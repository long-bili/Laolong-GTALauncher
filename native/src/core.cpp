// Laolong GTALauncher — Copyright (C) 2026 long-bili
// SPDX-License-Identifier: GPL-3.0-or-later

// Laolong GTALauncher — native core: configuration files, state, launching,
// tools and diagnostics. Every value the launcher shows or writes is read
// from, or written to, the files larp itself uses.
#include "core.h"
#include "resource.h"

#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <dxgi1_6.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <winhttp.h>
#include <wchar.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <filesystem>

#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "advapi32.lib")

namespace fs = std::filesystem;

namespace core {

std::string narrow(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring widen(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    if (n <= 0) n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring out(n, L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), out.data(), n) <= 0)
        MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), out.data(), n);
    return out;
}

std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && (unsigned char)s[a] <= ' ') a++;
    while (b > a && (unsigned char)s[b - 1] <= ' ') b--;
    return s.substr(a, b - a);
}

std::string lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}


json mandyState();  // defined in core scope below (after the anonymous namespace)

namespace {

HWND g_window = nullptr;
json buildState();
json buildLaunchState();
std::function<void(const json&)> g_emit;
Config g_config;
const wchar_t* TITLE_W = L"7952987A";
const char* TITLE_A = "7952987A";
const wchar_t* GAME_EXE = L"game_scarlett_master.exe";

// ---------------------------------------------------------------- files
std::string readFileUtf8(const std::wstring& p) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER size{};
    std::string out;
    if (GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < (1ll << 28)) {
        out.resize((size_t)size.QuadPart);
        DWORD read = 0;
        if (!ReadFile(h, out.data(), (DWORD)out.size(), &read, nullptr)) out.clear();
        else out.resize(read);
    }
    CloseHandle(h);
    return out;
}

bool writeFileUtf8(const std::wstring& p, const std::string& text) {
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(h, text.data(), (DWORD)text.size(), &written, nullptr) && written == text.size();
    CloseHandle(h);
    return ok;
}

bool fileExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}
bool dirExists(const std::wstring& p) {
    DWORD a = GetFileAttributesW(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
bool makeDirs(const std::wstring& p) {
    if (p.empty()) return false;
    if (dirExists(p)) return true;
    int r = SHCreateDirectoryExW(nullptr, p.c_str(), nullptr);
    return r == ERROR_SUCCESS || r == ERROR_ALREADY_EXISTS;
}

std::wstring join(const std::wstring& a, const std::wstring& b) {
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (b.size() > 1 && b[1] == L':') return b;
    std::wstring out = a;
    if (out.back() != L'\\' && out.back() != L'/') out += L'\\';
    size_t i = 0;
    while (i < b.size() && (b[i] == L'\\' || b[i] == L'/')) i++;
    return out + b.substr(i);
}

std::wstring normalizePath(const std::wstring& p) {
    if (p.empty()) return {};
    DWORD n = GetFullPathNameW(p.c_str(), 0, nullptr, nullptr);
    if (!n) return p;
    std::wstring out(n, L'\0');
    n = GetFullPathNameW(p.c_str(), n, out.data(), nullptr);
    out.resize(n);
    while (out.size() > 3 && (out.back() == L'\\' || out.back() == L'/')) out.pop_back();
    return out;
}

std::wstring exeDir() {
    wchar_t buf[MAX_PATH * 2];
    DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)std::size(buf));
    std::wstring p(buf, n);
    size_t at = p.find_last_of(L"\\/");
    return at == std::wstring::npos ? L"." : p.substr(0, at);
}

std::wstring appDataDir() {
    PWSTR path = nullptr;
    std::wstring out = exeDir();
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &path))) {
        out = join(path, L"LaolongGTALauncher");
        CoTaskMemFree(path);
    }
    makeDirs(out);
    return out;
}

std::wstring localAppDataDir() {
    PWSTR path = nullptr;
    std::wstring out = appDataDir();
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &path))) {
        out = join(path, L"LaolongGTALauncher");
        CoTaskMemFree(path);
    }
    makeDirs(out);
    return out;
}

std::string fmtBytes(unsigned long long n) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int i = 0;
    double v = (double)n;
    while (v >= 1024.0 && i < 4) { v /= 1024.0; i++; }
    char buf[64];
    snprintf(buf, sizeof(buf), (i == 0 ? "%.0f %s" : "%.1f %s"), v, units[i]);
    return buf;
}

std::string isoNow() {
    SYSTEMTIME st;
    GetSystemTime(&st);
    char buf[64];
    snprintf(buf, sizeof(buf), "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
             st.wSecond, st.wMilliseconds);
    return buf;
}

