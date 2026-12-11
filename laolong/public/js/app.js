// Laolong GTALauncher — Copyright (C) 2026 long-bili
// SPDX-License-Identifier: GPL-3.0-or-later

// Laolong GTALauncher — Material 3 front end.
// Every control maps 1:1 onto a key larp itself reads (settings.ini,
// options.ini, controls.ini, user.env or the run command line).

import { ENV_ENUMS, KEY_VALUES } from './env-enums.js';

const TOKEN = new URLSearchParams(location.search).get('t') || '';
const $ = (sel, root = document) => root.querySelector(sel);
const $$ = (sel, root = document) => [...root.querySelectorAll(sel)];
const esc = (v) => String(v ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
const fmtTime = (t) => new Date(t).toLocaleTimeString('zh-CN', { hour12: false });
const fmtDate = (t) => (t ? new Date(t).toLocaleString('zh-CN', { hour12: false }) : '—');

// ---------------------------------------------------------------- transport
// Inside the executable the page talks to the C++ core over WebView2's
// message bridge; opened in a plain browser it falls back to the local
// HTTP server (development only).
const nativeBridge = window.chrome && window.chrome.webview ? window.chrome.webview : null;
const pendingCalls = new Map();
let callSeq = 1;

function call(cmd, args = {}) {
  return new Promise((resolve, reject) => {
    if (!nativeBridge) return reject(new Error('原生消息桥不可用'));
    const id = callSeq++;
    pendingCalls.set(id, { resolve, reject });
    nativeBridge.postMessage({ id, cmd, args });
  });
}

if (nativeBridge) {
  nativeBridge.addEventListener('message', (event) => {
    const m = event.data;
    if (!m || typeof m !== 'object') return;
    if (typeof m.id === 'number' && pendingCalls.has(m.id)) {
      const pending = pendingCalls.get(m.id);
      pendingCalls.delete(m.id);
      if (m.ok) pending.resolve(m.data);
      else {
        const err = new Error(m.error || '操作失败');
        err.fromCore = true;
        pending.reject(err);
      }
      return;
    }
    handleCoreEvent(m);
  });
}

async function apiGet(path) {
  if (nativeBridge) {
    const [route, query] = path.split('?');
    const params = new URLSearchParams(query || '');
    switch (route) {
      case '/api/state': return call('state');
      case '/api/launch': return call('launch.state');
      case '/api/hardware': return (await call('state')).hardware;
      case '/api/raw': return call('raw.get', { file: params.get('file') });
      case '/api/logs': return call('logs.list');
      case '/api/log': return call('log.read', { path: params.get('path'), tail: Number(params.get('tail') || 800) });
      case '/api/schema': return {
        settings: await fetch('schema/settings.json').then((r) => r.json()),
        env: await fetch('schema/env.json').then((r) => r.json()),
      };
      default: throw new Error(`未知请求 ${path}`);
    }
  }
  const res = await fetch(`/api${path}`, { headers: { 'x-lt-token': TOKEN } });
  const body = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(body.error || `请求失败 (${res.status})`);
  return body;
}

async function apiPost(path, body = {}) {
  if (nativeBridge) {
    switch (path) {
      case '/api/config': return call('config.set', body);
      case '/api/setting': return call('setting.set', body);
      case '/api/setting/bulk': return call('setting.bulk', body);
      case '/api/raw': return call('raw.save', body);
      case '/api/launch': return body.dryRun ? call('launch.preview', body) : call('launch.start', body);
      case '/api/stop': return call('launch.stop');
      case '/api/tool': return call('tool', body);
      case '/api/shutdown': return call('app.quit');
      case '/api/mem/clean': return call('mem.clean', body);
      case '/api/mods/mandy/install': return call('mods.mandy.install', body);
      case '/api/mods/mandy/remove': return call('mods.mandy.remove', body);
      default: throw new Error(`未知请求 ${path}`);
    }
  }
  const res = await fetch(`/api${path}`, {
    method: 'POST',
    headers: { 'x-lt-token': TOKEN, 'content-type': 'application/json' },
    body: JSON.stringify(body),
  });
  const data = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(data.error || `请求失败 (${res.status})`);
  return data;
}

// ------------------------------------------------------------------ app state
const S = {
  state: null,
  schema: { settings: [], env: [] },
  route: 'dashboard',
  launches: { running: false, lines: [] },
  search: { logs: '', graphics: '' },
  booted: false,
  drawerCollapsed: false,
  memResult: null,
  // Group headers in the drawer: true = expanded. Session-only, all open at start.
  navGroups: {},
};

const NAV = [
  { group: '主页', items: [
    { id: 'dashboard', icon: 'space_dashboard', label: '概览', title: '概览' },
    { id: 'launch', icon: 'rocket_launch', label: '启动', title: '启动游戏' },
  ] },
  { group: '设置', items: [
    { id: 'display', icon: 'monitor', label: '画面与显示', title: '画面与显示' },
    { id: 'graphics', icon: 'high_quality', label: '图形质量', title: '图形质量（游戏原始字段）' },
    { id: 'upscale', icon: 'auto_awesome', label: '超分与帧生成', title: '超分与帧生成' },
    { id: 'input', icon: 'sports_esports', label: '输入与控制', title: '输入与手柄' },
    { id: 'perf', icon: 'memory', label: '性能与显存', title: '性能、显存与管线缓存' },
    { id: 'audio', icon: 'graphic_eq', label: '音频', title: '音频' },
    { id: 'mods', icon: 'extension', label: '模组', title: '模组与兼容层实验项' },
    { id: 'envall', icon: 'data_object', label: '全部环境变量', title: '全部环境变量' },
  ] },
  { group: '维护', items: [
    { id: 'files', icon: 'description', label: '配置文件', title: '配置文件（原始编辑）' },
    { id: 'tools', icon: 'build', label: '工具', title: '工具与诊断' },
    { id: 'logs', icon: 'article', label: '日志', title: '运行日志' },
    { id: 'about', icon: 'info', label: '关于', title: '关于' },
  ] },
];

const PAGE_META = Object.fromEntries(NAV.flatMap((g) => g.items).map((i) => [i.id, i]));

// ------------------------------------------------------------------ settings groups
const PICTURE_GROUPS = [
  { name: '输出与显示', icon: 'monitor', desc: '窗口、分辨率、帧率与同步。分辨率与 HDR 需要重启游戏生效。', keys: ['resolution', 'frame_rate', 'sync_interval', 'scaling_mode', 'taa'] },
  { name: '超分与帧生成', icon: 'auto_awesome', desc: '替代游戏自带超分；帧生成需要先开超分。', keys: ['upscaler', 'upscaler_mode', 'upscaler_sharpening', 'frame_generation', 'frame_generator', 'reflex'] },
  { name: '亮度与色彩', icon: 'palette', desc: '曝光、HDR10 与亮度上限。', keys: ['exposure', 'gamma', 'hdr', 'hdr_paper_white', 'hdr_peak_nits'] },
  { name: '视角与镜头', icon: 'videocam', desc: '第一人称视角与四个视角的视野宽度（仅 1.0.2.1）。', keys: ['first_person', 'fov_third_on_foot', 'fov_third_vehicle', 'fov_first_on_foot', 'fov_first_vehicle'] },
  { name: '画面细节', icon: 'blur_on', desc: '纹理细节、动态模糊与屏幕特效。', keys: ['texture_detail', 'motion_blur', 'motion_blur_limit', 'motion_blur_scale', 'vignette', 'film_grain', 'lens_flares'] },
  { name: 'HUD 与其他', icon: 'layers', desc: 'HUD 布局、天气修复、显存与界面语言。', keys: ['hud_placement', 'hud_scale', 'weather_fix', 'nvapi_cvv', 'language'] },
];

const UNTESTED_GROUPS = [
  { name: '阴影', icon: 'brightness_3', keys: ['directional_shadow_quality', 'local_shadow_quality', 'shadow_soft_shadows', 'shadow_alpha_shadow_quality', 'shadow_alpha_tinted_shadows', 'shadow_grass_shadows', 'shadow_long_shadows', 'shadow_particle_shadows', 'directional_screen_space_shadow_quality', 'world_height_shadow_quality', 'rt_directional_shadows', 'rt_local_shadows', 'rt_lod_light_shadows', 'rt_dynamic_shadows'] },
  { name: '光照、反射与体积效果', icon: 'light_mode', keys: ['global_illumination_quality', 'lighting_quality', 'reflection_quality', 'mirror_quality', 'subsurface_scatter_quality', 'alpha_transmission', 'bvh_quality', 'volumetrics_quality', 'volumetrics_lighting_quality', 'volumetrics_raymarch_resolution_unclamped', 'timecycle_quality', 'ssro_sample_count', 'vrs_enabled'] },
  { name: '纹理与可见距离', icon: 'texture', keys: ['texture_quality', 'texture_streaming_quality', 'texture_level_bias', 'texture_upgrades_a_frame', 'decoration_texture_shift', 'object_detail_distance', 'small_cull_threshold', 'people_texture_limit', 'people_props_texture_limit', 'vehicle_texture_limit', 'weapon_texture_limit', 'texture_distance_all', 'texture_distance_high_mat', 'texture_distance_medium_mat', 'texture_distance_low_mat', 'texture_distance_buildings', 'texture_distance_objects', 'texture_distance_hd_models', 'texture_distance_lone_hd', 'texture_distance_distant', 'texture_distance_far_1', 'texture_distance_far_2', 'texture_distance_far_3', 'texture_distance_far_4'] },
  { name: '水、地形与植被', icon: 'water', keys: ['water_quality', 'water_lighting_quality', 'water_simulation_quality', 'water_surface_wave_sim_quality', 'water_tessellation_quality', 'water_reflection_res_x', 'water_reflection_res_y', 'water_reflection_ssr', 'tessellation', 'tree_quality', 'tree_tessellation_enabled', 'grass_lod', 'fur_display_quality', 'hair_gpu_memory_budget', 'hair_simulation_quality', 'deepsurface_quality', 'pom_quality'] },
  { name: '载具、粒子与其他', icon: 'minor_crash', keys: ['vehicle_lod_bias', 'vehicle_hd_count', 'damage_models_enabled', 'decal_quality', 'particle_quality', 'imposter_quality', 'lens_flares_screen_res_div_exponent', 'sharpen_intensity', 'async_compute_enabled', 'transfer_queues_enabled', 'map_msaa', 'graphics_quality_preset', 'desired_fps'] },
];

const ENV_SETS = {
  display: ['LARP_RESOLUTION', 'LARP_DISPLAY_MODE', 'LARP_FRAME_RATE', 'LARP_NO_TEARING', 'LARP_DARK_TITLE', 'LARP_STRETCH', 'LARP_SKIP_INTRO', 'LARP_SKIP_BINK', 'LARP_EXPOSURE', 'LARP_HDR', 'LARP_HDR_MAX_NITS', 'LARP_HDR_PAPER_WHITE', 'LARP_PERF_OVERLAY', 'LARP_FIRST_PERSON', 'LARP_HUD_PLACEMENT', 'LARP_HUD_SCALE', 'LARP_TEXTURE_DETAIL'],
  upscale: ['LARP_UPSCALER', 'LARP_UPSCALER_SCALE', 'LARP_SHARPENING', 'LARP_FRAME_GENERATION', 'LARP_FRAME_GENERATOR', 'LARP_REFLEX', 'LARP_REFLEX_SLEEP', 'LARP_FG_BACKEND', 'LARP_FG_HUDLESS', 'LARP_FG_PACE_MADE', 'LARP_FG_MIDFRAME', 'LARP_MFG_UNLOCKER', 'LARP_MFG_UNLOCKER_DLL', 'LARP_DLSS_PATH', 'LARP_DLSS_PRESET', 'LARP_DLSS_LOG', 'LARP_FSR_PATH', 'LARP_FSR_FG_VERSION', 'LARP_FSR_AUTO_EXPOSURE', 'LARP_FSR_PRE_EXPOSURE', 'LARP_DITTOSR_PATH', 'LARP_STREAMLINE_DIR', 'LARP_STREAMLINE_VERIFY', 'LARP_STREAMLINE_LOG', 'LARP_SL_BUFFERS', 'LARP_SLFG_NO_CAMERA', 'LARP_CVV'],
  input: ['LARP_CONTROLS', 'LARP_PROMPTS', 'LARP_CONTROLS_INI', 'LARP_MOUSE_SENS', 'LARP_MOUSE_INVERT_Y', 'LARP_WHEEL_SCROLL_INVERT', 'LARP_VEHICLE_AUTO_CENTER', 'LARP_KEYBOARD_DRIVING', 'LARP_MOUSE_CAMERA', 'LARP_ADS_SENS', 'LARP_LMB_MELEE', 'LARP_WALK_KEY', 'LARP_WALK_SCALE', 'LARP_STICK_DRAG_RANGE', 'LARP_FLIGHT_MOUSE', 'LARP_MAP_MOUSE', 'LARP_WHEEL_RADIAL_PANELS', 'LARP_DS_TRIGGERS', 'LARP_DS_TRIGGER_STRENGTH', 'LARP_DS_TRIGGER_RUMBLE', 'LARP_DS_LIGHTBAR', 'LARP_DS_TOUCHPAD', 'LARP_DS_HAPTICS', 'LARP_HAPTICS_GAIN_DB', 'LARP_DUALSENSE', 'LARP_SDL_PATH'],
  perf: ['LARP_PRELOAD_THREADS', 'LARP_PRELOAD_CPU', 'LARP_PIPELINE_HOLD_PRIORITY', 'LARP_PRELOAD', 'LARP_PRELOAD_FLUSH_S', 'LARP_KEEP_DRAWN_PIPELINES', 'LARP_KEEP_GRAPHICS_PIPELINES', 'LARP_KEEP_WORLD_LOAD', 'LARP_QUAD_PREWARM', 'LARP_QUAD_VARIANT_WAIT', 'LARP_PIPELINE_CACHE_DIR', 'LARP_PIPELINE_BLOBS', 'LARP_PIPELINE_BLOBS_MEMORY_MB', 'LARP_WARM_MANIFEST', 'LARP_PIPELINE_WAIT_MS', 'LARP_DSTORAGE_WORKERS', 'LARP_DSTORAGE_STAGING_MB', 'LARP_TEXTURE_DETAIL', 'LARP_ALIAS_SHARE', 'LARP_PACK_COPIES', 'LARP_KEPT_MIPS_MB', 'LARP_RESIDENCY_PRIORITY', 'LARP_RESIDENCY_ALIAS_POOL', 'LARP_HOST_RAM_FLOOR_MB', 'LARP_AUDIO_LOCK', 'LARP_WORKER_STACK_MB'],
  audio: ['LARP_DSP_REVERB', 'LARP_XMA_PRIORITY', 'LARP_AUDIO_LOCK', 'LARP_DS_HAPTICS', 'LARP_HAPTICS_GAIN_DB', 'LARP_HAPTICS_LOG', 'LARP_PAD_EFFECTS_LOG'],
  mods: ['LARP_NO_MODS', 'LARP_HOST_NAME', 'LARP_TRAINER', 'LARP_MFG_UNLOCKER', 'LARP_MFG_UNLOCKER_DLL', 'LARP_AMD_GLASS_PREPASS', 'LARP_LEAVE_OUT', 'LARP_SHADER_REPLACE', 'LARP_ALLOW_NO_RT', 'LARP_TITLE_MEMORY'],
};

// ------------------------------------------------------------------ services
async function saveSetting(file, section, key, value) {
  try {
    S.state = await apiPost('/api/setting', { file, section, key, value });
    return true;
  } catch (err) {
    snack(`保存失败：${err.message}`, null, 'error');
    await refresh(false);
    return false;
  }
}

async function saveBulk(file, section, entries, launch) {
  S.state = await apiPost('/api/setting/bulk', { file, section, entries, launch });
}

async function refresh(rerender = true) {
  S.state = await apiGet('/api/state');
  if (rerender) render();
  else renderDrawerFoot();
}

async function boot() {
  const status = $('#splashStatus');
  const bar = $('#splashBar');
  const steps = $$('#splashSteps i');
  const stage = (pct, text, stepIndex) => {
    bar.style.width = `${pct}%`;
    status.textContent = text;
    steps.forEach((el, i) => el.classList.toggle('done', i < stepIndex));
  };

  stage(8, '载入设置架构…', 1);
  const schemaP = apiGet('/api/schema').catch(() => ({ settings: [], env: [] }));
  await sleep(240);
  stage(26, '定位 Larp 运行时…', 2);
  const stateP = apiGet('/api/state').catch((e) => ({ error: e.message }));
  const [schema, state] = await Promise.all([schemaP, stateP]);
  S.schema = schema;
  S.state = state;
  const hashRoute = location.hash.replace(/^#/, '');
  if (PAGE_META[hashRoute]) S.route = hashRoute;
  stage(52, state.error ? 'Larp 目录未配置，进入引导…' : '检查游戏文件与存档…', 3);
  await sleep(260);
  stage(74, '读取推荐配置…', 4);
  await sleep(220);
  stage(92, '准备界面…', 5);

  // Launch history for the console panel.
  try { S.launches = await apiGet('/api/launch'); } catch {}
  connectEvents();

  stage(100, '就绪', 5);
  await sleep(420);
  $('#splash').classList.add('hide');
  $('#app').classList.remove('hidden');
  document.documentElement.dataset.theme = S.state?.config?.ui?.theme || 'dark';
  render();
  applyDrawerState();
  setTimeout(() => { $('#splash').style.display = 'none'; }, 900);
  S.booted = true;
  if (S.launches.running) showLaunchOverlay(true);
}

// ------------------------------------------------------------------ events stream
let evtSource = null;

function handleCoreEvent(m) {
  if (!m || !m.event) return;
  if (m.event === 'lines') {
    for (const line of m.lines || []) {
      S.launches.lines.push(line);
      if (S.launches.lines.length > 1200) S.launches.lines.shift();
      appendConsoleLine(line);
      appendOverlayLine(line);
    }
    return;
  }
  if (m.event === 'status') {
    S.launches.running = true;
    renderDrawerFoot();
    const state = $('#consoleState');
    if (state) { state.textContent = '运行中'; state.classList.add('ok'); }
    return;
  }
  if (m.event === 'exit') {
    S.launches.running = false;
    hideLaunchOverlay();
    if (m.info && m.info.level === 'ok') snack('游戏已正常退出', null, 'success');
    else showExitDialog(m.info);
    refresh();
  }
}

function connectEvents() {
  if (nativeBridge) return; // pushes arrive through the bridge
  if (evtSource) evtSource.close();
  evtSource = new EventSource(`/api/events?t=${TOKEN}`);
  evtSource.addEventListener('line', (ev) => handleCoreEvent({ event: 'lines', lines: [JSON.parse(ev.data)] }));
  evtSource.addEventListener('status', () => handleCoreEvent({ event: 'status' }));
  evtSource.addEventListener('exit', (ev) => handleCoreEvent({ event: 'exit', info: JSON.parse(ev.data) }));
}

function appendConsoleLine(line) {
  const body = $('#consoleBody');
  if (!body) return;
  const empty = $('.console-empty', body);
  if (empty) empty.remove();
  const div = document.createElement('div');
  div.className = `line ${line.stream}`;
  div.innerHTML = `<span class="ln-time">${fmtTime(line.t)}</span><span>${esc(line.text)}</span>`;
  body.appendChild(div);
  body.scrollTop = body.scrollHeight;
}

function appendOverlayLine(line) {
  const box = $('#loLines');
  if (!box) return;
  const div = document.createElement('div');
  div.textContent = line.text;
  box.appendChild(div);
  while (box.children.length > 4) box.firstChild.remove();
}

// ------------------------------------------------------------------ render shell
function navGroupOpen(group) { return S.navGroups[group] !== false; }

function renderDrawer() {
  const nav = $('#nav');
  nav.innerHTML = NAV.map((g) => {
    const open = navGroupOpen(g.group);
    const active = g.items.some((i) => i.id === S.route);
    return `
    <div class="nav-group ${open ? '' : 'collapsed'} ${active ? 'has-active' : ''}" data-group="${esc(g.group)}">
      <button class="nav-group-head ripple" data-group-toggle="${esc(g.group)}" aria-expanded="${open}"
              aria-controls="nav-group-${esc(g.group)}" data-tip="${open ? '收起' : '展开'}「${esc(g.group)}」">
        <span class="nav-group-title">${esc(g.group)}</span>
        <span class="nav-group-count">${g.items.length}</span>
        <span class="icon nav-group-chevron">expand_more</span>
      </button>
      <div class="nav-group-items" id="nav-group-${esc(g.group)}"><div class="nav-group-inner">
        ${g.items.map((i) => `
          <button class="nav-item ripple ${S.route === i.id ? 'active' : ''}" data-route="${i.id}">
            <span class="icon">${i.icon}</span><span class="label">${i.label}</span>
            ${i.id === 'dashboard' && S.state?.game?.ok ? '<span class="tail">就绪</span>' : ''}
          </button>`).join('')}
      </div></div>
    </div>`;
  }).join('');
}

/** Expand the group that owns `route`, so a hidden destination never looks missing. */
function revealRouteGroup(route) {
  const group = NAV.find((g) => g.items.some((i) => i.id === route));
  if (group && !navGroupOpen(group.group)) S.navGroups[group.group] = true;
}

function renderDrawerFoot() {
  const foot = $('#drawerFoot');
  if (!foot) return;
  const pkg = S.state?.package;
  const game = S.state?.game;
  const running = S.launches.running;
  foot.innerHTML = `
    <div class="row"><span class="dot ${pkg?.ok ? 'ok' : 'err'}"></span><span>larp 运行时${pkg?.ok ? '已就绪' : '未配置'}</span></div>
    <div class="row"><span class="dot ${game?.ok ? 'ok' : 'err'}"></span><span>游戏文件${game?.ok ? '完整' : '不完整'}</span></div>
    <div class="row"><span class="dot ${running ? 'ok' : ''}"></span><span>${running ? '游戏运行中' : '游戏未运行'}</span></div>
  `;
}

function render() {
  if (!S.state) return;
  const view0 = $('#content');
  const sameRoute = S.renderedRoute === S.route;
  const keepScroll = sameRoute ? view0.scrollTop : 0;
  S.renderedRoute = S.route;
  const meta = PAGE_META[S.route] || PAGE_META.dashboard;
  $('#barTitle').textContent = meta.title;
  const pkg = S.state.package;
  $('#barSub').textContent = pkg?.root ? pkg.root : '未选择 Larp 目录';
  renderDrawer();
  renderDrawerFoot();
  $('#btnTheme').querySelector('.icon').textContent = document.documentElement.dataset.theme === 'dark' ? 'light_mode' : 'dark_mode';
  const view = $('#content');
  const page = {
    dashboard: pageDashboard,
    launch: pageLaunch,
    display: pageDisplay,
    graphics: pageGraphics,
    upscale: pageUpscale,
    input: pageInput,
    perf: pagePerf,
    audio: pageAudio,
    mods: pageMods,
    envall: pageEnvAll,
    files: pageFiles,
    tools: pageTools,
    logs: pageLogs,
    about: pageAbout,
  }[S.route] || pageDashboard;
  view.innerHTML = `<div class="page">${page()}</div>`;
  bindPage();
  syncPlayFab();
  view.scrollTop = keepScroll;
}

function navigate(route) {
  if (!PAGE_META[route]) return;
  const from = playButtonRect();
  const changed = route !== S.route;
  S.route = route;
  revealRouteGroup(route);
  history.replaceState(null, '', `#${route}`);
  render();
  if (changed) flyPlayButton(from, playButtonRect());
  if (window.innerWidth <= 760) $('#drawer').classList.remove('open');
}

// ---------------------------------------------------- floating play button
function playButtonEl() {
  return S.route === 'dashboard'
    ? $('.hero-fab[data-act="play"]')
    : $('#playFab');
}

function playButtonRect() {
  const el = playButtonEl();
  // `offsetParent` is null for position:fixed elements, so measure instead.
  if (!el || el.classList.contains('hidden')) return null;
  const r = el.getBoundingClientRect();
  return r.width && r.height ? { left: r.left, top: r.top, width: r.width, height: r.height } : null;
}

function syncPlayFab() {
  const fab = $('#playFab');
  if (!fab) return;
  const floating = S.route !== 'dashboard';
  fab.classList.toggle('hidden', !floating);
  fab.disabled = !S.state?.game?.ok;
  $('#app').classList.toggle('has-float-fab', floating);
}

let playFlight = null;

function cancelPlayFlight() {
  if (!playFlight) return;
  const { ghost, dest, anim } = playFlight;
  try { anim.cancel(); } catch {}
  ghost.remove();
  if (dest) dest.style.visibility = '';
  playFlight = null;
}

/** Move a copy of the button from `from` to `to` along a quadratic Bézier. */
function flyPlayButton(from, to) {
  cancelPlayFlight();
  if (!from || !to) return;
  if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) return;
  const dx = to.left - from.left;
  const dy = to.top - from.top;
  const distance = Math.hypot(dx, dy);
  if (distance < 4) return;

  const dest = playButtonEl();
  if (!dest) return;
  const ghost = dest.cloneNode(true);
  ghost.removeAttribute('id');
  ghost.setAttribute('aria-hidden', 'true');
  ghost.classList.add('play-ghost');
  ghost.style.left = `${from.left}px`;
  ghost.style.top = `${from.top}px`;
  ghost.style.width = `${from.width}px`;
  ghost.style.height = `${from.height}px`;
  dest.style.visibility = 'hidden';
  document.body.appendChild(ghost);

  // Bow the path towards the middle of the window, so the flight reads as an arc.
  let px = -dy / distance;
  let py = dx / distance;
  const midX = (from.left + to.left) / 2;
  const midY = (from.top + to.top) / 2;
  const bow = Math.min(150, distance * 0.2);
  const away = Math.hypot(midX + px * bow - innerWidth / 2, midY + py * bow - innerHeight / 2);
  const towards = Math.hypot(midX - px * bow - innerWidth / 2, midY - py * bow - innerHeight / 2);
  if (away > towards) { px = -px; py = -py; }
  const cx = midX + px * bow;
  const cy = midY + py * bow;

  const frames = [];
  const steps = 28;
  for (let i = 0; i <= steps; i++) {
    let t = i / steps;
    t = t * t * (3 - 2 * t); // ease-in-out along the path
    const x = (1 - t) ** 2 * from.left + 2 * (1 - t) * t * cx + t ** 2 * to.left;
    const y = (1 - t) ** 2 * from.top + 2 * (1 - t) * t * cy + t ** 2 * to.top;
    frames.push({ transform: `translate(${x - from.left}px, ${y - from.top}px)` });
  }
  const anim = ghost.animate(frames, { duration: 470, easing: 'linear', fill: 'forwards' });
  playFlight = { ghost, dest, anim };
  anim.onfinish = () => {
    ghost.remove();
    dest.style.visibility = '';
    playFlight = null;
  };
}

// ------------------------------------------------------------------ small UI pieces
function badge(text, tone = '', icon = '') {
  return `<span class="badge ${tone}">${icon ? `<span class="icon">${icon}</span>` : ''}${esc(text)}</span>`;
}
function whenBadge(s) {
  if (s.when === 'start') return badge('下次启动', 'warn', 'restart_alt');
  if (s.when === 'reset') return badge('立即生效 · 重建', '', 'bolt');
  return '';
}

function snack(text, action, tone = '') {
  const bar = $('#snackbar');
  $('#snackText').textContent = text;
  const btn = $('#snackAction');
  if (action) {
    btn.classList.remove('hidden');
    btn.textContent = action.label;
    btn.onclick = () => { bar.classList.remove('show'); action.onClick(); };
  } else btn.classList.add('hidden');
  bar.style.background = tone === 'error' ? 'var(--error-container)' : tone === 'success' ? 'var(--success-container)' : '';
  bar.style.color = tone === 'error' ? 'var(--on-error-container)' : tone === 'success' ? 'var(--on-success-container)' : '';
  bar.classList.add('show');
  clearTimeout(snack.timer);
  snack.timer = setTimeout(() => bar.classList.remove('show'), 4200);
}

function openDialog(html, { onMount } = {}) {
  const scrim = $('#scrim');
  const dlg = $('#dialog');
  dlg.innerHTML = html;
  scrim.classList.remove('hidden');
  // No requestAnimationFrame: it is throttled when the window is occluded,
  // which would leave the dialog invisible at opacity 0.
  void scrim.offsetWidth;
  scrim.classList.add('open');
  scrim.onclick = (e) => { if (e.target === scrim) closeDialog(); };
  onMount?.(dlg);
  return dlg;
}
function closeDialog() {
  const scrim = $('#scrim');
  scrim.classList.remove('open');
  setTimeout(() => scrim.classList.add('hidden'), 220);
}

function openMenu(anchor, items, { align = 'left', selected = null } = {}) {
  closeMenu();
  const menu = document.createElement('div');
  menu.className = 'menu';
  menu.id = 'activeMenu';
  menu.innerHTML = items.map((it, i) => it.label
    ? `<div class="menu-label">${esc(it.label)}</div>`
    : `<button class="menu-item ripple" data-i="${i}" aria-selected="${selected === it.value}">${it.icon ? `<span class="icon">${it.icon}</span>` : ''}<span>${esc(it.text)}</span></button>`).join('');
  document.body.appendChild(menu);
  const r = anchor.getBoundingClientRect();
  const width = menu.offsetWidth;
  let left = align === 'right' ? r.right - width : r.left;
  left = Math.max(8, Math.min(left, window.innerWidth - width - 8));
  let top = r.bottom + 6;
  if (top + menu.offsetHeight > window.innerHeight - 8) top = Math.max(8, r.top - menu.offsetHeight - 6);
  menu.style.left = `${left}px`;
  menu.style.top = `${top}px`;
  menu.addEventListener('click', (e) => {
    const b = e.target.closest('.menu-item');
    if (!b) return;
    const it = items[Number(b.dataset.i)];
    closeMenu();
    it.onPick?.();
  });
}
function closeMenu() { $('#activeMenu')?.remove(); }

document.addEventListener('pointerdown', (e) => {
  const target = e.target.closest('.ripple, .btn, .icon-btn, .fab, .nav-item, .seg, .chip, .menu-item, .select-btn, .preset');
  if (!target) return;
  if (target.dataset.noRipple === '1') return;
  const rect = target.getBoundingClientRect();
  const size = Math.max(rect.width, rect.height);
  const ink = document.createElement('span');
  ink.className = 'ripple-ink';
  ink.style.width = ink.style.height = `${size}px`;
  target.appendChild(ink);
  // The ink is absolutely positioned: measure against the box it actually
  // resolves to, not against the viewport (that put it in the page corner).
  const box = (ink.offsetParent || target).getBoundingClientRect();
  ink.style.left = `${e.clientX - box.left - size / 2}px`;
  ink.style.top = `${e.clientY - box.top - size / 2}px`;
  setTimeout(() => ink.remove(), 560);
}, true);

document.addEventListener('pointerdown', (e) => {
  if (!e.target.closest('#activeMenu') && !e.target.closest('.select-btn')) closeMenu();
}, true);

// ------------------------------------------------------------------ control builders
const isOnOff = (choices) => choices.length === 2 && choices[0].text === 'off' && choices[1].text === 'on';

function matchChoice(setting, raw) {
  const v = String(raw ?? '').trim();
  if (!v || v.toLowerCase() === 'default') return null;
  let c = setting.choices.find((x) => x.text.toLowerCase() === v.toLowerCase());
  if (!c && Number.isFinite(Number(v))) c = setting.choices.find((x) => Math.abs(x.value - Number(v)) < 1e-6);
  return c || { text: v, zh: v, value: Number(v) || 0, custom: true };
}

function controlKind(setting) {
  const c = setting.choices;
  if (!c.length) return 'text';
  if (isOnOff(c)) return 'switch';
  const numeric = c.every((x) => Number.isFinite(x.value));
  const steps = new Set();
  for (let i = 1; i < c.length; i++) steps.add(+(c[i].value - c[i - 1].value).toFixed(4));
  if (numeric && c.length > 5 && steps.size === 1) return 'slider';
  if (c.length <= 4 && c.every((x) => x.text.length <= 12)) return 'segmented';
  return 'select';
}

function settingRow(setting, section, value, { type = 'settings' } = {}) {
  const choice = matchChoice(setting, value);
  const current = choice ? choice.text : 'default';
  const kind = controlKind(setting);
  const changed = current !== 'default';
  const envSet = setting.env && S.state?.config?.launch?.env?.[setting.env] !== undefined;
  const defaultLabel = current === 'default'
    ? `<span class="muted">默认·${esc(setting.layer_default || '游戏原值')}</span>`
    : '';

  let control = '';
  if (kind === 'switch') {
    const on = current === 'on';
    control = `<label class="switch">
      <input type="checkbox" data-kind="switch" ${on ? 'checked' : ''} ${envSet ? 'disabled' : ''}>
      <span class="track"></span><span class="thumb"></span></label>`;
  } else if (kind === 'segmented') {
    control = `<div class="segmented small" role="radiogroup">
      ${setting.choices.map((c) => `<button class="seg ripple ${current === c.text ? 'on' : ''}" role="radio" aria-checked="${current === c.text}" data-value="${esc(c.text)}">${current === c.text ? '<span class="icon">check</span>' : ''}${esc(c.zh || c.text)}</button>`).join('')}
    </div>`;
  } else if (kind === 'slider') {
    const idx = Math.max(0, setting.choices.findIndex((c) => c.text === current));
    const shown = current === 'default' ? '默认' : (choice?.zh || choice?.text || '-');
    control = `<div class="slider-wrap">
      <input class="slider" type="range" data-kind="slider" min="0" max="${setting.choices.length - 1}" step="1" value="${idx}" style="--fill:${(idx / (setting.choices.length - 1)) * 100}%">
      <span class="slider-value">${esc(shown)}</span>
    </div>`;
  } else if (kind === 'select') {
    control = `<button class="select-btn ripple" data-kind="select">
      <span>${current === 'default' ? '默认' : esc(choice?.zh || choice?.text)}</span><span class="icon">expand_more</span></button>`;
  } else {
    control = `<div class="field setting-control-text"><div class="field-box"><input data-kind="text" value="${esc(current === 'default' ? '' : current)}" placeholder="默认"></div></div>`;
  }

  return `<div class="setting-row ${changed ? 'changed' : ''}" data-key="${esc(setting.key)}" data-section="${esc(section)}" data-type="${type}">
    <div class="sr-main">
      <div class="sr-title"><span class="name">${esc(setting.label_zh)}</span>${whenBadge(setting)}${envSet ? badge('被环境变量接管', 'warn', 'lock') : ''}</div>
      <div class="sr-about">${esc(setting.about_zh || '')}</div>
      <div class="sr-meta"><span class="mono">${esc(setting.key)}</span>${setting.env ? `<span class="mono">· ${esc(setting.env)}</span>` : ''}<span>·</span>${defaultLabel}</div>
    </div>
    <div class="sr-control">
      ${control}
      <button class="icon-btn sm reset-btn ripple" data-act="reset" data-tip="恢复默认"><span class="icon">restart_alt</span></button>
    </div>
  </div>`;
}

function groupCard({ name, icon, desc, rowsHtml, badgeHtml = '' }) {
  return `<div class="setting-group">
    <div class="sg-head"><span class="icon">${icon}</span><h3>${esc(name)}</h3>${badgeHtml}</div>
    ${desc ? `<div class="section-desc" style="margin:10px 16px 0">${esc(desc)}</div>` : ''}
    ${rowsHtml}
  </div>`;
}

function settingsSection(keys, section, entries, extra = {}) {
  return keys.map((k) => {
    const s = S.schema.settings.find((x) => x.key === k);
    if (!s) return '';
    return settingRow(s, section, entries?.[k] ?? 'default');
  }).join('');
}

// ------------------------------------------------------------------ setting binding
function bindBaseFields() {
  // Generic setting rows.
  $$('.setting-row').forEach((row) => {
    const key = row.dataset.key;
    const section = row.dataset.section;
    const setting = S.schema.settings.find((s) => s.key === key);
    const file = row.dataset.type === 'layer' ? 'settings' : row.dataset.type === 'env' ? 'env' : 'settings';
    if (!setting) return;

    const commit = async (value) => {
      const ok = await saveSetting('settings', section === 'none' ? null : section, key, value);
      if (ok) {
        snack(`已保存 ${setting.label_zh}`, null, 'success');
        render();
      }
    };

    const input = $('input[data-kind="switch"]', row);
    if (input) {
      input.addEventListener('change', () => commit(input.checked ? 'on' : 'off'));
    }
    $$('.seg[data-value]', row).forEach((b) => {
      b.addEventListener('click', () => commit(b.dataset.value));
    });
    const slider = $('input[data-kind="slider"]', row);
    if (slider) {
      const valEl = $('.slider-value', row);
      const ch = setting.choices;
      const paint = () => {
        slider.style.setProperty('--fill', `${(slider.value / (ch.length - 1)) * 100}%`);
        valEl.textContent = ch[slider.value]?.zh || ch[slider.value]?.text || '';
      };
      slider.addEventListener('input', paint);
      slider.addEventListener('change', () => commit(ch[slider.value].text));
    }
    const selectBtn = $('.select-btn', row);
    if (selectBtn) {
      selectBtn.addEventListener('click', () => {
        openMenu(selectBtn, setting.choices.map((c) => ({ text: `${c.zh && c.zh !== c.text ? `${c.zh} · ` : ''}${c.text}`, value: c.text, onPick: () => commit(c.text) })), { selected: matchChoice(setting, row.dataset.current || '')?.text });
      });
    }
    const textInput = $('input[data-kind="text"]', row);
    if (textInput) {
      textInput.addEventListener('change', () => commit(textInput.value.trim() || 'default'));
    }
    const reset = $('[data-act="reset"]', row);
    reset?.addEventListener('click', () => commit('default'));
    // Expand/collapse the description.
    $('.sr-main', row).addEventListener('click', (e) => {
      if (e.target.closest('.select-btn, .seg, input, label')) return;
      row.classList.toggle('expanded');
    });
  });

  // Env rows.
  $$('.env-row').forEach((row) => {
    const name = row.dataset.name;
    const commit = async (value) => {
      try {
        S.state = await apiPost('/api/setting', { file: 'env', key: name, value });
        snack(value ? `已写入 ${name}` : `已移除 ${name} 的覆盖`, null, 'success');
        render();
      } catch (err) { snack(`保存失败：${err.message}`, null, 'error'); }
    };
    const sw = $('input[data-env="switch"]', row);
    if (sw) sw.addEventListener('change', () => commit(sw.checked ? (sw.dataset.on || '1') : (sw.dataset.off || '0')));
    $$('.seg[data-value]', row).forEach((b) => b.addEventListener('click', () => commit(b.dataset.value)));
    const sel = $('[data-env="enum"]', row);
    if (sel) {
      sel.addEventListener('click', () => {
        const spec = ENV_ENUMS[name];
        if (!spec) return;
        const items = [{ label: '取值' }, { text: `默认（${spec.def || '未设置'}）`, value: '', onPick: () => commit('') }];
        for (const o of spec.values) items.push({ text: o.t || String(o.v), value: String(o.v), onPick: () => commit(String(o.v)) });
        if (spec.free) {
          items.push({ label: '' });
          items.push({ text: '自定义…', value: '__custom', onPick: () => askCustomValue(name, S.state.config.launch.env?.[name] ?? S.state.files.userEnv?.[name] ?? '', (v) => commit(v)) });
        }
        openMenu(sel, items, { selected: S.state.config.launch.env?.[name] ?? S.state.files.userEnv?.[name] ?? '' });
      });
    }
    const txt = $('[data-env="text"]', row);
    if (txt) txt.addEventListener('change', () => commit(txt.value.trim()));
    $('[data-env="clear"]', row)?.addEventListener('click', () => commit(''));
    const browse = $('[data-env="browse"]', row);
    if (browse) browse.addEventListener('click', () => pickFolder({ title: `选择 ${name}`, initial: txt?.value || S.state.config.larpRoot, onPick: (p) => commit(p) }));
  });

  // Launch option controls.
  $$('[data-launch]').forEach((el) => {
    const key = el.dataset.launch;
    if (el.dataset.kind === 'switch') {
      el.addEventListener('change', async () => {
        await apiPost('/api/config', { launch: { [key]: el.checked } });
        S.state = await apiGet('/api/state');
        updateCommandPreview();
      });
    } else if (el.dataset.kind === 'segmented') {
      $$('.seg', el).forEach((b) => b.addEventListener('click', async () => {
        await apiPost('/api/config', { launch: { [key]: b.dataset.value } });
        S.state = await apiGet('/api/state');
        updateCommandPreview();
        render();
      }));
    } else if (el.dataset.kind === 'select') {
      el.addEventListener('click', () => {
        const opts = (el.dataset.options || '').split(',').filter(Boolean);
        openMenu(el, opts.map((o) => ({ text: o, value: o, onPick: async () => {
          await apiPost('/api/config', { launch: { [key]: o } });
          S.state = await apiGet('/api/state');
          updateCommandPreview();
          render();
        } })));
      });
    } else if (el.dataset.kind === 'text') {
      el.addEventListener('change', async () => {
        await apiPost('/api/config', { launch: { [key]: el.value.trim() } });
        S.state = await apiGet('/api/state');
        updateCommandPreview();
      });
    }
  });

  const mandySwitch = $('#mandySwitch');
  if (mandySwitch) mandySwitch.addEventListener('change', () => setMandy(mandySwitch.checked, mandySwitch));
  $$('[data-act]').forEach((btn) => {
    if (btn.id === 'playFab') return; // bound once at start-up
    if (btn.id === 'memCleanBtn') { btn.addEventListener('click', () => cleanMemoryNow(btn)); return; }
    const act = btn.dataset.act;
    if (act === 'play') btn.addEventListener('click', startGame);
    if (act === 'stop') btn.addEventListener('click', stopGame);
    if (act === 'pick-larp') btn.addEventListener('click', pickLarpRoot);
    if (act === 'pick-game') btn.addEventListener('click', pickGameDir);
    if (act === 'tool') btn.addEventListener('click', () => runTool(btn.dataset.tool, btn));
    if (act === 'preset') btn.addEventListener('click', () => applyPreset(btn.dataset.preset));
    if (act === 'reveal') btn.addEventListener('click', () => apiPost('/api/tool', { name: 'reveal', path: btn.dataset.path }).catch(() => {}));
    if (act === 'save-raw') btn.addEventListener('click', () => saveRaw(btn.dataset.file));
    if (act === 'load-log') btn.addEventListener('click', () => loadLog(btn.dataset.path, btn));
    if (act === 'copy') btn.addEventListener('click', () => { navigator.clipboard.writeText(btn.dataset.text || ''); snack('已复制到剪贴板'); });
    if (act === 'theme') btn.addEventListener('click', toggleTheme);
    if (act === 'dialog-close') btn.addEventListener('click', closeDialog);
  });

  $$('[data-raw-tab]').forEach((tab) => tab.addEventListener('click', () => {
    $$('[data-raw-tab]').forEach((t) => t.setAttribute('aria-selected', String(t === tab)));
    S.rawFile = tab.dataset.rawTab;
    loadRaw(tab.dataset.rawTab);
  }));

  const search = $('#logSearch');
  if (search) search.addEventListener('input', () => { S.search.logs = search.value; highlightLog(); });
  const gsearch = $('#graphicsSearch');
  if (gsearch) {
    gsearch.addEventListener('input', () => {
      S.search.graphics = gsearch.value.trim().toLowerCase();
      $$('.setting-group').forEach((g) => {
        let visible = 0;
        $$('.setting-row', g).forEach((r) => {
          const hit = !S.search.graphics || r.textContent.toLowerCase().includes(S.search.graphics);
          r.style.display = hit ? '' : 'none';
          if (hit) visible++;
        });
        g.style.display = visible ? '' : 'none';
      });
    });
  }
}

// ------------------------------------------------------------------ pages
function pageDashboard() {
  const { package: pkg, game, hardware: hw, saves, mods, config } = S.state;
  const hasRoot = Boolean(pkg?.root);
  const presets = presetCards();
  if (!hasRoot) {
    return `
      ${pageHead('概览', '欢迎使用 Laolong GTALauncher —— 为 LARP（LarpCity）兼容层打造的 GTA6 启动器。', '')}
      <div class="card xl elevated" style="padding:28px">
        <div class="row" style="gap:16px;align-items:flex-start">
          <span class="icon lg" style="color:var(--primary)">folder_off</span>
          <div style="flex:1;min-width:220px">
            <h2 class="typescale-headline-small" style="margin:0 0 6px">先指定 Larp 运行时目录</h2>
            <p class="muted small" style="margin:0 0 12px">
              启动器会读写该目录下的 settings.ini、options.ini、controls.ini、user.env、game-dir.txt 与 mods\\，
              并调用 bin\\larp.exe 启动游戏。请选择解压后的 <b>FULL 版 Larp 文件夹</b>（里面有 bin\\larp.exe）。
            </p>
            <div class="row">
              <button class="btn filled" data-act="pick-larp"><span class="icon">folder_open</span>选择 Larp 目录</button>
              <a class="btn text" href="https://github.com/larpcity/larp/releases/latest" target="_blank" rel="noreferrer"><span class="icon">download</span>下载 LarpCity 发行包</a>
            </div>
          </div>
        </div>
      </div>
      <div class="section">
        ${groupCard({ name: '推荐的目录结构', icon: 'account_tree', desc: '', rowsHtml: `<div style="padding:0 16px 16px"><pre class="mono muted" style="margin:0;line-height:1.7">Larp\\
├── configure.cmd / series-s.cmd / series-x.cmd
├── options.ini
├── controls.ini          （可选）
├── game-dir.txt          （由启动器写入）
├── mods\\                 （可选）
└── bin\\
    ├── larp.exe          ← 必需
    ├── dlss\\ / fsr\\      ← 超分
    ├── D3D12\\            ← Agility SDK
    └── shader-replace\\   ← 必需</pre></div>` })}
      </div>`;
  }

  const gpu = hw?.gpu || '未知显卡';
  const ram = hw?.ram ? `${(hw.ram / 1024 ** 3).toFixed(0)} GB` : '—';
  const cpu = (hw?.cpu || '未知处理器').replace(/\s+/g, ' ').replace(/\(R\)|\(TM\)/g, '').trim();
  return `
    ${pageHead('概览', '依你机器上的 Larp 运行时与游戏文件生成的一站式检查与启动入口。', `
      <button class="btn tonal" data-act="reveal" data-path="${esc(pkg.root)}"><span class="icon">folder_open</span>打开目录</button>
      <button class="btn outlined" data-act="pick-game"><span class="icon">videogame_asset</span>游戏目录</button>`)}

    <div class="hero">
      <div>
        <div class="hero-kicker"><span class="icon sm">local_fire_department</span>READY TO RIDE</div>
        <h1>LAOLONG <span class="thin">GTALauncher</span></h1>
        <div class="hero-sub">${esc(pkg.build || 'LarpCity 运行时')}${pkg.exeSize ? ` · ${esc(pkg.exeSize)}` : ''}</div>
        <div class="hero-meta">
          ${game?.ok ? badge('游戏文件完整', 'ok', 'verified') : badge('游戏文件不完整', 'err', 'error')}
          ${saves?.has ? badge(`存档 ${saves.saves?.files || 0} 个文件`, 'primary', 'save') : badge('暂无存档', '', 'save')}
          ${mods?.list?.length ? badge(`${mods.list.length} 个模组`, 'tertiary', 'extension') : badge('未安装模组', '', 'extension')}
          ${badge(config.launch.console === 'series-s' ? 'Series S 配置' : 'Series X 配置', '', 'tune')}
        </div>
      </div>
      <div class="hero-cta">
        <button class="fab hero-fab ripple" data-act="play" ${game?.ok ? '' : 'disabled'}>
          <span class="icon">play_arrow</span>启动游戏
        </button>
        <div class="hint">${game?.ok ? '使用下方“启动”页的配置；首次启动需要等待着色器编译到 100%。' : '先指定包含 game_scarlett_master.exe 的游戏目录。'}</div>
      </div>
    </div>

    <div class="section">
      <div class="grid cols-4">
        ${stat('显卡', gpu, hw?.gpuRam ? `${(hw.gpuRam / 1024 ** 3).toFixed(0)} GB 显存 · 驱动 ${hw.driver || '—'}` : (hw?.driver ? `驱动 ${hw.driver}` : '—'), 'hardware')}
        ${stat('处理器', cpu, hw?.threads ? `${hw.cores || '?'} 核 / ${hw.threads} 线程` : '—', 'memory')}
        ${stat('内存', ram, hw?.os ? `${hw.os} · 内部版本 ${hw.build || '—'}` : '—', 'sd_card')}
        ${stat('存档位置', saves?.has ? '已检测到' : '尚无存档', saves?.mtime ? `最后修改 ${fmtDate(saves.mtime)}` : '首次启动后生成', 'save')}
      </div>
    </div>

    <div class="section">
      <div class="section-head"><h2>一键配置方案</h2>${badge('按显存选择', '', 'bolt')}</div>
      <div class="section-desc">写入 settings.ini 与启动参数；随时可以在各设置页里逐项微调。</div>
      <div class="preset-grid">${presets}</div>
    </div>

    <div class="section">
      <div class="section-head"><h2>运行时检查</h2>
        <span class="spacer"></span>
        <button class="btn small text" data-act="tool" data-tool="config"><span class="icon">terminal</span>larp config</button>
      </div>
      <div class="setting-group" style="padding:6px">
        <div class="checklist">
          ${(pkg.checks || []).map((c) => `
            <div class="check-row">
              <span class="icon ${c.ok ? 'ok' : c.optional ? 'opt' : 'no'}">${c.ok ? 'check_circle' : c.optional ? 'remove_circle' : 'cancel'}</span>
              <span class="ck-label">${esc(c.label)}${c.optional ? ' <span class="badge">可选</span>' : ''}</span>
              <span class="ck-detail">${c.ok ? '' : esc(c.hint || '')}</span>
            </div>`).join('')}
        </div>
      </div>
    </div>

    ${game?.checks?.length ? `<div class="section">
      <div class="section-head"><h2>游戏文件</h2><span class="spacer"></span><span class="mono muted small">${esc(game.dir || '')}</span></div>
      <div class="setting-group" style="padding:6px">
        <div class="checklist">
          ${game.checks.map((c) => `<div class="check-row">
            <span class="icon ${c.ok ? 'ok' : 'no'}">${c.ok ? 'check_circle' : 'cancel'}</span>
            <span class="ck-label">${esc(c.label)}</span>
            <span class="ck-detail">${esc(c.detail)}</span></div>`).join('')}
        </div>
      </div>
    </div>` : ''}
  `;
}

function stat(label, value, sub, icon) {
  return `<div class="stat">
    <div class="stat-top"><span class="icon sm">${icon}</span>${esc(label)}</div>
    <div class="stat-value sm">${esc(value)}</div>
    <div class="stat-sub">${esc(sub)}</div>
  </div>`;
}

function pageHead(title, desc, actions = '', eyebrow = '') {
  return `<div class="page-head">
    <div class="ph-text">
      ${eyebrow ? `<div class="eyebrow">${esc(eyebrow)}</div>` : ''}
      <h1>${esc(title)}</h1>
      <div class="desc">${desc}</div>
    </div>
    <div class="ph-actions">${actions}</div>
  </div>`;
}

function pageLaunch() {
  const { config, game, package: pkg } = S.state;
  const l = config.launch;
  const envEntries = Object.entries(l.env || {});
  return `
    ${pageHead('启动游戏', '使用与 series-s.cmd / series-x.cmd 相同的环境变量调用 bin\\larp.exe，并实时回传输出。', `
      <button class="btn text" data-act="tool" data-tool="config"><span class="icon">terminal</span>查看路径</button>
      <button class="btn tonal" data-act="play" ${game?.ok ? '' : 'disabled'}><span class="icon">play_arrow</span>启动</button>
      <button class="btn danger-text" data-act="stop" ${S.launches.running ? '' : 'disabled'}><span class="icon">stop_circle</span>停止</button>`)}

    <div class="launch-grid">
      <div class="stack">
        ${groupCard({
          name: '启动配置', icon: 'tune', desc: '控制台档位决定内存预算与默认画质；预算留空则交给 larp 自动决定。',
          rowsHtml: `
          <div class="setting-row">
            <div class="sr-main"><div class="sr-title"><span class="name">主机档位</span></div>
              <div class="sr-about">Series X 为 16 GB+ 显存的完整档位；Series S 以 1080p / 更小预算运行。</div>
              <div class="sr-meta mono">--console series-x|series-s</div></div>
            <div class="sr-control"><div class="segmented" data-launch="console" data-kind="segmented">
              <button class="seg ${l.console === 'series-x' ? 'on' : ''}" aria-checked="${l.console === 'series-x'}" data-value="series-x">${l.console === 'series-x' ? '<span class="icon">check</span>' : ''}Series X</button>
              <button class="seg ${l.console === 'series-s' ? 'on' : ''}" aria-checked="${l.console === 'series-s'}" data-value="series-s">${l.console === 'series-s' ? '<span class="icon">check</span>' : ''}Series S</button>
            </div></div>
          </div>
          ${launchTextRow('流式纹理预算', 'stream_budget（MB）。留空按 larp 自动值：8 GB 卡约 2500，千万不要设得比自动值低。', 'streamBudget', l.streamBudget, 'default 或 MB 数字')}
          ${launchTextRow('显存预算上限', 'card_budget（MB）。留空使用系统报告的显存预算。', 'cardBudget', l.cardBudget, 'default 或 MB 数字')}
          ${launchSwitchRow('跳过开场影片', '传入 -skipToIIS，和发行包里的 series-x.cmd 一致。关掉可以看开场动画。', 'skipIntro', l.skipIntro)}
          ${launchTextRow('游戏命令行参数', '追加在 -- 之后的参数，按空格分隔。', 'titleArgs', l.titleArgs, '例如 -skipToIIS')}
          ${launchSwitchRow('读取 Larp\\user.env', '把 user.env 里的 LARP_* 一起传入；下面的启动器覆盖优先于它。', 'useUserEnv', l.useUserEnv)}
        ` })}
        ${groupCard({
          name: '启动前内存清理', icon: 'memory',
          desc: '启动前自动修剪各程序的工作集并清空待机缓存——不会关闭任何程序、不会丢数据，给游戏腾出可用空间。',
          rowsHtml: `
          ${launchSwitchRow('启动前自动清理', '每次点「启动」都先清理一次内存，结果写进下方控制台。', 'preClean', l.preClean)}
          <div class="setting-row">
            <div class="sr-main">
              <div class="sr-title"><span class="name">立即清理一次</span></div>
              <div class="sr-about">现在手动执行同样的清理，看看能释放多少内存。</div>
            </div>
            <div class="sr-control"><button class="btn tonal" data-act="mem-clean" id="memCleanBtn"><span class="icon">cleaning_services</span>清理</button></div>
          </div>
          <div class="mem-result small muted" id="memResult">${renderMemResult(S.memResult)}</div>
        ` })}

        <div class="setting-group">
          <div class="sg-head"><span class="icon">code</span><h3>即将执行的命令</h3><button class="btn small text" data-act="copy" data-text="" id="copyCmd"><span class="icon">content_copy</span>复制</button></div>
          <div style="padding:14px 16px" class="stack tight">
            <div class="command-box" id="cmdPreview">读取中…</div>
            <div class="row small muted"><span class="icon xs">info</span>工作目录：${esc(pkg.root || '—')}</div>
            <div class="env-chip-list" id="envPreview">${envEntries.slice(0, 10).map(([k, v]) => badge(`${k}=${v}`, 'primary')).join('')}${envEntries.length > 10 ? badge(`+${envEntries.length - 10}`, '') : ''}</div>
          </div>
        </div>

        <div class="console">
          <div class="console-head"><span class="icon xs">terminal</span>游戏输出<span class="spacer"></span>
            <span class="badge ${S.launches.running ? 'ok' : ''}" id="consoleState">${S.launches.running ? '运行中' : '未运行'}</span>
            <button class="icon-btn sm" data-act="clear-console" data-tip="清空"><span class="icon">delete_sweep</span></button>
          </div>
          <div class="console-body" id="consoleBody">${S.launches.lines.length ? '' : '<div class="console-empty">启动游戏后，larp.exe 的 stdout / stderr 会实时出现在这里。</div>'}</div>
        </div>
      </div>

      <div class="stack">
        <div class="card lg outlined exit-card" id="exitCard">
          <h3>还没有运行记录</h3>
          <p class="small muted" style="margin:0">启动后这里会显示退出码的诊断结果与修复建议。</p>
        </div>
        <div class="setting-group">
          <div class="sg-head"><span class="icon">tips_and_updates</span><h3>启动前检查</h3></div>
          <div style="padding:12px 16px" class="stack tight">
            ${checkLine(game?.ok, game?.ok ? '游戏目录已就绪' : '游戏目录缺少文件')}
            ${checkLine(pkg?.checks?.find((c) => c.id === 'shader')?.ok, '替换着色器目录存在')}
            ${checkLine(pkg?.checks?.find((c) => c.id === 'dlss')?.ok || pkg?.checks?.find((c) => c.id === 'fsr')?.ok, '至少有一个超分运行库')}
            ${checkLine(true, '首次启动需要等待管线编译到 100%')}
            ${checkLine(true, '笔记本请在 Windows 图形设置里把 larp.exe 设为高性能')}
          </div>
        </div>
        <div class="setting-group">
          <div class="sg-head"><span class="icon">gamepad</span><h3>输入方案</h3></div>
          <div style="padding:12px 16px" class="stack tight">
            <button class="btn tonal full" data-act="preset" data-preset="kbm"><span class="icon">mouse</span>键鼠方案（直接鼠标 + 键盘驾驶）</button>
            <button class="btn outlined full" data-act="preset" data-preset="pad"><span class="icon">sports_esports</span>手柄方案（Xbox 图标）</button>
            <button class="btn outlined full" data-act="preset" data-preset="ps"><span class="icon">stadia_controller</span>DualSense 方案（PS 图标 + 自适应扳机）</button>
          </div>
        </div>
      </div>
    </div>
  `;
}

function checkLine(ok, text) {
  return `<div class="row small"><span class="icon xs ${ok ? '' : ''}" style="color:${ok ? 'var(--success)' : 'var(--warning)'}">${ok ? 'check_circle' : 'error'}</span>${esc(text)}</div>`;
}

function launchTextRow(label, about, key, value, placeholder) {
  return `<div class="setting-row">
    <div class="sr-main"><div class="sr-title"><span class="name">${esc(label)}</span></div>
      <div class="sr-about">${esc(about)}</div><div class="sr-meta mono">${esc(key)}</div></div>
    <div class="sr-control"><div class="field setting-control-text"><div class="field-box"><input data-launch="${key}" data-kind="text" value="${esc(value || '')}" placeholder="${esc(placeholder)}"></div></div></div>
  </div>`;
}
function renderMemResult(r) {
  if (!r) return '还没清理过。清理不会关闭任何程序；被修剪的程序下次用到时会稍慢一点，属正常现象。';
  let html = `<div>修剪 <b>${r.trimmed}</b> / ${r.tried} 个进程的工作集，释放约 <b>${r.freedMB} MB</b>${r.purgeOk ? '，待机缓存已清空' : ''}。</div>`;
  html += `<div>可用内存：<b>${r.availBeforeMB} → ${r.availAfterMB} MB</b>（共 ${r.totalMB} MB）</div>`;
  if (r.lowMemory) html += `<div style="color:var(--error);margin-top:6px">${esc(r.lowMemoryWarning)}</div>`;
  return html;
}

async function cleanMemoryNow(btn) {
  if (btn) btn.disabled = true;
  try {
    const r = await apiPost('/api/mem/clean');
    S.memResult = r;
    const box = $('#memResult');
    if (box) box.innerHTML = renderMemResult(r);
    snack(r.lowMemory
      ? `清理完成，但可用内存仅 ${r.availAfterMB} MB，偏低`
      : `清理完成：释放约 ${r.freedMB} MB，可用内存 ${r.availAfterMB} MB`, null, r.lowMemory ? 'warn' : 'success');
  } catch (err) {
    snack(`清理失败：${err.message}`, null, 'error');
  } finally {
    if (btn) btn.disabled = false;
  }
}

function launchSwitchRow(label, about, key, value) {
  return `<div class="setting-row">
    <div class="sr-main"><div class="sr-title"><span class="name">${esc(label)}</span></div><div class="sr-about">${esc(about)}</div><div class="sr-meta mono">${esc(key)}</div></div>
    <div class="sr-control"><label class="switch"><input type="checkbox" data-launch="${key}" data-kind="switch" ${value ? 'checked' : ''}><span class="track"></span><span class="thumb"></span></label></div>
  </div>`;
}

function pageDisplay() {
  const pic = S.state.files.settings;
  return `
    ${pageHead('画面与显示', '这些键写在 data\\7952987A\\settings.ini 的 [picture] 段，等价于游戏内 F10 菜单的“画面”页。', `
      <button class="btn text" data-act="nav" data-route="files"><span class="icon">description</span>原始文件</button>`)}
    ${PICTURE_GROUPS.map((g) => groupCard({
      name: g.name, icon: g.icon, desc: g.desc,
      badgeHtml: badge(`${g.keys.length} 项`, ''),
      rowsHtml: settingsSection(g.keys, 'picture', pic),
    })).join('<div style="height:12px"></div>')}
    <div class="section">
      ${groupCard({
        name: '显示相关环境变量', icon: 'data_object', desc: '作为启动环境变量传给 larp.exe（不改写 user.env）；环境变量优先于 settings.ini。',
        rowsHtml: ENV_SETS.display.map((n) => envRow(n)).join(''),
      })}
    </div>
  `;
}

function pageGraphics() {
  const un = S.state.files.untested;
  const leftovers = S.schema.settings.filter((s) => s.page === 'untested' && !UNTESTED_GROUPS.some((g) => g.keys.includes(s.key)));
  return `
    ${pageHead('图形质量', '游戏自身读取、但在本机效果未经核实的高级画质字段（[untested] 段）。改动会立即写入 settings.ini。', `
      <div class="field" style="width:260px"><div class="field-box"><input id="graphicsSearch" placeholder="搜索设置…" value="${esc(S.search.graphics)}"></div></div>`)}
    <div class="card lg filled" style="margin-bottom:12px">
      <div class="row small"><span class="icon sm" style="color:var(--warning)">science</span>
      <span class="muted">这些字段被游戏读取，但 larp 作者未能在本机确认效果。画质档位为 low / medium / high / ultra。逐项修改后建议进游戏实测，遇到异常先在“文件”页把对应键改回 default。</span></div>
    </div>
    ${UNTESTED_GROUPS.map((g) => groupCard({
      name: g.name, icon: g.icon, badgeHtml: badge(`${g.keys.filter((k) => S.schema.settings.some((s) => s.key === k)).length} 项`, ''),
      rowsHtml: settingsSection(g.keys, 'untested', un),
    })).join('<div style="height:12px"></div>')}
    ${leftovers.length ? `<div style="height:12px"></div>${groupCard({ name: '其他', icon: 'more_horiz', rowsHtml: leftovers.map((s) => settingRow(s, 'untested', un[s.key] ?? 'default')).join('') })}` : ''}
  `;
}

function pageUpscale() {
  return `
    ${pageHead('超分与帧生成', 'DLSS / FSR / DittoSR / MVFG、Streamline 与 MFG Unlocker 的全部开关。路径类变量留空即使用 Larp 包内默认位置。', '')}
    <div class="card lg filled" style="margin-bottom:12px"><div class="row small"><span class="icon sm" style="color:var(--primary)">auto_awesome</span><span class="muted">在 settings.ini 里选择的超分与帧生成（见“画面与显示”）是主开关；这里的变量用于指定后端、模型目录、倍率与调优。</span></div></div>
    <div class="stack">
      ${groupCard({ name: '超分辨率与帧生成', icon: 'auto_awesome', desc: '', rowsHtml: ENV_SETS.upscale.slice(0, 12).map((n) => envRow(n)).join('') })}
      ${groupCard({ name: 'DLSS / FSR / DittoSR 模型与调优', icon: 'tune', desc: '路径与版本控制；一般保持默认即可。', rowsHtml: ENV_SETS.upscale.slice(12).map((n) => envRow(n)).join('') })}
      ${groupCard({ name: '画面内设置（settings.ini）', icon: 'photo_filter', desc: '与“画面与显示”页共享同一份 settings.ini。', rowsHtml: settingsSection(['upscaler', 'upscaler_mode', 'upscaler_sharpening', 'frame_generation', 'frame_generator', 'reflex'], 'picture', S.state.files.settings) })}
    </div>`;
}

function pageInput() {
  const c = S.state.files.controls;
  const profile = c.profile || 'classic';
  const keyFields = [
    ['sensitivity', '鼠标灵敏度', '1.0'],
    ['invert_y', '垂直反转', '0'],
    ['wheel_invert', '滚轮反转', '0'],
    ['vehicle_auto_center', '载具镜头自动回正', '1'],
    ['keyboard_driving', '键盘驾驶', '1'],
    ['walk', '慢走键', 'G'],
    ['walk_scale', '慢走幅度', '0.4'],
    ['ads_sensitivity', '瞄准灵敏度', '1.0'],
    ['lmb_melee', '左键近战', '0'],
    ['stick_drag_range', '拖拽行程', '400'],
  ];
  const binds = ['move_up', 'move_down', 'move_left', 'move_right', 'sprint', 'jump', 'crouch', 'cover', 'reload', 'enter_vehicle', 'interact', 'weapon_wheel', 'look_behind', 'focus', 'view', 'menu', 'map', 'right_stick_mouse', 'handbrake', 'aim_key', 'shoot_key', 'dpad_up', 'dpad_down', 'dpad_left', 'dpad_right', 'horn', 'radio_wheel', 'headlights', 'left_stick_drag', 'right_stick_drag'];
  return `
    ${pageHead('输入与手柄', '写 Larp\\controls.ini 与相关环境变量。controls.ini 中的一行优先于同名环境变量。', `
      <button class="btn text" data-act="nav" data-route="files"><span class="icon">description</span>原始 controls.ini</button>`)}
    ${groupCard({
      name: '键位配置档案', icon: 'keyboard', desc: 'classic 为默认的 PC 动作游戏键位；modern 为现代射击布局；custom 使用下面的自定义绑定。',
      rowsHtml: `<div class="setting-row"><div class="sr-main"><div class="sr-title"><span class="name">profile</span></div>
        <div class="sr-about">写 controls.ini 的 profile 行。选择 custom 后可在下方逐项改键。</div><div class="sr-meta mono">profile</div></div>
        <div class="sr-control"><div class="segmented" data-controls-profile>
          ${['classic', 'modern', 'custom'].map((p) => `<button class="seg ${profile === p ? 'on' : ''}" data-value="${p}" aria-checked="${profile === p}">${profile === p ? '<span class="icon">check</span>' : ''}${p}</button>`).join('')}
        </div></div></div>`,
    })}
    <div class="section">${groupCard({ name: '鼠标与驾驶', icon: 'mouse', desc: '这些行与 LARP_MOUSE_SENS 等变量等价；这里直接写进 controls.ini。', rowsHtml: keyFields.map(([k, label, ph]) => controlsRow(k, label, c[k] ?? '', CONTROLS_TOGGLES.has(k) ? 'toggle' : 'text', ph)).join('') })}</div>
    <div class="section">${groupCard({ name: '按键绑定', icon: 'keyboard_command_key', desc: '可写多个键，用逗号分隔（如 F, E）。Mouse1-Mouse5 表示鼠标键，none 表示不绑定。', rowsHtml: binds.map((k) => controlsRow(k, k, c[k] ?? '', 'key')).join('') })}</div>
    <div class="section">${groupCard({ name: '输入与手柄环境变量', icon: 'sports_esports', desc: '', rowsHtml: ENV_SETS.input.map((n) => envRow(n)).join('') })}</div>`;
}

// controls.ini keys whose value is a fixed 0/1 switch.
const CONTROLS_TOGGLES = new Set(['invert_y', 'wheel_invert', 'vehicle_auto_center', 'keyboard_driving', 'lmb_melee']);

function controlsRow(key, label, value, kind, placeholder = '') {
  let control;
  if (kind === 'toggle') {
    const text = value === '' ? '默认（不写入）' : value === '1' ? '开（1）' : value === '0' ? '关（0）' : `自定义：${value}`;
    control = `<button class="select-btn ripple" data-controls-select="${esc(key)}" data-kind="toggle">
      <span class="truncate">${esc(text)}</span><span class="icon">expand_more</span></button>`;
  } else if (kind === 'key') {
    control = `<button class="select-btn ripple" data-controls-select="${esc(key)}" data-kind="key">
      <span class="truncate mono-inline">${esc(value || '默认（不写入）')}</span><span class="icon">expand_more</span></button>`;
  } else {
    control = `<div class="field setting-control-text"><div class="field-box"><input data-controls-input="${esc(key)}" value="${esc(value)}" placeholder="${esc(placeholder)}"></div></div>`;
  }
  return `<div class="setting-row ${value ? 'changed' : ''}" data-controls-key="${esc(key)}">
    <div class="sr-main"><div class="sr-title"><span class="name">${esc(label)}</span></div><div class="sr-meta mono">${esc(key)}</div></div>
    <div class="sr-control">${control}</div>
  </div>`;
}

function pagePerf() {
  const layer = S.state.files.layer;
  const layerRows = [
    layerRow('pipeline_cache_dir', '管线缓存目录', layer.pipeline_cache_dir || 'default', 'folder'),
    layerSelect('keep_graphics_pipelines', '常驻图形管线', layer.keep_graphics_pipelines || 'default', ['default', 'off', 'on'], '仅 64 GB 以上内存建议开启。'),
    layerSelect('preload_threads', '后台编译线程', layer.preload_threads || 'default', ['default', 'low', 'medium', 'high', 'max', ...Array.from({ length: 32 }, (_, i) => String(i + 1))], '首次编译的并发线程数：预设档位，或 1-32 的具体线程数。'),
  ].join('');
  return `
    ${pageHead('性能与显存', '编译线程、管线缓存、显存策略与 DirectStorage。修改后多数在下次启动生效。', `
      <button class="btn text" data-act="tool" data-tool="startup-report"><span class="icon">timer</span>启动时间线</button>`)}
    <div class="stack">
      ${groupCard({ name: '[layer] 段（settings.ini）', icon: 'layers', desc: 'larp 在启动时读取的三个层设置。', rowsHtml: layerRows })}
      ${groupCard({ name: '编译与缓存', icon: 'memory', desc: '', rowsHtml: ['LARP_PRELOAD_THREADS', 'LARP_PIPELINE_HOLD_PRIORITY', 'LARP_PRELOAD', 'LARP_PRELOAD_FLUSH_S', 'LARP_KEEP_DRAWN_PIPELINES', 'LARP_KEEP_GRAPHICS_PIPELINES', 'LARP_KEEP_WORLD_LOAD', 'LARP_QUAD_PREWARM', 'LARP_PIPELINE_CACHE_DIR', 'LARP_PIPELINE_BLOBS', 'LARP_PIPELINE_BLOBS_MEMORY_MB', 'LARP_WARM_MANIFEST', 'LARP_PIPELINE_WAIT_MS'].map((n) => envRow(n)).join('') })}
      ${groupCard({ name: '显存与内存', icon: 'sd_card', desc: '8-10 GB 显存的卡优先调这里，而不是把 stream_budget 压得很低。', rowsHtml: ['LARP_TEXTURE_DETAIL', 'LARP_ALIAS_SHARE', 'LARP_PACK_COPIES', 'LARP_KEPT_MIPS_MB', 'LARP_RESIDENCY_PRIORITY', 'LARP_RESIDENCY_ALIAS_POOL', 'LARP_HOST_RAM_FLOOR_MB'].map((n) => envRow(n)).join('') })}
      ${groupCard({ name: 'DirectStorage 与其他', icon: 'bolt', desc: '', rowsHtml: ['LARP_DSTORAGE_WORKERS', 'LARP_DSTORAGE_STAGING_MB', 'LARP_AUDIO_LOCK', 'LARP_WORKER_STACK_MB', 'LARP_GUARD_HOT', 'LARP_WINE_NO_SPARSE'].map((n) => envRow(n)).join('') })}
    </div>`;
}

function layerRow(key, label, value, kind) {
  const isDefault = !value || value === 'default';
  return `<div class="setting-row ${isDefault ? '' : 'changed'}" data-layer-key="${key}">
    <div class="sr-main"><div class="sr-title"><span class="name">${esc(label)}</span>${badge('下次启动', 'warn')}</div>
      <div class="sr-about">${kind === 'folder' ? '把编译好的管线缓存放到别的盘；留空则使用 cache\\pipelines。' : ''}</div>
      <div class="sr-meta mono">${key}</div></div>
    <div class="sr-control">
      <div class="field setting-control-text"><div class="field-box"><input data-layer-input="${key}" value="${esc(value === 'default' ? '' : value)}" placeholder="default"></div></div>
      ${kind === 'folder' ? `<button class="icon-btn sm" data-layer-browse="${key}" data-tip="浏览"><span class="icon">folder_open</span></button>` : ''}
      <button class="icon-btn sm reset-btn" data-layer-reset="${key}" data-tip="恢复默认"><span class="icon">restart_alt</span></button>
    </div></div>`;
}

function layerSelect(key, label, value, options, desc) {
  return `<div class="setting-row ${value === 'default' ? '' : 'changed'}" data-layer-key="${key}">
    <div class="sr-main"><div class="sr-title"><span class="name">${esc(label)}</span>${badge('下次启动', 'warn')}</div>
      <div class="sr-about">${esc(desc)}</div><div class="sr-meta mono">${key}</div></div>
    <div class="sr-control">
      <button class="select-btn" data-layer-select="${key}" data-options="${options.join(',')}"><span>${esc(value === 'default' ? '默认' : value)}</span><span class="icon">expand_more</span></button>
      <button class="icon-btn sm reset-btn" data-layer-reset="${key}" data-tip="恢复默认"><span class="icon">restart_alt</span></button>
    </div></div>`;
}

function pageAudio() {
  return `${pageHead('音频', 'XMA 解码优先级、卷积混响与手柄触觉。遇到音频卡顿/爆音时先调这里。', '')}
    <div class="stack">${groupCard({ name: '音频', icon: 'graphic_eq', rowsHtml: ENV_SETS.audio.map((n) => envRow(n)).join('') })}
    ${groupCard({ name: '说明', icon: 'help', rowsHtml: `<div style="padding:14px 16px" class="small muted stack tight">
      <div>· 电话语音无声：更新到 v2026.12.05-enhanced-v5 之后的 larp.exe（Opus / XMA2 修复）。</div>
      <div>· DualSense 触觉需要 USB 连接；蓝牙下没有触觉通道。</div>
      <div>· 音频卡顿可先设 LARP_AUDIO_LOCK=1，长时间游玩后更能保持稳定。</div></div>` })}</div>`;
}

function pageMods() {
  const mods = S.state.mods;
  const mandy = mods?.mandy || { installed: false, dllPath: '', gameRunning: false };
  const rootOk = !!S.state.config.larpRoot;
  return `${pageHead('模组', 'mods\\ 目录下的 .dll / .asi 会在启动时载入；这里同时放兼容层的实验开关。', `
      <button class="btn tonal" data-act="reveal" data-path="${esc(mods.dir || '')}"><span class="icon">folder_open</span>打开 mods</button>`)}
    <div class="setting-group">
      <div class="sg-head"><span class="icon">swap_horiz</span><h3>角色替换</h3><span class="spacer"></span>${mandy.installed ? badge('已安装', 'ok', 'check') : badge('未安装', '')}</div>
      <div class="setting-row">
        <div class="sr-main">
          <div class="sr-title"><span class="name">替换露西亚为曼迪</span>${badge('Mandy Love', 'tertiary', 'swap_horiz')}</div>
          <div class="sr-about">游戏里的露西亚全部换成曼迪：任务、过场同样生效，衣橱照常给曼迪穿露西亚的衣服。
            需要 <b>1.0.2.1</b> 版本的游戏。开关打开时从 GitHub（Cosatal/Mandy-love，GPL-3.0）下载并安装为
            <span class="mono">bin\\winmm.dll</span>；关闭时移除该文件与 protagonist-swap.ini。
            不要与其他角色替换类模组（完整版 Protagonist Swap、Vicky Mod 等）同时使用。
            <b>已知问题</b>：游戏内按 <b>=</b>（裸体切换）可能卡死（上游 bug，发布的 DLL 未必包含修复）；
            卡死时结束游戏进程，关闭此开关或按下方步骤用 mod = off 恢复即可，存档不会损坏。
            首次使用：启动 → 载入存档 → 存档 → 再载入一次，衣橱才会给曼迪穿衣。</div>
          <div class="sr-meta mono">${esc(mandy.dllPath || 'bin\\winmm.dll')}</div>
        </div>
        <div class="sr-control"><label class="switch"><input type="checkbox" id="mandySwitch" ${mandy.installed ? 'checked' : ''} ${!rootOk || mandy.gameRunning ? 'disabled' : ''}><span class="track"></span><span class="thumb"></span></label></div>
      </div>
      <div class="small muted" style="padding:0 16px 14px">卡死恢复：结束游戏 → 关闭开关（或把 bin\\protagonist-swap.ini 的 mod 改为 off）→ 重新启动游戏即为露西亚。
      移除前建议：先在游戏内把 mod 设为 off、重新存档一次，再关闭开关；以曼迪身份保存的存档会保留她的服装。
      问题日志：bin\\protagonist-swap.log（卡死时会停在某一步，可直接发给模组作者）。</div>
    </div>
    <div class="section">
      <div class="setting-group">
      <div class="sg-head"><span class="icon">extension</span><h3>已安装模组</h3><span class="spacer"></span>${badge(`${mods.list?.length || 0} 个文件`, '')}</div>
      <div style="padding:8px 16px">
        ${mods.list?.length ? mods.list.map((m) => `<div class="check-row"><span class="icon">deployed_code</span><span class="ck-label">${esc(m.name)}</span><span class="ck-detail">${(m.size / 1024).toFixed(0)} KB</span></div>`).join('') : '<div class="small muted" style="padding:12px 0">mods\\ 目录为空。把训练器或 ASI 模组放进去即可。</div>'}
      </div>
    </div>
    <div class="section">${groupCard({ name: '模组与实验开关', icon: 'science', desc: '这些开关会作为环境变量传给 larp.exe。', rowsHtml: ENV_SETS.mods.map((n) => envRow(n)).join('') })}</div>`;
}

async function setMandy(enable, sw) {
  sw.disabled = true;
  try {
    const r = await apiPost(enable ? '/api/mods/mandy/install' : '/api/mods/mandy/remove');
    S.state = await apiGet('/api/state');
    snack(enable ? '已安装「替换露西亚为曼迪」，重启游戏生效' : '已移除「替换露西亚为曼迪」', null, 'success');
    render();
  } catch (err) {
    snack(err.message, null, 'error');
    sw.checked = !enable; // 恢复到实际状态
    sw.disabled = false;
  }
}

function pageEnvAll() {
  const groups = [
    ['display', '画面、HDR、超分与帧生成', 'monitor'],
    ['input', '输入与手柄', 'sports_esports'],
    ['audio', '音频', 'graphic_eq'],
    ['perf', '性能、模组与诊断', 'memory'],
  ];
  const covered = new Set(Object.values(ENV_SETS).flat());
  const rest = S.schema.env.filter((e) => !covered.has(e.name));
  return `${pageHead('全部环境变量', `larp 支持 ${S.schema.env.length} 个 LARP_* 变量。按变量表分组展示，未在上面各页出现的诊断类变量都在“其他”里。`, badge(`${Object.keys(S.state.config.launch.env || {}).length} 个启动器覆盖`, 'primary'))}
    <div class="stack">
      ${groups.map(([g, label, icon]) => groupCard({ name: label, icon, desc: '', rowsHtml: S.schema.env.filter((e) => e.group === g).map((e) => envRow(e.name)).join('') })).join('')}
      ${groupCard({ name: '其他（诊断 / 高级）', icon: 'bug_report', desc: '', rowsHtml: rest.map((e) => envRow(e.name)).join('') })}
    </div>`;
}

function pageFiles() {
  const files = [
    ['settings', 'settings.ini', '游戏与层的设置（[picture] / [untested] / [layer]）'],
    ['options', 'options.ini', '启动器选项（stream_budget / card_budget）'],
    ['controls', 'controls.ini', '键鼠绑定与鼠标选项'],
    ['userenv', 'user.env', '每行一个 NAME=value 的环境变量'],
    ['gamedir', 'game-dir.txt', '游戏目录（由启动器写入）'],
  ];
  return `${pageHead('配置文件', '直接编辑 larp 自己的文件；保存前会保留注释与未知键。', `
      <button class="btn text" data-act="tool" data-tool="zip-logs"><span class="icon">folder_zip</span>打包日志</button>`)}
    <div class="tabs" style="margin-bottom:12px">
      ${files.map(([id, name], i) => `<button class="tab" data-raw-tab="${id}" aria-selected="${i === 0}">${esc(name)}</button>`).join('')}
    </div>
    <div class="editor-wrap">
      <div class="editor-head"><span class="icon xs">description</span><span id="rawPath">…</span><span class="spacer"></span>
        <button class="btn small text" data-act="save-raw" data-file="settings"><span class="icon">save</span>保存</button>
        <button class="btn small text" id="rawReload"><span class="icon">refresh</span>重新读取</button>
      </div>
      <textarea id="rawText" spellcheck="false" placeholder="读取中…"></textarea>
    </div>
    <div class="row small muted mt-8"><span class="icon xs">info</span>${files.map(([, n]) => n).join(' · ')} 均位于 Larp 根目录，settings.ini 位于 data\\7952987A\\。</div>`;
}

function pageTools() {
  const t = S.state.config.tools;
  const tools = [
    ['nvprofile', '读取 NVIDIA 着色器堆', '查看 larp 当前写入的着色器堆大小（无需管理员）。', 'visibility'],
    ['nvprofile-set', '写入着色器堆', '解决 0x887A0005 设备移除：12 GB 以上用 2048 MB，8-10 GB 用 1024 MB。会弹出 UAC。', 'build'],
    ['nvprofile-remove', '移除着色器堆配置', '删除 “Larp (shader heap)” 驱动配置。', 'delete'],
    ['recommend', '按本机硬件推荐', '只打印建议，不修改任何值。', 'auto_fix_high'],
    ['recommend-apply', '应用推荐设置', '把建议直接写入 settings.ini。', 'done_all'],
    ['zip-logs', '打包日志', '生成 larp-logs-*.zip，用于反馈问题。', 'folder_zip'],
    ['startup-report', '启动时间线', '读取最新的 play.log 并输出各阶段耗时。', 'timer'],
    ['config', '显示路径配置', '显示 larp 实际使用的 GAME/CACHE/DATA 目录。', 'terminal'],
    ['clear-cache', '清空管线缓存', '把 cache 改名为 cache-old-时间戳（不删除，存档不受影响）。', 'cleaning_services'],
    ['backup-saves', '备份存档', '把 data\\7952987A 下的 saves 与 storage 复制到启动器 backups 目录。', 'backup'],
  ];
  return `${pageHead('工具与诊断', '封装 larp 自带子命令；所有输出都会显示在弹窗里。', `
      <button class="btn text" data-act="tool" data-tool="config"><span class="icon">terminal</span>larp config</button>`)}
    <div class="grid cols-2">
      ${tools.map(([id, name, desc, icon]) => `<div class="card lg outlined" style="display:flex;flex-direction:column;gap:8px">
        <div class="row"><span class="icon" style="color:var(--primary)">${icon}</span><b>${esc(name)}</b></div>
        <div class="small muted" style="flex:1">${esc(desc)}</div>
        ${id === 'nvprofile-set' ? `<div class="row"><span class="small muted">堆大小</span><div class="segmented small" id="heapChooser">
            <button class="seg ${t.nvHeapMb === 1024 ? 'on' : ''}" data-mb="1024">1024 MB</button>
            <button class="seg ${t.nvHeapMb === 2048 ? 'on' : ''}" data-mb="2048">2048 MB</button></div></div>` : ''}
        <button class="btn tonal" data-act="tool" data-tool="${id}" ${id === 'nvprofile-set' ? 'data-mb="' + (t.nvHeapMb || 2048) + '"' : ''}>${esc(name)}</button>
      </div>`).join('')}
    </div>
    <div class="section">${groupCard({ name: '诊断与调试', icon: 'bug_report', desc: '排错时用；平时保持默认即可。', rowsHtml: ['LARP_LOG', 'LARP_D3D12_DEBUG', 'LARP_D3D12_DRED', 'LARP_STALL_S', 'LARP_CARD_TIMES', 'LARP_PIX', 'LARP_NAME_OBJECTS', 'LARP_SESSION_WATCH', 'LARP_NO_ADVISOR'].map((n) => envRow(n)).join('') })}</div>`;
}

function pageLogs() {
  return `${pageHead('日志', '读取 Larp\\logs 与 bin\\logs 下的 .log；新日志在游戏退出后自动出现在这里。', `
      <button class="btn text" data-act="tool" data-tool="startup-report"><span class="icon">timer</span>启动时间线</button>
      <button class="btn text" data-act="tool" data-tool="zip-logs"><span class="icon">folder_zip</span>打包</button>`)}
    <div class="row" style="margin-bottom:12px">
      <div class="field" style="width:280px"><div class="field-box"><input id="logSearch" placeholder="过滤高亮…" value="${esc(S.search.logs)}"></div></div>
      <span class="spacer"></span>
      <button class="btn text" id="logRefresh"><span class="icon">refresh</span>刷新列表</button>
    </div>
    <div class="grid cols-2" style="align-items:start">
      <div class="setting-group"><div class="sg-head"><span class="icon">folder</span><h3>日志文件</h3></div>
        <div id="logList" style="padding:6px 8px">${'<div class="small muted" style="padding:12px">读取中…</div>'}</div></div>
      <div class="log-viewer"><div class="row" style="padding:8px 12px;border-bottom:1px solid var(--outline-variant)"><span class="icon xs">article</span><span id="logName" class="small">未选择</span><span class="spacer"></span><label class="row small muted"><input type="checkbox" id="logFollow" checked>自动滚动</label></div>
        <pre id="logBody">从左侧选择一个日志文件。</pre></div>
    </div>`;
}

function pageAbout() {
  return `${pageHead('关于', '', '')}
    <div class="card xl elevated" style="padding:24px;display:flex;gap:20px;flex-wrap:wrap;align-items:center">
      <svg width="72" height="72" viewBox="0 0 64 64"><defs><linearGradient id="ab" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#ff2d8a"/><stop offset="1" stop-color="#00d6c8"/></linearGradient></defs><rect width="64" height="64" rx="18" fill="url(#ab)"/><path d="M22 16v26h20" fill="none" stroke="#120a0f" stroke-width="6.5" stroke-linecap="round" stroke-linejoin="round"/><circle cx="47" cy="18" r="4.4" fill="#120a0f"/></svg>
      <div style="flex:1;min-width:240px">
        <h2 class="typescale-headline-small" style="margin:0 0 4px">Laolong GTALauncher</h2>
        <div class="small muted">为 LARP（LarpCity）打造的 GTA6 第三方图形启动器 · Material 3 界面 · 本地运行，不上传任何数据</div>
      </div>
      ${badge('v1.2.0', 'primary')}
    </div>
    <div class="section">${groupCard({ name: '它做什么', icon: 'info', rowsHtml: `<div style="padding:14px 16px" class="stack tight small">
      <div>· 读取 / 写入 larp 自己的 settings.ini、options.ini、controls.ini、user.env 与 game-dir.txt，不引入私有格式。</div>
      <div>· 以 series-s.cmd / series-x.cmd 相同的环境与参数启动 bin\\larp.exe run，并实时显示输出与退出码诊断。</div>
      <div>· 覆盖 larp 全部 ${S.schema.settings.length} 个 settings 选项与 ${S.schema.env.length} 个 LARP_* 环境变量，外加 controls.ini 键位与模组。</div>
      <div>· 只监听 127.0.0.1，并需要一次性访问令牌；不联网、不收集遥测。</div>
    </div>` })}</div>
    <div class="section">${groupCard({ name: '致谢', icon: 'favorite', rowsHtml: `<div style="padding:14px 16px" class="stack tight small muted">
      <div>LarpCity / larp — github.com/larpcity/larp（GPL-3.0-or-later）</div>
      <div>VIctory by Marvisak · Darner by tyr0nsur · XCL by ivall · 以及 LarpCity 社区贡献者</div>
      <div>本项目不包含任何游戏文件、代码或素材；你需要自己拥有该游戏。</div>
      <div>启动器与界面：long-bili</div>
    </div>` })}</div>
    <div class="section">${groupCard({ name: '作者', icon: 'person', rowsHtml: `
      <a class="list-item clickable" href="https://space.bilibili.com/612400018" target="_blank" rel="noreferrer">
        <span class="leading brand-icon">
          <svg viewBox="0 0 24 24" width="24" height="24" fill="none" aria-hidden="true">
            <path d="M6.6 4.1 4.3 6.4M17.4 4.1l2.3 2.3" stroke="currentColor" stroke-width="1.6" stroke-linecap="round"/>
            <rect x="2.6" y="6.1" width="18.8" height="14.4" rx="4.2" stroke="currentColor" stroke-width="1.6"/>
            <path d="M8.2 10.9v3.6M15.8 10.9v3.6" stroke="currentColor" stroke-width="1.7" stroke-linecap="round"/>
          </svg>
        </span>
        <div class="text">
          <div class="headline">哔哩哔哩 · long-bili</div>
          <div class="supporting">space.bilibili.com/612400018</div>
        </div>
        <span class="icon sm">open_in_new</span>
      </a>
      <a class="list-item clickable" href="https://github.com/long-bili/" target="_blank" rel="noreferrer">
        <span class="leading brand-icon">
          <svg viewBox="0 0 16 16" width="24" height="24" fill="currentColor" aria-hidden="true">
            <path d="M8 0C3.58 0 0 3.58 0 8c0 3.54 2.29 6.53 5.47 7.59.4.07.55-.17.55-.38 0-.19-.01-.82-.01-1.49-2.01.37-2.53-.49-2.69-.94-.09-.23-.48-.94-.82-1.13-.28-.15-.68-.52-.01-.53.63-.01 1.08.58 1.23.82.72 1.21 1.87.87 2.33.66.07-.52.28-.87.51-1.07-1.78-.2-3.64-.89-3.64-3.95 0-.87.31-1.59.82-2.15-.08-.2-.36-1.02.08-2.12 0 0 .67-.21 2.2.82.64-.18 1.32-.27 2-.27.68 0 1.36.09 2 .27 1.53-1.04 2.2-.82 2.2-.82.44 1.1.16 1.92.08 2.12.51.56.82 1.27.82 2.15 0 3.07-1.87 3.75-3.65 3.95.29.25.54.73.54 1.48 0 1.07-.01 1.93-.01 2.2 0 .21.15.46.55.38A8.01 8.01 0 0 0 16 8c0-4.42-3.58-8-8-8Z"/>
          </svg>
        </span>
        <div class="text">
          <div class="headline">GitHub · long-bili</div>
          <div class="supporting">github.com/long-bili</div>
        </div>
        <span class="icon sm">open_in_new</span>
      </a>` })}</div>
    <div class="section row">
      <a class="btn outlined" href="https://github.com/larpcity/larp" target="_blank" rel="noreferrer"><span class="icon">link</span>larp 仓库</a>
      <a class="btn outlined" href="https://space.bilibili.com/612400018" target="_blank" rel="noreferrer"><span class="icon">smart_display</span>哔哩哔哩</a>
      <a class="btn outlined" href="https://github.com/long-bili/" target="_blank" rel="noreferrer"><span class="icon">code</span>GitHub</a>
      <a class="btn outlined" href="https://m3.material.io/" target="_blank" rel="noreferrer"><span class="icon">palette</span>Material 3</a>
      <button class="btn text" data-act="tool" data-tool="reveal" data-path="${esc(S.state.config.larpRoot || '')}"><span class="icon">folder_open</span>打开 Larp 目录</button>
    </div>`;
}

// ------------------------------------------------------------------ env row
function cleanValues(text) {
  return String(text).replace(/`/g, '').replace(/\s*\/\s*/g, ' / ').replace(/\s{2,}/g, ' ').trim();
}

function envRow(name) {
  const entry = S.schema.env.find((e) => e.name === name) || { name, label: name, desc: '', values: '', default: '', group: 'perf' };
  const override = S.state.config.launch.env?.[name];
  const fromFile = S.state.files.userEnv?.[name];
  const value = override !== undefined ? override : (fromFile ?? '');
  const source = override !== undefined ? badge('启动器', 'primary') : fromFile !== undefined ? badge('user.env', 'tertiary') : badge('未设置', '');
  const spec = ENV_ENUMS[name];

  let control;
  if (spec) {
    // A finite, enumerable range: one dropdown holding every documented value,
    // the "default (unset)" entry, and — for variables that also take other
    // values — a "custom…" entry that opens a text field.
    const match = spec.values.find((o) => String(o.v).toLowerCase() === String(value).toLowerCase());
    const label = value === '' ? `默认（${spec.def || '未设置'}）` : (match ? match.t : `自定义：${value}`);
    control = `<button class="select-btn ripple" data-env="enum" data-name="${esc(name)}" title="${esc(value || '默认')}">
      <span class="truncate">${esc(label)}</span><span class="icon">expand_more</span></button>`;
  } else {
    const isPath = /(DIR|PATH|INI|DLL|LOG)$/.test(name) || /文件夹|目录|路径/.test(entry.desc_zh || entry.desc || '');
    control = `<div class="field setting-control-text"><div class="field-box"><input data-env="text" value="${esc(value)}" placeholder="${esc(entry.default || '未设置')}"></div></div>
      ${isPath ? '<button class="icon-btn sm" data-env="browse" data-tip="浏览"><span class="icon">folder_open</span></button>' : ''}`;
  }

  return `<div class="setting-row env-row ${value ? 'changed' : ''}" data-name="${esc(name)}">
    <div class="sr-main">
      <div class="sr-title"><span class="name">${esc(entry.label_zh || entry.label || name)}</span>${source}</div>
      <div class="sr-about">${esc(entry.desc_zh || entry.desc || '')}</div>
      <div class="sr-meta"><span class="mono">${esc(name)}</span><span>· 默认 ${esc(entry.default || '未设置')}</span>${entry.values ? `<span>· 取值 ${esc(cleanValues(entry.values))}</span>` : ''}</div>
    </div>
    <div class="sr-control">${control}<button class="icon-btn sm" data-env="clear" data-tip="移除覆盖"><span class="icon">backspace</span></button></div>
  </div>`;
}

/** A text field for the values an enumerable variable also accepts. */
function askCustomValue(name, current, onOk) {
  openDialog(`<div class="dlg-icon icon">edit_note</div>
    <h2>自定义取值</h2>
    <p class="small muted">${esc(name)} 除下拉框里的取值外还接受其它写法，按 larp 的语法填写即可。</p>
    <div class="field"><div class="field-box filled"><input id="customVal" value="${esc(current)}" placeholder="例如 0.77"></div></div>
    <div class="dlg-actions"><button class="btn text" data-act="dialog-close">取消</button>
    <button class="btn filled" id="customOk">确定</button></div>`, {
    onMount: (d) => {
      const input = $('#customVal', d);
      input.focus();
      input.select();
      const ok = () => {
        const v = input.value.trim();
        closeDialog();
        if (v) onOk(v);
      };
      $('#customOk', d).onclick = ok;
      input.addEventListener('keydown', (e) => { if (e.key === 'Enter') ok(); });
    },
  });
}

// ------------------------------------------------------------------ post-render wiring
function bindPage() {
  bindBaseFields();
  // controls.ini inputs
  const saveControl = async (key, value, rerender = false) => {
    try {
      S.state = await apiPost('/api/setting', { file: 'controls', key, value });
      snack(value ? `已保存 controls.ini · ${key} = ${value}` : `已移除 controls.ini 的 ${key}`, null, 'success');
      if (rerender) render();
    } catch (err) { snack(`保存失败：${err.message}`, null, 'error'); }
  };
  $$('[data-controls-input]').forEach((input) => {
    input.addEventListener('change', () => saveControl(input.dataset.controlsInput, input.value.trim()));
  });
  $$('[data-controls-select]').forEach((btn) => {
    btn.addEventListener('click', () => {
      const key = btn.dataset.controlsSelect;
      const kind = btn.dataset.kind;
      const current = S.state.files.controls?.[key] ?? '';
      let items;
      if (kind === 'toggle') {
        items = [
          { label: '取值' },
          { text: '默认（不写入）', value: '', onPick: () => saveControl(key, '', true) },
          { text: '开（1）', value: '1', onPick: () => saveControl(key, '1', true) },
          { text: '关（0）', value: '0', onPick: () => saveControl(key, '0', true) },
          { label: '' },
          { text: '自定义…', value: '__custom', onPick: () => askCustomValue(key, current, (v) => saveControl(key, v, true)) },
        ];
      } else {
        items = [
          { label: '按键' },
          { text: '默认（不写入）', value: '', onPick: () => saveControl(key, '', true) },
          ...KEY_VALUES.map((k) => ({ text: k === 'none' ? 'none（不绑定）' : k, value: k, onPick: () => saveControl(key, k, true) })),
          { label: '' },
          { text: '自定义 / 组合键…', value: '__custom', onPick: () => askCustomValue(key, current, (v) => saveControl(key, v, true)) },
        ];
      }
      openMenu(btn, items, { selected: current });
    });
  });
  $$('[data-controls-profile] .seg').forEach((b) => b.addEventListener('click', async () => {
    try {
      S.state = await apiPost('/api/setting', { file: 'controls', key: 'profile', value: b.dataset.value });
      snack(`已切换键位档案：${b.dataset.value}`, null, 'success');
      render();
    } catch (err) { snack(`保存失败：${err.message}`, null, 'error'); }
  }));
  // [layer]
  $$('[data-layer-input]').forEach((input) => {
    input.addEventListener('change', async () => {
      const key = input.dataset.layerInput;
      const value = input.value.trim() || 'default';
      S.state = await apiPost('/api/setting', { file: 'settings', section: 'layer', key, value });
      snack('已保存 [layer] 设置', null, 'success');
      render();
    });
  });
  $$('[data-layer-select]').forEach((btn) => btn.addEventListener('click', () => {
    const key = btn.dataset.layerSelect;
    const options = btn.dataset.options.split(',');
    openMenu(btn, options.map((o) => ({ text: o, value: o, onPick: async () => {
      S.state = await apiPost('/api/setting', { file: 'settings', section: 'layer', key, value: o });
      snack('已保存 [layer] 设置', null, 'success');
      render();
    } })));
  }));
  $$('[data-layer-reset]').forEach((btn) => btn.addEventListener('click', async () => {
    S.state = await apiPost('/api/setting', { file: 'settings', section: 'layer', key: btn.dataset.layerReset, value: 'default' });
    snack('已恢复默认', null, 'success');
    render();
  }));
  $$('[data-layer-browse]').forEach((btn) => btn.addEventListener('click', () => {
    pickFolder({ title: '选择管线缓存目录', initial: S.state.config.larpRoot, onPick: async (p) => {
      S.state = await apiPost('/api/setting', { file: 'settings', section: 'layer', key: btn.dataset.layerBrowse, value: p });
      snack('已保存管线缓存目录', null, 'success');
      render();
    } });
  }));
  // tool heap chooser
  $$('#heapChooser .seg').forEach((b) => b.addEventListener('click', async () => {
    await apiPost('/api/config', { tools: { nvHeapMb: Number(b.dataset.mb) } });
    S.state = await apiGet('/api/state');
    $$('#heapChooser .seg').forEach((x) => {
      const on = x === b;
      x.classList.toggle('on', on);
      x.innerHTML = `${on ? '<span class="icon">check</span>' : ''}${x.dataset.mb} MB`;
    });
    $$('[data-tool="nvprofile-set"]').forEach((btn) => btn.dataset.mb = b.dataset.mb);
  }));

  // Raw editor
  if ($('#rawText')) loadRaw(S.rawFile || 'settings');
  $('#rawReload')?.addEventListener('click', () => {
    const active = $('[data-raw-tab][aria-selected="true"]')?.dataset.rawTab || 'settings';
    loadRaw(active);
  });

  // console clear
  $('[data-act="clear-console"]')?.addEventListener('click', () => {
    S.launches.lines = [];
    const body = $('#consoleBody');
    if (body) body.innerHTML = '<div class="console-empty">输出已清空。</div>';
  });

  if (S.route === 'launch') {
    renderConsoleHistory();
    updateCommandPreview();
  }
  if (S.route === 'logs') {
    loadLogList();
    $('#logRefresh')?.addEventListener('click', loadLogList);
    if (S.state.currentLog) loadLog(S.state.currentLog);
  }
}

function renderConsoleHistory() {
  const body = $('#consoleBody');
  if (!body) return;
  body.innerHTML = '';
  if (!S.launches.lines.length) {
    body.innerHTML = '<div class="console-empty">启动游戏后，larp.exe 的 stdout / stderr 会实时出现在这里。</div>';
    return;
  }
  for (const line of S.launches.lines.slice(-400)) appendConsoleLine(line);
}

let previewTimer = null;
function updateCommandPreview() {
  clearTimeout(previewTimer);
  previewTimer = setTimeout(async () => {
    try {
      const plan = await apiPost('/api/launch', { dryRun: true });
      const box = $('#cmdPreview');
      if (box) box.textContent = plan.command;
      const copy = $('#copyCmd');
      if (copy) copy.dataset.text = plan.command;
      const envBox = $('#envPreview');
      if (envBox) {
        envBox.innerHTML = (plan.env || []).slice(0, 10).map(([k, v]) => badge(`${k}=${v}`, 'primary')).join('') +
          (plan.env.length > 10 ? badge(`+${plan.env.length - 10}`, '') : '');
      }
    } catch (err) {
      const box = $('#cmdPreview');
      if (box) box.textContent = `无法生成命令：${err.message}`;
    }
  }, 120);
}

// ------------------------------------------------------------------ folder picking
async function pickLarpRoot() {
  pickFolder({ title: '选择 Larp 运行时目录', mode: 'larp', initial: S.state.config.larpRoot || '', onPick: async (p) => {
    try {
      S.state = await apiPost('/api/config', { larpRoot: p });
      snack('已设置 Larp 目录', null, 'success');
      render();
    } catch (err) { snack(`设置失败：${err.message}`, null, 'error'); }
  } });
}
async function pickGameDir() {
  pickFolder({ title: '选择游戏目录（含 game_scarlett_master.exe）', mode: 'game', initial: S.state.game?.dir || '', onPick: async (p) => {
    try {
      S.state = await apiPost('/api/config', { gameDir: p });
      snack('已写入 game-dir.txt', null, 'success');
      render();
    } catch (err) { snack(`设置失败：${err.message}`, null, 'error'); }
  } });
}

async function pickFolder({ title, initial, onPick }) {
  try {
    const res = await call('pick.folder', { title: title || '选择文件夹', initial: initial || '' });
    if (!res || res.canceled || !res.path) return;
    onPick(res.path);
  } catch (err) {
    snack(`打开文件夹对话框失败：${err.message}`, null, 'error');
  }
}

// ------------------------------------------------------------------ game launch
async function startGame() {
  try {
    const plan = await apiPost('/api/launch', { dryRun: true });
    $('#loLines').innerHTML = '';
    $('#loTitle').textContent = '正在启动 GTA6';
    $('#loSub').textContent = `larp.exe run · ${S.state.config.launch.console}`;
    showLaunchOverlay(true);
    const res = await apiPost('/api/launch');
    S.launches.running = true;
    if (res?.memClean?.lowMemory) {
      snack(`可用内存仅 ${res.memClean.availAfterMB} MB，建议关闭占用内存的程序`, null, 'warn');
    } else {
      snack('游戏已启动，等待着色器编译到 100%', null, 'success');
    }
    renderDrawerFoot();
    const consoleState = $('#consoleState');
    if (consoleState) { consoleState.textContent = '运行中'; consoleState.classList.add('ok'); }
    return res;
  } catch (err) {
    hideLaunchOverlay();
    openDialog(`<div class="dlg-icon icon" style="color:var(--error)">error</div>
      <h2>无法启动</h2><p>${esc(err.message)}</p>
      <div class="dlg-actions">
        <button class="btn text" data-act="dialog-close">关闭</button>
        <button class="btn tonal" id="fixRoot">选择 Larp 目录</button>
        <button class="btn filled" id="fixGame">选择游戏目录</button>
      </div>`, { onMount: (d) => {
        $('#fixRoot', d).onclick = () => { closeDialog(); pickLarpRoot(); };
        $('#fixGame', d).onclick = () => { closeDialog(); pickGameDir(); };
      } });
  }
}

async function stopGame() {
  await apiPost('/api/stop').catch(() => {});
  snack('已请求关闭游戏进程');
}

function showLaunchOverlay(show) {
  $('#launchOverlay').classList.toggle('show', show);
}
function hideLaunchOverlay() { showLaunchOverlay(false); }

$('#loMin')?.addEventListener('click', () => { hideLaunchOverlay(); if (S.route !== 'launch') navigate('launch'); });
$('#loConsole')?.addEventListener('click', () => { hideLaunchOverlay(); navigate('launch'); setTimeout(() => $('#consoleBody')?.scrollIntoView({ block: 'nearest' }), 120); });
$('#loStop')?.addEventListener('click', stopGame);

function showExitDialog(info) {
  const tone = info.level === 'ok' ? 'ok' : info.level === 'error' ? 'error' : 'warn';
  const icon = info.level === 'ok' ? 'task_alt' : info.level === 'error' ? 'error' : 'warning';
  openDialog(`
    <div class="dlg-icon icon" style="color:var(--${tone === 'ok' ? 'success' : tone === 'error' ? 'error' : 'warning'})">${icon}</div>
    <h2>${esc(info.title)}</h2>
    <p>${esc(info.text || '')}</p>
    ${info.exit?.seconds ? `<p class="small muted">运行时长 ${info.exit.seconds} 秒 · 退出码 ${esc(info.exit.code)}</p>` : ''}
    ${info.fixes?.length ? `<ul class="fixes">${info.fixes.map((f) => `<li>${esc(f)}</li>`).join('')}</ul>` : ''}
    <div class="dlg-actions">
      <button class="btn text" data-act="dialog-close">关闭</button>
      <button class="btn tonal" id="openLogs">查看日志</button>
      <button class="btn filled" data-act="play" id="relaunch">再次启动</button>
    </div>`, { onMount: (d) => {
      $('#openLogs', d).onclick = () => { closeDialog(); navigate('logs'); };
      $('#relaunch', d).onclick = () => { closeDialog(); startGame(); };
    } });
}

// ------------------------------------------------------------------ tools
async function runTool(name, btn) {
  const payload = { name };
  if (name === 'nvprofile-set') payload.mb = Number(btn?.dataset.mb || S.state.config.tools.nvHeapMb || 2048);
  if (name === 'recommend-apply') { payload.name = 'recommend'; payload.apply = true; }
  if (name === 'clear-cache' || name === 'backup-saves') {
    const confirmText = name === 'clear-cache'
      ? '将把 Larp\\cache 改名为 cache-old-时间戳 并新建空目录。存档位于 data\\，不会受影响，但首次进入游戏需要重新编译管线（可能数分钟）。'
      : '将把 saves 与 storage 复制到启动器的 backups 目录，原文件保持不变。';
    openDialog(`<div class="dlg-icon icon" style="color:var(--warning)">warning</div>
      <h2>${name === 'clear-cache' ? '清空管线缓存？' : '备份存档？'}</h2>
      <p>${esc(confirmText)}</p>
      <div class="dlg-actions"><button class="btn text" data-act="dialog-close">取消</button>
      <button class="btn ${name === 'clear-cache' ? 'danger' : 'filled'}" id="confirmTool">确认</button></div>`, {
      onMount: (d) => {
        $('#confirmTool', d).onclick = async () => {
          closeDialog();
          await execTool({ name, confirmed: true }, btn);
        };
      },
    });
    return;
  }
  await execTool(payload, btn);
}

async function execTool(payload, btn) {
  const original = btn?.innerHTML;
  if (btn) { btn.disabled = true; btn.innerHTML = '<span class="spinner" style="width:16px;height:16px;border-width:2px"></span> 执行中…'; }
  try {
    const res = await apiPost('/api/tool', payload);
    openDialog(`<div class="dlg-icon icon">terminal</div>
      <h2>${esc(res.title || '输出')}</h2>
      <pre>${esc(res.output || '（无输出）')}</pre>
      <div class="dlg-actions">
        <button class="btn text" data-act="dialog-close">关闭</button>
        ${res.zip ? `<button class="btn tonal" id="openZip"><span class="icon">folder_zip</span>打开所在文件夹</button>` : ''}
        ${res.path ? `<button class="btn tonal" id="openPath"><span class="icon">folder_open</span>打开文件夹</button>` : ''}
      </div>`, { onMount: (d) => {
        $('#openZip', d)?.addEventListener('click', () => apiPost('/api/tool', { name: 'reveal', path: res.zip }));
        $('#openPath', d)?.addEventListener('click', () => apiPost('/api/tool', { name: 'reveal', path: res.path }));
      } });
    if (payload.name === 'recommend') { await refresh(); }
  } catch (err) {
    snack(`执行失败：${err.message}`, null, 'error');
  } finally {
    if (btn) { btn.disabled = false; btn.innerHTML = original; }
  }
}

// ------------------------------------------------------------------ presets
const PRESETS = {
  low: { name: '8 GB 及以下', desc: 'Series S + 1080p + 平衡档超分 + 纹理降 1 级，避免显存打满。', icon: 'battery_saver', values: { resolution: '1920x1080', upscaler_mode: 'balanced', texture_detail: '1 level down', stream: 'default' } },
  mid: { name: '10-12 GB', desc: 'Series S + 1440p + 质量档超分，最稳妥的通用组合。', icon: 'balance', values: { resolution: '2560x1440', upscaler_mode: 'quality', texture_detail: 'default', stream: '3000' } },
  high: { name: '16 GB 及以上', desc: 'Series X + 1440p + 质量档超分 + 2x 帧生成。', icon: 'speed', values: { resolution: '2560x1440', upscaler_mode: 'quality', texture_detail: 'default', stream: 'default', frame_generation: '2x' } },
};

function presetCards() {
  return Object.entries(PRESETS).map(([id, p]) => `<button class="preset ripple" data-act="preset" data-preset="${id}">
    <div class="p-top"><span class="icon">${p.icon}</span><span class="p-name">${esc(p.name)} 显存</span></div>
    <div class="p-desc">${esc(p.desc)}</div>
    <div class="p-vals">
      <span>${p.values.resolution}</span><span>${p.values.upscaler_mode}</span>
      ${p.values.texture_detail !== 'default' ? `<span>纹理 ${p.values.texture_detail}</span>` : ''}
      ${p.values.frame_generation ? '<span>帧生成 2x</span>' : ''}
    </div>
  </button>`).join('');
}

async function applyPreset(id) {
  if (id === 'kbm' || id === 'pad' || id === 'ps') return applyInputProfile(id);
  const p = PRESETS[id];
  if (!p) return;
  const entries = { ...p.values };
  delete entries.stream;
  try {
    await saveBulk('settings', 'picture', entries, { console: id === 'high' ? 'series-x' : 'series-s', streamBudget: p.values.stream });
    snack(`已应用“${p.name} 显存”方案`, null, 'success');
    render();
  } catch (err) { snack(`应用失败：${err.message}`, null, 'error'); }
}

async function applyInputProfile(id) {
  const env = {
    kbm: { LARP_CONTROLS: 'mnk', LARP_PROMPTS: 'keys', LARP_MOUSE_CAMERA: 'direct', LARP_KEYBOARD_DRIVING: '1', LARP_VEHICLE_AUTO_CENTER: '0' },
    pad: { LARP_CONTROLS: 'pad', LARP_PROMPTS: 'xbox', LARP_MOUSE_CAMERA: 'stick' },
    ps: { LARP_CONTROLS: 'auto', LARP_PROMPTS: 'playstation', LARP_DS_TRIGGERS: '1', LARP_DS_HAPTICS: '1', LARP_DS_LIGHTBAR: '' },
  }[id];
  try {
    await apiPost('/api/config', { launch: { env: { ...(S.state.config.launch.env || {}), ...env } } });
    S.state = await apiGet('/api/state');
    snack('已应用输入方案', null, 'success');
    render();
  } catch (err) { snack(`应用失败：${err.message}`, null, 'error'); }
}

// ------------------------------------------------------------------ raw files
async function loadRaw(file) {
  try {
    const res = await apiGet(`/api/raw?file=${file}`);
    const ta = $('#rawText');
    if (!ta) return;
    ta.value = res.text;
    ta.dataset.file = file;
    ta.dataset.loaded = '1';
    const pathEl = $('#rawPath');
    if (pathEl) pathEl.textContent = `${res.path}${res.exists ? ` · ${res.size} 字节` : ' · 尚未创建'}`;
    const saveBtn = $('[data-act="save-raw"]');
    if (saveBtn) saveBtn.dataset.file = file;
  } catch (err) { snack(`读取失败：${err.message}`, null, 'error'); }
}

async function saveRaw(file) {
  const ta = $('#rawText');
  if (!ta) return;
  try {
    await apiPost('/api/raw', { file: ta.dataset.file || file, text: ta.value });
    snack('文件已保存', null, 'success');
    await refresh();
    if (S.route === 'files') { /* keep the editor as saved */ }
  } catch (err) { snack(`保存失败：${err.message}`, null, 'error'); }
}

// ------------------------------------------------------------------ logs
async function loadLogList() {
  const box = $('#logList');
  if (!box) return;
  try {
    const { list } = await apiGet('/api/logs');
    if (!list.length) { box.innerHTML = '<div class="small muted" style="padding:12px">没有日志文件。启动一次游戏后会生成 logs\\play.log。</div>'; return; }
    box.innerHTML = list.map((f) => `<div class="list-item clickable" data-log="${esc(f.path)}">
      <span class="leading icon">${f.name.includes('play') ? 'receipt_long' : 'description'}</span>
      <div class="text"><div class="headline">${esc(f.name)}</div>
      <div class="supporting">${esc(f.dir)} · ${esc(f.sizeText)} · ${fmtDate(f.mtime)}</div></div>
      <span class="icon sm">chevron_right</span></div>`).join('');
    $$('[data-log]', box).forEach((row) => row.addEventListener('click', () => loadLog(row.dataset.log)));
  } catch (err) {
    box.innerHTML = `<div class="small muted" style="padding:12px">${esc(err.message)}</div>`;
  }
}

async function loadLog(path) {
  try {
    S.state.currentLog = path;
    const res = await apiGet(`/api/log?path=${encodeURIComponent(path)}&tail=1200`);
    const body = $('#logBody');
    if (!body) return;
    body.textContent = res.text;
    $('#logName').textContent = path.split(/[\\/]/).pop();
    highlightLog();
    body.scrollTop = body.scrollHeight;
    $$('[data-log]').forEach((r) => r.style.background = r.dataset.log === path ? 'var(--secondary-container)' : '');
  } catch (err) { snack(`读取日志失败：${err.message}`, null, 'error'); }
}

function highlightLog() {
  const body = $('#logBody');
  const q = S.search.logs.trim();
  if (!body) return;
  if (!q) return;
  const text = body.textContent;
  const idx = text.toLowerCase().indexOf(q.toLowerCase());
  if (idx >= 0) {
    body.textContent = text;
    const range = document.createRange();
    const node = body.firstChild;
    if (!node) return;
    const start = Math.max(0, idx - 200);
    body.scrollTop = body.scrollTop; // keep
    // Scroll to the first hit by measuring a temporary span.
    const before = text.slice(0, idx).split('\n').length;
    body.scrollTop = Math.max(0, (before - 6) * 19);
  }
}

// ------------------------------------------------------------------ theme & chrome
// Theme change: a circular reveal grows from the toggle button across the whole
// window (View Transitions API + clip-path), like switching a physical light.
// Browsers without the API, or with reduced motion, switch instantly.
function themeToggleOrigin(event) {
  const btn = event?.currentTarget?.getBoundingClientRect
    ? event.currentTarget
    : $('#btnTheme');
  const rect = btn ? btn.getBoundingClientRect() : null;
  if (!rect || (!rect.width && !rect.height)) return { x: window.innerWidth - 48, y: 44 };
  return { x: rect.left + rect.width / 2, y: rect.top + rect.height / 2 };
}

async function toggleTheme(event) {
  const next = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
  const apply = () => {
    document.documentElement.dataset.theme = next;
    const icon = $('#btnTheme')?.querySelector('.icon');
    if (icon) icon.textContent = next === 'dark' ? 'light_mode' : 'dark_mode';
  };
  const persist = async () => {
    try { await apiPost('/api/config', { ui: { theme: next } }); } catch {}
  };

  const reduced = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  if (!document.startViewTransition || reduced) {
    apply();
    await persist();
    return;
  }

  const { x, y } = themeToggleOrigin(event);
  const radius = Math.hypot(Math.max(x, window.innerWidth - x), Math.max(y, window.innerHeight - y));
  let applied = false;
  const transition = document.startViewTransition(() => {
    apply();
    applied = true;
  });
  // A hidden/occluded window can postpone the transition indefinitely; switch
  // the theme anyway rather than leaving the button doing nothing.
  await Promise.race([
    transition.ready.catch(() => {}),
    new Promise((resolve) => setTimeout(resolve, 260)),
  ]);
  if (!applied) apply();
  try {
    document.documentElement.animate(
      { clipPath: [`circle(0px at ${x}px ${y}px)`, `circle(${radius}px at ${x}px ${y}px)`] },
      {
        duration: 560,
        easing: 'cubic-bezier(0.05, 0.7, 0.1, 1)',
        pseudoElement: '::view-transition-new(root)',
      },
    );
    await Promise.race([
      transition.finished.catch(() => {}),
      new Promise((resolve) => setTimeout(resolve, 900)),
    ]);
  } catch {
    /* an interrupted transition is fine: the new theme is already applied */
  }
  await persist();
}

// The top-bar button is the drawer toggle: expanded by default, one click collapses it.
function applyDrawerState() {
  const narrow = window.innerWidth <= 760;
  const collapsed = !narrow && S.drawerCollapsed;
  $('#app').classList.toggle('collapsed', collapsed);
  const btn = $('#menuBtn');
  if (!btn) return;
  btn.setAttribute('aria-expanded', String(!collapsed && (narrow ? $('#drawer').classList.contains('open') : true)));
  btn.setAttribute('aria-label', collapsed ? '展开侧边栏' : '收起侧边栏');
  const icon = $('.icon', btn);
  if (narrow) {
    const open = $('#drawer').classList.contains('open');
    if (icon) icon.textContent = open ? 'menu_open' : 'menu';
    btn.dataset.tip = open ? '关闭侧边栏' : '展开侧边栏';
  } else {
    if (icon) icon.textContent = collapsed ? 'menu' : 'menu_open';
    btn.dataset.tip = collapsed ? '展开侧边栏' : '收起侧边栏';
  }
}

function toggleDrawer() {
  if (window.innerWidth <= 760) {
    $('#drawer').classList.toggle('open');
  } else {
    S.drawerCollapsed = !S.drawerCollapsed;
  }
  applyDrawerState();
}

$('#menuBtn')?.addEventListener('click', toggleDrawer);

let drawerResizeTimer = null;
window.addEventListener('resize', () => {
  clearTimeout(drawerResizeTimer);
  drawerResizeTimer = setTimeout(() => {
    if (window.innerWidth <= 760) $('#drawer').classList.remove('open');
    applyDrawerState();
  }, 120);
});
$('#btnReload')?.addEventListener('click', async () => { await refresh(); snack('已重新读取全部配置文件', null, 'success'); });
$('#btnTheme')?.addEventListener('click', toggleTheme);
$('#playFab')?.addEventListener('click', startGame);
$('#btnPlayTop')?.addEventListener('click', startGame);
$('#btnMore')?.addEventListener('click', (e) => {
  openMenu(e.currentTarget, [
    { text: '重新读取配置', icon: 'refresh', onPick: async () => { await refresh(); snack('已重新读取'); } },
    { text: '打开 Larp 目录', icon: 'folder_open', onPick: () => apiPost('/api/tool', { name: 'reveal', path: S.state.config.larpRoot }) },
    { text: '打包日志', icon: 'folder_zip', onPick: () => execTool({ name: 'zip-logs' }) },
    { text: '退出启动器', icon: 'logout', onPick: () => apiPost('/api/shutdown') },
  ], { align: 'right' });
});

document.addEventListener('keydown', (e) => {
  if (e.key === 'Escape') { closeMenu(); if ($('#scrim').classList.contains('open')) closeDialog(); }
  if (e.key === 'F5') { e.preventDefault(); refresh().then(() => snack('已刷新')); }
});

document.addEventListener('click', (e) => {
  // Dialogs are created after bindPage(), so their close buttons are wired here.
  if (e.target.closest('[data-act="dialog-close"]')) { closeDialog(); return; }
  const head = e.target.closest('[data-group-toggle]');
  if (head) {
    const group = head.dataset.groupToggle;
    const box = head.closest('.nav-group');
    const open = navGroupOpen(group);
    S.navGroups[group] = !open;
    box.classList.toggle('collapsed', open);
    head.setAttribute('aria-expanded', String(!open));
    head.dataset.tip = `${open ? '展开' : '收起'}「${group}」`;
    return;
  }
  const nav = e.target.closest('[data-route]');
  if (nav) { navigate(nav.dataset.route); return; }
});

// nav is rendered dynamically, so delegate route clicks globally (above) and
// keep the drawer in sync after render.

// ------------------------------------------------------------------ go
boot().catch((err) => {
  $('#splashStatus').textContent = `启动失败：${err.message}`;
  console.error(err);
});
