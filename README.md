<div align="center">

# Laolong GTALauncher

**为 LARP（LarpCity）与 LarpCity Neo 打造的 GTA6 原生启动器 · Material 3 界面 · 单文件 EXE**

[![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6?logo=windows&logoColor=white)](#5-安装与首次运行)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)](#9-从源码构建)
[![UI](https://img.shields.io/badge/UI-Material%203-FF2D8A)](https://m3.material.io/)
[![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)](LICENSE)
[![Version](https://img.shields.io/badge/version-1.4.0-success)](CHANGELOG.md)
[![Author](https://img.shields.io/badge/GitHub-long--bili-181717?logo=github)](https://github.com/long-bili/)

<img src="assets/screenshots/01-splash.png" alt="启动动画" width="880">

</div>

---

## 目录

- [1. 项目简介](#1-项目简介)
- [2. 版本亮点](#2-版本亮点)
- [3. 功能特性](#3-功能特性)
- [4. 界面预览](#4-界面预览)
- [5. 安装与首次运行](#5-安装与首次运行)
- [6. 使用指南](#6-使用指南)
- [7. 配置项参考](#7-配置项参考)
- [8. 目录结构](#8-目录结构)
- [9. 从源码构建](#9-从源码构建)
- [10. 常见问题](#10-常见问题)
- [11. 贡献与开发](#11-贡献与开发)
- [12. 许可证与致谢](#12-许可证与致谢)

---

## 1. 项目简介

**Laolong GTALauncher** 是 [LARP（LarpCity）](https://git.larpcity.xyz/larpcity/larp) 与
[LarpCity Neo](https://git.larpcity.xyz/larpcity/larpcity-neo) 的第三方图形启动器。

LARP 在 Windows 上原生运行该 Xbox Series 作品，但配置分散在 `settings.ini`、`options.ini`、
`controls.ini`、`user.env`、`game-dir.txt` 以及大量 `LARP_*` 环境变量中；官方主要提供 `.cmd`
启动脚本和游戏内 `F10` 菜单。本启动器把这些配置集中到一个 Material 3 桌面界面，并以与发行包
`series-s.cmd` / `series-x.cmd`（Neo 包则按其自身规则）等价的环境和命令行调用 `bin\larp.exe`。

| | |
|---|---|
| **它是什么** | 面向 LARP / LarpCity Neo 的配置、启动与维护前端；读写运行时自己的文件，不引入私有配置格式 |
| **它不是什么** | 不是游戏、不是兼容层本身；不包含、不下载、不分发任何游戏文件或游戏素材 |
| **技术形态** | C++17 + Win32 外壳，WebView2 渲染界面；界面、字体、图标与 Schema 编译进单个 exe |
| **支持包** | 经典 LarpCity 与 LarpCity Neo；自动识别包类型，也可通过右上角按钮手动切换 |
| **网络说明** | 启动器核心不上传数据、不收集遥测、不需要账号；GTA6 地图与 GitHub 模组安装需要联网，外部链接交给系统浏览器 |
| **授权** | GPL-3.0-or-later，见 [LICENSE](LICENSE) 与 [NOTICE.md](NOTICE.md) |

---

## 2. 版本亮点

本节对应 **v1.4.0**，完整历史见 [CHANGELOG.md](CHANGELOG.md)。

- **全屏 GTA6 互动地图**：默认内嵌 `gta6map.io/zh-CN`，覆盖为启动器品牌，占满整个可视区域；
  打开时隐藏侧边栏，点击右下角「返回启动器」恢复；页面滚动被锁定，滚动条隐藏。
- **曼迪 / 维吉角色替换切换**：整合 Mandy-love 与 Vicky-Love，一套代码、一个分段控件，支持
  「关闭 / 曼迪 / 维吉」自由切换，两个模组互斥，切换时自动清理旧文件。
- **LarpCity Neo 兼容**：自动识别经典 LarpCity 与 Neo 包；适配 Neo 的 `options.ini` 选项、
  `bin\neo-switches.txt`、启动环境和命令行规则。Neo 不兼容 Rust 角色替换模组，切换时自动关闭并禁用相关选项。
- **右上角「选择启动器」**：在两个发行包之间切换；选择目录时校验包类型，避免选错文件夹。
- **切换包自动保留数据**：只把旧目录中缺失的存档、设置、模组等补到新目录，不覆盖已有文件，旧包保持不动。
- **稳定二次启动**：修复停止游戏后再次点击启动会卡在「正在启动」的问题；启动、停止、再启动流程现已正常。
- **同步 LarpCity 最新 main**（`f917e45`，2026-12-18）：设置 Schema 更新为 **118 项**、环境变量更新为
  **251 个**；新增安全模式 `--safe` / `--safe-strict` 界面开关，启动器不再强制 `LARP_CACHE_DIR`，
  改用最新版的游戏卷旁默认缓存解析，并同步新退出码诊断、`controls.ini` 键位与可选依赖检查。

---

## 3. 功能特性

### 3.1 配置覆盖

| 界面 | 写入位置 | 覆盖范围 |
|---|---|---|
| 画面与显示 / 图形质量 | `data\7952987A\settings.ini` 的 `[picture]`、`[untested]` | larp 的 118 项设置：分辨率、超分/光线重建、Anti-Lag 2、帧生成、HDR、FOV、绘制距离、阴影、水面、纹理、载具等 |
| 性能与显存 | `settings.ini` 的 `[layer]` + 环境变量 | 管线缓存目录、常驻管线、编译线程、DirectStorage、显存策略 |
| 超分与帧生成 | 环境变量 | DLSS / FSR / DittoSR / Streamline / MFG Unlocker 的路径、预设、后端与倍率 |
| 输入与控制 | `controls.ini` + 环境变量 | 键位档案、鼠标/驾驶选项、装备/飞行/软扳机键位、DualSense 扳机/灯条/触觉与面板设置 |
| 全部环境变量 | 启动环境，不改写 `user.env` | 最新文档中的 251 个 `LARP_*` 变量（含安全模式、UMA、AMD/Intel 实验项） |
| 启动 | `options.ini` + 命令行 | Series X / Series S、预算、`frame_rate`、`--safe` / `--safe-strict`、跳过开场、附加参数；Neo 包按 Neo 选项映射 |
| 模组 | `mods\` 与 `bin\winmm.dll` | 已安装模组列表与环境变量；曼迪 / 维吉角色替换开关 |
| GTA6 地图 | 内置地图页 | 全屏内嵌 `gta6map.io`，带本地轻量回退页；打开时隐藏侧边栏并锁定滚动 |
| 配置文件 | 原始编辑 | 经典包五个文件全文编辑；Neo 包额外支持可选的 `bin\neo-switches.txt` |

- 取值有限的设置项使用下拉框，选项来自 larp 文档的完整取值，并增加「默认（不写入）」。
- 支持「自定义…」输入分辨率、帧率、曝光、锐化、灯条颜色、超分比例等开放取值。
- 下拉框会回显生效值来源：启动器覆盖 / `user.env` / 未设置；历史自定义值不会被擅自改写。
- 每个设置项的标题和说明取自 larp 的 `locales/zh-CN.json`，与游戏内 `F10` 保持一致，并标注生效时机。
- 写入 INI 时保留注释与未知键；`default` 表示交还游戏原值。

### 3.2 启动与诊断

- **经典 LarpCity**：设置 `LARP_DATA_DIR`、`LARP_DLSS_PATH`、`LARP_FSR_PATH`、
  `LARP_SHADER_REPLACE`、`LARP_GAME_DIR`，再叠加 `user.env` 与界面覆盖，等价于最新
  `series-s.cmd` / `series-x.cmd`。**默认不再强制 `LARP_CACHE_DIR`**：由 larp 解析为
  `<游戏目录名>.larp-cache`（位于游戏目录旁，不可写时回退 `%LOCALAPPDATA%\larp\cache`）；
  在启动器或 `user.env` 中显式设置 `LARP_CACHE_DIR` 时仍以显式值为准。
- **LarpCity Neo**：通过 `LarpNeo.exe` 或 `BUILD.txt` 中的 `neo-tN` 标记识别；读取 `options.ini` 的
  `graphics_mode`、`frame_rate`、`stream_budget`、`preload_threads`、`pipeline_misses`，以及 AMD 包的
  `fsr_fg_version` 等选项，按 Neo 启动规则映射为参数/环境变量；不写 Neo 不认识的 `card_budget`。
- 经典包同样读取 `options.ini` 的 `frame_rate`、`stream_budget` 与 `card_budget`；命令行预算优先于选项文件。
- **安全模式**：启动页可选择「常规 / 安全 / 严格」；安全模式传 `--safe`（禁用模组、MFG Unlocker、
  帧生成，窗口化，使用独立 `safe-pipelines` 缓存与保守预算），严格模式传 `--safe-strict`
  （额外关闭超分与替换着色器）。与最新 `LARP_SAFE_MODE` / `LARP_SAFE_STRICT` 接口保持一致。
- 命令行形态：`run <游戏exe> --execute --console <档位> [--stream-budget N] [--card-budget N] [--safe|--safe-strict] -- -skipToIIS`。
- 实时控制台按行回传 `larp.exe` 的 stdout / stderr 并着色，退出后自动收尾。
- 退出码诊断见 [6.4](#64-退出码诊断)。
- 「停止游戏」只终止 `larp.exe` 本身，不会用进程树方式连带结束游戏进程。
- 启动、停止、再次启动共用同一套生命周期管理，不再因旧日志刷新线程未退出而卡死。
- 游戏运行时关闭启动器会二次确认，避免误操作。

### 3.3 启动器切换与数据安全

顶栏右上角提供 **「选择启动器」** 按钮：

1. 显示当前包类型与目录；
2. 选择 LarpCity（经典）或 LarpCity Neo；
3. 选择对应发行包目录；
4. 启动器先校验包类型是否匹配，不匹配则只提示、不切换；
5. 匹配后切换目录，并自动从旧目录补充新目录缺失的数据。

迁移范围包括：

- `data\`：存档、配置、settings.ini 等；
- `mods\`、`mfg\`；
- `bin\winmm.dll` 与 `protagonist-swap.ini` / `protagonist-swap.log`（仅切换到经典 LarpCity 包时迁移）；
- `controls.ini`、`user.env`、`game-dir.txt`。

迁移策略是 **只补缺失，不覆盖已有文件**，旧目录不会被删除或改写。切换到 LarpCity Neo 包时不会复制上述角色替换文件，并会自动清理 Neo 目录内已有的角色替换文件。即使如此，仍建议切换前自行备份重要存档。

### 3.4 角色替换模组

模组页提供「替换露西亚：曼迪 / 维吉」分段控件：

| 选项 | 来源 | 说明 |
|---|---|---|
| 关闭 | — | 移除 `bin\winmm.dll`、`protagonist-swap.ini`、`protagonist-swap.log` |
| 曼迪 | [Cosatal/Mandy-love](https://github.com/Cosatal/Mandy-love) | Protagonist Swap alpha 2.0 单角色版，GPL-3.0 |
| 维吉 | [Cosatal/Vicky-Love](https://github.com/Cosatal/Vicky-Love) | Protagonist Swap alpha 2.0 单角色版，GPL-3.0 |

- 两个模组互斥，共用同一个 DLL 和配置文件；切换时会先移除当前模组再安装所选角色。
- 安装需要从 GitHub 下载对应仓库，并写入 `<Larp>\bin\winmm.dll`；因此安装时需要联网。
- 两个模组均要求游戏版本 **1.0.2.1**。
- **LarpCity Neo 不兼容角色替换模组**：模组页会提示“LarpCity Neo(C++)不兼容LarpCity(Rust)的模组”。
  切换到 Neo 包时自动关闭角色替换并清理 `bin\winmm.dll`、`protagonist-swap.ini`、`protagonist-swap.log`；
  在 Neo 包下「关闭 / 曼迪 / 维吉」分段选项全部置灰禁用，后端也会拒绝安装请求。
- 不要与其他角色替换类模组同时使用，包括完整版 Protagonist Swap、Menyoo 的 Wear Appearance Mode 等。
- 游戏运行中、未配置 Larp 目录，或当前为 LarpCity Neo 包时，切换按钮会禁用。
- 游戏内按 `=` 可脱下/穿上服装；首次使用时建议：启动 → 载入存档 → 存档 → 再载入一次，衣橱才会给替换角色穿衣。
- 切换或移除前，建议先在游戏内把 `bin\protagonist-swap.ini` 的 `mod` 设为 `off` 并重新存档一次。

### 3.5 GTA6 互动地图

- 侧边栏「GTA6 地图」打开后为 **全屏地图模式**，不再以小块内嵌方式显示。
- 默认内嵌 `gta6map.io/zh-CN`，地图页品牌层覆盖为 **Laolong / GTA LAUNCHER**。
- 进入地图页时侧边栏自动隐藏；点击右下角「返回启动器」后恢复。
- 页面滚动被锁定，滚动条隐藏；地图高度与窗口客户区同步，适配不同屏幕尺寸。
- 当外站加载失败时，会回退到内置轻量地图页；回退页的底图瓦片与点位按需联网加载，不随程序分发。
- 地图数据版权归各自权利人所有，见 [NOTICE.md](NOTICE.md)；启动器退出时会清理 WebView2 网络缓存。

### 3.6 工具与维护

| 工具 | 作用 |
|---|---|
| NVIDIA 着色器堆 | 读取 / 写入（UAC）/ 移除 `nv-profile`，处理 `0x887A0005` |
| 按本机推荐 | `larp recommend`，只读查看或 `--apply` 写入建议 |
| 打包日志 | `larp zip-logs`，生成可直接附到 issue 的 zip |
| 启动时间线 | `larp startup-report`，输出各阶段耗时 |
| 路径配置 | `larp config`（以实际启动环境运行），显示 GAME/CACHE/DATA 与 pipelines 目录及来源 |
| 清空管线缓存 | 解析当前有效缓存目录并改名为 `<目录名>-old-时间戳`，不删存档 |
| 备份存档 | 复制 `saves\` 与 `storage\` 到启动器 `backups\` |
| 启动前内存清理 | 修剪工作集并清空待机缓存；不关闭程序，结果显示释放量 |

### 3.7 界面

- Material 3：颜色角色、状态层、涟漪、导航抽屉、分段按钮、滑杆、选择菜单、对话框、Snackbar。
- 深色霓虹启动风格：品红 primary + 青色 tertiary，渐变光晕、网格地面、色差字标开场动画。
- 明暗双主题；`prefers-reduced-motion` 自动降低动画。
- 侧边栏分组可折叠，条目数与箭头指示状态；跳转到收起分组时自动展开。
- 主题切换使用从顶栏扩散的圆形揭示动画；不支持 View Transitions 时自动降级。
- 「启动游戏」在概览页位于页头，切到其它页面时飞到右下角悬浮；返回概览时飞回原位。
- 界面文字默认不可框选；输入框、日志、命令预览等需要复制的位置保持可选。

---

## 4. 界面预览

| 概览（检测与一键方案） | 侧边栏分组折叠 |
|---|---|
| <img src="assets/screenshots/02-dashboard.png" width="440"> | <img src="assets/screenshots/03-groups.png" width="440"> |

| 启动页（配置与实时输出） | 全部环境变量（下拉框 + 回显） |
|---|---|
| <img src="assets/screenshots/04-launch.png" width="440"> | <img src="assets/screenshots/05-env.png" width="440"> |

| 输入与控制（按键下拉） | 关于与作者 |
|---|---|
| <img src="assets/screenshots/06-controls.png" width="440"> | <img src="assets/screenshots/07-about.png" width="440"> |

> 截图可能来自较早版本；实际界面以当前单文件 exe 为准。

---

## 5. 安装与首次运行

### 系统要求

| 项目 | 要求 |
|---|---|
| 系统 | Windows 10 1803+ 或 Windows 11，x64 |
| 运行时 | Microsoft Edge WebView2 Runtime（Windows 11 与装有 Edge 的 Windows 10 通常自带） |
| 其他运行库 | Microsoft Visual C++ 2015–2022 Redistributable (x64)（最新 `larp.exe` 需要 VC++ 运行库） |
| 显卡 | 与 LARP 本身一致，支持 D3D12 光线追踪的 NVIDIA / AMD 显卡 |
| 其他 | 自备游戏本体与解压后的 LarpCity / LarpCity Neo FULL 包 |

### 下载

发布包中的 `LaolongGTALauncher.exe` 就是完整程序：

- 约 5.7 MB，界面、Schema、字体与图标全部内嵌；
- 启动器自身静态链接 MSVC 运行时与 WebView2 Loader，不需要附带 DLL，也不需要 VC++ 运行库
  （但被启动的最新 `larp.exe` 仍需安装 VC++ 2015–2022 Redistributable）；
- 不写注册表、无需安装，可放在任意目录（含 U 盘）；
- 校验值见发布包中的 `SHA256SUMS.txt`：

```powershell
Get-FileHash .\LaolongGTALauncher.exe -Algorithm SHA256
```

### 首次运行

1. 双击 `LaolongGTALauncher.exe`，等待开场动画结束。
2. 选择 Larp 目录：解压后的 `Larp\`，经典包应包含 `bin\larp.exe`，Neo 包通常还包含 `LarpNeo.exe`。
   启动器会自动探测常见位置，也可使用右上角「选择启动器」按包类型选择。
3. 选择游戏目录：包含 `game_scarlett_master.exe` 的文件夹；启动器会写入 `Larp\game-dir.txt`。
4. 概览页的运行时检查与游戏文件检查通过后，点击「启动游戏」。

> 首次启动或清空缓存后，需要等待着色器编译完成；期间输入可能被 larp 暂扣，这是正常现象。

---

## 6. 使用指南

### 6.1 启动游戏

| 控制项 | 说明 |
|---|---|
| 启动模式 | 常规 / 安全模式（`--safe`）/ 严格安全模式（`--safe-strict`）；安全模式关闭模组、MFG Unlocker、帧生成并使用独立缓存 |
| 主机档位 | `Series X`（16 GB+ 显存）或 `Series S`（1080p / 更小预算）；安全模式下未指定时回退保守值 |
| 流式纹理预算 | `stream_budget`（MB）；留空交回 larp 自动值。6–8 GB 显存保持 `default`，不要低于自动值；10–12 GB 可按需设 2500–3000 |
| 显存预算上限 | `card_budget`（MB）；经典包有效，Neo 包不写入 `options.ini`，仅作命令行参数 |
| 跳过开场影片 | 传入 `-skipToIIS`，与发行包脚本一致 |
| 游戏命令行参数 | 追加在 `--` 之后的参数 |
| 启动前内存清理 | 启动前自动清理，结果显示释放量；也可在启动页手动执行一次 |
| 读取 `user.env` | 把 `user.env` 的 `LARP_*` 一并传入；界面覆盖优先 |

### 6.2 一键方案

概览页的三个方案会同时写入 `settings.ini` 与启动参数：

| 方案 | 档位 | 分辨率 | 超分 | 其他 |
|---|---|---|---|---|
| 8 GB 及以下 | Series S | 1920×1080 | 平衡 | 纹理降 1 级 |
| 10–12 GB | Series S | 2560×1440 | 质量 | `stream_budget = 3000` |
| 16 GB 及以上 | Series X | 2560×1440 | 质量 | 帧生成 2x |

### 6.3 设置页面速查

| 页面 | 写入 | 生效时机 |
|---|---|---|
| 画面与显示 | `settings.ini [picture]` + 显示类环境变量 | 多数立即；分辨率 / HDR 需重启游戏 |
| 图形质量 | `settings.ini [untested]` | 多数立即，游戏会重建渲染资源 |
| 超分与帧生成 | 环境变量 + `settings.ini` 主开关 | 换超分 / 帧生成后需重启游戏 |
| 输入与控制 | `controls.ini` + 输入类环境变量 | 下次启动 |
| 性能与显存 | `settings.ini [layer]` + 环境变量 | 多数下次启动 |
| 全部环境变量 | 启动环境，不改写 `user.env` | 下次启动 |
| 模组 | `bin\winmm.dll` 与 `protagonist-swap.*` | 下次启动游戏 |
| 配置文件 | 原始编辑 | 保存后由 larp 读取 |
| GTA6 地图 | 无配置写入 | 即时显示；外站与瓦片按需联网 |

### 6.4 退出码诊断

| 退出码 | 含义 | 常见处理 |
|---|---|---|
| `0` | 正常退出 | — |
| `-2005270523` (`0x887A0005`) | GPU 设备移除 / 着色器堆耗尽 | 工具页写入着色器堆 2048，8–10 GB 用 1024；改用 Series S 且保持 `stream_budget = default`，或先试安全模式 |
| `-2005270522` (`0x887A0006`) | GPU 设备挂起 | 先用安全模式定位；开启 DRED 查看 removal reason；更新驱动 |
| `-1073741819` (`0xC0000005`) | 访问冲突，AMD 常见于 `amdxc64.dll` | 更新驱动、清空有效缓存、开启 DRED，并按 `crashes.log` 偏移排查 |
| `-1073741515` (`0xC0000135`) | 缺少启动所需 DLL | 安装 Microsoft Visual C++ 2015–2022 Redistributable (x64)，并使用 FULL 包 |
| `-1073740791` | WaterTarget：没有宿主副本 | 指定高性能 GPU，改用 Series S，保持 `stream_budget = default`，降低纹理细节或试安全模式 |
| `-805306369` (`0xCFFFFFFF`) | 无响应被 Windows 结束（挂起） | 等 30 秒让 larp 看门狗记录；试安全模式，可设 `LARP_STACKS_AT_KILL=1` |
| `-2147483645` (`0x80000003`) | 断言失败 | 确认 `ttdb_graphics.ttpf` 为 34,411,776 字节；恢复默认预算；核对 `crashes.log` 偏移 |
| `78` | 不支持的 GPU | 需要 RTX 20 / RX 6000 以上；缺 SV_Barycentrics/网格着色器无回退 |

### 6.5 配置优先级

> 命令行预算（`--stream-budget` / `--card-budget`） > `options.ini`；
> 环境变量 > `settings.ini`；启动器界面覆盖 > `user.env` > larp 默认值。
> 界面会在被环境变量接管的设置项上标注「被环境变量接管」。

Neo 包中 `card_budget` 不写入 `options.ini`；`stream_budget` 在启动器预算为空时回退到 Neo 的 `options.ini`。

### 6.6 切换启动器包

1. 点击右上角「选择启动器」。
2. 选择 LarpCity（经典）或 LarpCity Neo。
3. 选择对应发行包目录。
4. 启动器校验包类型；匹配后切换并提示迁移结果。
5. 若切换到 LarpCity Neo，启动器会自动关闭并清理角色替换模组，相关选项随之禁用。
6. 检查概览页的包类型与运行时状态，再启动游戏。

切换仅补充缺失文件，不会用旧包覆盖新包已有文件。

### 6.7 切换角色模组

1. 打开「模组」页，确认当前为经典 LarpCity 包、Larp 目录已设置且游戏未运行（LarpCity Neo 包下选项为灰色禁用）。
2. 在「替换露西亚：曼迪 / 维吉」分段控件中选择「曼迪」或「维吉」。
3. 等待下载与安装完成，状态徽章显示「已启用 · 曼迪 / 维吉」。
4. 选择「关闭」可移除角色替换模组。
5. 按模组说明进入游戏验证服装与存档表现。

### 6.8 使用 GTA6 地图

1. 点击侧边栏「GTA6 地图」。
2. 地图页全屏显示，侧边栏隐藏，页面滚动锁定。
3. 使用地图站点的缩放、搜索、筛选与点位详情功能。
4. 点击右下角「返回启动器」恢复常规界面。

---

## 7. 配置项参考

### 7.1 文件映射

| 文件 | 位置 | 由谁写入 | 说明 |
|---|---|---|---|
| `settings.ini` | `<Larp>\data\7952987A\settings.ini` | 启动器 / larp | 画面、图形质量和兼容层设置 |
| `options.ini` | `<Larp>\options.ini` | 启动器 / 手动 | 经典包预算；Neo 包额外含 Neo 选项 |
| `controls.ini` | `<Larp>\controls.ini` | 启动器 / 手动 | 键鼠绑定与鼠标选项 |
| `user.env` | `<Larp>\user.env` | 用户 | 每行一个 `NAME=value` |
| `game-dir.txt` | `<Larp>\game-dir.txt` | 启动器 / `configure.cmd` | 游戏目录 |
| `neo-switches.txt` | `<Larp>\bin\neo-switches.txt` | 用户 | Neo 包可选的高级开关覆盖 |
| `mods\` | `<Larp>\mods\` | larp / 用户 | 模组目录 |
| `bin\winmm.dll` | `<Larp>\bin\winmm.dll` | 角色替换模组 | 曼迪 / 维吉使用同一文件，互斥 |
| 启动器设置 | `%APPDATA%\LaolongGTALauncher\launcher.json` | 启动器 | 目录、主题、启动选项、环境变量覆盖 |
| 诊断日志 | `%LOCALAPPDATA%\LaolongGTALauncher\launcher.log` | 启动器 | WebView2 与页面错误 |

### 7.2 `settings.ini`

值沿用 larp 的文本形式；`default` 表示交还游戏原值，写入时保留注释与必要引号。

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

经典包：

```ini
; 与最新 series-x.cmd / series-s.cmd 读取的键一致
frame_rate = default
stream_budget = default
card_budget = default
```

Neo 包：

```ini
graphics_mode = low
frame_rate = 30
stream_budget = 2500
preload_threads = high
pipeline_misses = default
; AMD 包可选：
; fsr_fg_version = default
```

### 7.4 `controls.ini`

```ini
profile = classic
invert_y = 1
keyboard_driving = 1
vehicle_auto_center = auto
wheel_phone_back = 1
smooth_steering = 0
soft_trigger_scale = 0.45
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

| 变量 | 常用取值 | 作用 |
|---|---|---|
| `LARP_RESOLUTION` | `3840x2160` / `2560x1440` / `1920x1080` / 自定义 `WxH` | 输出分辨率 |
| `LARP_DISPLAY_MODE` | `windowed` / `borderless` | 窗口或无边框全屏 |
| `LARP_UPSCALER` | `off` / `dlss` / `fsr` / `dittosr` | 超分实现 |
| `LARP_FRAME_GENERATION` | `off` / `2x`–`6x` | 帧生成倍率 |
| `LARP_REFLEX` | `off` / `on` / `boost` | NVIDIA Reflex |
| `LARP_PRELOAD_THREADS` | `low` / `medium` / `high` / `max` / `1`–`32` | 后台编译线程 |
| `LARP_MFG_UNLOCKER` | `0` / `1` | 多帧生成解锁 |
| `LARP_D3D12_DRED` | `0` / `1` | 设备移除时记录命令与地址 |
| `LARP_TRAINER` | `1` | Neo 启动时按包规则设置 |
| `LARP_DS_TRIGGERS` | `1` | Neo 启动时按包规则设置 |
| `LARP_PROMPTS` | `auto` / `keys` / `playstation` / `nintendo` / `xbox` | 按键提示图标；可被 `user.env` 覆盖 |
| `LARP_SAFE_MODE` | `1` / `0` | 等同 `--safe`；`0` 拒绝崩溃标记触发的自动安全模式 |
| `LARP_SAFE_STRICT` | `1` | 等同 `--safe-strict`，额外关闭超分与替换着色器 |
| `LARP_ANTILAG2` | `0` / `1` | AMD Anti-Lag 2（帧生成时自动关闭） |
| `LARP_UMA` | `1` / `0` | 按 UMA 或独立显卡处理显存行为 |
| `LARP_CORES` | `fast` / `ccd` / `title` | 游戏线程使用的 CPU 核心策略 |
| `LARP_CACHE_DIR` | 路径 | 显式覆盖缓存根目录；留空由 larp 默认解析到游戏卷旁 |
| `LARP_PANEL_*` | 见界面 | 性能面板位置、缩放、不透明度、颜色与细节开关 |
| `LARP_SMOOTH_STEERING` | `0` / `1` / `30`–`500` | 键盘驾驶平滑转向（毫秒时间常数） |
| `LARP_FSR_VERSION` | 版本名/前缀 | 固定 AMD FSR 超分 provider 版本 |
| `LARP_CRASH_DUMP` | `small` / `full` / `0` | 崩溃时写入内存转储 |

---

## 8. 目录结构

### 仓库

```text
.
├─ README.md                 本文件
├─ LICENSE                   GPL-3.0 全文
├─ NOTICE.md                 版权与第三方组件声明
├─ CONTRIBUTING.md           贡献指南
├─ CHANGELOG.md              更新日志
├─ dist/                     已编译的单文件 exe
├─ native/                   C++ 源码与构建脚本
│  ├─ src/
│  │  ├─ main.cpp            Win32 窗口、WebView2 宿主、资源服务、消息桥、帧注入
│  │  ├─ core.cpp            配置、检测、进程、模组、包迁移、工具、诊断
│  │  ├─ ini.cpp             与 larp 一致的 INI 读写
│  │  └─ resources.generated.*   脚本生成的内嵌资源表
│  ├─ build.cmd              MSVC 构建（vcvars）
│  └─ build.sh               MSVC 构建（Git Bash）
├─ laolong/public/           界面源码，编译时内嵌
│  ├─ index.html
│  ├─ css/
│  ├─ js/
│  ├─ schema/
│  ├─ map/gta6.html          GTA6 地图页与内置回退
│  └─ fonts/
├─ third_party/              WebView2 SDK、nlohmann/json
├─ tools/                    资源 / 图标 / Schema / 发布脚本
├─ assets/screenshots/       README 用图
└─ licenses/                 第三方许可全文
```

### 运行时

```text
<Larp>\
├─ bin\larp.exe                    兼容层本体
├─ bin\neo-switches.txt            Neo 包可选高级开关
├─ bin\winmm.dll                   角色替换模组使用
├─ bin\protagonist-swap.ini/.log   角色替换配置与日志
├─ data\7952987A\settings.ini
├─ options.ini / controls.ini / user.env / game-dir.txt
├─ mods\                           模组
├─ bin\D3D12\ / bin\streamline\    可选 Agility SDK / Streamline 依赖
├─ bin\dittosr\                    可选 DittoSR 超分/帧生成
├─ logs\play.log                   运行日志
└─ （缓存默认在游戏目录旁：<游戏目录名>.larp-cache\，或 LARP_CACHE_DIR 指定位置）

%APPDATA%\LaolongGTALauncher\launcher.json
%LOCALAPPDATA%\LaolongGTALauncher\
├─ WebView2\ / WebView2-safe1\     界面缓存与兼容模式配置
└─ launcher.log                    诊断日志
```

---

## 9. 从源码构建

### 依赖

| 依赖 | 版本 | 获取 |
|---|---|---|
| Visual Studio 2022 生成工具 | MSVC v143，C++ x64 | 官方安装器 |
| Windows SDK | 10.0.19041+ | 随 VS 安装 |
| Python | 3.9+ | 生成资源表、图标与 Schema |
| WebView2 SDK | 1.0.4370.26 | 已在 `third_party/` |
| nlohmann/json | 3.11.3 | 已在 `third_party/json.hpp` |

> 运行时依赖（由 LarpCity FULL/UPDATE 包提供）：`larp.exe` 需要 Microsoft Visual C++ 2015–2022
> Redistributable (x64)；FULL 包建议包含 `bin\D3D12`（Agility SDK，缺失时回退系统 D3D12），
> `bin\dlss`、`bin\fsr`、`bin\streamline`、`bin\dittosr`、`bin\shader-replace` 按所用功能提供。

### 构建

```bat
cd native
build.cmd
```

Git Bash，不调用 `vcvars64.bat`：

```bash
cd native && ./build.sh
```

产物为 `native/LaolongGTALauncher.exe`。若修改过 `laolong/public/`，先重建内嵌资源表：

```bash
python tools/make_resources.py
```

Schema 可从 larp 源码重新生成（`larp-src` 内相关文件已同步 LarpCity `main` `f917e45`，2026-12-18）：

```bash
python tools/parse_settings.py larp-src laolong/public/schema/settings.json
python tools/parse_env.py      larp-src laolong/public/schema/env.json
```

可选发布打包：

```bash
python tools/package.py 1.4.0
```

开发开关与自测：

```bash
LaolongGTALauncher.exe --selftest <json>
LaolongGTALauncher.exe --shot <path>
LaolongGTALauncher.exe --safe
```

> `--selftest` 会写入测试用配置。运行前请备份 `launcher.json` 以及 Larp 包内的
> `options.ini`、`controls.ini`、`settings.ini`，测试后恢复。

---

## 10. 常见问题

<details>
<summary><b>界面空白或只有深色窗口</b></summary>

WebView2 渲染进程未能启动。启动器会自动重试：正常参数 → `--no-sandbox` → 软件渲染；成功后记住兼容模式；
全部失败时原生绘制错误页并写日志。可强制使用兼容模式：

```text
LaolongGTALauncher.exe --safe
```

日志位置：`%LOCALAPPDATA%\LaolongGTALauncher\launcher.log`。

</details>

<details>
<summary><b>启动即退出，退出码 -2005270523</b></summary>

NVIDIA 着色器堆不足。工具页 → 写入着色器堆：12 GB 以上用 2048 MB，8–10 GB 用 1024 MB，需要管理员权限。

</details>

<details>
<summary><b>WaterTarget：没有宿主副本</b></summary>

多半运行到了核显或显存不足。Windows 设置 → 显示 → 显卡，把 `bin\larp.exe` 设为高性能；
改用 Series S，并保持 `stream_budget = default`（6–8 GB 显存不要手动压到自动值以下）；
降低纹理细节 1–2 级，或先在启动页选「安全」启动一次。

</details>

<details>
<summary><b>启动即退出，退出码 -1073741515 / 0xC0000135</b></summary>

Windows 找不到 `larp.exe` 依赖的 DLL。安装
[Microsoft Visual C++ 2015–2022 Redistributable (x64)](https://aka.ms/vs/17/release/vc_redist.x64.exe)，
确认使用完整 FULL 包，并重启 Windows 后再试；不要从第三方站点单独下载 DLL。

</details>

<details>
<summary><b>什么是安全模式 / 严格安全模式？</b></summary>

最新 larp 提供 `--safe` / `--safe-strict`（也可用 `LARP_SAFE_MODE` / `LARP_SAFE_STRICT`）。安全模式关闭
模组、MFG Unlocker 和帧生成，改为窗口模式、独立 `safe-pipelines` 缓存与保守预算；严格模式再关闭超分和
替换着色器。启动器启动页的「启动模式」会直接传入这些参数，适合崩溃恢复和定位问题。

</details>

<details>
<summary><b>0x80000003 断言失败</b></summary>

先确认 `data\ttdb\graphics\ttdb_graphics.ttpf` 为 34,411,776 字节；恢复默认 `stream_budget`；
换用 1920×1080 或 2560×1440 再试。

</details>

<details>
<summary><b>存档在哪里？清缓存会删档吗？</b></summary>

存档位于 `<Larp>\data\7952987A\saves\` 与 `storage\`。清空管线缓存只把**当前有效缓存目录**
（默认是游戏目录旁的 `<游戏目录名>.larp-cache`，或 `LARP_CACHE_DIR` 指定位置）改名为
`<目录名>-old-时间戳`，不会触碰 `data\`；工具页还提供「备份存档」。

</details>

<details>
<summary><b>需要联网吗？会上传数据吗？</b></summary>

启动器核心不上传数据、不收集遥测、不需要账号。以下功能需要联网：

- GTA6 地图内嵌站点与回退瓦片；
- 从 GitHub 安装曼迪 / 维吉角色模组；
- 点击启动器内的外部链接时调用系统浏览器。

退出启动器时会清理 WebView2 网络缓存。模组 DLL 属于用户主动安装的本地文件，不会自动删除。

</details>

<details>
<summary><b>地图打不开、滚动或侧边栏异常怎么办？</b></summary>

地图页默认内嵌 `gta6map.io/zh-CN`。若外站不可达，会自动切换到内置轻量回退页。地图模式下侧边栏隐藏、
滚动锁定；点击右下角「返回启动器」即可恢复。若品牌或布局异常，请确认使用的是当前版本单文件 exe。

</details>

<details>
<summary><b>为什么角色模组按钮是灰的？</b></summary>

未配置 Larp 目录、游戏正在运行，或当前包为 **LarpCity Neo** 时，模组切换按钮会禁用。
LarpCity Neo(C++) 不兼容 LarpCity(Rust) 的角色替换模组，切换到 Neo 包时会自动清理相关文件并把选项置灰；
请退出游戏、设置正确的 Larp 目录，或切回经典 LarpCity 包后再使用。
两个角色模组互斥，不能与完整版 Protagonist Swap 或 Menyoo 的 Wear Appearance Mode 同时使用。

</details>

<details>
<summary><b>怎么判断当前是经典 LarpCity 还是 Neo？</b></summary>

概览页、启动页和关于页会显示包类型。启动器也会检查 `LarpNeo.exe` 与 `BUILD.txt` 的 `neo-tN` 标记。
如需手动切换，使用右上角「选择启动器」。

</details>

<details>
<summary><b>切换启动器会覆盖我的存档或模组吗？</b></summary>

不会。切换时只把旧目录中新目录缺失的文件复制过去，已有文件一律不覆盖，旧目录也不会被删除或改写。
重要存档仍建议提前备份。

</details>

<details>
<summary><b>停止游戏后无法再次启动？</b></summary>

该问题已在 v1.2.0 修复。若仍出现，请更新到当前版本，并确认停止的是 `larp.exe` 进程；
若启动器长时间停留在「正在启动」，请查看启动控制台与 `%LOCALAPPDATA%\LaolongGTALauncher\launcher.log`。

</details>

<details>
<summary><b>如何卸载？</b></summary>

删除 exe 即可。若要清理启动器配置，删除 `%APPDATA%\LaolongGTALauncher` 与
`%LOCALAPPDATA%\LaolongGTALauncher`。Larp 目录内的文件属于运行时和用户数据，请自行决定是否保留。

</details>

---

## 11. 贡献与开发

欢迎 issue 与 PR。请先阅读 [CONTRIBUTING.md](CONTRIBUTING.md)，其中含开发环境、代码分层约定、
界面规范、提交前自检与报告问题所需信息。

简要约定：

1. 配置必须写进 larp 自己的文件，不引入私有格式；
2. 界面颜色与状态层统一使用 Material 3 颜色角色；
3. 修改 `laolong/public/` 后先运行 `python tools/make_resources.py` 再编译；
4. 提交前跑 `--selftest`，改动界面附 `--shot` 截图；
5. 自测前备份用户配置，避免测试写入个人设置；
6. 不提交游戏文件、日志、存档或构建中间产物。

更多开发开关见 [CONTRIBUTING.md](CONTRIBUTING.md#6-提交前自检)。

---

## 12. 许可证与致谢

本项目以 **GNU General Public License v3.0 or later** 发布，全文见 [LICENSE](LICENSE)；
第三方组件与素材授权见 [NOTICE.md](NOTICE.md) 与 [`licenses/`](licenses)。

### 上游与模组项目

- [LarpCity / larp](https://git.larpcity.xyz/larpcity/larp) — GPL-3.0-or-later
- [LarpCity Neo](https://git.larpcity.xyz/larpcity/larpcity-neo) — 兼容包适配参考
- [Mandy-love](https://github.com/Cosatal/Mandy-love) — GPL-3.0
- [Vicky-Love](https://github.com/Cosatal/Vicky-Love) — GPL-3.0
- [VIctory](https://github.com/Marvisak/VIctory) by Marvisak — GPL-3.0-or-later
- [Darner](https://github.com/tyr0nsur/Darner) by tyr0nsur — GPL-3.0-or-later
- [XCL](https://github.com/ivall/xcl) by ivall — GPL-2.0-only，行为参考
- LarpCity 社区的所有贡献者与测试者

### 地图与界面素材

- GTA6 地图：[gta6map.io](https://gta6map.io/zh-CN)；回退瓦片与点位数据由 antwen.cn 聚合，不随程序分发
- [Material Design 3](https://m3.material.io/) · [Material Symbols](https://fonts.google.com/icons)（Apache-2.0）
- [Roboto Flex](https://fonts.google.com/specimen/Roboto+Flex)（SIL OFL 1.1）

### 作者

**long-bili** — [哔哩哔哩](https://space.bilibili.com/612400018) · [GitHub](https://github.com/long-bili/)

> 本项目与游戏开发商、发行商及 LarpCity 项目均无隶属关系；
> 不包含任何游戏文件、代码或素材，使用前请自备合法拥有的游戏本体。
