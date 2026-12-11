// Laolong GTALauncher — Copyright (C) 2026 long-bili
// SPDX-License-Identifier: GPL-3.0-or-later

// Laolong GTALauncher — Win32 shell.
// The window hosts a WebView2 control that renders the Material 3 interface
// from resources embedded in this executable; every action goes through a
// JSON message bridge into the native core (core.cpp).
#include "core.h"
#include "resource.h"

#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <wincrypt.h>
#include <dwmapi.h>
#include <wrl.h>
#include <WebView2.h>
#include <WebView2EnvironmentOptions.h>

#include <string>
#include <vector>
#include <memory>
#include <thread>
#include <cstring>
#include <cwchar>

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

using namespace Microsoft::WRL;

namespace {

bool g_debugLog = false;

// Always-on diagnostics: %LOCALAPPDATA%\LaolongGTALauncher\launcher.log,
// restarted when it grows past ~512 KB.
void writeLogLine(const char* text) {
    wchar_t base[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH)) return;
    std::wstring dir = std::wstring(base) + L"\\LaolongGTALauncher";
    CreateDirectoryW(dir.c_str(), nullptr);
    std::wstring path = dir + L"\\launcher.log";
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fad) &&
        (((unsigned long long)fad.nFileSizeHigh << 32) | fad.nFileSizeLow) > (512ull << 10)) {
        DeleteFileW(path.c_str());
    }
    HANDLE h = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    char buf[1024];
    int n = snprintf(buf, sizeof(buf), "%02u:%02u:%02u.%03u %s\r\n", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, text);
    DWORD written = 0;
    WriteFile(h, buf, (DWORD)(n > 0 ? n : 0), &written, nullptr);
    CloseHandle(h);
}

void logLine(const char* text) { writeLogLine(text); }
void logVerbose(const char* text) {
    if (g_debugLog) writeLogLine(text);
}

const wchar_t* kWindowClass = L"LaolongGTALauncherWindow";
const wchar_t* kHost = L"laolong.local";
const wchar_t* kStartUrl = L"https://laolong.local/index.html";

HINSTANCE g_inst = nullptr;
HWND g_hwnd = nullptr;
ComPtr<ICoreWebView2Environment> g_env;
ComPtr<ICoreWebView2Controller> g_controller;
ComPtr<ICoreWebView2> g_webview;
bool g_ready = false;
bool g_failed = false;

constexpr UINT WM_APP_EMIT = WM_APP + 1;
constexpr UINT WM_APP_REPLY = WM_APP + 2;

std::wstring g_shotPath;
std::wstring g_shotRoute;
bool g_shotMode = false;
bool g_shotLaunch = false;
bool g_forceSafe = false;
bool g_shotBottom = false;
bool g_shotCollapse = false;
int g_shotGroup = -1;
std::wstring g_shotClick;
int g_shotScroll = 0;
std::wstring g_shotTheme;
int g_shotDelay = 3800;

std::wstring widenLocal(const std::string& s) { return core::widen(s); }

std::wstring mimeFor(const std::wstring& path) {
    auto ends = [&](const wchar_t* ext) {
        size_t n = wcslen(ext);
        return path.size() >= n && _wcsicmp(path.c_str() + path.size() - n, ext) == 0;
    };
    if (ends(L".html")) return L"text/html; charset=utf-8";
    if (ends(L".css")) return L"text/css; charset=utf-8";
    if (ends(L".js")) return L"text/javascript; charset=utf-8";
    if (ends(L".json")) return L"application/json; charset=utf-8";
    if (ends(L".woff2")) return L"font/woff2";
    if (ends(L".svg")) return L"image/svg+xml";
    if (ends(L".png")) return L"image/png";
    if (ends(L".ico")) return L"image/x-icon";
    if (ends(L".webp")) return L"image/webp";
    return L"application/octet-stream";
}

const ResEntry* findResource(const std::wstring& path) {
    for (int i = 0; i < kResCount; i++) {
        if (_wcsicmp(kResTable[i].path, path.c_str()) == 0) return &kResTable[i];
    }
    return nullptr;
}

