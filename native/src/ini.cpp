// Laolong GTALauncher — Copyright (C) 2026 long-bili
// SPDX-License-Identifier: GPL-3.0-or-later

// INI reading and writing that mirrors larp's own settings reader
// (crates/larp-hle/src/settings/file.rs): `key = value` lines under
// `[section]`, `;`/`#` comments, quoted values, comments preserved when a
// value changes, one line per key.
#include "core.h"

#include <algorithm>
#include <cctype>

namespace {

std::string ltrim(std::string s) {
    size_t i = 0;
    while (i < s.size() && (unsigned char)s[i] <= ' ') i++;
    return s.substr(i);
}
std::string rtrim(std::string s) {
    size_t n = s.size();
    while (n > 0 && (unsigned char)s[n - 1] <= ' ') n--;
    return s.substr(0, n);
}
std::string trimAll(const std::string& s) { return rtrim(ltrim(s)); }

std::vector<std::string> splitLines(const std::string& text) {
    std::string t = text;
    if (t.size() >= 3 && (unsigned char)t[0] == 0xEF && (unsigned char)t[1] == 0xBB && (unsigned char)t[2] == 0xBF) t = t.substr(3);
    std::vector<std::string> lines;
    size_t start = 0;
    for (size_t i = 0; i <= t.size(); i++) {
        if (i == t.size() || t[i] == '\n') {
            std::string line = t.substr(start, i - start);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(line);
            start = i + 1;
        }
    }
    if (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

std::string joinLines(const std::vector<std::string>& lines) {
    std::string out;
    for (size_t i = 0; i < lines.size(); i++) {
        out += lines[i];
        out += '\n';
    }
    return out;
}

// The text and where an inline comment starts (-1 when there is none).
struct Split {
    std::string value;
    int comment = -1;
};

Split splitValue(const std::string& value) {
    Split out;
    size_t start = 0;
    while (start < value.size() && (unsigned char)value[start] <= ' ') start++;
    if (start < value.size() && value[start] == '"') {
        std::string rest = value.substr(start + 1);
        std::vector<size_t> quotes;
        for (size_t i = 0; i < rest.size(); i++)
            if (rest[i] == '"') quotes.push_back(i);
        int end = -1;
        for (size_t at : quotes) {
            std::string after = rest.substr(at + 1);
            std::string a = ltrim(after);
            if (!a.empty() && (a[0] == ';' || a[0] == '#')) { end = (int)at; break; }
        }
        if (end < 0 && !quotes.empty()) {
            size_t last = quotes.back();
            if (trimAll(rest.substr(last + 1)).empty()) end = (int)last;
        }
        if (end >= 0) {
            size_t after = start + 1 + (size_t)end + 1;
            out.value = rest.substr(0, (size_t)end);
            size_t c = value.find_first_of(";#", after);
            out.comment = (c == std::string::npos) ? -1 : (int)c;
            return out;
        }
    }
    size_t c = value.find_first_of(";#");
    out.value = (c == std::string::npos) ? trimAll(value) : trimAll(value.substr(0, c));
    out.comment = (c == std::string::npos) ? -1 : (int)c;
    return out;
}

bool isPlainLine(const std::string& line) {
    std::string t = trimAll(line);
    if (t.empty()) return true;
    if (t[0] == ';' || t[0] == '#') return true;
    if (t.front() == '[' && t.back() == ']') return true;
    return false;
}

bool entryOf(const std::string& line, std::string& key, std::string& value) {
    std::string t = trimAll(line);
    if (t.empty() || t[0] == ';' || t[0] == '#' || t[0] == '[') return false;
    size_t eq = t.find('=');
    if (eq == std::string::npos) return false;
    key = trimAll(t.substr(0, eq));
    value = splitValue(t.substr(eq + 1)).value;
    return true;
}

bool sectionOf(const std::string& line, std::string& name) {
    std::string t = trimAll(line);
    if (t.size() >= 2 && t.front() == '[' && t.back() == ']') {
        name = trimAll(t.substr(1, t.size() - 2));
        return true;
    }
    return false;
}

std::string commentOf(const std::string& line) {
    size_t eq = line.find('=');
    if (eq == std::string::npos) return {};
    Split s = splitValue(line.substr(eq + 1));
    if (s.comment < 0) return {};
    return rtrim(line.substr(eq + 1 + (size_t)s.comment));
}

std::string writtenValue(const std::string& v) {
    bool quote = v.find_first_of(";#") != std::string::npos || trimAll(v) != v || (!v.empty() && v[0] == '"');
    return quote ? "\"" + v + "\"" : v;
}

}  // namespace

namespace ini {

std::string splitValueText(const std::string& value) { return splitValue(value).value; }

std::string get(const std::string& text, const std::string& key, const std::string& section, bool hasSection, bool* found) {
    auto lines = splitLines(text);
    std::string current;
    bool seenSection = false;
    std::string out;
    bool got = false;
    for (const auto& line : lines) {
        std::string name;
        if (sectionOf(line, name)) { current = name; seenSection = true; continue; }
        std::string k, v;
        if (!entryOf(line, k, v)) continue;
        if (k != key) continue;
        if (hasSection) {
            if (!seenSection || current != section) continue;
        }
        out = v;
        got = true;
    }
    if (found) *found = got;
    return out;
}

std::map<std::string, std::string> entries(const std::string& text, const std::string& section, bool hasSection) {
    std::map<std::string, std::string> out;
    auto lines = splitLines(text);
    std::string current;
    for (const auto& line : lines) {
        std::string name;
        if (sectionOf(line, name)) { current = name; continue; }
        std::string k, v;
        if (!entryOf(line, k, v)) continue;
        if (hasSection && current != section) continue;
        out[k] = v;
    }
    return out;
}

std::string set(const std::string& text, const std::string& key, const std::string& value, const std::string& section, bool hasSection) {
    auto lines = splitLines(text);
    std::string line = key + " = " + writtenValue(value);

    // The key's last line, comment kept.
    for (int i = (int)lines.size() - 1; i >= 0; i--) {
        std::string k, v;
        if (entryOf(lines[i], k, v) && k == key) {
            std::string comment = commentOf(lines[i]);
            lines[i] = comment.empty() ? line : line + " " + comment;
            return joinLines(lines);
        }
    }

    if (!hasSection) {
        int limit = (int)lines.size();
        for (size_t i = 0; i < lines.size(); i++) {
            std::string n;
            if (sectionOf(lines[i], n)) { limit = (int)i; break; }
        }
        int after = -1;
        for (int i = 0; i < limit; i++) {
            std::string k, v;
            if (entryOf(lines[i], k, v)) after = i;
        }
        if (after < 0) lines.insert(lines.begin(), line);
        else lines.insert(lines.begin() + after + 1, line);
        return joinLines(lines);
    }

    std::string header = "[" + section + "]";
    int start = -1;
    for (size_t i = 0; i < lines.size(); i++)
        if (trimAll(lines[i]) == header) { start = (int)i; break; }
    if (start < 0) {
        if (!lines.empty() && !trimAll(lines.back()).empty()) lines.push_back("");
        lines.push_back(header);
        lines.push_back(line);
        return joinLines(lines);
    }
    int end = (int)lines.size();
    for (size_t i = (size_t)start + 1; i < lines.size(); i++) {
        std::string n;
        if (sectionOf(lines[i], n)) { end = (int)i; break; }
    }
    int after = start;
    for (int i = start + 1; i < end; i++) {
        std::string k, v;
        if (entryOf(lines[i], k, v)) after = i;
    }
    lines.insert(lines.begin() + after + 1, line);
    return joinLines(lines);
}

std::string remove(const std::string& text, const std::string& key, const std::string& section, bool hasSection) {
    auto lines = splitLines(text);
    std::vector<std::string> out;
    std::string current;
    bool seenSection = false;
    for (const auto& line : lines) {
        std::string n;
        if (sectionOf(line, n)) { current = n; seenSection = true; }
        std::string k, v;
        if (entryOf(line, k, v) && k == key) {
            bool inSection = hasSection ? (seenSection && current == section) : true;
            if (inSection) continue;
        }
        out.push_back(line);
    }
    return joinLines(out);
}

std::map<std::string, std::string> parseEnv(const std::string& text) {
    std::map<std::string, std::string> out;
    for (auto line : splitLines(text)) {
        std::string t = trimAll(line);
        if (t.empty() || t[0] == '#' || t[0] == ';') continue;
        size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        out[trimAll(t.substr(0, eq))] = trimAll(t.substr(eq + 1));
    }
    return out;
}

}  // namespace ini
