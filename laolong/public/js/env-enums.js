// Laolong GTALauncher — Copyright (C) 2026 long-bili
// SPDX-License-Identifier: GPL-3.0-or-later

// Explicit value sets for the LARP_* variables whose range is finite and
// enumerable. `v` is exactly what larp accepts (what gets written), `t` is the
// label shown in the dropdown. `def` only labels the "default" item; the real
// default stays visible in each row's meta line (taken from larp's docs).
// `free: true` adds a "自定义…" entry for variables that also accept values
// outside the list (a hex colour, a size, a multiplier).
export const ENV_ENUMS = {
  // ------------------------------------------------------------------ input
  LARP_CONTROLS: { def: '自动', values: [
    { v: 'auto', t: '自动（跟随设备）' }, { v: 'mnk', t: '键鼠' }, { v: 'pad', t: '手柄' },
  ] },
  LARP_PROMPTS: { def: '自动', values: [
    { v: 'auto', t: '自动（跟随最后使用的设备）' }, { v: 'keys', t: '键帽' },
    { v: 'playstation', t: 'PlayStation 符号' }, { v: 'xbox', t: 'Xbox 图标' },
  ] },
  LARP_MOUSE_INVERT_Y: { def: '关', values: [
    { v: '0', t: '关（0）' }, { v: '1', t: '开（1）' },
  ] },
  LARP_WHEEL_SCROLL_INVERT: { def: '关', values: [
    { v: '0', t: '关（0）' }, { v: '1', t: '开（1）' },
  ] },
  LARP_VEHICLE_AUTO_CENTER: { def: '开', values: [
    { v: '1', t: '开（1，默认）' }, { v: 'auto', t: '自动（auto，1.5 秒后回正）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_KEYBOARD_DRIVING: { def: '开', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_MOUSE_CAMERA: { def: '直接', values: [
    { v: 'direct', t: '直接 1:1（direct）' }, { v: 'stick', t: '摇杆模拟（stick）' },
  ] },
  LARP_WALK_KEY: { def: '未设置', free: true, values: [
    { v: 'G', t: 'G' }, { v: 'SHIFT', t: 'SHIFT' }, { v: 'CTRL', t: 'CTRL' }, { v: 'ALT', t: 'ALT' },
    { v: 'E', t: 'E' }, { v: 'Q', t: 'Q' }, { v: 'V', t: 'V' }, { v: 'C', t: 'C' },
  ] },
  LARP_LMB_MELEE: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_FLIGHT_MOUSE: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_MAP_MOUSE: { def: '开', values: [
    { v: '1', t: '开（1，默认）' }, { v: 'wheel', t: '仅滚轮缩放（wheel）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_WHEEL_RADIAL_PANELS: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_DS_TRIGGERS: { def: '自动', values: [
    { v: '1', t: '开（1，PS5 原生扳机）' }, { v: '0', t: '关（0）' },
    { v: '2', t: '模式 2' }, { v: '3', t: '模式 3' },
  ] },
  LARP_DS_TRIGGER_STRENGTH: { def: '强', values: [
    { v: 'strong', t: '强（strong）' }, { v: 'medium', t: '中（medium）' },
    { v: 'weak', t: '弱（weak）' }, { v: 'off', t: '关（off）' },
  ] },
  LARP_DS_TRIGGER_RUMBLE: { def: '动态振动', values: [
    { v: 'wall', t: '刚性墙（wall）' },
  ] },
  LARP_DS_LIGHTBAR: { def: '跟随游戏', free: true, values: [
    { v: 'off', t: '关闭灯条（off）' }, { v: 'blue', t: '蓝（blue）' }, { v: 'red', t: '红（red）' },
    { v: 'amber', t: '琥珀（amber）' }, { v: 'magenta', t: '品红（magenta）' }, { v: 'white', t: '白（white）' },
  ] },
  LARP_DS_TOUCHPAD: { def: '自动', values: [
    { v: 'auto', t: '自动（auto，默认）' }, { v: 'map', t: '仅地图（map）' },
    { v: 'split', t: '分区（split）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_DS_HAPTICS: { def: '自动', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_HAPTICS_LOG: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_PAD_EFFECTS_LOG: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },

  // ------------------------------------------------------------------ display
  LARP_RESOLUTION: { def: '游戏自身', free: true, values: [
    { v: '3840x2160', t: '3840×2160（4K）' }, { v: '5120x1440', t: '5120×1440（超宽 32:9）' },
    { v: '3440x1440', t: '3440×1440（超宽 21:9）' }, { v: '3840x1200', t: '3840×1200' },
    { v: '2560x1440', t: '2560×1440（1440p）' }, { v: '1920x1080', t: '1920×1080（1080p）' },
    { v: '1664x936', t: '1664×936（936p）' }, { v: '1280x720', t: '1280×720（720p）' },
  ] },
  LARP_DISPLAY_MODE: { def: '窗口', values: [
    { v: 'windowed', t: '窗口（windowed，默认）' }, { v: 'borderless', t: '无边框全屏（borderless）' },
  ] },
  LARP_FRAME_RATE: { def: '游戏自身', free: true, values: [
    { v: '30', t: '30 帧' }, { v: '40', t: '40 帧' }, { v: '60', t: '60 帧' },
  ] },
  LARP_NO_TEARING: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_DARK_TITLE: { def: '自动', values: [
    { v: 'auto', t: '自动（跟随系统）' }, { v: '1', t: '深色（1）' }, { v: '0', t: '浅色（0）' },
  ] },
  LARP_SKIP_INTRO: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_SKIP_BINK: { def: '关', values: [
    { v: '0', t: '关（0）' }, { v: '1', t: '跳过一次性影片（1）' }, { v: 'all', t: '全部跳过，含循环影片（all）' },
  ] },
  LARP_EXPOSURE: { def: '0.0', free: true, values: [
    { v: '-2.0', t: '-2.00 EV' }, { v: '-1.5', t: '-1.50 EV' }, { v: '-1.0', t: '-1.00 EV' },
    { v: '-0.75', t: '-0.75 EV' }, { v: '-0.5', t: '-0.50 EV' }, { v: '-0.25', t: '-0.25 EV' },
    { v: '0.0', t: '0.00 EV' }, { v: '0.25', t: '+0.25 EV' }, { v: '0.5', t: '+0.50 EV' },
    { v: '0.75', t: '+0.75 EV' }, { v: '1.0', t: '+1.00 EV' }, { v: '1.5', t: '+1.50 EV' },
    { v: '2.0', t: '+2.00 EV' },
  ] },
  LARP_HDR: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_PERF_OVERLAY: { def: '关', values: [
    { v: 'mini', t: '迷你面板（mini）' }, { v: 'medium', t: '标准面板（medium）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_STRETCH: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '拉伸（1）' }] },
  LARP_FIRST_PERSON: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_WEATHER_FIX: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_HUD_PLACEMENT: { def: '居中', values: [
    { v: 'centered', t: '居中（centered）' }, { v: 'screen edges', t: '屏幕边缘（screen edges）' },
  ] },
  LARP_HUD_SCALE: { def: '100%', values: [
    { v: '50%', t: '50%' }, { v: '75%', t: '75%' }, { v: '100%', t: '100%' },
    { v: '125%', t: '125%' }, { v: '150%', t: '150%' },
  ] },

  // ------------------------------------------------------------- upscaling
  LARP_UPSCALER: { def: '自动', values: [
    { v: 'off', t: '关闭（off）' }, { v: 'dlss', t: 'DLSS' }, { v: 'fsr', t: 'FSR' }, { v: 'dittosr', t: 'DittoSR' },
  ] },
  LARP_UPSCALER_SCALE: { def: 'performance（0.5）', free: true, values: [
    { v: 'native', t: '原生（native，1.0）' }, { v: 'ultra quality', t: '超高质量（ultra quality）' },
    { v: 'quality', t: '质量（quality）' }, { v: 'balanced', t: '平衡（balanced）' },
    { v: 'performance', t: '性能（performance，0.5）' },
    { v: 'ultra performance', t: '超级性能（ultra performance）' },
  ] },
  LARP_SHARPENING: { def: '关', free: true, values: [
    { v: 'off', t: '关（off）' }, { v: '0.2', t: '0.2（轻微）' }, { v: '0.4', t: '0.4' },
    { v: '0.6', t: '0.6' }, { v: '0.8', t: '0.8' }, { v: '1.0', t: '1.0（最强）' },
  ] },
  LARP_FRAME_GENERATION: { def: '关', free: true, values: [
    { v: 'off', t: '关（off）' }, { v: '2x', t: '2x' }, { v: '3x', t: '3x' }, { v: '4x', t: '4x' },
    { v: '5x', t: '5x' }, { v: '6x', t: '6x' },
  ] },
  LARP_FRAME_GENERATOR: { def: '自动', values: [
    { v: 'dlss', t: 'DLSS' }, { v: 'fsr', t: 'FSR' }, { v: 'mvfg', t: 'MVFG' }, { v: 'ditto', t: 'DittoSR' },
  ] },
  LARP_REFLEX: { def: '开', values: [
    { v: 'off', t: '关（off）' }, { v: 'on', t: '开（on）' }, { v: 'boost', t: '增强（boost）' },
  ] },
  LARP_TEXTURE_DETAIL: { def: '完整', values: [
    { v: 'full', t: '完整（full）' }, { v: '1 level down', t: '降 1 级' }, { v: '2 levels down', t: '降 2 级' },
  ] },
  LARP_FG_HUDLESS: { def: '开', values: [{ v: '1', t: '开（1，排除界面）' }, { v: '0', t: '关（0）' }] },
  LARP_FG_PACE_MADE: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_FG_MIDFRAME: { def: '自动', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_FG_BACKEND: { def: 'NGX', values: [{ v: 'ngx', t: 'NGX（自制路径）' }, { v: 'streamline', t: 'Streamline' }] },
  LARP_STREAMLINE_VERIFY: { def: '开', values: [{ v: '1', t: '校验（1）' }, { v: '0', t: '跳过校验（0）' }] },
  LARP_SL_BUFFERS: { def: '4', values: [2, 3, 4, 5, 6, 7, 8].map((n) => ({ v: String(n), t: `${n} 个后台缓冲` })) },
  LARP_SLFG_NO_CAMERA: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_DLSS_PRESET: { def: 'M', free: true, values: 'ABCDEFGHIJKLMNO'.split('').map((c) => ({ v: c, t: `预设 ${c}` })) },
  LARP_REFLEX_SLEEP: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_CVV: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_MFG_UNLOCKER: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_DLSS_LOG: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },

  // ------------------------------------------------------------------ audio
  LARP_DSP_REVERB: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_XMA_PRIORITY: { def: '1', values: [-2, -1, 0, 1, 2].map((n) => ({ v: String(n), t: `${n}（优先级偏移）` })) },
  LARP_AUDIO_LOCK: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },

  // -------------------------------------------------------------- performance
  LARP_ALIAS_SHARE: { def: '自动', values: [
    { v: '1', t: '开（1）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_PACK_COPIES: { def: '自动', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_PRELOAD_THREADS: { def: '自动', values: [
    { v: 'low', t: '低（low）' }, { v: 'medium', t: '中（medium）' }, { v: 'high', t: '高（high）' },
    { v: 'max', t: '最大（max）' },
    ...Array.from({ length: 32 }, (_, i) => ({ v: String(i + 1), t: `${i + 1} 个线程` })),
  ] },
  LARP_PIPELINE_HOLD_PRIORITY: { def: '低', values: [
    { v: 'below', t: '低于正常（below）' }, { v: 'normal', t: '正常（normal）' },
  ] },
  LARP_PRELOAD: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1，仅编译后退出）' }] },
  LARP_QUAD_PREWARM: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_QUAD_VARIANT_WAIT: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_KEEP_WORLD_LOAD: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_KEEP_DRAWN_PIPELINES: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_KEEP_GRAPHICS_PIPELINES: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_PIPELINE_BLOBS: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_WARM_MANIFEST: { def: '开', values: [
    { v: '1', t: '开（1）' }, { v: 'verify', t: '校验（verify）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_WINE_NO_SPARSE: { def: '自动', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_DSTORAGE_WORKERS: { def: '自动', values: Array.from({ length: 64 }, (_, i) => ({ v: String(i + 1), t: `${i + 1} 个线程` })) },
  LARP_DXC_JOBS: { def: '自动', values: Array.from({ length: 16 }, (_, i) => ({ v: String(i + 1), t: `${i + 1} 个进程` })) },

  // ---------------------------------------------------------------- language
  LARP_LANGUAGE: { def: '自动（系统）', values: [
    { v: 'auto', t: '自动（系统语言）' }, { v: 'en', t: 'English' }, { v: 'de', t: 'Deutsch' },
    { v: 'fr', t: 'Français' }, { v: 'es', t: 'Español' }, { v: 'it', t: 'Italiano' },
    { v: 'pl', t: 'Polski' }, { v: 'pt-BR', t: 'Português (Brasil)' }, { v: 'ru', t: 'Русский' },
    { v: 'tr', t: 'Türkçe' }, { v: 'zh-CN', t: '简体中文' }, { v: 'zh-TW', t: '繁體中文' },
  ] },

  // ------------------------------------------------------------- mods / misc
  LARP_NO_MODS: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1，禁用模组）' }] },
  LARP_PATCH_INSERTQ: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_ALLOW_NO_RT: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_TITLE_MEMORY: { def: '整进程', values: [
    { v: 'process', t: '整个进程（process，默认）' }, { v: 'title', t: '仅游戏（title）' },
  ] },
  LARP_AGILITY: { def: '开', values: [{ v: '0', t: '关（0，用系统 D3D12）' }, { v: '1', t: '开（1）' }] },
  LARP_TRAINER: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_AMD_GLASS_PREPASS: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_TITLE_WATCHDOG: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_NO_ADVISOR: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1，不提示）' }] },

  // ---------------------------------------------------------------- diagnose
  LARP_D3D12_DEBUG: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_D3D12_DRED: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_NAME_OBJECTS: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_RT_WHOLE: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_CARD_TIMES: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_PIX: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_PIX_MARKERS: { def: '自动', values: [
    { v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }, { v: 'log', t: '只记录（log）' }, { v: 'all', t: '全部（all）' },
  ] },
  LARP_BYTE_VIEWS: { def: '开', values: [{ v: '0', t: '关（0，按元素视图）' }, { v: '1', t: '开（1）' }] },
  LARP_LOOP_REPORT: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_MESH_EDGE_FLAGS: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_STACKS_AT_KILL: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_GPU_TIMING: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_MEMORY_ORPHANS: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_CAPTURE_WORLD: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_DUMP_TARGETS: { def: '关', values: [{ v: '0', t: '关（0）' }, { v: '1', t: '开（1）' }] },
  LARP_SESSION_WATCH: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_PATCH_WAITS: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },

  // ------------------------------------------------------- host / internals
  LARP_NVIDIA_SHADOW_REPLACE: { def: '自动', values: [
    { v: 'auto', t: '自动（auto）' }, { v: '1', t: 'O3（1 / o3）' }, { v: 'od', t: 'OD（od）' }, { v: '0', t: '关（0）' },
  ] },
  LARP_HOST_NVIDIA: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_FAST_HEAP_TABLES: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_OPT_COPY_BATCH: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_DESCRIPTOR_STRIPES: { def: '0', values: [
    { v: '0', t: '0（64 把锁）' }, { v: '1', t: '1' }, { v: '2', t: '2' },
  ] },
  LARP_OPT_VIEW_MIRROR: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_OPT_LIST_REUSE: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_OPT_RELEASE_HELD: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_OPT_FENCE_WAIT: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_RESIDENCY_PRIORITY: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_RESIDENCY_ALIAS_POOL: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_TEXTURE_AT_CACHE: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_COPY_MEMO: { def: '关', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_HEAP_COALESCE: { def: '开', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
  LARP_FSR_AUTO_EXPOSURE: { def: '跟随游戏', values: [{ v: '1', t: '开（1）' }, { v: '0', t: '关（0）' }] },
};

// Key names controls.ini accepts (the example file's vocabulary). A value may
// still be a comma list or a name outside this list: the "自定义…" entry keeps
// hand-written combinations working.
export const KEY_VALUES = [
  'none', 'SPACE', 'ENTER', 'BACKSPACE', 'TAB', 'ESC', 'CAPSLOCK', 'SHIFT', 'CTRL', 'ALT',
  'UP', 'DOWN', 'LEFT', 'RIGHT',
  'Mouse1', 'Mouse2', 'Mouse3', 'Mouse4', 'Mouse5',
  'F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7', 'F8', 'F9', 'F10', 'F11', 'F12',
  'NUM0', 'NUM1', 'NUM2', 'NUM3', 'NUM4', 'NUM5', 'NUM6', 'NUM7', 'NUM8', 'NUM9',
  'NUMADD', 'NUMSUBTRACT',
  ...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'.split(''),
  ...'0123456789'.split(''),
];
