# 更新日志（CHANGELOG）

本项目遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/) 的结构，
版本号使用 [语义化版本](https://semver.org/lang/zh-CN/)。

## [Unreleased]

### 计划
- 多语言界面（中/英）与导出配置快照
- 启动历史与帧率摘要（解析 `play.log`）

---

## [1.0.0] — 2026-12-12

首个公开版本：**Laolong GTALauncher**，一个为 LARP（LarpCity）打造的 GTA6 原生启动器。

### 新增

- **原生单文件程序**：C++17 + Win32 + WebView2，静态 CRT 与静态 WebView2Loader，
  界面、Schema、字体全部编译进 exe；约 5.0 MB，无需附带 DLL 或安装程序。
- **Material 3 界面**：完整颜色角色、状态层、涟漪、导航抽屉、分段按钮、滑杆、选择菜单、对话框与 Snackbar；
  明暗双主题，`prefers-reduced-motion` 降级。
- **启动动画**：渐变光晕 + 霓虹网格 + 色差字标 + 真实启动步骤进度。
- **覆盖 larp 全部设置**：
  - `settings.ini` 的 `[picture]`、`[untested]`、`[layer]` 共 114 项，含中文说明、生效时机与环境变量提示；
  - 154 个 `LARP_*` 环境变量，其中 114 个有限取值改为下拉框（支持“自定义…”；
    已选值按 启动器覆盖 → `user.env` → 未设置 回显）；
  - `controls.ini`：键位档案、鼠标/驾驶选项、30 个按键绑定的按键下拉（保留组合键自定义）；
  - `options.ini`：`stream_budget` / `card_budget` 与 Series X / Series S 档位；
  - `mods\` 列表、`user.env`、`game-dir.txt` 与五个文件的原始编辑器。
- **启动链路**：与 `series-s.cmd` / `series-x.cmd` 等价的环境变量与命令行
  （`run <exe> --execute --console … -- -skipToIIS`），实时回传 stdout/stderr。
- **退出码诊断**：`0x887A0005`、`0xC0000005`、`WaterTarget`、`0x80000003`、不支持的 GPU 等给出中文原因与修复步骤。
- **工具页**：读取/写入/移除 NVIDIA 着色器堆（UAC）、`recommend`、`zip-logs`、`startup-report`、
  `config`、清空管线缓存（改名保留）、备份存档。
- **日志页**：读取 `logs\` 与 `bin\logs\`，支持过滤高亮。
- **侧边栏**：品牌与导航图标；分组标签可折叠（条目数 + 箭头，`1fr → 0fr` 过渡），
  顶栏按钮整体收起/展开；跳转到被收起分组时自动展开。
- **健壮性**：WebView2 渲染进程失败时自动降级（`--no-sandbox` → 软件渲染），
  成功后记住兼容模式；全部失败时用 Win32 原生绘制错误页并写日志。
- **单实例行为**：游戏运行时关闭启动器会二次确认；界面文字默认不可框选。

### 已知限制

- 启动器不包含游戏文件，也不下载游戏或 larp；需自备。
- 依赖系统 WebView2 运行时（Windows 11 与装有 Edge 的 Windows 10 默认具备）。
- 仅支持 Windows x64。
