#!/usr/bin/env python3
"""Parse docs/environment-variables.md into an environment-variable catalogue.

Every table row becomes one entry: group (from the `###` heading), name, values,
default and description. A hand-written Chinese label map gives the common ones
a readable name; the rest keep their English description.
"""
import json
import re
import sys
from pathlib import Path

SRC = Path(sys.argv[1] if len(sys.argv) > 1 else "larp-src")
OUT = Path(sys.argv[2] if len(sys.argv) > 2 else "laolong/public/schema/env.json")

md = (SRC / "docs/environment-variables.md").read_text(encoding="utf-8")
md = md[md.index("## 2. Environment Variables"):]

GROUPS = {
    "Input, Mouse & DualSense": ("input", "输入与手柄"),
    "Display, HDR, Upscaling & Frame Generation": ("display", "画面、HDR、超分与帧生成"),
    "Audio": ("audio", "音频"),
    "Mods, AMD Workarounds, Performance & Diagnostics": ("perf", "性能、模组与诊断"),
}

rows = []
group = None
for line in md.splitlines():
    h = re.match(r"^### (.+)$", line.strip())
    if h and h.group(1) in GROUPS:
        group = GROUPS[h.group(1)]
        continue
    if not group or not line.startswith("|"):
        continue
    cells = [c.strip() for c in line.strip().strip("|").split("|")]
    if len(cells) < 4 or cells[0].startswith("---") or cells[0].startswith("Variable"):
        continue
    m = re.search(r"`([A-Z0-9_]+)`", cells[0])
    if not m:
        continue
    name = m.group(1)
    values = cells[1].replace("`", "")
    default = cells[2].replace("`", "")
    desc = re.sub(r"\[([^\]]+)\]\([^)]+\)", r"\1", cells[3])
    rows.append({"name": name, "group": group[0], "values": values, "default": default, "desc": desc})