// ---------------------------------------------------------------- resources
HRESULT onWebResourceRequested(ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs* args) {
    ComPtr<ICoreWebView2WebResourceRequest> request;
    args->get_Request(&request);
    if (!request) return S_OK;
    LPWSTR uriRaw = nullptr;
    request->get_Uri(&uriRaw);

    std::wstring path = L"/index.html";
    std::wstring url = uriRaw ? uriRaw : L"";
    if (uriRaw) CoTaskMemFree(uriRaw);
    size_t at = url.find(L"://");
    if (at != std::wstring::npos) {
        size_t slash = url.find(L'/', at + 3);
        path = (slash == std::wstring::npos) ? L"/index.html" : url.substr(slash);
    }
    size_t query = path.find_first_of(L"?#");
    if (query != std::wstring::npos) path = path.substr(0, query);
    if (path == L"/" || path.empty()) path = L"/index.html";

    logVerbose(("resource request: " + core::narrow(path)).c_str());
    const ResEntry* entry = findResource(path);
    int status = 200;
    const wchar_t* reason = L"OK";
    IStream* stream = nullptr;
    std::wstring headers = L"Content-Type: " + mimeFor(entry ? path : L".html") + L"\r\nCache-Control: no-store\r\n";

    if (!entry) {
        // Unknown path: answer 404 instead of leaking a browser error page.
        const char* body = "not found";
        stream = SHCreateMemStream((const BYTE*)body, (UINT)strlen(body));
        status = 404;
        reason = L"Not Found";
        headers = L"Content-Type: text/plain; charset=utf-8\r\n";
    } else {
        HRSRC res = FindResourceW(g_inst, MAKEINTRESOURCEW(entry->id), RT_RCDATA);
        if (res) {
            DWORD size = SizeofResource(g_inst, res);
            HGLOBAL mem = LoadResource(g_inst, res);
            const void* data = mem ? LockResource(mem) : nullptr;
            if (data && size) stream = SHCreateMemStream((const BYTE*)data, size);
        }
        if (!stream) {
            const char* body = "resource missing";
            stream = SHCreateMemStream((const BYTE*)body, (UINT)strlen(body));
            status = 500;
            reason = L"Internal Server Error";
            headers = L"Content-Type: text/plain; charset=utf-8\r\n";
        }
    }

    ComPtr<ICoreWebView2WebResourceResponse> response;
    if (SUCCEEDED(g_env->CreateWebResourceResponse(stream, status, reason, headers.c_str(), &response)) && response) {
        args->put_Response(response.Get());
    }
    if (stream) stream->Release();
    return S_OK;
}

// ---------------------------------------------------------------- bridge
void replyAsync(int64_t id, const json& payload) {
    json j = payload;
    j["id"] = id;
    auto* text = new std::string(j.dump(-1, ' ', false, json::error_handler_t::replace));
    PostMessageW(g_hwnd, WM_APP_REPLY, 0, (LPARAM)text);
}

void dispatch(std::string body) {
    int64_t id = 0;
    std::string cmd;
    json args;
    try {
        json req = json::parse(body);
        id = req.value("id", (int64_t)0);
        cmd = req.value("cmd", "");
        args = req.contains("args") ? req["args"] : json::object();
    } catch (...) {
        return;
    }
    if (cmd == "log.error") {
        std::string message = "page error: " + args.value("message", "");
        logLine(message.c_str());
        logLine(args.value("stack", "").c_str());
        return;
    }
    // The folder dialog and window calls must run on this (UI) thread.
    if (cmd == "pick.folder" || cmd == "open.path" || cmd == "app.quit") {
        try {
            json data = core::handle(cmd, args);
            replyAsync(id, {{"ok", true}, {"data", data}});
        } catch (const std::exception& e) {
            replyAsync(id, {{"ok", false}, {"error", e.what()}});
        }
        return;
    }
    std::thread([id, cmd, args] {
        try {
            json data = core::handle(cmd, args);
            replyAsync(id, {{"ok", true}, {"data", data}});
        } catch (const std::exception& e) {
            logLine(("bridge error (" + cmd + "): " + std::string(e.what())).c_str());
            replyAsync(id, {{"ok", false}, {"error", e.what()}});
        } catch (...) {
            logLine(("bridge error (" + cmd + "): unknown").c_str());
            replyAsync(id, {{"ok", false}, {"error", "未知错误"}});
        }
    }).detach();
}

HRESULT onWebMessageReceived(ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) {
    LPWSTR jsonRaw = nullptr;
    if (FAILED(args->get_WebMessageAsJson(&jsonRaw)) || !jsonRaw) return S_OK;
    std::string body = core::narrow(jsonRaw);
    CoTaskMemFree(jsonRaw);
    dispatch(body);
    return S_OK;
}

// ---------------------------------------------------------------- window
void setDarkFrame(HWND hwnd) {
    BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd, 20 /*DWMWA_USE_IMMERSIVE_DARK_MODE*/, &dark, sizeof(dark));
    COLORREF caption = RGB(25, 17, 20);
    DwmSetWindowAttribute(hwnd, 35 /*DWMWA_CAPTION_COLOR*/, &caption, sizeof(caption));
    COLORREF text = RGB(240, 222, 227);
    DwmSetWindowAttribute(hwnd, 36 /*DWMWA_TEXT_COLOR*/, &text, sizeof(text));
    COLORREF border = RGB(52, 42, 46);
    DwmSetWindowAttribute(hwnd, 34 /*DWMWA_BORDER_COLOR*/, &border, sizeof(border));
}

void resizeWebView() {
    if (!g_controller || !g_hwnd) return;
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    g_controller->put_Bounds(rc);
}

