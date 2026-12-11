#!/usr/bin/env python3
"""Parse larp's settings table (crates/larp-game/src/settings.rs) into JSON.

Merges the Chinese catalogue (locales/zh-CN.json) so the launcher can render
larp's own labels/about text, and keeps the raw English for fallback.
"""
import json
import re
import sys
from pathlib import Path

SRC = Path(sys.argv[1] if len(sys.argv) > 1 else "larp-src")
OUT = Path(sys.argv[2] if len(sys.argv) > 2 else "laolong/public/schema/settings.json")

text = (SRC / "crates/larp-game/src/settings.rs").read_text(encoding="utf-8")
zh = json.loads((SRC / "locales/zh-CN.json").read_text(encoding="utf-8"))["messages"]

start = text.index("pub const SETTINGS: &[Setting] = &[")
end = text.index("\n];", start)
body = text[start:end]

CHOICE = re.compile(r'c\(\s*"((?:[^"\\]|\\.)*)"\s*,\s*(.+?)\s*\)(?=\s*[,\]]|\s*$)', re.M)
SIZE = re.compile(r"size\(\s*(\d+)\s*,\s*(\d+)\s*\)")


def unescape(s):
    return s.replace('\\"', '"')


def choice_value(raw):
    """A choice's Rust expression -> float. Handles `size(w, h)` and fractions."""
    m = SIZE.search(raw)
    if m:
        return float(int(m.group(1)) * 65536 + int(m.group(2)))
    try:
        return float(eval(raw, {"__builtins__": {}}, {}))  # e.g. 2.0 / 3.0
    except Exception:
        return 0.0


def parse_choices(chunk):
    chunk = chunk.strip()
    if chunk in ("SWITCH", "QUALITY", "FOV"):
        return "@" + chunk
    out = []
    for m in CHOICE.finditer(chunk):
        out.append({"text": unescape(m.group(1)), "value": choice_value(m.group(2))})
    return out


LAYER_DEFAULT = {
    "Upscaler": "DLSS 可用时用 DLSS，否则用 FSR",
    "UpscalerScale": "performance（0.5）",
    "Sharpening": "off",
    "Exposure": "0.0 EV",
    "HdrOutput": "off",
    "HdrPaperWhite": "150 nits",
    "HdrPeakNits": "显示器自身数值",
    "HudPlacement": "centered",
    "HudScale": "100%",
    "Reflex": "on",
    "FrameGeneration": "off",
    "FrameGenerator": "DLSS 可用时用 DLSS，否则用 FSR",
    "TextureDetail": "full",
    "NvapiCvv": "off",
    "Language": "auto",
    "FirstPerson": "off",
    "Vignette": "on",
    "FilmGrain": "on",
    "LensFlares": "on",
    "Fov": "游戏自身数值",
    "WeatherFix": "off",
}

settings = []

# --- `Setting { ... }` blocks -------------------------------------------------
for m in re.finditer(r"Setting \{\n(.*?)\n    \},", body, re.S):
    block = m.group(1)
    key = re.search(r'key:\s*"([^"]+)"', block).group(1)
    page = "picture" if "Page::Picture" in block else "untested"
    label = unescape(re.search(r'label:\s*"((?:[^"\\]|\\.)*)"', block).group(1))
    about_m = re.search(r'about:\s*((?:"(?:[^"\\]|\\.)*"\s*\+?\s*)+),', block)
    about = ""
    if about_m:
        about = "".join(unescape(x) for x in re.findall(r'"((?:[^"\\]|\\.)*)"', about_m.group(1)))
    tm = re.search(r"target:\s*(.+?),\n", block)
    target = tm.group(1).strip() if tm else ""
    choices_m = re.search(r"choices:\s*(&\[.*?\]|SWITCH|QUALITY|FOV)", block, re.S)
    choices = parse_choices(choices_m.group(1)) if choices_m else []
    when = "now"
    when_reason = ""
    if "When::Reset" in block:
        when = "reset"
    elif "When::Start(" in block:
        when = "start"
        when_reason = unescape(re.search(r'When::Start\("([^"]*)"\)', block).group(1))
    env_m = re.search(r'env:\s*Some\("([^"]+)"\)', block)
    env = env_m.group(1) if env_m else None
    settings.append(dict(key=key, page=page, label=label, about=about, target=target,
                         choices=choices, when=when, when_reason=when_reason, env=env))

