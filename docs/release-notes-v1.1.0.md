<div align="center">

# Laolong GTALauncher v1.1.0

**为 LARP（LarpCity）打造的 GTA6 原生启动器 —— 单文件 EXE，Material 3 界面**

[⬇️ 下载](#下载) · [✨ 新增](#-新增) · [🛠 升级方式](#-升级方式) · [反馈](https://github.com/long-bili/)

<img src="assets/screenshots/02-dashboard.png" alt="Laolong GTALauncher" width="720">

</div>

---

## 下载

| 文件 | 说明 |
|---|---|
| `LaolongGTALauncher.exe` | 主程序，**单文件**（5.05 MB），无需安装与附带 DLL |
| `LaolongGTALauncher-v1.1.0-win64.zip` | 完整发布包（含 README / LICENSE / NOTICE / CHANGELOG / 截图 / 许可证） |
| `LaolongGTALauncher-v1.1.0-src.zip` | 源码包（含 WebView2 SDK 与 json.hpp，可离线构建） |
| `SHA256SUMS.txt` | 校验值 |

```
LaolongGTALauncher.exe
SHA-256  0f6a16ff78ccdc38ea4f7607f760cfdafc4b53aff6de160f0e386a0c92dc0c80
```

---

## ✨ 新增

- **悬浮「启动游戏」按钮**
  概览页保留页头原位；切到其它页面时沿**贝塞尔曲线**飞至右下角常驻悬浮，返回概览时沿原路飞回。
  悬浮态为页面预留底部 140px / 宽窗口右侧 212px 留白，不遮挡任何设置行。
- **主题切换全屏动画**
  明暗切换时，新主题从顶栏按钮**圆形扩散**覆盖整个窗口（560ms Material 3 缓动）；
  不支持 View Transitions 或开启“减少动态效果”时自动改为直接切换，窗口被遮挡时也会兜底生效。
- **界面文字默认不可框选**
  拖动界面不再选中标签；输入框、原始配置编辑器、命令预览、游戏输出控制台与日志查看器仍可复制。
- **外部链接交给系统浏览器**
  关于页的作者主页（[哔哩哔哩](https://space.bilibili.com/612400018) / [GitHub](https://github.com/long-bili/)）、
  larp 仓库、Material 3 链接均直接在默认浏览器打开，不再弹出 WebView2 内部窗口。

## 🔧 优化

- 侧边栏分组折叠动画，当前页所在分组以主色高亮，始终可定位。
- 版本号在「关于」页与 exe 属性中同步显示为 1.1.0。

## 🐛 修复

- 下拉框 / 菜单项 / 芯片的**涟漪动画偏移**到页面左上角的问题（补齐包含块并按 `offsetParent` 计算落点）。

---

## 🛠 升级方式

- **从 1.0.0 升级**：下载新 `LaolongGTALauncher.exe` 覆盖旧文件即可。
  配置存于 `%APPDATA%\LaolongGTALauncher`，缓存存于 `%LOCALAPPDATA%\LaolongGTALauncher`，
  Larp 目录内的设置、存档与缓存完全不受影响，无需任何迁移步骤。
- **全新安装**：把 exe 放到任意目录双击运行，按提示选择 Larp 目录与游戏目录。

## ✅ 系统要求

Windows 10 1803+ / Windows 11（x64），系统自带 WebView2 运行时；
缺失时安装 [WebView2 Runtime](https://developer.microsoft.com/microsoft-edge/webview2/) 即可。

---

## 📝 完整更新日志

见 [`CHANGELOG.md`](CHANGELOG.md)。本项目以 GPL-3.0-or-later 授权，
不包含任何游戏文件、代码或素材 —— 使用前请自备合法拥有的游戏本体与 Larp 运行时。

**作者**：long-bili — [哔哩哔哩](https://space.bilibili.com/612400018) · [GitHub](https://github.com/long-bili/)
