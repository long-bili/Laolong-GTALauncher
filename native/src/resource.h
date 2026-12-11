// Resource table shared by the WebView2 resource handler.
#pragma once
#include <windows.h>

struct ResEntry {
    const wchar_t* path;  // URL path, e.g. L"/css/app.css"
    int id;               // RCDATA id
};

extern const ResEntry kResTable[];
extern const int kResCount;

#define IDI_APP 1