std::string isoFromFileTime(const FILETIME& ft) {
    FILETIME local{};
    SYSTEMTIME st{};
    FileTimeToLocalFileTime(&ft, &local);
    FileTimeToSystemTime(&local, &st);
    char buf[64];
    snprintf(buf, sizeof(buf), "%04u-%02u-%02uT%02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

// ---------------------------------------------------------------- config file
std::wstring configPath() { return join(appDataDir(), L"launcher.json"); }

void loadConfig() {
    std::string text = readFileUtf8(configPath());
    if (text.empty()) return;
    try {
        json j = json::parse(text);
        if (j.contains("larpRoot") && j["larpRoot"].is_string()) g_config.larpRoot = j["larpRoot"].get<std::string>();
        if (j.contains("gameDir") && j["gameDir"].is_string()) g_config.gameDir = j["gameDir"].get<std::string>();
        if (j.contains("ui") && j["ui"].contains("theme") && j["ui"]["theme"].is_string()) g_config.theme = j["ui"]["theme"];
        if (j.contains("launch")) {
            auto& l = j["launch"];
            if (l.contains("console") && l["console"].is_string()) g_config.consoleProfile = l["console"];
            if (l.contains("skipIntro") && l["skipIntro"].is_boolean()) g_config.skipIntro = l["skipIntro"];
            if (l.contains("streamBudget")) g_config.streamBudget = l["streamBudget"].is_string() ? l["streamBudget"].get<std::string>() : std::to_string(l["streamBudget"].get<long long>());
            if (l.contains("cardBudget")) g_config.cardBudget = l["cardBudget"].is_string() ? l["cardBudget"].get<std::string>() : std::to_string(l["cardBudget"].get<long long>());
            if (l.contains("titleArgs") && l["titleArgs"].is_string()) g_config.titleArgs = l["titleArgs"];
            if (l.contains("useUserEnv") && l["useUserEnv"].is_boolean()) g_config.useUserEnv = l["useUserEnv"];
            if (l.contains("preClean") && l["preClean"].is_boolean()) g_config.preClean = l["preClean"];
            if (l.contains("env") && l["env"].is_object())
                for (auto it = l["env"].begin(); it != l["env"].end(); ++it)
                    if (it.value().is_string()) g_config.env[it.key()] = it.value().get<std::string>();
        }
        if (j.contains("tools") && j["tools"].contains("nvHeapMb") && j["tools"]["nvHeapMb"].is_number())
            g_config.nvHeapMb = j["tools"]["nvHeapMb"].get<int>();
    } catch (...) {
    }
    g_config.larpRoot = narrow(normalizePath(widen(g_config.larpRoot)));
    g_config.gameDir = narrow(normalizePath(widen(g_config.gameDir)));
}

void saveConfig() {
    json j;
    j["larpRoot"] = g_config.larpRoot;
    j["gameDir"] = g_config.gameDir;
    j["ui"] = {{"theme", g_config.theme}, {"language", "zh"}};
    j["launch"] = {{"console", g_config.consoleProfile},
                   {"skipIntro", g_config.skipIntro},
                   {"streamBudget", g_config.streamBudget},
                   {"cardBudget", g_config.cardBudget},
                   {"titleArgs", g_config.titleArgs},
                   {"useUserEnv", g_config.useUserEnv},
                   {"preClean", g_config.preClean},
                   {"env", g_config.env}};
    j["tools"] = {{"nvHeapMb", g_config.nvHeapMb}};
    writeFileUtf8(configPath(), j.dump(2));
}

// ---------------------------------------------------------------- paths
std::wstring rootPath(std::initializer_list<const wchar_t*> parts) {
    if (g_config.larpRoot.empty()) return {};
    std::wstring p = widen(g_config.larpRoot);
    for (auto part : parts) p = join(p, part);
    return p;
}

std::wstring settingsPath() { return rootPath({L"data", TITLE_W, L"settings.ini"}); }

std::wstring resolveFile(const std::string& name) {
    if (name == "settings") return settingsPath();
    if (name == "options") return rootPath({L"options.ini"});
    if (name == "controls") return rootPath({L"controls.ini"});
    if (name == "userenv") return rootPath({L"user.env"});
    if (name == "gamedir") return rootPath({L"game-dir.txt"});
    throw std::runtime_error("unknown file " + name);
}

// ---------------------------------------------------------------- detection

// ---------------------------------------------------------------- reports
struct DirSize {
    unsigned long long bytes = 0;
    int files = 0;
};

DirSize dirSize(const std::wstring& dir, int depth = 0) {
    DirSize out;
    if (depth > 6) return out;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(join(dir, L"*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        std::wstring name = fd.cFileName;
        if (name == L"." || name == L"..") continue;
        std::wstring p = join(dir, name);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            DirSize sub = dirSize(p, depth + 1);
            out.bytes += sub.bytes;
            out.files += sub.files;
        } else {
            out.bytes += ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            out.files++;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return out;
}

json packageReport() {
    json out;
    out["missing"] = g_config.larpRoot.empty();
    if (g_config.larpRoot.empty()) {
        out["ok"] = false;
        out["checks"] = json::array();
        return out;
    }
    std::wstring root = widen(g_config.larpRoot);
    struct Check {
        const char* id;
        const wchar_t* rel;
        const char* label;
        const char* hint;
        bool optional;
        bool isDir;
    };
    const Check checks[] = {
        {"exe", L"bin\\larp.exe", "bin\\larp.exe", "核心可执行文件；缺失说明选错了目录或只解压了源码", false, false},
        {"shader", L"bin\\shader-replace", "bin\\shader-replace", "替换着色器；缺失会导致“no replacement shaders”启动失败", false, true},
        {"dlss", L"bin\\dlss", "bin\\dlss", "DLSS 模型（NVIDIA 用）", true, true},
        {"fsr", L"bin\\fsr", "bin\\fsr", "FSR 运行库（AMD / 通用）", true, true},
        {"d3d12", L"bin\\D3D12", "bin\\D3D12", "Agility SDK 运行时（可选）", true, true},
        {"streamline", L"bin\\streamline", "bin\\streamline", "Streamline（MFG Unlocker 需要）", true, true},
        {"options", L"options.ini", "options.ini", "启动器选项（stream_budget / card_budget）", true, false},
        {"data", L"data", "data", "存档与设置目录", true, true},
        {"logs", L"logs", "logs", "运行日志目录", true, true},
        {"mods", L"mods", "mods", "模组目录（.dll / .asi）", true, true},
    };
    json arr = json::array();
    bool ok = true;
    for (auto& c : checks) {
        std::wstring p = join(root, c.rel);
        bool exists = c.isDir ? dirExists(p) : fileExists(p);
        if (!exists && !c.optional) ok = false;
        arr.push_back({{"id", c.id}, {"label", c.label}, {"ok", exists}, {"optional", c.optional}, {"hint", exists ? "" : c.hint}, {"path", narrow(p)}});
    }
    std::string build;
    for (auto name : {L"BUILD.txt", L"bin\\BUILD.txt"}) {
        std::string t = readFileUtf8(join(root, name));
        if (!trim(t).empty()) {
            size_t at = t.find('\n');
            build = trim(at == std::string::npos ? t : t.substr(0, at));
            break;
        }
    }
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    std::string exeSize, exeMtime;
    if (GetFileAttributesExW(join(root, L"bin\\larp.exe").c_str(), GetFileExInfoStandard, &fad)) {
        exeSize = fmtBytes(((unsigned long long)fad.nFileSizeHigh << 32) | fad.nFileSizeLow);
        exeMtime = isoFromFileTime(fad.ftLastWriteTime);
    }
    out["ok"] = ok;
    out["root"] = g_config.larpRoot;
    out["build"] = build;
    out["exeSize"] = exeSize;
    out["exeMtime"] = exeMtime;
    out["checks"] = arr;
    return out;
}

json gameReport() {
    json out;
    // larp's own game-dir.txt (written by configure.cmd or by this launcher)
    // wins; the stored copy is the fallback for a package without one.
    std::string dirStr;
    {
        std::string txt = readFileUtf8(rootPath({L"game-dir.txt"}));
        size_t at = txt.find_first_of("\r\n");
        std::string line = trim(at == std::string::npos ? txt : txt.substr(0, at));
        if (line.size() >= 2 && line.front() == '"' && line.back() == '"') line = line.substr(1, line.size() - 2);
        dirStr = line;
    }
    // A relative path is relative to the Larp folder (as the package's .cmd
    // files run from there); a path that does not exist falls back to the
    // copy saved by this launcher.
    if (!dirStr.empty()) {
        std::wstring p = widen(dirStr);
        if (p.size() > 1 && p[1] != L':') p = join(widen(g_config.larpRoot), p);
        p = normalizePath(p);
        if (dirExists(p)) dirStr = narrow(p);
        else dirStr.clear();
    }
    if (dirStr.empty()) dirStr = g_config.gameDir;
    out["dir"] = dirStr;
    out["ok"] = false;
    out["checks"] = json::array();
    if (dirStr.empty() || !dirExists(widen(dirStr))) return out;
    std::wstring dir = widen(dirStr);
    json checks = json::array();

    bool hasExe = fileExists(join(dir, GAME_EXE));
    checks.push_back({{"id", "exe"}, {"ok", hasExe}, {"label", narrow(GAME_EXE)}, {"detail", hasExe ? "已找到" : "缺少"}});

    int rpf = 0;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(join(dir, L"*.rpf").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) rpf++;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    checks.push_back({{"id", "rpf"}, {"ok", rpf > 0}, {"label", ".rpf 归档"}, {"detail", rpf ? std::to_string(rpf) + " 个" : "缺少"}});

    std::wstring ttdb = join(dir, L"data\\ttdb\\graphics\\ttdb_graphics.ttpf");
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    unsigned long long ttdbSize = 0;
    if (GetFileAttributesExW(ttdb.c_str(), GetFileExInfoStandard, &fad))
        ttdbSize = ((unsigned long long)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
    std::string detail;
    if (!ttdbSize) detail = "缺少";
    else {
        detail = std::to_string(ttdbSize) + " 字节";
        detail += (ttdbSize == 34411776ULL) ? "（正确）" : "（应为 34,411,776）";
    }
    checks.push_back({{"id", "ttdb"}, {"ok", ttdbSize == 34411776ULL}, {"label", "ttdb_graphics.ttpf"}, {"detail", detail}});

    bool ok = true;
    for (auto& c : checks)
        if (!c["ok"].get<bool>()) ok = false;
    out["ok"] = ok;
    out["checks"] = checks;
    out["rpfCount"] = rpf;
    out["ttdbSize"] = ttdbSize;
    return out;
}

json savesReport() {
    json out;
    out["has"] = false;
    if (g_config.larpRoot.empty()) return out;
    std::wstring base = rootPath({L"data", TITLE_W});
    std::wstring saves = join(base, L"saves");
    std::wstring storage = join(base, L"storage");
    bool hasSaves = dirExists(saves), hasStorage = dirExists(storage);
    out["path"] = narrow(base);
    if (!hasSaves && !hasStorage) return out;
    out["has"] = true;
    if (hasSaves) {
        DirSize s = dirSize(saves);
        out["saves"] = {{"bytes", s.bytes}, {"files", s.files}};
    }
    if (hasStorage) {
        DirSize s = dirSize(storage);
        out["storage"] = {{"bytes", s.bytes}, {"files", s.files}};
    }
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    std::wstring newest = hasSaves ? saves : storage;
    if (GetFileAttributesExW(newest.c_str(), GetFileExInfoStandard, &fad)) out["mtime"] = isoFromFileTime(fad.ftLastWriteTime);
    return out;
}

json modsReport() {
    json out;
    out["dir"] = g_config.larpRoot.empty() ? "" : narrow(rootPath({L"mods"}));
    json list = json::array();
    std::wstring dir = rootPath({L"mods"});
    if (!dir.empty() && dirExists(dir)) {
        std::error_code ec;
        int count = 0;
        for (auto it = fs::recursive_directory_iterator(fs::path(dir), fs::directory_options::skip_permission_denied, ec);
             it != fs::recursive_directory_iterator() && !ec && count < 300; it.increment(ec)) {
            if (!it->is_regular_file(ec)) continue;
            auto size = (unsigned long long)it->file_size(ec);
            list.push_back({{"name", narrow(it->path().filename().wstring())},
                            {"path", narrow(it->path().wstring())},
                            {"size", size}});
            count++;
        }
    }
    out["list"] = list;
    return out;
}

// ---------------------------------------------------------------- hardware
struct Hardware {
    std::string gpu, driver, cpu, os;
    unsigned long long gpuRam = 0, ram = 0;
    int cores = 0, threads = 0;
    unsigned int build = 0;
    long long at = 0;
};
Hardware g_hw;
std::mutex g_hwMu;

Hardware queryHardware() {
    Hardware hw;
    IDXGIFactory1* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        IDXGIAdapter1* best = nullptr;
        unsigned long long bestMem = 0;
        for (UINT i = 0; factory->EnumAdapters1(i, &best) == S_OK; i++) {
            DXGI_ADAPTER_DESC1 desc{};
            if (SUCCEEDED(best->GetDesc1(&desc))) {
                if (!(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
                    unsigned long long mem = desc.DedicatedVideoMemory;
                    if (!best) bestMem = 0;
                    if (hw.gpu.empty() || mem > bestMem) {
                        hw.gpu = narrow(desc.Description);
                        hw.gpuRam = mem;
                        bestMem = mem;
                    }
                }
            }
            best->Release();
        }
        factory->Release();
    }
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) hw.ram = ms.ullTotalPhys;

    wchar_t buf[512];
    DWORD size = sizeof(buf);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString",
                     RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS)
        hw.cpu = trim(narrow(buf));

    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    hw.threads = (int)si.dwNumberOfProcessors;
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    if (len) {
        std::vector<char> data(len);
        if (GetLogicalProcessorInformationEx(RelationProcessorCore, (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)data.data(), &len)) {
            DWORD offset = 0;
            while (offset < len) {
                auto* info = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)(data.data() + offset);
                if (info->Relationship == RelationProcessorCore) hw.cores++;
                offset += info->Size;
            }
        }
    }
    if (!hw.cores) hw.cores = hw.threads;

    size = sizeof(buf);
    std::string product = "Windows";
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"ProductName", RRF_RT_REG_SZ,
                     nullptr, buf, &size) == ERROR_SUCCESS)
        product = narrow(buf);
    DWORD build = 0;
    size = sizeof(buf);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"CurrentBuildNumber",
                     RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS)
        build = (DWORD)atoi(narrow(buf).c_str());
    hw.build = build;
    if (build >= 22000) {
        size_t at = product.find("Windows 10");
        if (at != std::string::npos) product.replace(at, 10, "Windows 11");
    }
    hw.os = product;

    // Driver version of the first display adapter class key.
    HKEY key;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\0000",
                      0, KEY_READ, &key) == ERROR_SUCCESS) {
        size = sizeof(buf);
        if (RegGetValueW(key, nullptr, L"DriverVersion", RRF_RT_REG_SZ, nullptr, buf, &size) == ERROR_SUCCESS)
            hw.driver = narrow(buf);
        RegCloseKey(key);
    }
    hw.at = nowMs();
    return hw;
}

const Hardware& hardware() {
    std::lock_guard<std::mutex> lock(g_hwMu);
    if (g_hw.at == 0 || nowMs() - g_hw.at > 10 * 60 * 1000) g_hw = queryHardware();
    return g_hw;
}