void onReady() {
    logLine("navigation completed / ready");
    if (g_webview) {
        g_webview->ExecuteScript(
            L"JSON.stringify({w:innerWidth,h:innerHeight,dpr:devicePixelRatio})",
            Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                [](HRESULT, LPCWSTR result) -> HRESULT {
                    logVerbose(("viewport: " + core::narrow(result ? result : L"")).c_str());
                    return S_OK;
                })
                .Get());
    }
    g_ready = true;
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);
    resizeWebView();
    if (g_shotMode) SetTimer(g_hwnd, 12, 30000, nullptr);  // never leave a headless run behind
    if (g_shotMode && g_shotLaunch) SetTimer(g_hwnd, 2, 900, nullptr);
    else if (g_shotMode) SetTimer(g_hwnd, 1, (UINT)g_shotDelay, nullptr);
}

void capturePreview(const std::wstring& path);

std::string base64Decode(const std::string& in) {
    DWORD size = 0;
    if (!CryptStringToBinaryA(in.c_str(), (DWORD)in.size(), CRYPT_STRING_BASE64, nullptr, &size, nullptr, nullptr)) return {};
    std::string out(size, '\0');
    if (!CryptStringToBinaryA(in.c_str(), (DWORD)in.size(), CRYPT_STRING_BASE64, (BYTE*)out.data(), &size, nullptr, nullptr)) return {};
    out.resize(size);
    return out;
}

bool writeBinary(const std::wstring& path, const std::string& data) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(file, data.data(), (DWORD)data.size(), &written, nullptr);
    CloseHandle(file);
    return ok && written == data.size();
}

// A fresh frame from the renderer (CapturePreview can hand back a cached
// frame when the window is not composited, e.g. over a remote session).
void captureViaCdp(const std::wstring& path) {
    if (!g_webview) return;
    g_webview->CallDevToolsProtocolMethod(
        L"Page.captureScreenshot", L"{\"format\":\"png\",\"fromSurface\":true}",
        Callback<ICoreWebView2CallDevToolsProtocolMethodCompletedHandler>(
            [path](HRESULT hr, LPCWSTR jsonResult) -> HRESULT {
                bool ok = false;
                if (SUCCEEDED(hr) && jsonResult) {
                    try {
                        json j = json::parse(core::narrow(jsonResult));
                        std::string data = base64Decode(j.value("data", ""));
                        ok = !data.empty() && writeBinary(path, data);
                    } catch (...) {
                    }
                }
                logLine(ok ? "cdp screenshot written" : "cdp screenshot failed");
                if (!ok) capturePreview(path);
                else PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
                return S_OK;
            })
            .Get());
}

void capturePreview(const std::wstring& path) {
    if (!g_webview) return;
    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &stream))) return;
    ComPtr<ICoreWebView2> webview = g_webview;
    webview->CapturePreview(
        COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, stream,
        Callback<ICoreWebView2CapturePreviewCompletedHandler>([stream, path](HRESULT hr) -> HRESULT {
            if (SUCCEEDED(hr)) {
                HGLOBAL mem = nullptr;
                if (SUCCEEDED(GetHGlobalFromStream(stream, &mem)) && mem) {
                    SIZE_T size = GlobalSize(mem);
                    void* data = GlobalLock(mem);
                    if (data) {
                        HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                        if (file != INVALID_HANDLE_VALUE) {
                            DWORD written = 0;
                            WriteFile(file, data, (DWORD)size, &written, nullptr);
                            CloseHandle(file);
                        }
                        GlobalUnlock(mem);
                    }
                }
            }
            stream->Release();
            PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
            return S_OK;
        }).Get());
}

// ---------------------------------------------------------------- webview boot
// A renderer process that refuses to start leaves a blank window, which is the
// one failure a launcher cannot show in its own UI. Each attempt therefore uses
// its own browser profile and adds compatibility flags; the first success is
// remembered so the next start is immediate.
int g_attempt = 0;
int g_epoch = 0;
bool g_restarting = false;

