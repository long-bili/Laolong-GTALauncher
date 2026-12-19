# 更新日志（CHANGELOG）

本项目遵循 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/) 的结构，
版本号使用 [语义化版本](https://semver.org/lang/zh-CN/)。

## [1.4.0] — 2026-12-17

### 新增
- **LarpCity Neo 禁用角色替换模组**：模组页「角色替换」卡片新增提示
  “LarpCity Neo(C++)不兼容LarpCity(Rust)的模组”；切换到 LarpCity Neo 包时自动移除
  `bin\winmm.dll`、`protagonist-swap.ini`、`protagonist-swap.log`，迁移到 Neo 包时也不再复制这些文件；
  Neo 包下「关闭 / 曼迪 / 维吉」选项置灰并禁止点击，后端同样拒绝安装请求。

### 变更
- 启动器版本统一更新为 **1.4.0**：同步 Windows 文件/产品版本、关于页版本徽章、HTTP User-Agent、README 与打包脚本默认版本。
- 当前版本包含 1.2.0 的全部功能：全屏 GTA6 地图、曼迪 / 维吉角色替换、LarpCity Neo 兼容、
  右上角「选择启动器」、切换包保留存档与模组，以及二次启动修复。

### 同步最新 LarpCity main（2026-12-19，`f917e45`）
- **Schema 更新**：设置 114 → **118** 项（新增 `ray_reconstruction`、`antilag2`、`draw_scale`，
  `first_person` 拆分为 `first_person_on_foot` / `first_person_vehicle`；修正 `picture(...)` 构造器解析与
  `texture_upgrades_a_frame` 页面归属；帧率选项新增 15/20/25，超分/帧生成说明同步最新中文 locale）。
  环境变量 154 → **251** 个（新增安全模式、UMA、AMD/Intel 实验项、性能面板、地图拖动、音频/诊断等 97 项，
  并补齐中文说明与值枚举）。
- **启动行为**：不再强制设置 `LARP_CACHE_DIR`，默认交由 larp 解析到游戏目录旁
  `<游戏目录名>.larp-cache`（不可用时回退 `%LOCALAPPDATA%\larp\cache`）；显式 `LARP_CACHE_DIR` 仍优先。
  `paths.cache` 与工具页「清空管线缓存」改为操作当前有效缓存目录。
- **安全模式**：启动页新增「常规 / 安全 / 严格」分段选项，分别传 `--safe` / `--safe-strict`；
  `launcher.json` 新增 `launch.safeMode`，与最新 `LARP_SAFE_MODE` / `LARP_SAFE_STRICT` 接口一致。
- **options.ini**：经典包也读取 `frame_rate`；经典包的 `card_budget` 作为命令行预算的回退项。
- **工具与诊断**：`larp config` / `recommend` / `zip-logs` / `startup-report` 以实际启动环境运行；
  更新退出码诊断（设备挂起、缺少 VC++ DLL、无响应挂起、安全模式/预算建议），并提示最新
  `bin\D3D12` / `bin\dittosr` / `bin\streamline` 依赖。
- **controls.ini**：同步最新键位（`wheel_phone_back`、`smooth_steering`、`pad_layout`、`soft_trigger`、
  `soft_trigger_scale`、飞行键位等）与 `LARP_CONTROLS=direct`、`LARP_PROMPTS=nintendo` 等新取值。
- 文档同步最新上游（GPL-3.0-or-later）来源说明；启动器版本保持 **1.4.0**。

## [1.2.0] — 2026-12-12

### 新增
- **修复停止游戏后无法再次启动**：首次启动留下的日志刷新线程只在程序退出时才会收到停止信号，
  第二次启动会在 `join()` 上永久卡住（界面停在“正在启动”）。现在重新启动前会先通知旧线程退出再等待，
  停止或正常退出游戏后都可以再次点击启动。
- **顶栏「选择启动器」按钮**：界面右上角新增按钮，打开对话框在 LarpCity（经典）与 LarpCity Neo 之间选择；
  选定后挑选对应启动器的运行时文件夹并校验包类型，切换时自动保留旧文件夹缺失的存档/设置/模组（不覆盖已有文件）。
- **兼容 LarpCity Neo**：自动识别 LarpCity 与 LarpCity Neo 发行包（`LarpNeo.exe` / `BUILD.txt` 的 `neo-tN` 标记）。
  Neo 包下按 Neo 启动器的规则把 `options.ini` 的 `graphics_mode`、`frame_rate`、`stream_budget`、`preload_threads`、`pipeline_misses`（及 AMD 包的 `fsr_fg_version` 等）映射为启动参数/环境变量，并设置
  `LARP_TRAINER=1`、`LARP_DS_TRIGGERS=1`、`LARP_PROMPTS=auto`；不改写 Neo 不认识的 `card_budget` 选项；
  配置文件页在 Neo 包下新增 `bin\neo-switches.txt` 编辑项；界面显示检测到的包类型。
- **切换包自动保留存档与模组**：在启动器里切换 Larp 目录（如经典 LarpCity ↔ LarpCity Neo）时，自动把旧目录的
  `data\`（saves / storage / settings.ini / controls.ini）、`mods\`、`mfg\`、`bin\winmm.dll`、
  `protagonist-swap.*`、`controls.ini`、`user.env`、`game-dir.txt` **仅补充新目录缺失的文件**；
  旧包保持不动，新包已有文件一律不覆盖（并提示共保留了多少个文件）。
- **角色替换切换「替换露西亚：曼迪 / 维吉」**（模组页）：整合
  [Mandy-love](https://github.com/Cosatal/Mandy-love)（曼迪）与
  [Vicky-Love](https://github.com/Cosatal/Vicky-Love)（维吉）两个 Protagonist Swap alpha 2.0 单角色版
  （GPL-3.0），用分段按钮「关闭 / 曼迪 / 维吉」自由切换。所选模组从 GitHub 下载 `mod\winmm.dll` 安装为
  `<Larp>\bin\winmm.dll`；两者互斥，切换时会先移除当前模组（含 `protagonist-swap.ini` / `.log`）再安装所选角色；
  切换为「关闭」移除全部模组文件。需要游戏 1.0.2.1；不与其他角色替换类模组同用。
- 模组页显示已启用角色徽章与文件路径；游戏运行中或未配置 Larp 目录时切换按钮禁用。
- 对话框的「关闭」按钮改为事件委托绑定，动态创建的对话框不再出现按钮无响应的问题。

### 新增
- **侧边栏「GTA6 互动地图」**：内置一个轻量地图页（白天/夜间/手绘三种底图、拖拽平移、滚轮缩放、
  33 类共 521 个点位的分类筛选/搜索/详情）。瓦片与点位数据来自 antwen.cn，**按需联网加载**、
  不写入本地缓存；退出启动器时自动清除 WebView2 的网络缓存，不留本地副本。
  地图页为独立同源资源，不影响其余设置页与启动流程。

### 移除
- **Menyoo DX12 修改器功能**：因下载即被安全软件判定为风险，已完整移除该开关、下载/安装逻辑与相关代码；
  启动器不再提供修改器内置或下载能力。角色替换模组与其余功能不受影响。

### 修复
- 「停止游戏」现在只终止 `larp.exe` 进程本身：移除 `taskkill /T` 进程树开关，避免连带结束由 LARP
  启动的游戏进程；若 `taskkill` 未生效，则直接结束 LARP 的进程句柄。

## [1.1.1] — 2026-12-12

### 新增
- **启动前内存清理**（默认开启）：点「启动」后自动修剪各程序的工作集、清空待机缓存——
  不关闭、不中断任何程序，不丢数据；清理结果写入启动控制台（释放量 / 可用内存变化 / 修剪的进程数）
- 启动页新增「启动前内存清理」卡片：开关 + 「立即清理一次」手动执行，实时显示释放的内存量；
  清理后可用内存不足（<2 GB 或 <12%）时给出提示与建议

### 优化
- 启动流程：清理发生在 `larp.exe` 创建之前，为游戏预留最大可用内存

## [1.1.0] — 2026-12-12

### 新增
- **悬浮「启动游戏」按钮**：概览页保留页头原位，切到其它页面时沿贝塞尔曲线飞至右下角常驻悬浮，
  返回概览时沿原路飞回；悬浮态为页面预留底部 140px / 宽窗口右侧 212px 留白，不遮挡任何设置行
- **主题切换全屏圆形揭示动画**：新主题从顶栏按钮圆形扩散（560ms M3 缓动）；
  不支持 View Transitions 或开启“减少动态效果”时直接切换，窗口被遮挡时也会兜底生效
- **界面文字默认不可框选**（`user-select: none`）：拖动界面不再选中标签；输入框、原始配置编辑器、
  命令预览、游戏输出控制台与日志查看器仍可复制
- **外部链接交给系统浏览器**：关于页与作者主页（哔哩哔哩 / GitHub）在新窗口请求时直接调用系统浏览器

### 优化
- 侧边栏分组折叠动画与“当前分组”主色高亮（概览页所在分组始终可定位）

### 修复
- 下拉框 / 菜单项 / 芯片的涟漪动画偏移到页面左上角的问题（补齐包含块并按 `offsetParent` 计算落点）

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
