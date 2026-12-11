<div align="center">

# Laolong GTALauncher

**为 LARP（LarpCity）打造的 GTA6 原生启动器 · Material 3 界面 · 单文件 EXE**

[![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6?logo=windows&logoColor=white)](#系统要求)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)](#从源码构建)
[![UI](https://img.shields.io/badge/UI-Material%203-FF2D8A)](https://m3.material.io/)
[![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)
[![Version](https://img.shields.io/badge/version-1.2.0-success)](CHANGELOG.md)
[![Author](https://img.shields.io/badge/GitHub-long--bili-181717?logo=github)](https://github.com/long-bili/)

<img src="assets/screenshots/01-splash.png" alt="启动动画" width="880">

</div>

---

## 目录

- [1. 项目简介](#1-项目简介)
- [2. 功能特性](#2-功能特性)
- [3. 界面预览](#3-界面预览)
- [4. 安装与首次运行](#4-安装与首次运行)
- [5. 使用指南](#5-使用指南)
- [6. 示例](#6-示例)
- [7. 配置项参考](#7-配置项参考)
- [8. 目录结构](#8-目录结构)
- [9. 从源码构建](#9-从源码构建)
- [10. 贡献指南](#10-贡献指南)
- [11. 常见问题](#11-常见问题)
- [12. 许可证与致谢](#12-许可证与致谢)

---

## 1. 项目简介

**Laolong GTALauncher** 是 [LARP（LarpCity）](https://github.com/larpcity/larp) 的第三方图形启动器。
LARP 是一个在 Windows 上原生运行该 Xbox Series 作品的兼容层，其配置散落在
`settings.ini`、`options.ini`、`controls.ini`、`user.env`、`game-dir.txt` 与上百个 `LARP_*`
环境变量中；官方只提供 `.cmd` 启动脚本与游戏内的 `F10` 菜单。

本项目把这些配置集中到一个 **Material 3** 桌面界面里，并以与发行包
`series-s.cmd` / `series-x.cmd` **完全一致**的环境与命令行调用 `larp.exe`，
同时提供实时输出、退出码诊断与一串维护工具。

| | |
|---|---|
| **它是什么** | 面向 LARP 运行时的配置与启动前端，读写 larp 自己的文件，不引入私有格式 |
| **它不是什么** | 不是游戏、不是兼容层本身、不包含也不下载任何游戏文件或素材 |
| **技术形态** | C++17 + Win32 外壳，WebView2 渲染界面；界面与字体全部编译进单个 exe |
| **数据去向** | 仅在本机读写；不联网、不收集遥测、不需要账号 |
| **授权** | GPL-3.0-or-later（见 [LICENSE](LICENSE) 与 [NOTICE.md](NOTICE.md)） |

---

## 2. 功能特性

### 2.1 配置覆盖

| 界面 | 写入位置 | 覆盖范围 |
|---|---|---|
| 画面与显示 / 图形质量 | `data\7952987A\settings.ini` 的 `[picture]`、`[untested]` | larp 全部 **114 项**设置：分辨率、超分、帧生成、HDR、FOV、阴影/水面/纹理/载具等 |
| 性能与显存 | `settings.ini` 的 `[layer]` + 环境变量 | 管线缓存目录、常驻管线、编译线程、DirectStorage、显存策略 |
| 超分与帧生成 | 环境变量 | DLSS / FSR / DittoSR / Streamline / MFG Unlocker 的路径、预设、后端与倍率 |
| 输入与控制 | `controls.ini` + 环境变量 | 键位档案、鼠标/驾驶选项、**30 个按键绑定**、DualSense 扳机/灯条/触觉 |
| 全部环境变量 | 启动环境（不改写 `user.env`） | 文档中的全部 **154 个 `LARP_*`** |
| 启动 | `options.ini` + 命令行 | Series X / Series S、`stream_budget`、`card_budget`、跳过开场、附加参数 |
| 模组 | `mods\` + 环境变量 | 已安装模组列表；`LARP_NO_MODS`、`LARP_HOST_NAME` 等；内置「替换露西亚为曼迪」角色替换模组开关（自动从 GitHub 安装/移除） |
| 配置文件 | 原始编辑 | 五个文件的全文编辑，保留注释与未知键 |

- **取值有限的字段全部是下拉框**：114 个环境变量包含开关、语言、DLSS 预设 A–O、
  XMA 优先级 −2..2、后台线程 1–32、DirectStorage 线程 1–64 等；下拉项即 larp 文档的完整取值，
  另加「默认（不写入）」；对还接受其它写法的变量（分辨率、帧率、曝光、锐化、灯条 `#RRGGBB`、
  超分比例小数）提供「自定义…」。
- **回显**：下拉框显示生效值并标注来源（`启动器` 覆盖 / `user.env` / 未设置）；
  列表外的历史取值显示为「自定义：xxx」，不会被改写。
- **中文说明**：每个设置项的标题与说明取自 larp 自带的 `locales/zh-CN.json`，与游戏内 `F10` 一致，
  并标注生效时机（立即 / 重建渲染资源 / 下次启动）。

### 2.2 启动与诊断

- 与 `series-x.cmd` / `series-s.cmd` 等价：`LARP_CACHE_DIR`、`LARP_DATA_DIR`、`LARP_DLSS_PATH`、
  `LARP_FSR_PATH`、`LARP_SHADER_REPLACE`、`LARP_GAME_DIR`，再叠加 `user.env` 与界面覆盖。
- 命令行：`run <游戏exe> --execute --console series-x|series-s [--stream-budget N] [--card-budget N] -- -skipToIIS`。
- **实时控制台**：`larp.exe` 的 stdout / stderr 按行回传并着色，退出后自动收尾。
- **退出码诊断**：见 [5.4](#54-退出码诊断)。
- **关闭保护**：游戏运行时关闭启动器会二次确认，避免误杀进程。

### 2.3 工具与维护

| 工具 | 作用 |
|---|---|
| NVIDIA 着色器堆 | 读取 / 写入（UAC）/ 移除 `nv-profile`，解决 `0x887A0005` |
| 按本机推荐 | `larp recommend`（只读）或 `--apply` 写入建议 |
| 打包日志 | `larp zip-logs`，生成可直接附到 issue 的 zip |
| 启动时间线 | `larp startup-report`，输出各阶段耗时 |
| 路径配置 | `larp config`，显示实际使用的目录 |
| 清空管线缓存 | 把 `cache` 改名为 `cache-old-时间戳`（不删存档） |
| 备份存档 | 复制 `saves\` 与 `storage\` 到启动器 `backups\` |

### 2.4 界面

- Material 3：完整颜色角色、状态层、涟漪、导航抽屉、分段按钮、滑杆、选择菜单、对话框、Snackbar；
  明暗双主题，`prefers-reduced-motion` 自动降级。
- 开场动画：渐变光晕 + 霓虹网格 + 色差字标 + 真实启动步骤进度。
- 侧边栏图标完整保留；分类标签可折叠（条目数 + 箭头，`1fr → 0fr` 过渡），
  顶栏按钮可整体收起侧边栏；跳转到被收起分组时自动展开。
- 切换明暗主题时，新主题以圆形揭示从顶栏按钮扩散到整个窗口。
- 「启动游戏」在概览页位于页头，切换到其它页面时沿贝塞尔曲线飞到右下角悬浮；返回概览时飞回原位。
  悬浮状态下页面底部与右侧预留空间，宽窗口下按钮位于内容之外的留白带里，不遮挡任何设置行。
- 界面文字默认不可框选；输入框、日志、命令预览等需要复制的位置保持可选。

---

## 3. 界面预览

| 概览（检测与一键方案） | 侧边栏分组折叠 |
|---|---|
| <img src="assets/screenshots/02-dashboard.png" width="440"> | <img src="assets/screenshots/03-groups.png" width="440"> |

| 启动页（配置与实时输出） | 全部环境变量（下拉框 + 回显） |
|---|---|
| <img src="assets/screenshots/04-launch.png" width="440"> | <img src="assets/screenshots/05-env.png" width="440"> |

| 输入与控制（按键下拉） | 关于与作者 |
|---|---|
| <img src="assets/screenshots/06-controls.png" width="440"> | <img src="assets/screenshots/07-about.png" width="440"> |

---

## 4. 安装与首次运行

### 系统要求

| 项目 | 要求 |
|---|---|
| 系统 | Windows 10 1803+ 或 Windows 11，**x64** |
| 运行时 | Microsoft Edge **WebView2 Runtime**（Windows 11 与装有 Edge 的 Windows 10 自带） |
| 显卡 | 与 LARP 本身一致（支持 D3D12 光线追踪的 NVIDIA / AMD 显卡） |
| 其他 | 自备游戏本体与解压后的 **Larp FULL 包** |

### 下载

发布包中的 `LaolongGTALauncher.exe` 就是完整程序：

- 约 **5.0 MB**，界面、Schema、字体与图标全部内嵌；
- 静态链接 MSVC 运行时与 WebView2 Loader，**不需要任何附带 DLL**，也不需要 VC++ 运行库；
- 不写注册表、无需安装，可放在任意目录（含 U 盘）；
- 校验值见发布包里的 `SHA256SUMS.txt`：

```powershell
Get-FileHash .\LaolongGTALauncher.exe -Algorithm SHA256
```

### 首次运行

1. 双击 `LaolongGTALauncher.exe`，等待开场动画结束。
2. **选择 Larp 目录**：解压后的 `Larp\`，其中应包含 `bin\larp.exe`。
   启动器会自动探测 `C:\Larp`、`D:\Larp`、`G:\Larp`、用户目录、程序旁的 `Larp\` 等位置。
3. **选择游戏目录**：包含 `game_scarlett_master.exe` 的文件夹；启动器会写入 `Larp\game-dir.txt`
   （等价于运行 `configure.cmd`）。
4. 概览页的「运行时检查」与「游戏文件」全部通过后，点 **启动游戏**。

> 首次启动（或清空缓存后）需要等待着色器编译到 100%，期间键盘、鼠标与手柄输入会被 larp 暂扣，
> 这是正常现象。

---

## 5. 使用指南

### 5.1 启动游戏

启动页提供与发行包脚本相同的控制项：

| 控制项 | 说明 |
|---|---|
| 主机档位 | `Series X`（16 GB+ 显存）或 `Series S`（1080p / 更小预算） |
| 流式纹理预算 | `stream_budget`（MB）；留空交回 larp 自动值（8 GB 卡约 2500） |
| 显存预算上限 | `card_budget`（MB）；留空使用系统报告的预算 |
| 跳过开场影片 | 传入 `-skipToIIS`，与 `series-x.cmd` 一致 |
| 游戏命令行参数 | 追加在 `--` 之后的参数 |
| 启动前内存清理 | 自动修剪各程序工作集并清空待机缓存（不关闭任何程序），结果显示释放量；可用内存不足时给出提示 |
| 读取 `user.env` | 把 `user.env` 的 `LARP_*` 一并传入；界面覆盖优先 |

### 5.2 一键方案

概览页的三个方案会同时写入 `settings.ini` 与启动参数：

| 方案 | 档位 | 分辨率 | 超分 | 其他 |
|---|---|---|---|---|
| 8 GB 及以下 | Series S | 1920×1080 | 平衡 | 纹理降 1 级 |
| 10–12 GB | Series S | 2560×1440 | 质量 | `stream_budget = 3000` |
| 16 GB 及以上 | Series X | 2560×1440 | 质量 | 帧生成 2x |

### 5.3 设置页面速查

| 页面 | 写入 | 生效时机 |
|---|---|---|
| 画面与显示 | `settings.ini [picture]` + 显示类环境变量 | 多数立即；分辨率 / HDR 需重启游戏 |
| 图形质量 | `settings.ini [untested]` | 多数立即（游戏会重建渲染资源） |
| 超分与帧生成 | 环境变量 + `settings.ini` 主开关 | 换超分/帧生成后需重启游戏 |
| 输入与控制 | `controls.ini` + 输入类环境变量 | 下次启动 |
| 性能与显存 | `settings.ini [layer]` + 环境变量 | 多数下次启动 |
| 全部环境变量 | 启动环境（不改写 `user.env`） | 下次启动 |
| 配置文件 | 原始编辑 | 保存后由 larp 读取 |

### 5.4 退出码诊断

启动器在游戏退出后按退出码给出中文原因与修复步骤：

| 退出码 | 含义 | 常见处理 |
|---|---|---|
| `0` | 正常退出 | — |
| `-2005270523` (`0x887A0005`) | GPU 设备移除 / 着色器堆耗尽 | 工具页写入着色器堆 2048（8–10 GB 用 1024） |
| `-1073741819` (`0xC0000005`) | 访问冲突（AMD 常见于 `amdxc64.dll`） | 更新驱动、清空管线缓存、开 DRED |
| `-1073740791` | WaterTarget：没有宿主副本 | 指定高性能 GPU、改用 Series S、`stream_budget 2000–2500` |
| `-2147483645` (`0x80000003`) | 断言失败 | 确认 `ttdb_graphics.ttpf` 为 34,411,776 字节；`stream_budget` 回默认 |
| `78` | 不支持的 GPU | 需要 RTX 20 / RX 6000 以上 |

### 5.5 配置优先级

> 命令行预算（`--stream-budget` / `--card-budget`） **>** `options.ini`；
> 环境变量 **>** `settings.ini`；本启动器界面覆盖 **>** `user.env` **>** larp 默认值。
> 界面会在被环境变量接管的设置项上标注「被环境变量接管」。

---

## 6. 示例

### 示例 1 · 从零到进游戏

1. 解压 `Larp-vX.Y.Z-windows-nvidia-FULL.zip` 到 `G:\Larp`；
2. 打开启动器 → 选择 `G:\Larp` → 选择游戏目录 `G:\GTA6`；
3. 概览页确认四项检查为绿色；
4. 启动页保持 `Series X` 与 `stream_budget = default`，点 **启动**；
5. 等待顶部编译进度到 100%，随后进入标题画面。

### 示例 2 · 8 GB 显存档

```
画面与显示 → 分辨率          1920x1080
画面与显示 → 超分辨率         DLSS（不可用时 FSR）
画面与显示 → 超分比例         平衡
画面与显示 → 纹理细节         降 1 级
性能与显存 → 流式纹理预算     default（自动约 2500）
```

工具页 → 写入着色器堆 → **1024 MB**（需要管理员权限）。

### 示例 3 · 4K / Series X

```
启动 → 主机档位              Series X
画面与显示 → 分辨率          3840x2160
超分与帧生成 → 超分比例      质量
超分与帧生成 → 帧生成        2x（RTX 40/50 或 Radeon 可用）
```

### 示例 4 · 把管线缓存挪到别的盘

- 图形界面：`性能与显存 → [layer] 管线缓存目录` 选择 `D:\larp-pipelines`；
- 等价环境变量：`LARP_PIPELINE_CACHE_DIR=D:\larp-pipelines`；
- 也可写在 `settings.ini`：

```ini
[layer]
pipeline_cache_dir = "D:\larp-pipelines"
```

### 示例 5 · 启动失败如何排查

1. 启动页控制台看最后几行；退出后看诊断卡片；
2. 工具页 → **启动时间线**（`startup-report`）看卡在哪个阶段；
3. 工具页 → **打包日志**，把 `Larp\logs\larp-logs-*.zip` 附到 issue；
4. 界面本身空白时，看 `%LOCALAPPDATA%\LaolongGTALauncher\launcher.log`。

### 示例 6 · 开发者自检

```bat
:: 内核自检：读写 settings/options/controls/user.env 并生成启动命令
native\LaolongGTALauncher.exe --selftest selftest.json

:: 离屏渲染某页（无交互环境也可用）
native\LaolongGTALauncher.exe --shot out.png --shot-route envall --shot-delay 2000
```

---

## 7. 配置项参考

### 7.1 文件映射

| 文件 | 位置 | 由谁写入 | 说明 |
|---|---|---|---|
| `settings.ini` | `<Larp>\data\7952987A\settings.ini` | 本启动器 / 游戏内 F10 | `[picture]` `[untested]` `[layer]` |
| `options.ini` | `<Larp>\options.ini` | 本启动器 / 手动 | `stream_budget`、`card_budget` |
| `controls.ini` | `<Larp>\controls.ini` | 本启动器 / 手动 | 键鼠绑定与鼠标选项 |
| `user.env` | `<Larp>\user.env` | 手动 | 每行一个 `NAME=value` |
| `game-dir.txt` | `<Larp>\game-dir.txt` | 本启动器 / `configure.cmd` | 游戏目录 |
| `mods\` | `<Larp>\mods\` | 手动 | `.dll` / `.asi` 模组 |
| 启动器设置 | `%APPDATA%\LaolongGTALauncher\launcher.json` | 本启动器 | 目录、主题、启动选项、环境变量覆盖 |
| 诊断日志 | `%LOCALAPPDATA%\LaolongGTALauncher\launcher.log` | 本启动器 | WebView2 与页面错误 |

### 7.2 `settings.ini`

值直接沿用 larp 的文本形式；`default` 表示交还游戏原值。写入时保留注释、按需加引号。

```ini
[picture]
resolution = 2560x1440
upscaler = dlss
upscaler_mode = quality
frame_generation = 2x
reflex = boost

[untested]
water_quality = high
global_illumination_quality = medium

[layer]
pipeline_cache_dir = default
preload_threads = high
```

### 7.3 `options.ini`

```ini
; 与 series-x.cmd / series-s.cmd 读取的键一致
stream_budget = default
card_budget = default
```

### 7.4 `controls.ini`

```ini
profile = classic
invert_y = 1
keyboard_driving = 1
vehicle_auto_center = auto
move_up = W, UP
sprint = SPACE
shoot_key = Mouse1
```

### 7.5 `user.env`

```ini
# 每行一个 NAME=value；注释单独成行
LARP_LANGUAGE=zh-CN
LARP_DISPLAY_MODE=borderless
LARP_UPSCALER_SCALE=0.77
```

### 7.6 常用环境变量

| 变量 | 取值 | 作用 |
|---|---|---|
| `LARP_RESOLUTION` | `3840x2160` / `2560x1440` / `1920x1080` / 自定义 `WxH` | 输出分辨率 |
| `LARP_DISPLAY_MODE` | `windowed` / `borderless` | 窗口或无边框全屏 |
| `LARP_UPSCALER` | `off` / `dlss` / `fsr` / `dittosr` | 超分实现 |
| `LARP_FRAME_GENERATION` | `off` / `2x`–`6x` | 帧生成倍率 |
| `LARP_REFLEX` | `off` / `on` / `boost` | NVIDIA Reflex |
| `LARP_PRELOAD_THREADS` | `low` / `medium` / `high` / `max` / `1`–`32` | 后台编译线程 |
| `LARP_MFG_UNLOCKER` | `0` / `1` | 多帧生成解锁 |
| `LARP_D3D12_DRED` | `0` / `1` | 设备移除时记录命令与地址 |

> 全部 154 项见「全部环境变量」页；有限取值的 114 项均为下拉框。

---

## 8. 目录结构

### 仓库

```text
.
├─ README.md                本文件
├─ LICENSE                  GPL-3.0 全文
├─ NOTICE.md                版权与第三方组件声明
├─ CONTRIBUTING.md          贡献指南
├─ CHANGELOG.md             更新日志
├─ dist/                    已编译的单文件 exe
├─ native/                  C++ 源码与构建脚本
│  ├─ src/
│  │  ├─ main.cpp           Win32 窗口、WebView2 宿主、资源服务、消息桥
│  │  ├─ core.cpp           配置、检测、进程、工具、退出码诊断
│  │  ├─ ini.cpp            与 larp 一致的 INI 读写
│  │  ├─ app.rc / app.ico / app.manifest / resource.h
│  │  └─ resources.generated.*   由脚本生成的内嵌资源表
│  ├─ build.cmd             MSVC 构建（vcvars）
│  └─ build.sh              MSVC 构建（Git Bash，无需 vcvars）
├─ laolong/public/          界面源码（编译时内嵌）
│  ├─ index.html
│  ├─ css/{tokens,components,app}.css
│  ├─ js/{app.js,env-enums.js}
│  ├─ schema/{settings.json,env.json}
│  └─ fonts/{RobotoFlex-latin,MaterialSymbolsOutlined}.woff2
├─ third_party/             WebView2 SDK、nlohmann/json
├─ tools/                   资源 / 图标 / Schema 生成脚本
├─ assets/screenshots/      README 用图
└─ licenses/                第三方许可全文
```

### 运行时

```text
<Larp>\
├─ bin\larp.exe             兼容层本体
├─ data\7952987A\settings.ini
├─ options.ini / controls.ini / user.env / game-dir.txt
├─ mods\                    模组
├─ cache\                   管线与着色器缓存（可删）
└─ logs\play.log            运行日志

%APPDATA%\LaolongGTALauncher\launcher.json        启动器设置
%LOCALAPPDATA%\LaolongGTALauncher\
├─ WebView2\ / WebView2-safe1\                    界面缓存与兼容模式配置
└─ launcher.log                                   诊断日志
```

---

## 9. 从源码构建

### 依赖

| 依赖 | 版本 | 获取 |
|---|---|---|
| Visual Studio 2022 生成工具 | MSVC v143（C++ x64） | 官方安装器 |
| Windows SDK | 10.0.19041+ | 随 VS 安装 |
| Python | 3.9+ | 仅生成资源表/图标/Schema |
| WebView2 SDK | 1.0.4370.26 | 已在 `third_party/` |
| nlohmann/json | 3.11.3 | 已在 `third_party/json.hpp` |

### 构建

```bat
cd native
build.cmd
```

Git Bash（不调用 `vcvars64.bat`，适合 `reg.exe` 受限的环境）：

```bash
cd native && ./build.sh
```

产物为 `native/LaolongGTALauncher.exe`。若修改过 `laolong/public/`，先重建内嵌资源表：

```bash
python tools/make_resources.py
```

Schema 可随时从 larp 源码重新生成：

```bash
python tools/parse_settings.py larp-src laolong/public/schema/settings.json
python tools/parse_env.py      larp-src laolong/public/schema/env.json
```

更多开发开关（`--selftest`、`--shot*`、`LAOLONG_DEBUG`）见 [CONTRIBUTING.md](CONTRIBUTING.md#6-提交前自检)。

---

## 10. 贡献指南

欢迎 issue 与 PR。请先阅读 [CONTRIBUTING.md](CONTRIBUTING.md)，其中包含开发环境、
代码分层约定、界面规范、提交前自检与报告问题所需的信息。

简要规则：

1. 配置必须写进 larp 自己的文件，不引入私有格式；
2. 界面只用 `css/tokens.css` 的颜色角色，遵循 Material 3；
3. 提交前跑 `--selftest`，改动界面附 `--shot` 截图；
4. 不提交游戏文件、日志、存档或构建中间产物。

---

## 11. 常见问题

<details>
<summary><b>界面空白 / 只有深色窗口</b></summary>

WebView2 渲染进程未能启动。启动器会自动重试：正常参数 → `--no-sandbox` → 软件渲染，
成功后记住兼容模式；全部失败时会隐藏 WebView2 并原生绘制错误页。
强制兼容模式：`LaolongGTALauncher.exe --safe`。日志：`%LOCALAPPDATA%\LaolongGTALauncher\launcher.log`。
</details>

<details>
<summary><b>启动即退出，退出码 -2005270523</b></summary>

NVIDIA 着色器堆不足。工具页 → 写入着色器堆：12 GB 以上用 2048 MB，8–10 GB 用 1024 MB（需管理员）。
</details>

<details>
<summary><b>WaterTarget：没有宿主副本</b></summary>

多半跑到了核显或显存不足。Windows 设置 → 显示 → 显卡，把 `bin\larp.exe` 设为“高性能”；
改用 Series S；`stream_budget` 设 2000–2500。
</details>

<details>
<summary><b>0x80000003 断言失败</b></summary>

先确认 `data\ttdb\graphics\ttdb_graphics.ttpf` 为 34,411,776 字节；把 `stream_budget` 恢复默认；
换用内置分辨率（1920×1080 / 2560×1440）再试。
</details>

<details>
<summary><b>存档在哪里？会被清缓存删掉吗？</b></summary>

存档在 `<Larp>\data\7952987A\saves\` 与 `storage\`。清空管线缓存只改名 `cache\`，
不会触碰 `data\`；工具页另提供“备份存档”。
</details>

<details>
<summary><b>需要联网吗？会上传数据吗？</b></summary>

不需要。除打开外链（作者主页、larp 仓库）会调用系统浏览器外，启动器不联网、不收集遥测。
</details>

<details>
<summary><b>如何卸载？</b></summary>

删除 exe 即可。若想清理配置：`%APPDATA%\LaolongGTALauncher` 与 `%LOCALAPPDATA%\LaolongGTALauncher`；
Larp 目录内的文件属于 larp，请自行决定是否保留。
</details>

---

## 12. 许可证与致谢

本项目以 **GNU General Public License v3.0 or later** 发布，全文见 [LICENSE](LICENSE)，
第三方组件与素材授权见 [NOTICE.md](NOTICE.md) 与 [`licenses/`](licenses)。

### 上游项目

- [LarpCity / larp](https://github.com/larpcity/larp) — GPL-3.0-or-later
- [VIctory](https://github.com/Marvisak/VIctory) by Marvisak — GPL-3.0-or-later
- [Darner](https://github.com/tyr0nsur/Darner) by tyr0nsur — GPL-3.0-or-later
- [XCL](https://github.com/ivall/xcl) by ivall — GPL-2.0-only（行为参考）
- LarpCity 社区的所有贡献者与测试者

### 界面素材

- [Material Design 3](https://m3.material.io/) · [Material Symbols](https://fonts.google.com/icons)（Apache-2.0）
- [Roboto Flex](https://fonts.google.com/specimen/Roboto+Flex)（SIL OFL 1.1）

### 作者

**long-bili** — [哔哩哔哩](https://space.bilibili.com/612400018) · [GitHub](https://github.com/long-bili/)

> 本项目与游戏开发商、发行商及 LarpCity 项目均无隶属关系；
> 不包含任何游戏文件、代码或素材，使用前请自备合法拥有的游戏本体。