std::wstring appDataFile(const wchar_t* name) {
    wchar_t base[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", base, MAX_PATH)) return L"";
    std::wstring dir = std::wstring(base) + L"\\LaolongGTALauncher";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\" + name;
}

bool safeModePreferred() {
    std::wstring flag = appDataFile(L"webview-safe.flag");
    return !flag.empty() && GetFileAttributesW(flag.c_str()) != INVALID_FILE_ATTRIBUTES;
}

void rememberSafeMode(bool on) {
    std::wstring flag = appDataFile(L"webview-safe.flag");
    if (flag.empty()) return;
    if (on) {
        HANDLE h = CreateFileW(flag.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    } else {
        DeleteFileW(flag.c_str());
    }
}

void createWebView(int attempt);
void restartWebView(int next);

void showErrorPage(int status, int attempts) {
    // The WebView2 child window covers the client area, so a dead renderer
    // would hide anything the parent paints: hide it and draw natively.
    g_failed = true;
    g_ready = false;
    if (g_controller) g_controller->put_IsVisible(FALSE);
    ShowWindow(g_hwnd, SW_SHOW);
    InvalidateRect(g_hwnd, nullptr, TRUE);
    UpdateWindow(g_hwnd);
    char msg[192];
    snprintf(msg, sizeof(msg), "interface failed: status=%d attempts=%d", status, attempts);
    logLine(msg);
}

void handleNavigationResult(int attempt, BOOL ok, int status) {
    char msg[192];
    snprintf(msg, sizeof(msg), "navigation finished attempt=%d ok=%d status=%d", attempt, ok ? 1 : 0, status);
    logLine(msg);
    KillTimer(g_hwnd, 10);
    if (ok) {
        rememberSafeMode(attempt > 0);
        onReady();
        return;
    }
    if (attempt < 2) {
        logLine("webview renderer unavailable; retrying with compatibility flags");
        restartWebView(attempt + 1);
    } else {
        logLine("webview renderer unavailable on every attempt; showing the built-in error page");
        g_failed = true;
        showErrorPage(status, attempt + 1);
        InvalidateRect(g_hwnd, nullptr, TRUE);
    }
}

void restartWebView(int next) {
    if (g_restarting) return;
    g_restarting = true;
    KillTimer(g_hwnd, 10);
    if (g_controller) g_controller->Close();
    g_controller.Reset();
    g_webview.Reset();
    g_env.Reset();
    g_ready = false;
    createWebView(next);
    g_restarting = false;
}

void createWebView(int attempt) {
    g_attempt = attempt;
    const int epoch = ++g_epoch;
    std::wstring dataDir = core::userDataDir();
    if (attempt > 0) dataDir += L"-safe" + std::to_wstring(attempt);
    logLine(("webview attempt " + std::to_string(attempt) + " profile=" + core::narrow(dataDir)).c_str());

    auto options = Make<CoreWebView2EnvironmentOptions>();
    std::wstring browserArgs =
        L"--disable-features=msWebOOUI,msPdfOOUI,msSmartScreenProtection --autoplay-policy=no-user-gesture-required "
        L"--disable-background-networking --disable-sync --no-first-run";
    if (attempt >= 1) browserArgs += L" --no-sandbox";
    if (attempt >= 2) browserArgs += L" --disable-gpu --disable-gpu-compositing";
    wchar_t extra[2048];
    if (GetEnvironmentVariableW(L"LAOLONG_WEBVIEW_ARGS", extra, 2048) > 0) {
        browserArgs += L" ";
        browserArgs += extra;
    }
    options->put_AdditionalBrowserArguments(browserArgs.c_str());
    options->put_Language(L"zh-CN");

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr, dataDir.c_str(), options.Get(),
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [attempt, epoch](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (epoch != g_epoch) return S_OK;
                if (FAILED(result) || !env) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), "environment failed hr=0x%08lx attempt=%d", (unsigned long)result, attempt);
                    logLine(msg);
                    if (attempt < 2) {
                        restartWebView(attempt + 1);
                    } else {
                        MessageBoxW(g_hwnd,
                                    L"无法初始化 WebView2 运行时。\n\n"
                                    L"Windows 11 与已安装 Edge 的 Windows 10 自带该运行时；"
                                    L"如果缺失，请安装 Microsoft Edge WebView2 Runtime 后重试。\n\n"
                                    L"详细信息见 %LOCALAPPDATA%\\LaolongGTALauncher\\launcher.log",
                                    L"Laolong GTALauncher", MB_ICONERROR | MB_OK);
                        PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
                    }
                    return S_OK;
                }
                g_env = env;
                LPWSTR version = nullptr;
                if (SUCCEEDED(env->get_BrowserVersionString(&version)) && version) {
                    logLine(("webview2 runtime " + core::narrow(version)).c_str());
                    CoTaskMemFree(version);
                }
                env->CreateCoreWebView2Controller(
                    g_hwnd, Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                                [attempt, epoch](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
                                    if (epoch != g_epoch) return S_OK;
                                    if (FAILED(result) || !controller) {
                                        char msg[160];
                                        snprintf(msg, sizeof(msg), "controller failed hr=0x%08lx attempt=%d",
                                                 (unsigned long)result, attempt);
                                        logLine(msg);
                                        if (attempt < 2) restartWebView(attempt + 1);
                                        else showErrorPage((int)result, attempt + 1);
                                        return S_OK;
                                    }
                                    logLine("controller created");
                                    g_controller = controller;
                                    controller->get_CoreWebView2(&g_webview);
                                    ComPtr<ICoreWebView2Controller2> c2;
                                    if (SUCCEEDED(controller->QueryInterface(IID_PPV_ARGS(&c2)))) {
                                        COREWEBVIEW2_COLOR bg{255, 25, 17, 20};
                                        c2->put_DefaultBackgroundColor(bg);
                                    }
                                    ComPtr<ICoreWebView2Settings> settings;
                                    if (SUCCEEDED(g_webview->get_Settings(&settings)) && settings) {
                                        settings->put_AreDefaultContextMenusEnabled(FALSE);
                                        settings->put_IsStatusBarEnabled(FALSE);
                                        settings->put_IsZoomControlEnabled(FALSE);
                                        ComPtr<ICoreWebView2Settings3> settings3;
                                        if (SUCCEEDED(settings.As(&settings3))) settings3->put_AreBrowserAcceleratorKeysEnabled(FALSE);
                                        ComPtr<ICoreWebView2Settings4> settings4;
                                        if (SUCCEEDED(settings.As(&settings4))) {
                                            settings4->put_IsPasswordAutosaveEnabled(FALSE);
                                            settings4->put_IsGeneralAutofillEnabled(FALSE);
                                        }
                                    }
                                    g_webview->AddWebResourceRequestedFilter(L"https://laolong.local/*",
                                                                             COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
                                    EventRegistrationToken token;
                                    g_webview->add_WebResourceRequested(
                                        Callback<ICoreWebView2WebResourceRequestedEventHandler>(onWebResourceRequested).Get(), &token);
                                    g_webview->add_WebMessageReceived(
                                        Callback<ICoreWebView2WebMessageReceivedEventHandler>(onWebMessageReceived).Get(), &token);
                                    g_webview->add_NavigationCompleted(
                                        Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                            [attempt, epoch](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                                if (epoch != g_epoch) return S_OK;
                                                BOOL ok = FALSE;
                                                args->get_IsSuccess(&ok);
                                                COREWEBVIEW2_WEB_ERROR_STATUS status = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
                                                args->get_WebErrorStatus(&status);
                                                handleNavigationResult(attempt, ok, (int)status);
                                                return S_OK;
                                            })
                                            .Get(),
                                        &token);
                                    // External links (author pages, larp repo) belong in the
                                    // system browser, not in a WebView2 popup.
                                    g_webview->add_NewWindowRequested(
                                        Callback<ICoreWebView2NewWindowRequestedEventHandler>(
                                            [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* args) -> HRESULT {
                                                LPWSTR uri = nullptr;
                                                args->get_Uri(&uri);
                                                if (uri) {
                                                    logLine(("open external: " + core::narrow(uri)).c_str());
                                                    ShellExecuteW(nullptr, L"open", uri, nullptr, nullptr, SW_SHOWNORMAL);
                                                    CoTaskMemFree(uri);
                                                }
                                                args->put_Handled(TRUE);
                                                return S_OK;
                                            })
                                            .Get(),
                                        &token);
                                    g_webview->add_ProcessFailed(
                                        Callback<ICoreWebView2ProcessFailedEventHandler>(
                                            [attempt, epoch](ICoreWebView2*, ICoreWebView2ProcessFailedEventArgs* args) -> HRESULT {
                                                if (epoch != g_epoch) return S_OK;
                                                COREWEBVIEW2_PROCESS_FAILED_KIND kind =
                                                    COREWEBVIEW2_PROCESS_FAILED_KIND_RENDER_PROCESS_EXITED;
                                                args->get_ProcessFailedKind(&kind);
                                                char msg[160];
                                                snprintf(msg, sizeof(msg), "webview process failed kind=%d attempt=%d",
                                                         (int)kind, attempt);
                                                logLine(msg);
                                                // A utility process restarting is routine; anything
                                                // else taking the renderer down means no UI.
                                                if (kind == COREWEBVIEW2_PROCESS_FAILED_KIND_UTILITY_PROCESS_EXITED) return S_OK;
                                                if (!g_ready) {
                                                    handleNavigationResult(attempt, FALSE, -(int)kind);
                                                } else if (kind == COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED) {
                                                    logLine("browser process gone after start; cannot recover");
                                                    g_ready = false;
                                                    g_failed = true;
                                                    InvalidateRect(g_hwnd, nullptr, TRUE);
                                                } else {
                                                    // The UI went blank behind our back: bring it back.
                                                    logLine("renderer lost after start; reloading the interface");
                                                    g_webview->Reload();
                                                }
                                                return S_OK;
                                            })
                                            .Get(),
                                        &token);
                                    resizeWebView();
                                    std::wstring url = kStartUrl;
                                    if (!g_shotRoute.empty()) url += L"#" + g_shotRoute;
                                    g_webview->Navigate(url.c_str());
                                    // A renderer that never comes up may never report either way.
                                    SetTimer(g_hwnd, 10, 4500, nullptr);
                                    return S_OK;
                                })
                                .Get());
                return S_OK;
            })
            .Get());

    if (FAILED(hr)) {
        logLine(("CreateCoreWebView2EnvironmentWithOptions failed hr=" + std::to_string((long)hr)).c_str());
        MessageBoxW(g_hwnd, L"无法加载 WebView2 运行时。请安装 Microsoft Edge WebView2 Runtime。",
                    L"Laolong GTALauncher", MB_ICONERROR | MB_OK);
        PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_SIZE:
            resizeWebView();
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            if (!g_ready) {
                RECT rc{};
                GetClientRect(hwnd, &rc);
                SetBkMode(dc, TRANSPARENT);
                HFONT hBrand = CreateFontW(-34, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                          DEFAULT_PITCH, L"Segoe UI");
                HFONT hBody = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                          OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                          DEFAULT_PITCH, L"Microsoft YaHei UI");
                HGDIOBJ old = SelectObject(dc, hBrand);
                SetTextColor(dc, RGB(255, 177, 200));
                RECT top = rc;
                top.bottom = rc.bottom / 2 - 8;
                DrawTextW(dc, L"LAOLONG", -1, &top, DT_CENTER | DT_BOTTOM | DT_SINGLELINE);

                SelectObject(dc, hBody);
                RECT body = rc;
                body.top = rc.bottom / 2 + 4;
                body.left += 40;
                body.right -= 40;
                if (g_failed) {
                    SetTextColor(dc, RGB(255, 180, 171));
                    DrawTextW(dc, L"界面加载失败", -1, &body, DT_CENTER | DT_TOP | DT_SINGLELINE);
                    body.top += 30;
                    SetTextColor(dc, RGB(215, 193, 198));
                    DrawTextW(dc,
                              L"WebView2 的渲染进程未能启动。\n\n"
                              L"请安装或修复 Microsoft Edge WebView2 Runtime 后重试。\n"
                              L"诊断日志：%LOCALAPPDATA%\\LaolongGTALauncher\\launcher.log",
                              -1, &body, DT_CENTER | DT_TOP | DT_WORDBREAK);
                } else {
                    SetTextColor(dc, RGB(215, 193, 198));
                    DrawTextW(dc, L"正在启动界面…", -1, &body, DT_CENTER | DT_TOP | DT_SINGLELINE);
                }
                SelectObject(dc, old);
                DeleteObject(hBrand);
                DeleteObject(hBody);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = (MINMAXINFO*)lp;
            mmi->ptMinTrackSize.x = 1080;
            mmi->ptMinTrackSize.y = 700;
            return 0;
        }
        case WM_APP_EMIT: {
            auto* text = (json*)lp;
            if (text) {
                std::wstring w = core::widen(text->dump(-1, ' ', false, json::error_handler_t::replace));
                HRESULT hr = E_FAIL;
                if (g_webview) hr = g_webview->PostWebMessageAsJson(w.c_str());
                char msg[160];
                snprintf(msg, sizeof(msg), "emit event=%s hr=0x%08lx len=%zu",
                         text->value("event", "?").c_str(), (unsigned long)hr, w.size());
                logVerbose(msg);
                delete text;
            }
            return 0;
        }
        case WM_APP_REPLY: {
            auto* text = (std::string*)lp;
            if (text) {
                std::wstring w = core::widen(*text);
                if (g_webview) g_webview->PostWebMessageAsJson(w.c_str());
                delete text;
            }
            return 0;
        }
        case WM_TIMER:
            if (wp == 1) {
                KillTimer(hwnd, 1);
                if (g_webview) {
                    std::wstring script;
                    // Screenshots: freeze transitions so nothing is captured mid-way.
                    script += L"var st=document.createElement('style');"
                              L"st.textContent='*{transition:none!important;animation:none!important}';"
                              L"document.head.appendChild(st);";
                    if (g_shotCollapse) script += L"var m=document.querySelector('#menuBtn'); if(m){m.click();}";
                    if (g_shotGroup >= 0) script += L"var g=document.querySelectorAll('[data-group-toggle]')[" + std::to_wstring(g_shotGroup) + L"]; if(g){g.click();}";
                    if (!g_shotClick.empty()) {
                        std::wstring q = L"'" + g_shotClick + L"'";
                        script += L"var t=document.querySelector(" + q + L"); if(t){var r=t.getBoundingClientRect();"
                                  L"t.dispatchEvent(new PointerEvent('pointerdown',{bubbles:true,clientX:r.left+r.width/2,clientY:r.top+r.height/2}));"
                                  L"t.click();"
                                  L"window.__ink=(function(){var k=t.querySelector('.ripple-ink');if(!k)return null;var a=t.getBoundingClientRect(),c=k.getBoundingClientRect();"
                                  L"return {parent:k.offsetParent===t,dx:Math.round(c.left-a.left),dy:Math.round(c.top-a.top),w:Math.round(c.width),pos:getComputedStyle(t).position};})();}";
                    }
                    if (g_shotBottom) script += L"var c=document.querySelector('#content'); if(c){c.scrollTop=c.scrollHeight;}";
                    else if (g_shotScroll > 0) script += L"var c=document.querySelector('#content'); if(c){c.scrollTop=" + std::to_wstring(g_shotScroll) + L";}";
                    if (!g_shotTheme.empty()) script += L"document.documentElement.dataset.theme='" + g_shotTheme + L"';";
                    script += L"JSON.stringify({groups:[...document.querySelectorAll('.nav-group')].map(g=>[g.dataset.group,g.className.trim(),g.querySelectorAll('.nav-item').length,getComputedStyle(g.querySelector('.nav-group-chevron')).transform,g.querySelector('.nav-group-items').getBoundingClientRect().height]),theme:[document.documentElement.dataset.theme,getComputedStyle(document.body).backgroundColor,getComputedStyle(document.documentElement).getPropertyValue('--surface').trim()],sel:[getComputedStyle(document.body).userSelect,getComputedStyle(document.querySelector('.nav-item .label')).userSelect,getComputedStyle(document.querySelector('textarea')||document.body).userSelect,getComputedStyle(document.querySelector('.command-box')||document.body).userSelect],ink:window.__ink||null})";
                    if (!script.empty())
                        g_webview->ExecuteScript(
                            script.c_str(),
                            Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                                [](HRESULT hr, LPCWSTR result) -> HRESULT {
                                    logLine(("shot dom: " + core::narrow(result ? result : L"")).c_str());
                                    return S_OK;
                                })
                                .Get());
                }
                SetTimer(hwnd, 3, 14000, nullptr);
            } else if (wp == 12) {
                KillTimer(hwnd, 12);
                PostMessageW(hwnd, WM_CLOSE, 0, 0);
            } else if (wp == 10) {
                KillTimer(hwnd, 10);
                logLine("navigation watchdog: no answer from the webview renderer");
                handleNavigationResult(g_attempt, FALSE, -1);
            } else if (wp == 3) {
                KillTimer(hwnd, 3);
                if (g_webview) {
                    g_webview->ExecuteScript(
                        L"JSON.stringify({mandy:(function(){var f=document.getElementById('mandySwitch');return f?{checked:f.checked,disabled:f.disabled}:null;})(),theme:document.documentElement.dataset.theme,play:(function(){var f=document.getElementById('playFab');if(!f)return null;var r=f.getBoundingClientRect();return{hidden:f.classList.contains('hidden'),ghosts:document.querySelectorAll('.play-ghost').length,right:Math.round(innerWidth-r.right),bottom:Math.round(innerHeight-r.bottom),w:Math.round(r.width),h:Math.round(r.height),pad:getComputedStyle(document.getElementById('content')).paddingBottom};})()})",
                        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                            [](HRESULT, LPCWSTR result) -> HRESULT {
                                logLine(("post shot: " + core::narrow(result ? result : L"")).c_str());
                                return S_OK;
                            })
                            .Get());
                }
                captureViaCdp(g_shotPath);
            } else if (wp == 2) {
                KillTimer(hwnd, 2);
                logLine("shot-launch: starting");
                try {
                    core::handle("launch.start", json::object());
                } catch (const std::exception& e) {
                    logLine((std::string("shot-launch failed: ") + e.what()).c_str());
                }
                SetTimer(hwnd, 1, (UINT)g_shotDelay, nullptr);
            }
            return 0;
        case WM_CLOSE:
            if (!g_shotMode && core::launchRunning()) {
                if (MessageBoxW(hwnd, L"游戏正在运行。\n\n关闭启动器会同时结束 larp.exe 与游戏进程，确定吗？", L"Laolong GTALauncher",
                                MB_ICONWARNING | MB_OKCANCEL | MB_DEFBUTTON2) != IDOK)
                    return 0;
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}


