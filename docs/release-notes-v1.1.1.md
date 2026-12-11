<div align="center">

# Laolong GTALauncher v1.1.1

**为 LARP（LarpCity）打造的 GTA6 原生启动器 —— 单文件 EXE，Material 3 界面**

[⬇️ 下载](#下载) · [🧹 新增](#-新增-启动前内存清理) · [🛠 升级方式](#-升级方式) · [反馈](https://github.com/long-bili/)

<img src="assets/screenshots/02-dashboard.png" alt="Laolong GTALauncher" width="720">

</div>

---

## 下载

| 文件 | 说明 |
|---|---|
| `LaolongGTALauncher.exe` | 主程序，**单文件**（5.06 MB），无需安装与附带 DLL |
| `LaolongGTALauncher-v1.1.1-win64.zip` | 完整发布包（含 README / LICENSE / NOTICE / CHANGELOG / 截图 / 许可证） |
| `LaolongGTALauncher-v1.1.1-src.zip` | 源码包（含 WebView2 SDK 与 json.hpp，可离线构建） |
| `SHA256SUMS.txt` | 校验值 |

```
LaolongGTALauncher.exe
SHA-256  08a68e11639589146ea50c59699b20e47bb6595139f344609e1c91ec97371305
```

---

## 🧹 新增：启动前内存清理

点「启动」时，启动器会在创建 `larp.exe` 之前自动清理一次系统内存，为游戏腾出可用空间：

- **修剪程序工作集**：对所有可访问的进程调用 `EmptyWorkingSet`，把暂时不用的页面移出物理内存；
- **清空待机列表**：通过 `NtSetSystemInformation` 清空待机缓存（纯缓存页，再次需要时从磁盘读回）。

**安全性**：不终止、不挂起、不卸载任何程序，不丢任何数据——被清理的程序只是把暂时不用的页移出
物理内存，下次使用时会从缓存/页面文件稍慢地读回来。如果游戏正在运行，只清系统缓存，不修剪工作集。

**结果显示**：清理完成后自动写入启动控制台——

```
内存清理：修剪 127 个进程工作集，已清空待机缓存；可用内存 18148 → 20299 MB（释放约 3657 MB）
```

**内存不足提示**：清理后可用内存仍低于 2 GB（或总内存的 12%）时，会弹出提示并给出建议
（关闭占用内存的大型程序、改用 Series S 档位）。

启动页新增「启动前内存清理」卡片：**开关**（默认开启）+ **「立即清理一次」**手动执行，
实时显示释放的内存量、修剪的进程数与前后可用内存对比。

---

## 🛠 升级方式

- **从 1.1.0 / 1.1.0 以下升级**：用新 `LaolongGTALauncher.exe` 覆盖旧文件即可。
  配置存于 `%APPDATA%\LaolongGTALauncher`，缓存存于 `%LOCALAPPDATA%\LaolongGTALauncher`，
  Larp 目录内的设置、存档与缓存完全不受影响。
- **全新安装**：把 exe 放到任意目录双击运行，按提示选择 Larp 目录与游戏目录。

## ✅ 系统要求

Windows 10 1803+ / Windows 11（x64），系统自带 WebView2 运行时；
缺失时安装 [WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/) 即可。

---

## 📝 完整更新日志

见 [`CHANGELOG.md`](CHANGELOG.md)（v1.1.0：悬浮启动按钮 / 主题切换全屏动画 / 分组折叠 / 文字框选关闭 /
涟漪修复）。本项目以 GPL-3.0-or-later 授权，不包含任何游戏文件、代码或素材 ——
使用前请自备合法拥有的游戏本体与 Larp 运行时。

**作者**：long-bili — [哔哩哔哩](https://space.bilibili.com/612400018) · [GitHub](https://github.com/long-bili/)
