# 贡献指南（CONTRIBUTING）

感谢你愿意改进 Laolong GTALauncher。本文说明开发环境、代码结构、提交规范与验证方式，
目标是让每一次改动都能被快速理解、复现与合并。

---

## 1. 行为准则

- 讨论聚焦技术与事实，不针对个人。
- 不提交任何游戏文件、exe/dll、存档、日志压缩包或他人的隐私数据。
- 本项目是 **LARP（LarpCity）** 的第三方启动器，与游戏开发商、发行商及 larp 项目无隶属关系；
  请勿在 issue 中索要或分发游戏本体。

## 2. 开发环境

| 依赖 | 版本 | 说明 |
|---|---|---|
| Windows | 10 1803+ / 11 x64 | WebView2 需要 |
| Visual Studio 2022 生成工具 | MSVC v143 | 选择“使用 C++ 的桌面开发” |
| Windows SDK | 10.0.19041 或更新 | 本仓库在 10.0.26100 上验证 |
| Python | 3.9+ | 仅用于生成资源/图标/Schema |
| WebView2 SDK | 1.0.4370.26 | 已放在 `third_party/` |
| nlohmann/json | 3.11.3 | 已放在 `third_party/json.hpp` |

## 3. 构建与运行

```bat
cd native
build.cmd
```

Git Bash 环境（不调用 `vcvars64.bat`，适合 `reg.exe` 受限的环境）：

```bash
cd native && ./build.sh
```

产物：`native/LaolongGTALauncher.exe`（单文件，无需附带 DLL）。
构建前若改过 `laolong/public/`，必须先生成内嵌资源表：

```bash
python tools/make_resources.py
```

## 4. 代码结构

| 路径 | 职责 |
|---|---|
| `native/src/main.cpp` | Win32 窗口、WebView2 宿主、资源服务、消息桥、截图/自检开关 |
| `native/src/core.cpp` | 配置读写、包/游戏/存档检测、硬件信息、进程启动、工具、退出码诊断 |
| `native/src/ini.cpp` | 与 larp 一致的 INI 解析与写入 |
| `native/src/app.rc` | 图标、版本信息、内嵌资源清单 |
| `laolong/public/` | 界面源码（HTML/CSS/JS、Schema、字体），编译时全部内嵌 |
| `laolong/public/js/env-enums.js` | 环境变量的有限取值表（下拉框数据源） |
| `tools/` | `make_resources.py`、`make_icon.py`、`parse_settings.py`、`parse_env.py` |
| `third_party/` | WebView2 SDK、nlohmann/json |

### 分层约定

- **C++ 内核**负责一切副作用：文件、进程、注册表读取、系统对话框。界面只发命令、收状态。
- 消息协议：`{ id, cmd, args }` → `{ id, ok, data | error }`；事件为 `{ event, ... }`。
- 新增命令时，在 `core::handle()` 中实现，并在 `app.js` 的 `apiGet/apiPost` 里映射；保持 JSON 形状稳定。
- 所有配置必须落在 larp 自己的文件里（`settings.ini`、`options.ini`、`controls.ini`、`user.env`、
  `game-dir.txt`），不要引入私有格式。INI 写入须保留注释、按需加引号、`default` 表示交还游戏原值。

## 5. 界面规范

- 遵循 Material Design 3（颜色角色、状态层、涟漪、28px 对话框圆角、导航抽屉）。
- 配色只用 `css/tokens.css` 的变量，禁止在组件里硬编码颜色。
- 交互元素需有 hover / focus-visible / disabled 状态；图标按钮要有 `data-tip`。
- 文字默认不可框选（`user-select: none`），仅在输入框、日志、命令预览等需要复制的位置放开。
- 动效遵守 `prefers-reduced-motion`。

## 6. 提交前自检

```bat
:: 1) 配置与启动命令的内核自检
native\LaolongGTALauncher.exe --selftest selftest.json

:: 2) 界面离屏渲染（可在无交互环境验证）
native\LaolongGTALauncher.exe --shot out.png --shot-route dashboard --shot-delay 2000
```

`--selftest` 会读写一次 `settings.ini`、`options.ini`、`controls.ini`、`user.env` 并生成启动命令，
用于确认读写逻辑未被破坏；日志写入 `%LOCALAPPDATA%\LaolongGTALauncher\launcher.log`。

开发用开关（正常发布不需要）：

```
--selftest <file>        无界面跑内核并输出 JSON
--shot <png>             离屏截图
--shot-route <page>      指定页面（dashboard/launch/display/.../about）
--shot-delay <ms>        截图前等待
--shot-theme light       截图用浅色主题
--shot-scroll <px>       截图前滚动
--shot-group <n>         收起第 n 个侧边栏分组
--shot-collapse          收起整个侧边栏
--shot-click <selector>  点击元素（带涟漪几何探针）
--shot-launch            触发一次启动流程
--safe                   强制 WebView2 兼容模式
LAOLONG_DEBUG=1          输出详细日志
LAOLONG_WEBVIEW_ARGS=... 追加 WebView2 启动参数
```

## 7. 提交规范

- 一个提交只做一件事；标题用祈使句，例如 `fix: keep INI comments when writing keys`。
- 建议前缀：`feat:`、`fix:`、`ui:`、`docs:`、`build:`、`refactor:`。
- PR 描述请包含：改了什么、为什么、如何验证（截图/selftest 输出）、影响的配置项。
- 不要提交 `native/build/`、`dist/` 的临时产物；发布包由维护者统一生成。

## 8. 报告问题

请提供：

1. 启动器版本（关于页）与 `%LOCALAPPDATA%\LaolongGTALauncher\launcher.log` 的相关片段；
2. Larp 版本（`BUILD.txt` 或 `larp.exe config` 输出）与游戏版本；
3. 显卡 / 驱动 / 内存 / Windows 版本（概览页已汇总，可直接截图）；
4. 复现步骤；若是启动失败，附 `larp.exe zip-logs` 生成的压缩包。

**界面空白**优先看日志里的 `webview attempt / process failed / navigation finished` 行；
启动器会自动尝试 `--no-sandbox` 与软件渲染，并在全部失败时绘制原生错误页。

## 9. 许可证

提交即表示你同意以 **GPL-3.0-or-later** 授权你的贡献。新增第三方代码或素材时，
请在 `NOTICE.md` 与 `licenses/` 中补充对应授权信息。