// Headless self test: exercises the native core (state, INI writes, launch
// planning, tools) and writes the result as JSON. Used by the build checks.
std::wstring g_selfTestPath;

void runSelfTest() {
    logLine("selftest: begin");
    json report;
    try {
        logLine("selftest: state");
        json st = core::handle("state", json::object());
        logLine("selftest: state ok");
        report["package_ok"] = st["package"]["ok"];
        report["package_build"] = st["package"]["build"];
        report["game_ok"] = st["game"]["ok"];
        report["game_checks"] = st["game"]["checks"];
        report["settings"] = st["files"]["settings"];
        report["layer"] = st["files"]["layer"];
        report["user_env"] = st["files"]["userEnv"];
        report["hardware"] = st["hardware"];

        logLine("selftest: write reflex");
        core::handle("setting.set", {{"file", "settings"}, {"section", "picture"}, {"key", "reflex"}, {"value", "off"}});
        logLine("selftest: reflex written");
        report["after_reflex_off"] = core::state()["files"]["settings"].value("reflex", "");
        core::handle("setting.set", {{"file", "settings"}, {"section", "picture"}, {"key", "reflex"}, {"value", "boost"}});
        report["after_reflex_boost"] = core::state()["files"]["settings"].value("reflex", "");

        core::handle("setting.set", {{"file", "options"}, {"section", ""}, {"key", "stream_budget"}, {"value", "2500"}});
        logLine("selftest: options written");
        report["options_text"] = core::handle("raw.get", {{"file", "options"}})["text"];

        core::handle("setting.set", {{"file", "controls"}, {"section", ""}, {"key", "sensitivity"}, {"value", "1.15"}});
        report["controls_sensitivity"] = core::state()["files"]["controls"].value("sensitivity", "");

        core::handle("setting.set", {{"file", "env"}, {"key", "LARP_LANGUAGE"}, {"value", "zh-TW"}});
        report["env_language_set"] = core::state()["config"]["launch"]["env"].value("LARP_LANGUAGE", "");
        core::handle("setting.set", {{"file", "env"}, {"key", "LARP_LANGUAGE"}, {"value", ""}});
        report["env_language_cleared"] = !core::state()["config"]["launch"]["env"].contains("LARP_LANGUAGE");

        core::handle("config.set", {{"launch", {{"streamBudget", "3000"}, {"console", "series-s"}}}});
        report["config_stream"] = core::state()["config"]["launch"]["streamBudget"];
        logLine("selftest: preview");
        json plan = core::handle("launch.preview", json::object());
        logLine("selftest: preview ok");
        report["command"] = plan["command"];
        report["env_count"] = plan["env"].size();
        report["env"] = plan["env"];

        logLine("selftest: mem clean");
        report["memClean"] = core::handle("mem.clean", json::object());

        report["log_files"] = core::handle("logs.list", json::object())["list"].size();
        logLine("selftest: tool config");
        report["tool_config"] = core::handle("tool", {{"name", "config"}})["output"];
        report["ok"] = true;
    } catch (const std::exception& e) {
        report["ok"] = false;
        report["error"] = e.what();
    } catch (...) {
        report["ok"] = false;
        report["error"] = "unknown";
    }
    logLine("selftest: writing report");
    std::string text = report.dump(2, ' ', false, json::error_handler_t::replace);
    HANDLE h = CreateFileW(g_selfTestPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(h, text.data(), (DWORD)text.size(), &written, nullptr);
        CloseHandle(h);
        logLine("selftest: report written");
    } else {
        char msg[128];
        snprintf(msg, sizeof(msg), "selftest: report open failed %lu", GetLastError());
        logLine(msg);
    }
}