ZH = {
    "LARP_CONTROLS": ("控制方式", "auto 自动：先用键鼠，插上手柄后用按键盘对应提示；mnk 强制键鼠；pad 禁用鼠标捕获。"),
    "LARP_SDL_PATH": ("SDL3 路径", "SDL3.dll 所在文件夹，用于 Switch Pro / 8BitDo 等通用手柄。"),
    "LARP_CONTROLS_INI": ("controls.ini 路径", "显式指定要加载的 controls.ini。"),
    "LARP_MOUSE_SENS": ("鼠标灵敏度", "视角灵敏度倍率（也可写在 controls.ini）。"),
    "LARP_MOUSE_INVERT_Y": ("垂直反转", "1 = 反转垂直视角。"),
    "LARP_WHEEL_SCROLL_INVERT": ("滚轮方向反转", "1 = 反转滚轮切换武器/电台的方向。"),
    "LARP_VEHICLE_AUTO_CENTER": ("载具镜头自动回正", "0 保持你留下的角度；auto 鼠标停止 1.5 秒后平滑回正。"),
    "LARP_KEYBOARD_DRIVING": ("键盘驾驶", "在车上 W/S 油门刹车、A/D 转向、Space 手刹、Shift/Ctrl 压车。"),
    "LARP_PROMPTS": ("按键提示图标", "auto 跟随最后使用的设备；keys 键帽；playstation PS 符号；xbox 原版图标。"),
    "LARP_DS_TRIGGERS": ("DualSense 自适应扳机", "1 开启 PS5 自适应扳机；0 关闭全部挂钩。"),
    "LARP_DS_TRIGGER_STRENGTH": ("扳机力度", "自适应扳机的力度档位。"),
    "LARP_DS_TRIGGER_RUMBLE": ("扳机震动方式", "wall = 刚性反馈，默认动态振动。"),
    "LARP_DS_LIGHTBAR": ("DualSense 灯条", "固定颜色（#RRGGBB 或颜色名），off 关闭；留空跟随游戏。"),
    "LARP_DS_TOUCHPAD": ("DualSense 触摸板", "auto 地图平移/缩放 + 游戏内方向滑动；map 只保留地图；0 关闭。"),
    "LARP_DS_HAPTICS": ("DualSense 触觉", "把游戏的手柄触觉混音送到手柄振动单元。"),
    "LARP_HAPTICS_GAIN_DB": ("触觉增益", "手柄触觉流增益，单位 dB（-24 到 +24）。"),
    "LARP_HAPTICS_LOG": ("触觉日志", "每 5 秒记录触觉混音的帧率、丢弃与峰值。"),
    "LARP_PAD_EFFECTS_LOG": ("扳机效果日志", "记录 PS5 R2 油门挡位状态变化。"),
    "LARP_RESOLUTION": ("输出分辨率", "3840x2160 / 2560x1440 / 1920x1080 / 1664x936 / 1280x720，原生超宽屏另有 3440x1440 等。"),
    "LARP_DISPLAY_MODE": ("显示模式", "windowed 窗口；borderless 无边框全屏。"),
    "LARP_FRAME_RATE": ("帧率上限", "游戏目标帧率，30/40/60 或 1-1000；优先于 settings.ini。"),
    "LARP_NO_TEARING": ("禁用撕裂优化", "关闭 tearing 标志，无边框出现撕裂条时可开启。"),
    "LARP_DARK_TITLE": ("深色标题栏", "auto 跟随系统主题，1 强制深色。"),
    "LARP_SKIP_INTRO": ("跳过开场影片", "1 = 跳过 4K 开场影片，直接进入菜单。"),
    "LARP_SKIP_BINK": ("跳过 Bink 影片", "1 跳过一次性影片；all 连循环影片也跳过（菜单会变黑）。"),
    "LARP_EXPOSURE": ("曝光补偿 (EV)", "画面亮度偏移，-2.0 到 +2.0。"),
    "LARP_HDR": ("HDR10 输出", "在系统开启 HDR 时输出原生 HDR10。下次启动生效。"),
    "LARP_HDR_MAX_NITS": ("HDR 峰值亮度", "告诉游戏的显示器峰值亮度（nits），影响 HDR 色调映射。"),
    "LARP_HDR_PAPER_WHITE": ("HDR 纸白亮度", "HDR 下 HUD 与菜单的亮度（nits）。"),
    "LARP_MFG_UNLOCKER": ("MFG Unlocker", "开启内置 / 外置多帧生成解锁（RTX 40/50 内置 2x-6x）。"),
    "LARP_DLSS_LOG": ("DLSS 日志", "把 NVIDIA NGX 的消息写进 play.log。"),
    "LARP_MFG_UNLOCKER_DLL": ("MFG Unlocker DLL", "外置解锁 DLL 的完整路径。"),
    "LARP_CVV": ("NVAPI CPU 可见显存", "Resizable BAR 显卡在缺少 GPU_UPLOAD 时启用 CVV。下次启动生效。"),
    "LARP_UPSCALER": ("超分辨率", "off / dlss / fsr / dittosr。"),
    "LARP_UPSCALER_SCALE": ("超分比例", "native / quality / balanced / performance 等，或 0.33-1.0。"),
    "LARP_SHARPENING": ("锐化", "超分画面的锐化强度 0-1。"),
    "LARP_FRAME_GENERATION": ("帧生成", "off / 2x-6x，需要先开超分。"),
    "LARP_REFLEX": ("NVIDIA Reflex", "on 低延迟；boost 同时锁最高频率。"),
    "LARP_TEXTURE_DETAIL": ("纹理细节", "整体降低 1-2 级纹理细节以省显存。"),
    "LARP_HUD_PLACEMENT": ("HUD 位置", "超宽屏下雷达的位置：centered / screen edges。"),
    "LARP_HUD_SCALE": ("HUD 缩放", "雷达大小（50%-150%）。"),
    "LARP_FRAME_GENERATOR": ("帧生成器", "dlss / fsr / mvfg / ditto。"),
    "LARP_FG_HUDLESS": ("帧生成排除 UI", "关闭后帧生成不再单独处理界面层。"),
    "LARP_FG_PACE_MADE": ("帧生成节奏", "按 GPU 产出时间排帧，0 恢复旧时序。"),
    "LARP_FG_MIDFRAME": ("帧生成中点节奏", "单队列下把游戏画面插到下一帧命令列表中间。"),
    "LARP_FG_BACKEND": ("帧生成后端", "ngx 自制路径；streamline 使用 NVIDIA Streamline。"),
    "LARP_STREAMLINE_DIR": ("Streamline 目录", "存放 sl.interposer.dll 的文件夹。"),
    "LARP_STREAMLINE_VERIFY": ("Streamline 签名校验", "加载前校验 sl.interposer.dll 的数字签名。"),
    "LARP_STREAMLINE_LOG": ("Streamline 日志目录", "输出 Streamline 的详细日志。"),
    "LARP_SL_BUFFERS": ("Streamline 后台缓冲", "2-8 个后台缓冲区，默认 4。"),
    "LARP_SLFG_NO_CAMERA": ("Streamline 无相机", "仅在对比测试时使用。"),
    "LARP_DLSS_PATH": ("DLSS 模型目录", "存放 nvngx_dlss.dll 的文件夹。"),
    "LARP_DLSS_PRESET": ("DLSS 预设", "A-O，默认 M（Transformer 模型建议 J/M）。"),
    "LARP_FSR_PATH": ("FSR 目录", "存放 amd_fidelityfx_loader_dx12.dll 的文件夹。"),
    "LARP_FSR_FG_VERSION": ("FSR 帧生成版本", "固定 FSR 帧生成的 provider 版本。"),
    "LARP_REFLEX_SLEEP": ("Reflex 睡眠", "0 跳过驱动 pre-tick 睡眠，牺牲延迟换吞吐。"),
    "LARP_DITTOSR_PATH": ("DittoSR 目录", "DittoSR 的 dll 与 ini 所在文件夹。"),
    "LARP_MOUSE_CAMERA": ("鼠标直连视角", "direct 1:1 鼠标视角；stick 恢复右摇杆模拟。"),
    "LARP_WALK_KEY": ("走路键", "按住把左摇杆缩短为慢走。"),
    "LARP_WALK_SCALE": ("走路摇杆幅度", "走路时的左摇杆长度（0.1-0.95）。"),
    "LARP_LMB_MELEE": ("左键近战", "空手时左键同时触发近战。"),
    "LARP_ADS_SENS": ("瞄准灵敏度", "开镜时的视角灵敏度倍率。"),
    "LARP_STICK_DRAG_RANGE": ("拖拽行程", "解谜拖拽时鼠标到满摇杆的计数值。"),
    "LARP_FLIGHT_MOUSE": ("飞行鼠标", "驾驶飞机时用鼠标控制俯仰与滚转。"),
    "LARP_MAP_MOUSE": ("地图鼠标", "地图上点击设点、拖动平移、滚轮缩放。"),
    "LARP_WHEEL_RADIAL_PANELS": ("滚轮切换轮盘", "滚轮切换武器轮盘面板。"),
    "LARP_FIRST_PERSON": ("第一人称视角", "游戏自带的第一人称视角（F7 也可切换）。"),
    "LARP_WEATHER_FIX": ("天气修复", "实验性：修复卡死的天气与季节。下次启动生效。"),
    "LARP_PERF_OVERLAY": ("性能面板", "mini / medium；F9 在游戏中切换。"),
    "LARP_STRETCH": ("拉伸画面", "非 16:9 窗口拉伸铺满而不是加黑边。"),
    "LARP_DSP_REVERB": ("卷积混响", "0 旁路 CPU 卷积混响，用于对比音频卡顿。"),
    "LARP_XMA_PRIORITY": ("XMA 解码线程优先级", "-2 到 2 的优先级偏移，默认 1。"),
    "LARP_GAME_DIR": ("游戏目录", "游戏文件所在文件夹（含 game_scarlett_master.exe）。"),
    "LARP_ALIAS_SHARE": ("别名池共享显存", "8-10 GB 显卡可省 1-1.5 GB 显存，但可能出现水边彩边。"),
    "LARP_CACHE_DIR": ("缓存目录", "着色器翻译、管线缓存与图像的根目录。可随时删除。"),
    "LARP_DATA_DIR": ("数据目录", "存档与设置的根目录，不能放在缓存里。"),
    "LARP_NO_MODS": ("禁用模组", "1 = 不加载 mods\\ 下的 dll/asi。"),
    "LARP_PATCH_INSERTQ": ("insertq 补丁", "Intel CPU 上把 insertq 改写成原生调用。"),
    "LARP_ALLOW_NO_RT": ("允许无光追显卡", "没有 DXR 的显卡也尝试启动（3D 场景可能卡住）。"),
    "LARP_TITLE_MEMORY": ("内存统计口径", "title 只报游戏自身内存；process 报整个进程。"),
    "LARP_HOST_NAME": ("宿主进程名", "给只认特定宿主程序的模组伪装进程名。"),
    "LARP_AGILITY": ("Agility SDK", "0 = 使用系统自带 D3D12 运行时。"),
    "LARP_TRAINER": ("训练器页", "映射 Z-ROX 共享手柄页面。"),
    "LARP_AMD_GLASS_PREPASS": ("AMD 玻璃预处理", "1 = 在 AMD 上保留可破坏玻璃着色器。"),
    "LARP_LEAVE_OUT": ("跳过管线", "逗号分隔的着色器哈希，跳过对应管线。"),
    "LARP_PRELOAD_THREADS": ("编译线程数", "low/medium/high/max 或 1-32，后台着色器编译线程。"),
    "LARP_PRELOAD_CPU": ("编译线程数（旧）", "PRELOAD_THREADS 未设置时的后备值。"),
    "LARP_PIPELINE_HOLD_PRIORITY": ("编译优先级", "normal = 首次编译时占用全部性能，约快 3%。"),
    "LARP_PRELOAD": ("预编译模式", "只编译并保存管线列表后退出，下次进菜单更快。"),
    "LARP_QUAD_PREWARM": ("预热 quad 变体", "额外预热淡入用的管线变体（占内存）。"),
    "LARP_WORKER_STACK_MB": ("工作线程栈", "编译线程栈大小（MB），Wine 下默认 64。"),
    "LARP_GUARD_HOT": ("热点内存保护", "被反复写入的内存块暂不保护，减少写保护开销。"),
    "LARP_WINE_NO_SPARSE": ("Wine 非稀疏缓冲", "Wine 下避免保留式缓冲的映射失败。"),
    "LARP_PIPELINE_CACHE_DIR": ("管线缓存目录", "只放编译好的管线缓存，可放到别的盘。"),
    "LARP_PIPELINE_BLOBS": ("磁盘管线缓存", "0 = 不落盘也不加载，每次重新编译。"),
    "LARP_WARM_MANIFEST": ("预热清单", "记住已编译管线的文件名，下次启动直接跳过翻译。"),
    "LARP_PIPELINE_BLOBS_MEMORY_MB": ("内存管线缓存", "无磁盘缓存时保留在内存中的管线上限（MiB）。"),
    "LARP_PIPELINE_WAIT_MS": ("管线等待预算", "每帧允许等待未完成管线的时间（毫秒）。"),
    "LARP_QUAD_VARIANT_WAIT": ("等待 quad 变体", "绘制时等待 quad 变体编译完成。"),
    "LARP_KEEP_WORLD_LOAD": ("保留载入期管线", "保留世界载入阶段创建的管线。"),
    "LARP_KEEP_DRAWN_PIPELINES": ("保留实际绘制管线", "把真正被绘制用到的管线常驻内存，消除首次卡顿。"),
    "LARP_KEEP_GRAPHICS_PIPELINES": ("常驻图形管线", "64 GB 以上内存才建议开启。"),
    "LARP_LANGUAGE": ("界面语言", "auto 或 en/de/fr/es/it/pl/pt-BR/ru/tr/zh-CN/zh-TW。"),
    "LARP_LOG": ("日志过滤器", "tracing 过滤器，例如 larp_loader=trace,info。"),
    "LARP_CARD_TIMES": ("GPU 计时", "记录各类工作的 GPU 时间戳（会影响帧时间）。"),
    "LARP_WAIT_SPIN_US": ("等待自旋", "阻塞前短暂轮询的微秒数（上限 200）。"),
    "LARP_DSTORAGE_WORKERS": ("DirectStorage 线程", "解压工作线程数 1-64。"),
    "LARP_DSTORAGE_STAGING_MB": ("DirectStorage 暂存", "暂存缓冲区大小（MiB）。"),
    "LARP_STALL_S": ("卡顿看门狗", "多少秒无新帧就记录所有线程等待状态；0 关闭。"),
    "LARP_PATCH_WAITS": ("monitorx 补丁", "在 Intel CPU 上把 monitorx/mwaitx 改写掉。"),
    "LARP_STACKS_AT_KILL": ("退出栈转储", "被看门狗结束时打印所有线程栈。"),
    "LARP_TITLE_WATCHDOG": ("游戏看门狗", "0 = 关闭游戏自带的 30 秒看门狗。"),
    "LARP_GPU_TIMING": ("同步提交", "每次提交都等显卡完成，便于定位故障。"),
    "LARP_MEMORY_ORPHANS": ("释放孤儿内存", "实验性：释放只有着色器地址表引用的宿主副本。"),
    "LARP_HOST_RAM_FLOOR_MB": ("宿主内存下限", "低于该空闲物理内存时不再新建显卡侧副本。"),
    "LARP_NO_ADVISOR": ("关闭启动建议", "不再提示 NVIDIA 着色器堆与内存频率建议。"),
    "LARP_D3D12_DEBUG": ("D3D12 调试层", "开启 D3D12 调试层（需要图形工具组件）。"),
    "LARP_D3D12_DRED": ("DRED", "设备移除时记录停在哪条命令、哪个 GPU 地址。"),
    "LARP_NAME_OBJECTS": ("命名 D3D12 对象", "便于 Nsight 等外部工具查看。"),
    "LARP_RT_WHOLE": ("光追整块缓冲", "光追结构与位置池使用整块缓冲。"),
    "LARP_INPUT_SCRIPT": ("输入脚本", "按时间脚本自动按键，用于无人值守测试。"),
    "LARP_CAPTURE_WORLD": ("世界截图", "配合 LARP_CAPTURE 额外保存进入世界后的帧。"),
    "LARP_DUMP_TARGETS": ("导出渲染目标", "诊断版本下导出指定帧的渲染目标。"),
    "LARP_PIX": ("PIX 捕获", "加载 PIX 捕获库，便于附加调试。"),
    "LARP_PIX_MARKERS": ("PIX 标记", "转发 Xbox 的标记事件到 D3D12。"),
    "LARP_BYTE_VIEWS": ("按元素视图", "关闭字节偏移缓冲视图，用于排查设备移除。"),
    "LARP_SHADER_OPT": ("着色器优化掩码", "十六进制位掩码，0 = 关闭全部清理。"),
    "LARP_SHADER_LOOP_LIMIT": ("循环上限", "诊断版本覆盖翻译后的循环迭代上限。"),
    "LARP_LOOP_REPORT": ("循环报告", "诊断版本记录命中循环上限的着色器。"),
    "LARP_MESH_EDGE_FLAGS": ("网格边标志", "把顶点角读作 9 位索引 + 边标志。"),
    "LARP_DXIL": ("DXIL 校验器", "translate --validate 使用的 dxil.dll。"),
    "LARP_SHADER_REPLACE": ("替换着色器目录", "替换着色器所在目录；0 = 全部用翻译版。"),
    "LARP_NVIDIA_SHADOW_REPLACE": ("NVIDIA 阴影着色器", "auto / o3 / od / 0。"),
    "LARP_HOST_FLOAT": ("浮点快速路径", "仅 NVIDIA：浮点降级快速路径位掩码。"),
    "LARP_OWNERLESS_VIEWS": ("无主视图上限", "保留多少个无人释放的视图表项。"),
    "LARP_PACK_COPIES": ("打包宿主副本", "小副本四个一组放进 256 KiB 堆，省 AMD 显存。"),
    "LARP_KEPT_MIPS_MB": ("缓存 mip 上限", "未使用 mip 纹理的缓存上限（MiB）。"),
    "LARP_FAST_HEAP_TABLES": ("快速堆表", "绘制时快速路径检查堆表。"),
    "LARP_OPT_COPY_BATCH": ("批量拷贝", "合并不相交的拷贝并排序。"),
    "LARP_DESCRIPTOR_STRIPES": ("描述符分片锁", "0/1/2，调整描述符槽的锁数量。"),
    "LARP_OPT_VIEW_MIRROR": ("视图镜像优化", "跳过冗余的 D3D12 调用。"),
    "LARP_OPT_LIST_REUSE": ("命令列表复用", "跳过冗余的 clear/reset。"),
    "LARP_OPT_RELEASE_HELD": ("延迟释放", "用低优先级线程回收已完成的上传。"),
    "LARP_OPT_FENCE_WAIT": ("栅栏等待优化", "把忙等改为 WaitOnAddress。"),
    "LARP_RESIDENCY_PRIORITY": ("驻留优先级", "给渲染目标、深度等设置高驻留优先级。"),
    "LARP_RESIDENCY_ALIAS_POOL": ("别名池驻留", "10 GiB 以下显卡给别名池堆高优先级。"),
    "LARP_SESSION_WATCH": ("会话观察", "每分钟记录帧率、GPU 等待与内存。"),
    "LARP_AUDIO_LOCK": ("锁定音频内存", "把 APU 堆页锁在工作集，避免长时间游玩后卡音。"),
    "LARP_DXC_JOBS": ("DXC 并行度", "构建期并行编译替换着色器的进程数。"),
    "LARP_FSR_AUTO_EXPOSURE": ("FSR 自动曝光", "清除 FSR 的自动曝光标志。"),
    "LARP_FSR_PRE_EXPOSURE": ("FSR 预曝光", "覆盖 FSR 的 pre_exposure。"),
    "LARP_TEXTURE_AT_CACHE": ("纹理查找缓存", "缓存 texture_at 查询。"),
    "LARP_COPY_MEMO": ("拷贝备忘", "命令列表内的 shadow 查找备忘。"),
    "LARP_HEAP_COALESCE": ("堆写入合并", "关闭小写入合并（回滚开关）。"),
}

out = []
seen = set()
for r in rows:
    if r["name"] in seen:
        continue
    seen.add(r["name"])
    zh = ZH.get(r["name"])
    r["label"] = zh[0] if zh else r["name"].replace("LARP_", "").replace("_", " ").title()
    r["desc_zh"] = zh[1] if zh else ""
    out.append(r)

OUT.parent.mkdir(parents=True, exist_ok=True)
OUT.write_text(json.dumps(out, ensure_ascii=False, indent=1), encoding="utf-8")
print(f"{len(out)} variables -> {OUT}")
print("missing zh:", [r["name"] for r in out if not r["desc_zh"]])