// ---------------------------------------------------------------- launch manager
struct Launch {
    bool running = false;
    HANDLE process = nullptr;
    DWORD pid = 0;
    std::string id, command;
    long long startedAt = 0;
    std::vector<LaunchLine> lines;
    json exitInfo;
    bool hasExit = false;
    std::mutex mu;
    std::condition_variable cv;
    std::deque<LaunchLine> pending;
    std::thread flusher, waiter;
    bool stopFlusher = false;
    std::map<std::string, std::string> envUsed;
};

Launch g_launch;

void emit(const json& j) {
    if (g_emit) g_emit(j);
}

void pushLine(const std::string& stream, const std::string& text) {
    LaunchLine line{nowMs(), stream, text};
    {
        std::lock_guard<std::mutex> lock(g_launch.mu);
        g_launch.lines.push_back(line);
        if (g_launch.lines.size() > 2000) g_launch.lines.erase(g_launch.lines.begin(), g_launch.lines.begin() + 500);
        g_launch.pending.push_back(line);
    }
    g_launch.cv.notify_one();
}

json lineJson(const LaunchLine& l) { return {{"t", l.t}, {"stream", l.stream}, {"text", l.text}}; }

void flushLoop() {
    for (;;) {
        std::deque<LaunchLine> batch;
        {
            std::unique_lock<std::mutex> lock(g_launch.mu);
            g_launch.cv.wait_for(lock, std::chrono::milliseconds(120), [&] { return g_launch.stopFlusher || !g_launch.pending.empty(); });
            if (g_launch.stopFlusher && g_launch.pending.empty()) return;
            batch.swap(g_launch.pending);
        }
        if (!batch.empty()) {
            json arr = json::array();
            for (auto& l : batch) arr.push_back(lineJson(l));
            emit({{"event", "lines"}, {"lines", arr}});
        }
    }
}

void readerLoop(HANDLE pipe, const char* stream) {
    std::string buffer;
    char chunk[4096];
    DWORD read = 0;
    while (ReadFile(pipe, chunk, sizeof(chunk), &read, nullptr) && read > 0) {
        buffer.append(chunk, read);
        for (;;) {
            size_t at = buffer.find('\n');
            if (at == std::string::npos) break;
            std::string line = buffer.substr(0, at);
            buffer.erase(0, at + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) pushLine(stream, line);
        }
    }
    if (!buffer.empty()) pushLine(stream, buffer);
    CloseHandle(pipe);
}

std::string quoteArg(const std::string& arg) {
    if (arg.find_first_of(" \t") == std::string::npos && !arg.empty()) return arg;
    std::string out = "\"";
    for (size_t i = 0; i < arg.size(); i++) {
        if (arg[i] == '"') out += "\\\"";
        else out += arg[i];
    }
    out += "\"";
    return out;
}

std::vector<wchar_t> buildEnvBlock(const std::map<std::string, std::string>& extra) {
    std::map<std::string, std::string, std::less<>> vars;
    LPWCH block = GetEnvironmentStringsW();
    if (block) {
        for (LPWCH p = block; *p;) {
            std::wstring entry(p);
            p += entry.size() + 1;
            std::string e = narrow(entry);
            size_t eq = e.find('=');
            if (eq == std::string::npos) continue;
            std::string name = e.substr(0, eq);
            if (name.empty() || name[0] == '=') continue;  // hidden drive variables
            if (lower(name).rfind("larp_", 0) == 0) continue;
            if (name == "RUST_LOG") continue;
            vars[name] = e.substr(eq + 1);
        }
        FreeEnvironmentStringsW(block);
    }
    for (auto& [k, v] : extra) vars[k] = v;
    std::string joined;
    for (auto& [k, v] : vars) {
        joined += k;
        joined += '=';
        joined += v;
        joined += '\0';
    }
    joined += '\0';
    std::wstring wide = widen(joined);
    std::vector<wchar_t> out(wide.begin(), wide.end());
    out.push_back(L'\0');
    return out;
}

json diagnosis(int code, const std::string& error, int seconds) {
    json out;
    out["exit"] = {{"code", code}, {"seconds", seconds}};
    if (!error.empty()) {
        out["level"] = "warn";
        out["title"] = "进程未能启动";
        out["text"] = error;
        out["fixes"] = json::array();
        return out;
    }
    auto set = [&](const char* level, const char* title, const char* text, std::vector<std::string> fixes) {
        out["level"] = level;
        out["title"] = title;
        out["text"] = text;
        out["fixes"] = fixes;
    };
    switch (code) {
        case 0:
            set("ok", "正常退出", "游戏关闭，没有错误。", {});
            break;
        case -2005270523:
            set("error", "GPU 设备移除 / 着色器堆耗尽（0x887A0005）", "NVIDIA 显卡最常见的崩溃：驱动默认只给 512 MiB 着色器堆。",
                {"用“工具 → 写入着色器堆”写入 2048 MB（8-10 GB 显存用 1024 MB），需要管理员权限。",
                 "改用 Series S 配置并保持 stream_budget = default。",
                 "关闭后台占用显存的程序（浏览器、壁纸引擎、覆盖层）。"});
            break;
        case -1073741819:
            set("error", "访问冲突 0xC0000005", "AMD RX 9000 系列常见于 amdxc64.dll 崩溃。",
                {"更新到最新的 AMD Radeon 测试版驱动。", "清空 Larp\\cache 后重新进入游戏（首次编译会较慢）。",
                 "在“工具 → 诊断”里打开 D3D12 DRED，日志会指出崩溃的命令。"});
            break;
        case -1073740791:
            set("error", "WaterTarget：没有宿主副本", "通常是选错了显卡（跑到核显）或显存不足。",
                {"在 Windows 设置 → 系统 → 显示 → 显卡 中把 larp.exe 设为“高性能”。",
                 "改用 Series S 启动，并把 stream_budget 设为 2000-2500。", "降低纹理细节（降 1-2 级）。"});
            break;
        case -2147483645:
            set("error", "断言失败 0x80000003", "常见原因：缺少 ttdb 纹理数据库、自定义分辨率、或流式加载死锁。",
                {"确认 data\\ttdb\\graphics\\ttdb_graphics.ttpf = 34,411,776 字节（见概览页检查项）。",
                 "把 stream_budget 恢复为 default，不要低于自动值。", "换用 1920x1080 / 2560x1440 等内置分辨率再试。"});
            break;
        case 78:
            set("error", "不支持的 GPU", "显卡缺少 D3D12 光线追踪或网格着色器。", {"需要 RTX 20 系 / RX 6000 系以上。"});
            break;
        default:
            set("warn", ("退出码 " + std::to_string(code)).c_str(),
                "未收录的退出码。可以在“工具 → 打包日志”生成 zip 并附到 GitHub Issues。",
                {"运行“工具 → 启动时间线”查看时间线。", "打包日志后检查 play.log 的最后几行。"});
            break;
    }
    out["code"] = code;
    return out;
}

std::wstring quoteWinArg(const std::wstring& arg);

// ------------------------------------------------------------- pre-launch memory cleanup
void emit(const json& j);       // defined in the launch section below
void pushLine(const std::string& stream, const std::string& text);
// Safe by design: nothing is terminated, nothing is unloaded. We only ask
// Windows to move pages that are not currently in use out of process working
// sets (EmptyWorkingSet) and to empty the standby list / file cache, which is
// plain cache. Running programs keep working; they may page back in slowly.
bool enablePrivilege(const wchar_t* name) {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok)) return false;
    TOKEN_PRIVILEGES tp{};
    tp.PrivilegeCount = 1;
    if (!LookupPrivilegeValueW(nullptr, name, &tp.Privileges[0].Luid)) { CloseHandle(tok); return false; }
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    BOOL ok = AdjustTokenPrivileges(tok, FALSE, &tp, sizeof(tp), nullptr, nullptr);
    DWORD err = GetLastError();
    CloseHandle(tok);
    return ok && err == ERROR_SUCCESS;
}

json lastMemClean;