std::vector<std::wstring> commandLineArgs() {
    std::vector<std::wstring> args;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return args;
    for (int i = 1; i < argc; i++) args.emplace_back(argv[i]);
    LocalFree(argv);
    return args;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int) {
    g_inst = inst;
    logLine("wWinMain start");
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    auto args = commandLineArgs();
    wchar_t debugEnv[8];
    g_debugLog = GetEnvironmentVariableW(L"LAOLONG_DEBUG", debugEnv, 8) > 0;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == L"--shot" && i + 1 < args.size()) {
            g_shotMode = true;
            g_shotPath = args[++i];
        } else if (args[i] == L"--shot-route" && i + 1 < args.size()) {
            g_shotRoute = args[++i];
        } else if (args[i] == L"--shot-delay" && i + 1 < args.size()) {
            g_shotDelay = _wtoi(args[++i].c_str());
        } else if (args[i] == L"--safe") {
            g_forceSafe = true;
        } else if (args[i] == L"--shot-bottom") {
            g_shotBottom = true;
        } else if (args[i] == L"--shot-click" && i + 1 < args.size()) {
            g_shotClick = args[++i];
        } else if (args[i] == L"--shot-group" && i + 1 < args.size()) {
            g_shotGroup = _wtoi(args[++i].c_str());
        } else if (args[i] == L"--shot-collapse") {
            g_shotCollapse = true;
        } else if (args[i] == L"--shot-scroll" && i + 1 < args.size()) {
            g_shotScroll = _wtoi(args[++i].c_str());
        } else if (args[i] == L"--shot-theme" && i + 1 < args.size()) {
            g_shotTheme = args[++i];
        } else if (args[i] == L"--shot-launch") {
            g_shotLaunch = true;
        } else if (args[i] == L"--selftest" && i + 1 < args.size()) {
            g_selfTestPath = args[++i];
        }
    }
    if (!g_selfTestPath.empty()) {
        core::init(nullptr);
        runSelfTest();
        core::shutdown();
        logLine("selftest: done, exiting");
        ExitProcess(0);
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(25, 17, 20));
    wc.lpszClassName = kWindowClass;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = wc.hIcon;
    RegisterClassExW(&wc);

    int width = 1500, height = 960;
    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.left + ((work.right - work.left) - width) / 2;
    int y = work.top + ((work.bottom - work.top) - height) / 2;

    g_hwnd = CreateWindowExW(0, kWindowClass, L"Laolong GTALauncher", WS_OVERLAPPEDWINDOW,
                             x, y, width, height, nullptr, nullptr, inst, nullptr);
    if (!g_hwnd) return 1;
    setDarkFrame(g_hwnd);
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);

    logLine("window created");
    core::init(g_hwnd);
    core::setEmitter([](const json& j) {
        auto* copy = new json(j);
        PostMessageW(g_hwnd, WM_APP_EMIT, 0, (LPARAM)copy);
    });

    createWebView(g_forceSafe || safeModePreferred() ? 1 : 0);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    core::shutdown();
    return 0;
}