# --- untested(...) / fov(...) helper rows ------------------------------------
for m in re.finditer(r'    untested\("([^"]+)",\s*"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)",\s*(0x[0-9a-fA-F]+),\s*Kind::(\w+),\s*(&\[.*?\]|SWITCH|QUALITY),\s*When::(\w+)(?:\("([^"]*)"\))?\)', body, re.S):
    key, label, about, at, kind, choices, when, reason = m.groups()
    settings.append(dict(key=key, page="untested", label=unescape(label), about=unescape(about),
                         target=f"field({at}, Kind::{kind})", choices=parse_choices(choices),
                         when={"Now": "now", "Reset": "reset", "Start": "start"}[when],
                         when_reason=unescape(reason) if reason else "", env=None, kind=kind, at=at))

for m in re.finditer(r'    fov\("([^"]+)",\s*"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)",\s*FovView::(\w+)\)', body, re.S):
    key, label, about, view = m.groups()
    settings.append(dict(key=key, page="picture", label=unescape(label), about=unescape(about),
                         target=f"Fov({view})", choices="@FOV", when="now", when_reason="", env=None))

assert settings, "no settings parsed"

# --- resolve shared choice tables -------------------------------------------
SWITCH = [{"text": "off", "value": 0.0}, {"text": "on", "value": 1.0}]
QUALITY = [{"text": t, "value": float(i)} for i, t in enumerate(["low", "medium", "high", "ultra"])]
FOV = [{"text": str(d), "value": float(d)} for d in range(80, 121, 5)]
SHARED = {"@SWITCH": SWITCH, "@QUALITY": QUALITY, "@FOV": FOV}
for s in settings:
    if isinstance(s["choices"], str):
        s["choices"] = SHARED[s["choices"]]

# --- Chinese catalogue -------------------------------------------------------
MANUAL_ZH = {"reflex": ("NVIDIA Reflex", "驱动会让每一帧的游戏逻辑尽量晚开始，让手柄操作更快反映到画面。增强模式还会把显卡锁在最高频率。适用于 NVIDIA 显卡。")}

def choice_zh(text):
    key = "menu.choice." + re.sub(r"[^a-z0-9]+", "_", text.lower()).strip("_")
    return zh.get(key, text)

for s in settings:
    s["label_zh"] = zh.get(f"setting.{s['key']}.label") or MANUAL_ZH.get(s["key"], (s["label"], ""))[0]
    s["about_zh"] = zh.get(f"setting.{s['key']}.about") or MANUAL_ZH.get(s["key"], ("", s["about"]))[1]
    s["label_en"] = s["label"]
    s["about_en"] = s["about"]
    del s["label"], s["about"]
    for c in s["choices"]:
        c["zh"] = choice_zh(c["text"])

# layer defaults / effect text
for s in settings:
    t = s["target"]
    name = re.match(r"(?:Target::)?([A-Za-z]+)", t)
    s["effect"] = {"now": "立即生效", "reset": "立即生效（游戏会重建渲染资源）", "start": "下次启动生效"}[s["when"]]
    s["layer_default"] = LAYER_DEFAULT.get(name.group(1)) if name else None
    if s["target"].startswith("field(") or s["target"].startswith("OutputSize"):
        s["layer_default"] = None

seen = set()
uniq = []
for s in settings:
    if s["key"] in seen:
        continue
    seen.add(s["key"])
    uniq.append(s)

OUT.parent.mkdir(parents=True, exist_ok=True)
OUT.write_text(json.dumps(uniq, ensure_ascii=False, indent=1), encoding="utf-8")
print(f"{len(uniq)} settings -> {OUT}")
print("picture:", sum(1 for s in uniq if s["page"] == "picture"), "untested:", sum(1 for s in uniq if s["page"] == "untested"))