json memoryCleanup() {
    const double MB = 1024.0 * 1024.0;
    json out;
    out["ok"] = true;
    try {

    MEMORYSTATUSEX before{};
    before.dwLength = sizeof(before);
    GlobalMemoryStatusEx(&before);
    const unsigned long long availBefore = before.ullAvailPhys;

    enablePrivilege(L"SeProfileSingleProcessPrivilege");
    enablePrivilege(L"SeIncreaseQuotaPrivilege");

    auto k32 = GetModuleHandleW(L"kernel32.dll");
    auto pEmpty = (BOOL(WINAPI*)(HANDLE))GetProcAddress(k32, "K32EmptyWorkingSet");
    auto pMemInfo = (BOOL(WINAPI*)(HANDLE, PROCESS_MEMORY_COUNTERS*, DWORD))GetProcAddress(k32, "K32GetProcessMemoryInfo");
    if (!pEmpty) { auto psapi = LoadLibraryW(L"psapi.dll"); if (psapi) pEmpty = (BOOL(WINAPI*)(HANDLE))GetProcAddress(psapi, "EmptyWorkingSet"); }
    if (!pMemInfo) { auto psapi = LoadLibraryW(L"psapi.dll"); if (psapi) pMemInfo = (BOOL(WINAPI*)(HANDLE, PROCESS_MEMORY_COUNTERS*, DWORD))GetProcAddress(psapi, "GetProcessMemoryInfo"); }

    const DWORD self = GetCurrentProcessId();
    const bool gameRunning = g_launch.running; // never touch a running game
    unsigned long long wsBefore = 0, wsAfter = 0;
    int tried = 0, trimmed = 0;

    auto forEachProcess = [&](const std::function<void(HANDLE, const PROCESSENTRY32W&)>& fn) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return;
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        if (Process32FirstW(snap, &pe)) {
            do {
                if (pe.th32ProcessID == self || pe.th32ProcessID == 0) continue;
                HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_QUOTA | PROCESS_VM_READ,
                                       FALSE, pe.th32ProcessID);
                if (h) { fn(h, pe); CloseHandle(h); }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
    };

    forEachProcess([&](HANDLE h, const PROCESSENTRY32W&) {
        PROCESS_MEMORY_COUNTERS mc{};
        mc.cb = sizeof(mc);
        if (pMemInfo && pMemInfo(h, &mc, sizeof(mc))) wsBefore += mc.WorkingSetSize;
    });

    if (!gameRunning && pEmpty) {
        forEachProcess([&](HANDLE h, const PROCESSENTRY32W& pe) {
            (void)pe;
            tried++;
            if (pEmpty(h)) trimmed++;
        });
        forEachProcess([&](HANDLE h, const PROCESSENTRY32W&) {
            PROCESS_MEMORY_COUNTERS mc{};
            mc.cb = sizeof(mc);
            if (pMemInfo && pMemInfo(h, &mc, sizeof(mc))) wsAfter += mc.WorkingSetSize;
        });
    } else {
        wsAfter = wsBefore;
    }

    // Empty the standby list (plain cache: pages on it are re-read from disk
    // if something needs them again — no data is lost, no process is stopped).
    bool purgeOk = false;
    auto ntdll = GetModuleHandleW(L"ntdll.dll");
    auto pNtSetSysInfo = (LONG(WINAPI*)(ULONG, PVOID, ULONG))GetProcAddress(ntdll, "NtSetSystemInformation");
    if (pNtSetSysInfo) {
        ULONG cmd = 4; // MemoryPurgeStandbyList
        LONG st = pNtSetSysInfo(80 /*SystemMemoryListInformation*/, &cmd, sizeof(cmd));
        purgeOk = (st == 0);
        if (!purgeOk) {
            cmd = 3; // MemoryPurgeLowPriorityStandbyList
            st = pNtSetSysInfo(80, &cmd, sizeof(cmd));
            purgeOk = (st == 0);
        }
    }

    // NOTE: we deliberately do NOT touch SetSystemFileCacheSize here. The
    // trim/restore trick can leave the file cache capped if the restore fails,
    // which would make the whole system (and the game) crawl afterwards.

    MEMORYSTATUSEX after{};
    after.dwLength = sizeof(after);
    GlobalMemoryStatusEx(&after);
    const unsigned long long availAfter = after.ullAvailPhys;

    const double freedWS = wsAfter < wsBefore ? (wsBefore - wsAfter) / MB : 0.0;
    const double availFreed = availAfter > availBefore ? (availAfter - availBefore) / MB : 0.0;
    const bool low = availAfter < (2ull << 30) || after.ullAvailPhys * 100.0 / after.ullTotalPhys < 12.0;

    out["freedMB"] = (int)(freedWS + 0.5);
    out["availBeforeMB"] = (int)(availBefore / MB);
    out["availAfterMB"] = (int)(availAfter / MB);
    out["totalMB"] = (int)(before.ullTotalPhys / MB);
    out["tried"] = tried;
    out["trimmed"] = trimmed;
    out["purgeOk"] = purgeOk;
    out["gameRunning"] = gameRunning;
    out["lowMemory"] = low;
    if (low) {
        char buf[256];
        snprintf(buf, sizeof(buf), "清理后可用内存约 %d MB（占 %.0f%%），仍然偏低。建议关闭占用内存的大型程序，或改用 Series S 档位。",
                 (int)(availAfter / MB), after.ullAvailPhys * 100.0 / after.ullTotalPhys);
        out["lowMemoryWarning"] = buf;
    }
    out["freedTotalMB"] = (int)(freedWS / MB + availFreed + 0.5);
    lastMemClean = out;
    } catch (const std::exception& e) {
        out["ok"] = false;
        out["error"] = e.what();
    } catch (...) {
        out["ok"] = false;
        out["error"] = "unknown";
    }
    return out;
}

void logMemResult(const json& r) {
    std::string line = "内存清理：";
    if (r.value("gameRunning", false)) {
        line += "游戏运行中，仅清理系统缓存，不修剪程序工作集；";
    } else {
        line += "修剪 " + std::to_string(r.value("trimmed", 0)) + " 个进程工作集";
        if (r.value("purgeOk", false)) line += "，已清空待机缓存";
        line += "；";
    }
    if (r["availAfterMB"].get<int>() > r["availBeforeMB"].get<int>()) {
        line += "可用内存 " + std::to_string(r["availBeforeMB"].get<int>()) + " → "
              + std::to_string(r["availAfterMB"].get<int>()) + " MB";
    } else {
        line += "可用内存 " + std::to_string(r["availAfterMB"].get<int>()) + " MB";
    }
    if (r["freedMB"].get<int>() > 0) line += "（释放约 " + std::to_string(r["freedMB"].get<int>()) + " MB）";
    pushLine("launcher", line);
    if (r.value("lowMemory", false)) {
        pushLine("launcher", "内存提示：" + r.value("lowMemoryWarning", "可用内存偏低，建议关闭占用内存的程序。"));
        json d;
        d["level"] = "warn";
        d["title"] = "可用内存偏低";
        d["text"] = r.value("lowMemoryWarning", "");
        d["fixes"] = json::array({"关闭浏览器等占用内存的程序", "或改用 Series S 档位以降低内存预算"});
        emit(d);
    }
}

struct LaunchPlan {
    std::wstring exe, cwd;
    std::string command;
    std::vector<std::wstring> args;
    std::map<std::string, std::string> env;
    json envShown = json::array();
};

bool parseBudget(const std::string& v, int& out) {
    if (v.empty() || lower(v) == "default") return false;
    char* end = nullptr;
    long n = strtol(v.c_str(), &end, 10);
    if (!end || *end || n <= 0) return false;
    out = (int)n;
    return true;
}

LaunchPlan buildPlan() {
    if (g_config.larpRoot.empty()) throw std::runtime_error("尚未指定 Larp 目录");
    std::wstring root = widen(g_config.larpRoot);
    LaunchPlan plan;
    plan.exe = join(join(root, L"bin"), L"larp.exe");
    if (!fileExists(plan.exe)) throw std::runtime_error("找不到 " + narrow(plan.exe));

    json game = gameReport();
    std::string gameDir = game["dir"].get<std::string>();
    if (gameDir.empty()) throw std::runtime_error("尚未指定游戏目录（需要包含 game_scarlett_master.exe）");
    std::wstring gameExe = join(widen(gameDir), GAME_EXE);
    if (!fileExists(gameExe)) throw std::runtime_error("找不到 " + narrow(gameExe));

    plan.cwd = root;
    plan.env["LARP_CACHE_DIR"] = narrow(join(root, L"cache"));
    plan.env["LARP_DATA_DIR"] = narrow(join(root, L"data"));
    if (dirExists(join(root, L"bin\\dlss"))) plan.env["LARP_DLSS_PATH"] = narrow(join(root, L"bin\\dlss"));
    if (dirExists(join(root, L"bin\\fsr"))) plan.env["LARP_FSR_PATH"] = narrow(join(root, L"bin\\fsr"));
    if (dirExists(join(root, L"bin\\shader-replace"))) plan.env["LARP_SHADER_REPLACE"] = narrow(join(root, L"bin\\shader-replace"));
    plan.env["LARP_GAME_DIR"] = gameDir;
    makeDirs(join(root, L"cache"));
    makeDirs(join(root, L"data"));

    if (g_config.useUserEnv) {
        auto fromFile = ini::parseEnv(readFileUtf8(join(root, L"user.env")));
        for (auto& [k, v] : fromFile) plan.env[k] = v;
    }
    for (auto& [k, v] : g_config.env) {
        if (v.empty()) plan.env.erase(k);
        else plan.env[k] = v;
    }

    plan.args.push_back(L"run");
    plan.args.push_back(gameExe);
    plan.args.push_back(L"--execute");
    plan.args.push_back(L"--console");
    plan.args.push_back(g_config.consoleProfile == "series-s" ? L"series-s" : L"series-x");
    int budget = 0;
    if (parseBudget(g_config.streamBudget, budget)) {
        plan.args.push_back(L"--stream-budget");
        plan.args.push_back(widen(std::to_string(budget)));
    }
    if (parseBudget(g_config.cardBudget, budget)) {
        plan.args.push_back(L"--card-budget");
        plan.args.push_back(widen(std::to_string(budget)));
    }
    std::vector<std::wstring> titleArgs;
    if (!trim(g_config.titleArgs).empty()) {
        std::string rest = trim(g_config.titleArgs);
        size_t i = 0;
        while (i < rest.size()) {
            while (i < rest.size() && rest[i] == ' ') i++;
            size_t start = i;
            while (i < rest.size() && rest[i] != ' ') i++;
            if (i > start) titleArgs.push_back(widen(rest.substr(start, i - start)));
        }
    } else if (g_config.skipIntro) {
        titleArgs.push_back(L"-skipToIIS");
    }
    if (!titleArgs.empty()) {
        plan.args.push_back(L"--");
        for (auto& a : titleArgs) plan.args.push_back(a);
    }

    std::string cmd = "\"" + narrow(plan.exe) + "\"";
    for (auto& a : plan.args) cmd += " " + quoteArg(narrow(a));
    plan.command = cmd;
    for (auto& [k, v] : plan.env) plan.envShown.push_back(json::array({k, v}));
    return plan;
}

void finishLaunch(int code, const std::string& error);

