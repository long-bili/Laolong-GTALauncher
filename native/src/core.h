// Laolong GTALauncher — Copyright (C) 2026 long-bili
// SPDX-License-Identifier: GPL-3.0-or-later

// Laolong GTALauncher — native core.
// All configuration I/O, process launching and diagnostics live here; the
// WebView2 front end is only the view (Material 3 markup) and talks to this
// through a small JSON message bridge.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <map>
#include <functional>

#include "../third_party/json.hpp"
using json = nlohmann::json;

namespace ini {
// `key = value` lines under `[section]`, `;`/`#` comments, quoted values that
// may hold a `;`, `#` or surrounding spaces — larp's own reader's rules.
std::string get(const std::string& text, const std::string& key, const std::string& section, bool hasSection, bool* found = nullptr);
std::map<std::string, std::string> entries(const std::string& text, const std::string& section, bool hasSection);
std::string set(const std::string& text, const std::string& key, const std::string& value, const std::string& section, bool hasSection);
std::string remove(const std::string& text, const std::string& key, const std::string& section, bool hasSection);
std::map<std::string, std::string> parseEnv(const std::string& text);
std::string splitValueText(const std::string& value);
}  // namespace ini

namespace core {

// ---------------------------------------------------------------- text/paths
std::string narrow(const std::wstring& w);
std::wstring widen(const std::string& s);
std::string trim(const std::string& s);

std::wstring userDataDir();    // %LOCALAPPDATA%\LaolongGTALauncher\WebView2
std::wstring dataDir();        // %APPDATA%\LaolongGTALauncher

// ---------------------------------------------------------------- state
struct Config {
    std::string larpRoot;
    std::string gameDir;
    std::string theme = "dark";
    std::string consoleProfile = "series-x";
    bool skipIntro = true;
    std::string streamBudget = "default";
    std::string cardBudget = "default";
    std::string titleArgs;
    bool useUserEnv = true;
    bool preClean = true;
    std::map<std::string, std::string> env;
    int nvHeapMb = 2048;
};

struct LaunchLine {
    long long t = 0;
    std::string stream;
    std::string text;
};

void init(HWND notifyWindow);
void shutdown();
void setEmitter(std::function<void(const json&)> fn);

json state();
json handle(const std::string& cmd, const json& args);

// Launch state shared with the window (used for the console view).
json launchState();
void stopLaunch();
bool launchRunning();

// Folder picker (IFileOpenDialog, blocks until the user chooses).
std::wstring pickFolder(HWND owner, const std::wstring& title, const std::wstring& initial);

}  // namespace core