void waitLoop() {
    WaitForSingleObject(g_launch.process, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(g_launch.process, &code);
    CloseHandle(g_launch.process);
    g_launch.process = nullptr;
    // Let the readers drain.
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    finishLaunch((int)(int32_t)code, "");
}

void finishLaunch(int code, const std::string& error) {
    {
        std::lock_guard<std::mutex> lock(g_launch.mu);
        g_launch.running = false;
        g_launch.hasExit = true;
        g_launch.exitInfo = {{"code", code}, {"error", error}, {"seconds", (int)((nowMs() - g_launch.startedAt) / 1000)}};
    }
    int seconds = (int)((nowMs() - g_launch.startedAt) / 1000);
    json d = diagnosis(code, error, seconds);
    pushLine("launcher", "游戏进程结束：" + (error.empty() ? ("退出码 " + std::to_string(code)) : error));
    emit({{"event", "exit"}, {"info", d}});
}

void startLaunch() {
    if (g_launch.running) throw std::runtime_error("游戏已在运行");
    LaunchPlan plan = buildPlan();

    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE outRead = nullptr, outWrite = nullptr, errRead = nullptr, errWrite = nullptr;
    if (!CreatePipe(&outRead, &outWrite, &sa, 0) || !CreatePipe(&errRead, &errWrite, &sa, 0))
        throw std::runtime_error("无法创建输出管道");
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(errRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = outWrite;
    si.hStdError = errWrite;
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    si.hStdInput = (nul == INVALID_HANDLE_VALUE) ? GetStdHandle(STD_INPUT_HANDLE) : nul;
    PROCESS_INFORMATION pi{};

    std::wstring cmdline;
    cmdline += L"\"" + plan.exe + L"\"";
    for (auto& a : plan.args) cmdline += L" " + quoteWinArg(a);
    std::wstring cwd = plan.cwd;
    std::vector<wchar_t> env = buildEnvBlock(plan.env);

    // Run the cleanup BEFORE larp.exe is created, so the freed memory is
    // available to the game. Console lines are pushed after the line reset
    // below (they would be wiped otherwise).
    if (g_config.preClean) {
        try { lastMemClean = memoryCleanup(); }
        catch (...) { lastMemClean = {{"ok", false}, {"error", "清理过程出错"}}; }
    }

    BOOL ok = CreateProcessW(plan.exe.c_str(), cmdline.data(), nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT, env.data(), cwd.c_str(), &si, &pi);
    CloseHandle(outWrite);
    CloseHandle(errWrite);
    if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) {
        CloseHandle(outRead);
        CloseHandle(errRead);
        DWORD err = GetLastError();
        throw std::runtime_error("无法启动 larp.exe（错误 " + std::to_string(err) + "）");
    }
    CloseHandle(pi.hThread);

    {
        std::lock_guard<std::mutex> lock(g_launch.mu);
        g_launch.running = true;
        g_launch.process = pi.hProcess;
        g_launch.pid = pi.dwProcessId;
        g_launch.startedAt = nowMs();
        g_launch.command = plan.command;
        g_launch.envUsed = plan.env;
        g_launch.lines.clear();
        g_launch.pending.clear();
        g_launch.hasExit = false;
        g_launch.exitInfo = json::object();
        g_launch.id = std::to_string(pi.dwProcessId);
    }
    if (g_launch.flusher.joinable()) g_launch.flusher.join();
    {
        std::lock_guard<std::mutex> lock(g_launch.mu);
        g_launch.stopFlusher = false;
    }
    g_launch.flusher = std::thread(flushLoop);
    if (g_launch.waiter.joinable()) g_launch.waiter.join();
    g_launch.waiter = std::thread(waitLoop);

    std::thread(readerLoop, outRead, "stdout").detach();
    std::thread(readerLoop, errRead, "stderr").detach();

    if (g_config.preClean && lastMemClean.is_object()) logMemResult(lastMemClean);
    pushLine("launcher", "启动命令：" + plan.command);
    pushLine("launcher", "工作目录：" + narrow(plan.cwd));
    emit({{"event", "status"}, {"data", buildLaunchState()}});
}

// ---------------------------------------------------------------- process helpers
struct CaptureResult {
    bool ok = false;
    int code = 0;
    std::string out;
    std::string error;
};

std::wstring quoteWinArg(const std::wstring& arg) {
    if (arg.find_first_of(L" \t") == std::wstring::npos) return arg;
    return L"\"" + arg + L"\"";
}

bool validUtf8(const std::string& s) {
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = (unsigned char)s[i];
        int extra = 0;
        if (c < 0x80) extra = 0;
        else if ((c & 0xE0) == 0xC0) extra = 1;
        else if ((c & 0xF0) == 0xE0) extra = 2;
        else if ((c & 0xF8) == 0xF0) extra = 3;
        else return false;
        if (i + extra >= s.size()) return false;
        for (int k = 1; k <= extra; k++)
            if (((unsigned char)s[i + k] & 0xC0) != 0x80) return false;
        i += extra + 1;
    }
    return true;
}

std::string sanitizeUtf8(const std::string& s) {
    if (validUtf8(s)) return s;
    int n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), nullptr, 0);
    if (n <= 0) return s;
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), w.data(), n);
    return narrow(w);
}

CaptureResult runCapture(const std::wstring& exe, const std::wstring& args, const std::wstring& cwd, int timeoutMs = 120000) {
    CaptureResult res;
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE readEnd = nullptr, writeEnd = nullptr;
    if (!CreatePipe(&readEnd, &writeEnd, &sa, 0)) {
        res.error = "无法创建管道";
        return res;
    }
    SetHandleInformation(readEnd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = writeEnd;
    si.hStdError = writeEnd;
    PROCESS_INFORMATION pi{};
    std::wstring cmd = quoteWinArg(exe) + (args.empty() ? L"" : L" " + args);
    std::wstring dir = cwd;
    BOOL ok = CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
                             dir.empty() ? nullptr : dir.c_str(), &si, &pi);
    CloseHandle(writeEnd);
    if (!ok) {
        CloseHandle(readEnd);
        res.error = "无法启动 " + narrow(exe);
        return res;
    }
    std::string out;
    std::thread reader([&] {
        char buf[4096];
        DWORD read = 0;
        while (ReadFile(readEnd, buf, sizeof(buf), &read, nullptr) && read > 0) out.append(buf, read);
    });
    DWORD wait = WaitForSingleObject(pi.hProcess, (DWORD)timeoutMs);
    if (wait == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 1);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    reader.join();
    CloseHandle(readEnd);
    res.code = (int)(int32_t)code;
    res.ok = (wait != WAIT_TIMEOUT) && res.code == 0;
    res.out = sanitizeUtf8(out);
    if (wait == WAIT_TIMEOUT) res.error = "命令超时";
    return res;
}

bool runElevated(const std::wstring& exe, const std::wstring& params) {
    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    sei.lpVerb = L"runas";
    sei.lpFile = exe.c_str();
    sei.lpParameters = params.c_str();
    sei.nShow = SW_HIDE;
    if (!ShellExecuteExW(&sei)) return false;
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, 60000);
        CloseHandle(sei.hProcess);
    }
    return true;
}

void openWithExplorer(const std::wstring& path) {
    if (path.empty()) return;
    ShellExecuteW(nullptr, L"open", L"explorer.exe", (L"\"" + path + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
}

std::wstring pickFolderImpl(HWND owner, const std::wstring& title, const std::wstring& initial) {
    std::wstring result;
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) return result;
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    if (!title.empty()) dialog->SetTitle(title.c_str());
    if (!initial.empty()) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(SHCreateItemFromParsingName(initial.c_str(), nullptr, IID_PPV_ARGS(&item)))) {
            dialog->SetFolder(item);
            item->Release();
        }
    }
    if (SUCCEEDED(dialog->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                result = path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dialog->Release();
    return result;
}

// ---------------------------------------------------------------- tools
json tool(const std::string& name, const json& args) {
    auto fail = [&](const std::string& msg) { throw std::runtime_error(msg); };
    std::wstring root = g_config.larpRoot.empty() ? std::wstring() : widen(g_config.larpRoot);
    std::wstring exe = root.empty() ? std::wstring() : join(join(root, L"bin"), L"larp.exe");
    if (name != "reveal" && name != "clear-cache" && name != "backup-saves" && (root.empty() || !fileExists(exe)))
        fail("尚未指定有效的 Larp 目录");

    if (name == "nvprofile") {
        auto r = runCapture(exe, L"nv-profile", root, 30000);
        std::string out = trim(r.out);
        return {{"title", "NVIDIA 着色器堆（当前值）"}, {"output", out.empty() ? "（没有输出）" : out}};
    }
    if (name == "nvprofile-set") {
        int mb = args.value("mb", g_config.nvHeapMb);
        std::wstring params = L"nv-profile --mb " + std::to_wstring(mb);
        bool ok = runElevated(exe, params);
        return {{"title", "写入着色器堆 " + std::to_string(mb) + " MB"},
                {"output", ok ? "已在管理员权限下执行。回到“工具”页用“读取当前值”确认。" : "用户取消了管理员权限请求。"}};
    }
    if (name == "nvprofile-remove") {
        bool ok = runElevated(exe, L"nv-profile --remove");
        return {{"title", "移除着色器堆配置"}, {"output", ok ? "已移除。“Larp (shader heap)” 驱动配置已删除。" : "用户取消了管理员权限请求。"}};
    }
    if (name == "zip-logs") {
        auto r = runCapture(exe, L"zip-logs", root, 180000);
        std::string out = trim(r.out);
        std::string zip;
        size_t at = out.find(".zip");
        if (at != std::string::npos) {
            size_t start = out.rfind('\n', at);
            start = (start == std::string::npos) ? 0 : start + 1;
            size_t end = out.find('\n', at);
            zip = out.substr(start, (end == std::string::npos ? out.size() : end) - start);
            zip = trim(zip);
        }
        return {{"title", "打包日志"}, {"output", out.empty() ? "（没有输出）" : out}, {"zip", zip}};
    }
    if (name == "recommend") {
        bool apply = args.value("apply", false);
        auto r = runCapture(exe, apply ? L"recommend --apply" : L"recommend", root, 180000);
        std::string out = trim(r.out);
        return {{"title", apply ? "按本机硬件推荐并应用" : "按本机硬件推荐（只读）"}, {"output", out.empty() ? "（没有输出）" : out}};
    }
    if (name == "config") {
        auto r = runCapture(exe, L"config", root, 30000);
        std::string out = trim(r.out);
        return {{"title", "larp 当前路径配置"}, {"output", out.empty() ? "（没有输出）" : out}};
    }
    if (name == "startup-report") {
        auto r = runCapture(exe, L"startup-report", root, 60000);
        std::string out = trim(r.out);
        return {{"title", "启动时间线"}, {"output", out.empty() ? "（没有输出）" : out}};
    }
    if (name == "clear-cache") {
        if (!args.value("confirmed", false)) fail("需要确认");
        std::wstring cache = join(root, L"cache");
        if (!dirExists(cache)) return {{"title", "清空缓存"}, {"output", "没有 cache 目录，无需清理。"}};
        SYSTEMTIME st;
        GetLocalTime(&st);
        wchar_t stamp[64];
        swprintf(stamp, 64, L"cache-old-%04u%02u%02u-%02u%02u%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        std::wstring target = join(root, stamp);
        if (!MoveFileExW(cache.c_str(), target.c_str(), MOVEFILE_COPY_ALLOWED)) fail("无法重命名 cache 目录");
        makeDirs(cache);
        return {{"title", "清空缓存"}, {"output", "已把旧缓存改名保留为：\n" + narrow(target) + "\n\n确认游戏正常后可自行删除该文件夹。存档不受影响（存档在 data\\）。"}};
    }
    if (name == "backup-saves") {
        std::wstring base = join(join(root, L"data"), TITLE_W);
        if (!dirExists(base)) fail("没有找到 data 目录");
        SYSTEMTIME st;
        GetLocalTime(&st);
        wchar_t stamp[64];
        swprintf(stamp, 64, L"%04u%02u%02u-%02u%02u%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        std::wstring dest = join(join(appDataDir(), L"backups"), stamp);
        makeDirs(dest);
        std::vector<std::string> copied;
        for (auto sub : {L"saves", L"storage"}) {
            std::wstring from = join(base, sub);
            if (!dirExists(from)) continue;
            std::wstring to = join(dest, sub);
            std::error_code ec;
            fs::copy(fs::path(from), fs::path(to), fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
            if (!ec) copied.push_back(narrow(sub));
        }
        std::string out = copied.empty() ? "saves/ 与 storage/ 都不存在，没有可备份的内容。"
                                         : "已复制 " + copied[0] + (copied.size() > 1 ? " + " + copied[1] : "") + " 到：\n" + narrow(dest);
        return {{"title", "备份存档"}, {"output", out}, {"path", narrow(dest)}};
    }
    if (name == "reveal") {
        std::string path = args.value("path", g_config.larpRoot);
        if (path.empty()) fail("没有可打开的路径");
        openWithExplorer(widen(path));
        return {{"title", "打开文件夹"}, {"output", path}};
    }
    fail("未知工具 " + name);
    return {};
}

// ---------------------------------------------------------------- state json
json buildLaunchState() {
    json j;
    j["id"] = g_launch.id;
    j["startedAt"] = g_launch.startedAt;
    j["running"] = g_launch.running;
    j["command"] = g_launch.command;
    if (g_launch.hasExit) j["exit"] = g_launch.exitInfo;
    json lines = json::array();
    std::lock_guard<std::mutex> lock(g_launch.mu);
    size_t start = g_launch.lines.size() > 500 ? g_launch.lines.size() - 500 : 0;
    for (size_t i = start; i < g_launch.lines.size(); i++) lines.push_back(lineJson(g_launch.lines[i]));
    j["lines"] = lines;
    return j;
}

json buildState() {
    // The user chooses the Larp directory themselves; nothing is auto-probed.
    std::wstring root = g_config.larpRoot.empty() ? std::wstring() : widen(g_config.larpRoot);

    json files;
    std::string settingsText = readFileUtf8(settingsPath());
    files["settings"] = ini::entries(settingsText, "picture", true);
    files["untested"] = ini::entries(settingsText, "untested", true);
    files["layer"] = ini::entries(settingsText, "layer", true);
    files["options"] = ini::entries(readFileUtf8(rootPath({L"options.ini"})), "", false);
    files["controls"] = ini::entries(readFileUtf8(rootPath({L"controls.ini"})), "", false);
    files["userEnv"] = ini::parseEnv(readFileUtf8(rootPath({L"user.env"})));

    const Hardware& hw = hardware();
    json configJson;
    configJson["larpRoot"] = g_config.larpRoot;
    configJson["gameDir"] = g_config.gameDir;
    configJson["ui"] = {{"theme", g_config.theme}, {"language", "zh"}};
    configJson["launch"] = {{"console", g_config.consoleProfile},
                            {"skipIntro", g_config.skipIntro},
                            {"streamBudget", g_config.streamBudget},
                            {"cardBudget", g_config.cardBudget},
                            {"titleArgs", g_config.titleArgs},
                            {"useUserEnv", g_config.useUserEnv},
                            {"preClean", g_config.preClean},
                            {"env", g_config.env}};
    configJson["tools"] = {{"nvHeapMb", g_config.nvHeapMb}};

    json out;
    out["config"] = configJson;
    out["package"] = packageReport();
    out["game"] = gameReport();
    out["saves"] = savesReport();
    out["mods"] = modsReport();
    out["mods"]["mandy"] = mandyState();
    out["hardware"] = {{"gpu", hw.gpu},
                       {"gpuRam", hw.gpuRam},
                       {"driver", hw.driver},
                       {"cpu", hw.cpu},
                       {"cores", hw.cores},
                       {"threads", hw.threads},
                       {"ram", hw.ram},
                       {"os", hw.os},
                       {"build", hw.build}};
    out["paths"] = {{"root", g_config.larpRoot},
                    {"settings", settingsPath().empty() ? "" : narrow(settingsPath())},
                    {"options", root.empty() ? "" : narrow(rootPath({L"options.ini"}))},
                    {"controls", root.empty() ? "" : narrow(rootPath({L"controls.ini"}))},
                    {"userEnv", root.empty() ? "" : narrow(rootPath({L"user.env"}))},
                    {"gameDirFile", root.empty() ? "" : narrow(rootPath({L"game-dir.txt"}))},
                    {"logs", root.empty() ? "" : narrow(rootPath({L"logs"}))},
                    {"cache", root.empty() ? "" : narrow(rootPath({L"cache"}))},
                    {"data", root.empty() ? "" : narrow(join(join(root, L"data"), TITLE_W))},
                    {"mods", root.empty() ? "" : narrow(rootPath({L"mods"}))}};
    out["files"] = files;
    out["launches"] = launchState();
    return out;
}

}  // namespace

// ---------------------------------------------------------------- public API
std::wstring userDataDir() { return join(localAppDataDir(), L"WebView2"); }
std::wstring dataDir() { return appDataDir(); }

void init(HWND notifyWindow) {
    g_window = notifyWindow;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    loadConfig();
}

void shutdown() {
    if (g_launch.running && g_launch.process) TerminateProcess(g_launch.process, 0);
    {
        std::lock_guard<std::mutex> lock(g_launch.mu);
        g_launch.stopFlusher = true;
    }
    g_launch.cv.notify_all();
    if (g_launch.flusher.joinable()) g_launch.flusher.join();
    if (g_launch.waiter.joinable()) g_launch.waiter.detach();
}

void setEmitter(std::function<void(const json&)> fn) { g_emit = std::move(fn); }

std::wstring pickFolder(HWND owner, const std::wstring& title, const std::wstring& initial) {
    return pickFolderImpl(owner, title, initial);
}

void stopLaunchImpl() {
    if (!g_launch.running || !g_launch.process) return;
    pushLine("launcher", "正在结束 LARP 进程（不触碰由它启动的游戏进程）…");
    // 只终止 larp.exe 本身：绝不能带 /T，否则会连带终止它启动的游戏子进程。
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "/pid %lu /F", (unsigned long)g_launch.pid);
    CaptureResult r = runCapture(L"taskkill.exe", widen(cmd), L"", 15000);
    if (!r.ok && !r.error.empty()) pushLine("launcher", "taskkill: " + r.error);
    // 兜底：确认 larp.exe 是否真的退出；仍在运行就直接结束其句柄。
    DWORD code = 0;
    if (GetExitCodeProcess(g_launch.process, &code) && code == STILL_ACTIVE) {
        pushLine("launcher", "taskkill 未生效，直接终止 larp.exe…");
        TerminateProcess(g_launch.process, 0);
    }
    pushLine("launcher", "LARP 进程已结束；若游戏窗口仍在运行，请手动关闭。");
}


// -------------------------------------------------------------- Mandy-love mod
void logCore(const std::string& text);
// github.com/Cosatal/Mandy-love — replaces Lucia with Mandy. For larp runners
// the mod installs as bin\winmm.dll (next to larp.exe) plus its
// protagonist-swap.ini settings file. Downloaded from the repo's zipball at
// install time; nothing is bundled with this launcher.
std::wstring mandyDllPath() {
    std::wstring root = g_config.larpRoot.empty() ? std::wstring() : widen(g_config.larpRoot);
    return root.empty() ? std::wstring() : join(join(root, L"bin"), L"winmm.dll");
}

json mandyState() {
    std::wstring dll = mandyDllPath();
    std::wstring ini = dll.empty() ? std::wstring()
                                   : join(join(widen(g_config.larpRoot), L"bin"), L"protagonist-swap.ini");
    json out;
    out["installed"] = !dll.empty() && fileExists(dll);
    out["iniExists"] = !ini.empty() && fileExists(ini);
    out["dllPath"] = narrow(dll);
    out["gameRunning"] = g_launch.running;
    return out;
}

// Plain HTTPS download via WinHTTP (no IE-zone dependencies). Returns true on
// HTTP 200 with the body written to `file`.
bool httpDownload(const std::wstring& url, const std::wstring& outFile) {
    // split scheme://host/path
    std::wstring host, path;
    {
        std::wstring u = url;
        size_t p = u.find(L"://");
        if (p == std::wstring::npos) return false;
        u = u.substr(p + 3);
        p = u.find(L'/');
        if (p == std::wstring::npos) return false;
        host = u.substr(0, p);
        path = u.substr(p);
    }

    // Session order: env proxy (sandbox/CI) -> system proxy -> direct. Each
    // attempt runs the full request, so a session that cannot reach the host
    // falls through to the next one.
    auto openSession = [&](int attempt) -> HINTERNET {
        HINTERNET s = nullptr;
        wchar_t buf[1024];
        bool haveEnv = false;
        for (const wchar_t* name : {L"https_proxy", L"HTTPS_PROXY", L"http_proxy", L"HTTP_PROXY", L"all_proxy", L"ALL_PROXY"}) {
            if (GetEnvironmentVariableW(name, buf, 1024)) {
                std::wstring proxy = buf;
                size_t sp = proxy.find(L"://");
                if (sp != std::wstring::npos) proxy = proxy.substr(sp + 3);
                if (!proxy.empty()) haveEnv = true;
                break;
            }
        }
        if (haveEnv) {
            std::wstring proxy = buf;
            size_t sp = proxy.find(L"://");
            if (sp != std::wstring::npos) proxy = proxy.substr(sp + 3);
            s = WinHttpOpen(L"LaolongGTALauncher/1.2.0",
                            WINHTTP_ACCESS_TYPE_NAMED_PROXY, proxy.c_str(), WINHTTP_NO_PROXY_BYPASS, 0);
            if (s && attempt == 0) return s;
            if (s) { WinHttpCloseHandle(s); s = nullptr; }
        }
        if (attempt == 1) {
            s = WinHttpOpen(L"LaolongGTALauncher/1.2.0",
                            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
            if (s) return s;
        }
        if (attempt == 2) {
            s = WinHttpOpen(L"LaolongGTALauncher/1.2.0",
                            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
            if (s) return s;
        }
        if (attempt == 3) {
            s = WinHttpOpen(L"LaolongGTALauncher/1.2.0",
                            WINHTTP_ACCESS_TYPE_NO_PROXY, nullptr, nullptr, 0);
        }
        return s;
    };

    bool ok = false;
    std::string lastError;
    for (int attempt = 0; attempt < 4 && !ok; attempt++) {
        HINTERNET ses = openSession(attempt);
        if (!ses) continue;
        HINTERNET con = nullptr, req = nullptr;
        HANDLE hFile = INVALID_HANDLE_VALUE;
        try {
            con = WinHttpConnect(ses, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
            if (!con) throw std::runtime_error("connect failed " + std::to_string(GetLastError()));
            req = WinHttpOpenRequest(con, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                     WINHTTP_NO_ADDITIONAL_HEADERS, WINHTTP_FLAG_SECURE);
            if (!req) throw std::runtime_error("request failed " + std::to_string(GetLastError()));
            DWORD recvTimeout = 30000;
            WinHttpSetOption(req, WINHTTP_OPTION_RECEIVE_TIMEOUT, &recvTimeout, sizeof(recvTimeout));
            if (!WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
                throw std::runtime_error("send failed " + std::to_string(GetLastError()));
            if (!WinHttpReceiveResponse(req, nullptr)) throw std::runtime_error("receive failed " + std::to_string(GetLastError()));

            DWORD status = 0, sz = sizeof(status);
            WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr,
                                &status, &sz, WINHTTP_NO_HEADER_INDEX);
            if (status != 200) throw std::runtime_error("http status " + std::to_string(status));

            hFile = CreateFileW(outFile.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (hFile == INVALID_HANDLE_VALUE) throw std::runtime_error("无法写入临时文件");
            DWORD total = 0;
            for (;;) {
                DWORD read = 0;
                BYTE buf[64 * 1024];
                if (!WinHttpReadData(req, buf, sizeof(buf), &read) || read == 0) break;
                DWORD written = 0;
                if (!WriteFile(hFile, buf, read, &written, nullptr) || written != read)
                    throw std::runtime_error("写入临时文件失败");
                total += written;
            }
            ok = total > 0;
        } catch (const std::exception& e) {
            lastError = e.what();
        } catch (...) {
            lastError = "unknown";
        }
        if (hFile != INVALID_HANDLE_VALUE) CloseHandle(hFile);
        if (req) WinHttpCloseHandle(req);
        if (con) WinHttpCloseHandle(con);
        if (ses) WinHttpCloseHandle(ses);
    }
    if (!ok) logCore(("mandy: download failed over " + std::to_string(4) + " sessions: " + lastError).c_str());
    return ok;
}

void logCore(const std::string& text) {
    wchar_t base[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH)) return;
    std::wstring dir = std::wstring(base) + L"\\LaolongGTALauncher";
    std::wstring path = dir + L"\\launcher.log";
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    char buf[600];
    int n = snprintf(buf, sizeof(buf), "[core] %02u:%02u:%02u.%03u %s\r\n",
                     st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, text.c_str());
    DWORD written = 0;
    WriteFile(h, buf, (DWORD)(n > 0 ? n : 0), &written, nullptr);
    CloseHandle(h);
}

json installMandy() {
    std::wstring root = g_config.larpRoot.empty() ? std::wstring() : widen(g_config.larpRoot);
    if (root.empty()) throw std::runtime_error("尚未指定 Larp 目录");
    if (!fileExists(join(join(root, L"bin"), L"larp.exe")))
        throw std::runtime_error("Larp 目录无效（缺少 bin\\larp.exe）");
    if (g_launch.running) throw std::runtime_error("游戏运行中，无法更改模组文件");

    wchar_t tbuf[MAX_PATH];
    GetTempPathW(MAX_PATH, tbuf);
    std::wstring tmp = std::wstring(tbuf) + L"laolong-mandy";
    std::wstring zip = join(tmp, L"mandy-love.zip");
    std::wstring extract = join(tmp, L"extract");
    makeDirs(extract);

    const wchar_t* zipUrl = L"https://codeload.github.com/Cosatal/Mandy-love/zip/refs/heads/main";
    if (!httpDownload(zipUrl, zip)) {
        logCore("mandy: httpDownload FAILED");
        throw std::runtime_error("下载模组失败。请检查网络后重试。");
    }
    logCore("mandy: downloaded, extracting");
    {
        WIN32_FILE_ATTRIBUTE_DATA f{};
        if (GetFileAttributesExW(zip.c_str(), GetFileExInfoStandard, &f)) {
            unsigned long long zb = ((unsigned long long)f.nFileSizeHigh << 32) | f.nFileSizeLow;
            logCore(("mandy: zip size " + std::to_string(zb) + " bytes").c_str());
        }
    }

    wchar_t sysDir[MAX_PATH];
    GetSystemDirectoryW(sysDir, MAX_PATH);
    CaptureResult ex = runCapture(join(std::wstring(sysDir), L"tar.exe"),
                                  L"-xf \"" + zip + L"\" -C \"" + extract + L"\"", tmp, 60000);
    if (!ex.ok) throw std::runtime_error("解压模组失败：" + (ex.error.empty() ? "tar.exe" : ex.error));

    std::wstring srcDll;
    {
        std::wstring cand = join(join(extract, L"Mandy-love-main"), L"mod\\winmm.dll");
        if (fileExists(cand)) {
            srcDll = cand;
        } else {
            WIN32_FIND_DATAW fd{};
            HANDLE h = FindFirstFileW((extract + L"\\*").c_str(), &fd);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                        std::wstring cand2 = join(join(extract, fd.cFileName), L"mod\\winmm.dll");
                        if (fileExists(cand2)) { srcDll = cand2; break; }
                    }
                } while (FindNextFileW(h, &fd));
                FindClose(h);
            }
        }
    }
    if (srcDll.empty()) throw std::runtime_error("下载的模组里没有 mod\\winmm.dll");

    std::wstring dll = mandyDllPath();
    makeDirs(join(root, L"bin"));
    if (!CopyFileW(srcDll.c_str(), dll.c_str(), FALSE))
        throw std::runtime_error("复制模组到 bin\\winmm.dll 失败");

    json out;
    out["ok"] = true;
    out["installed"] = true;
    out["dllPath"] = narrow(dll);
    return out;
}

json removeMandy() {
    std::wstring dll = mandyDllPath();
    std::wstring ini = dll.empty() ? std::wstring()
                                   : join(join(widen(g_config.larpRoot), L"bin"), L"protagonist-swap.ini");
    if (dll.empty() || (!fileExists(dll) && !fileExists(ini)))
        throw std::runtime_error("替换模组未安装");
    if (g_launch.running) throw std::runtime_error("游戏运行中，无法更改模组文件");

    int removed = 0;
    logCore(("mandy remove: dll=" + narrow(dll) + " exists=" + std::to_string(fileExists(dll))).c_str());
    if (fileExists(dll) && DeleteFileW(dll.c_str())) removed++;
    else logCore(("mandy remove: dll delete failed err=" + std::to_string(GetLastError())).c_str());
    if (fileExists(ini) && DeleteFileW(ini.c_str())) removed++;

    json out;
    out["ok"] = true;
    out["installed"] = false;
    out["removed"] = removed;
    out["note"] = "以曼迪身份保存的存档会保留她的服装。要完全恢复露西亚："
                  "先在游戏内把 protagonist-swap.ini 的 mod 设为 off 并重新存档，再关闭此开关。";
    return out;
}

json handle(const std::string& cmd, const json& args) {
    if (cmd == "state") return buildState();
    if (cmd == "launch.state") return buildLaunchState();

    if (cmd == "config.set") {
        if (args.contains("larpRoot") && args["larpRoot"].is_string()) {
            std::wstring p = normalizePath(widen(args["larpRoot"].get<std::string>()));
            if (!dirExists(p)) throw std::runtime_error("目录不存在");
            g_config.larpRoot = narrow(p);
            g_config.gameDir.clear();
        }
        if (args.contains("gameDir") && args["gameDir"].is_string()) {
            std::string dir = args["gameDir"].get<std::string>();
            if (!dir.empty()) {
                std::wstring p = normalizePath(widen(dir));
                if (!dirExists(p)) throw std::runtime_error("目录不存在");
                g_config.gameDir = narrow(p);
                if (!g_config.larpRoot.empty()) writeFileUtf8(rootPath({L"game-dir.txt"}), g_config.gameDir + "\r\n");
            } else {
                g_config.gameDir.clear();
                if (!g_config.larpRoot.empty()) DeleteFileW(rootPath({L"game-dir.txt"}).c_str());
            }
        }
        if (args.contains("ui") && args["ui"].is_object()) {
            auto& ui = args["ui"];
            if (ui.contains("theme") && ui["theme"].is_string()) g_config.theme = ui["theme"];
        }
        if (args.contains("tools") && args["tools"].is_object()) {
            auto& t = args["tools"];
            if (t.contains("nvHeapMb") && t["nvHeapMb"].is_number()) g_config.nvHeapMb = t["nvHeapMb"].get<int>();
        }
        if (args.contains("launch") && args["launch"].is_object()) {
            auto& l = args["launch"];
            if (l.contains("console") && l["console"].is_string()) g_config.consoleProfile = l["console"];
            if (l.contains("skipIntro") && l["skipIntro"].is_boolean()) g_config.skipIntro = l["skipIntro"];
            if (l.contains("useUserEnv") && l["useUserEnv"].is_boolean()) g_config.useUserEnv = l["useUserEnv"];
            if (l.contains("preClean") && l["preClean"].is_boolean()) g_config.preClean = l["preClean"];
            if (l.contains("titleArgs") && l["titleArgs"].is_string()) g_config.titleArgs = l["titleArgs"];
            if (l.contains("streamBudget")) g_config.streamBudget = l["streamBudget"].is_string() ? l["streamBudget"].get<std::string>() : std::to_string(l["streamBudget"].get<long long>());
            if (l.contains("cardBudget")) g_config.cardBudget = l["cardBudget"].is_string() ? l["cardBudget"].get<std::string>() : std::to_string(l["cardBudget"].get<long long>());
            if (l.contains("env") && l["env"].is_object()) {
                for (auto it = l["env"].begin(); it != l["env"].end(); ++it) {
                    if (it.value().is_null() || (it.value().is_string() && it.value().get<std::string>().empty())) g_config.env.erase(it.key());
                    else if (it.value().is_string()) g_config.env[it.key()] = it.value().get<std::string>();
                }
            }
            if (l.contains("streamBudget") || l.contains("cardBudget")) {
                std::wstring p = rootPath({L"options.ini"});
                std::string text = readFileUtf8(p);
                if (text.empty()) text = "; Laolong GTALauncher\n";
                text = ini::set(text, "stream_budget", g_config.streamBudget, "", false);
                text = ini::set(text, "card_budget", g_config.cardBudget, "", false);
                makeDirs(widen(g_config.larpRoot));
                writeFileUtf8(p, text);
            }
        }
        saveConfig();
        return buildState();
    }

    if (cmd == "setting.set") {
        std::string file = args.value("file", "");
        std::string key = args.value("key", "");
        if (key.empty()) throw std::runtime_error("缺少 key");
        json value = args.contains("value") ? args["value"] : json("");
        std::string text = value.is_string() ? value.get<std::string>() : "";

        if (file == "env") {
            if (text.empty()) g_config.env.erase(key);
            else g_config.env[key] = text;
            saveConfig();
        } else if (file == "settings" || file == "options" || file == "controls") {
            std::wstring p = resolveFile(file);
            std::string current = readFileUtf8(p);
            std::string section = args.contains("section") && args["section"].is_string() ? args["section"].get<std::string>() : "";
            bool hasSection = !section.empty();
            std::string next = text.empty() ? ini::remove(current, key, section, hasSection)
                                            : ini::set(current, key, text, section, hasSection);
            if (trim(next).empty()) next = "; Laolong GTALauncher\n[" + (hasSection ? section : "picture") + "]\n";
            makeDirs(std::filesystem::path(p).parent_path().wstring());
            if (!writeFileUtf8(p, next)) throw std::runtime_error("无法写入 " + narrow(p));
        } else {
            throw std::runtime_error("未知目标 " + file);
        }
        return buildState();
    }

    if (cmd == "setting.bulk") {
        std::string file = args.value("file", "");
        std::string section = args.contains("section") && args["section"].is_string() ? args["section"].get<std::string>() : "";
        bool hasSection = !section.empty();
        if (!file.empty()) {
            std::wstring p = resolveFile(file);
            std::string text = readFileUtf8(p);
            if (args.contains("entries") && args["entries"].is_object()) {
                for (auto it = args["entries"].begin(); it != args["entries"].end(); ++it) {
                    std::string v = it.value().is_string() ? it.value().get<std::string>() : "";
                    text = v.empty() ? ini::remove(text, it.key(), section, hasSection) : ini::set(text, it.key(), v, section, hasSection);
                }
            }
            makeDirs(std::filesystem::path(p).parent_path().wstring());
            writeFileUtf8(p, text);
        }
        if (args.contains("launch") && args["launch"].is_object()) {
            auto& l = args["launch"];
            if (l.contains("console") && l["console"].is_string()) g_config.consoleProfile = l["console"];
            if (l.contains("streamBudget")) g_config.streamBudget = l["streamBudget"].is_string() ? l["streamBudget"].get<std::string>() : std::to_string(l["streamBudget"].get<long long>());
            if (l.contains("cardBudget")) g_config.cardBudget = l["cardBudget"].is_string() ? l["cardBudget"].get<std::string>() : std::to_string(l["cardBudget"].get<long long>());
            if (l.contains("skipIntro") && l["skipIntro"].is_boolean()) g_config.skipIntro = l["skipIntro"];
            if (l.contains("useUserEnv") && l["useUserEnv"].is_boolean()) g_config.useUserEnv = l["useUserEnv"];
            if (l.contains("preClean") && l["preClean"].is_boolean()) g_config.preClean = l["preClean"];
            if (l.contains("titleArgs") && l["titleArgs"].is_string()) g_config.titleArgs = l["titleArgs"];
            if (l.contains("env") && l["env"].is_object())
                for (auto it = l["env"].begin(); it != l["env"].end(); ++it)
                    if (it.value().is_string()) g_config.env[it.key()] = it.value().get<std::string>();
        }
        saveConfig();
        return buildState();
    }

    if (cmd == "raw.get") {
        std::wstring p = resolveFile(args.value("file", "settings"));
        WIN32_FILE_ATTRIBUTE_DATA fad{};
        bool exists = GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &fad);
        return {{"path", narrow(p)},
                {"text", readFileUtf8(p)},
                {"exists", exists},
                {"size", exists ? (long long)(((unsigned long long)fad.nFileSizeHigh << 32) | fad.nFileSizeLow) : 0}};
    }
    if (cmd == "raw.save") {
        std::wstring p = resolveFile(args.value("file", "settings"));
        std::string text = args.value("text", "");
        makeDirs(std::filesystem::path(p).parent_path().wstring());
        if (!writeFileUtf8(p, text)) throw std::runtime_error("无法写入 " + narrow(p));
        return {{"ok", true}, {"path", narrow(p)}};
    }

    if (cmd == "launch.preview") {
        LaunchPlan plan = buildPlan();
        return {{"command", plan.command}, {"env", plan.envShown}};
    }
    if (cmd == "launch.start") {
        startLaunch();
        return buildLaunchState();
    }
    if (cmd == "launch.stop") {
        stopLaunchImpl();
        return buildLaunchState();
    }
    if (cmd == "tool") return tool(args.value("name", ""), args);

    if (cmd == "logs.list") {
        json list = json::array();
        for (auto dir : {rootPath({L"logs"}), rootPath({L"bin", L"logs"})}) {
            if (dir.empty()) continue;
            WIN32_FIND_DATAW fd;
            HANDLE h = FindFirstFileW(join(dir, L"*.log").c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE) continue;
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                unsigned long long size = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
                list.push_back({{"name", narrow(fd.cFileName)},
                                {"path", narrow(join(dir, fd.cFileName))},
                                {"size", size},
                                {"sizeText", fmtBytes(size)},
                                {"mtime", isoFromFileTime(fd.ftLastWriteTime)},
                                {"dir", narrow(std::filesystem::path(dir).filename().wstring())}});
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        std::sort(list.begin(), list.end(), [](const json& a, const json& b) {
            return a["mtime"].get<std::string>() > b["mtime"].get<std::string>();
        });
        return {{"list", list}};
    }
    if (cmd == "log.read") {
        std::string path = args.value("path", "");
        if (path.empty()) throw std::runtime_error("缺少 path");
        std::wstring p = normalizePath(widen(path));
        bool allowed = false;
        for (auto dir : {rootPath({L"logs"}), rootPath({L"bin", L"logs"})}) {
            if (dir.empty()) continue;
            std::wstring prefix = normalizePath(dir);
            std::wstring target = normalizePath(p);
            if (target.size() > prefix.size() && _wcsnicmp(target.c_str(), prefix.c_str(), prefix.size()) == 0) allowed = true;
        }
        if (!allowed) throw std::runtime_error("只能读取 Larp 的日志目录");
        std::string text = readFileUtf8(p);
        std::vector<std::string> lines;
        size_t start = 0;
        for (size_t i = 0; i <= text.size(); i++) {
            if (i == text.size() || text[i] == '\n') {
                std::string line = text.substr(start, i - start);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                lines.push_back(line);
                start = i + 1;
            }
        }
        int tail = args.value("tail", 800);
        size_t from = lines.size() > (size_t)tail ? lines.size() - (size_t)tail : 0;
        std::string joined;
        for (size_t i = from; i < lines.size(); i++) {
            joined += lines[i];
            if (i + 1 < lines.size()) joined += "\n";
        }
        return {{"path", narrow(p)}, {"lines", lines.size()}, {"text", joined}};
    }

    if (cmd == "mem.clean") return memoryCleanup();
    if (cmd == "mods.mandy.install") return installMandy();
    if (cmd == "mods.mandy.remove") return removeMandy();
    if (cmd == "pick.folder") {
        std::wstring title = widen(args.value("title", "选择文件夹"));
        std::wstring initial = widen(args.value("initial", ""));
        std::wstring picked = pickFolder(g_window, title, initial);
        return {{"path", narrow(picked)}, {"canceled", picked.empty()}};
    }
    if (cmd == "open.path") {
        openWithExplorer(widen(args.value("path", "")));
        return {{"ok", true}};
    }
    if (cmd == "app.quit") {
        saveConfig();
        PostMessageW(g_window, WM_CLOSE, 0, 0);
        return {{"ok", true}};
    }
    throw std::runtime_error("未知命令 " + cmd);
}

json state() {
    json st = buildState();
    st["mods"]["mandy"] = mandyState();
    return st;
}
bool launchRunning() { return g_launch.running; }
json launchState() { return buildLaunchState(); }
void stopLaunch() { stopLaunchImpl(); }


}  // namespace core
