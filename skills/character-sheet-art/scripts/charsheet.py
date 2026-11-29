#!/usr/bin/env python3
"""Character Sheet Art: consistent character sheets (portrait, expressions, emotions, turnaround).

Each sheet is generated as ONE image with every panel inside it, so the character stays identical
across panels. Using the same character file + seed keeps sheets consistent with each other.

Free backends only (open-source FLUX models):
  space  free Hugging Face ZeroGPU Space (default; free daily GPU quota, needs a free HF token)
  local  your own NVIDIA GPU via diffusers (unlimited)

Examples
  # 1. save a character once
  python charsheet.py init --name ravi --character "a young Indian man in his late twenties with thick messy \
      shoulder-length black hair parted in the middle, round black-rimmed glasses, thin mustache and short stubble" \
      --outfit "plain olive-green long-sleeve crew-neck t-shirt, dark-wash blue jeans, white sneakers, black wristwatch"

  # 2. make sheets
  python charsheet.py make --char ravi --sheet expressions
  python charsheet.py make --char ravi --sheet all --split
  python charsheet.py make --char ravi --sheet custom --panels "laughing; typing on a laptop; waving hello"
  python charsheet.py make --char ravi --sheet expressions --dry-run
"""
from __future__ import annotations

import argparse
import datetime as dt
import hashlib
import json
import os
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CHAR_DIR = HERE.parent / "characters"

# ----------------------------------------------------------------- styles

STYLES = {
    # Copied from the reference sheets: semi-realistic graphic-novel character art.
    "ink-semi-real": {
        "style": (
            "Highly detailed realistic portrait illustration: realistic adult face and anatomy as in a photo, rendered as "
            "digital painting with thin dark inked outlines traced over it, comic-book realism, fine ink hatching for "
            "stubble pores eyebrows and many individual hair strands, smooth painted skin shading with warm golden-tan "
            "tones and soft brown shadows, realistic eyes, matte finish, muted earthy palette. Not a cartoon."
        ),
        "background": "Plain flat cool medium-grey studio background in every panel, each panel filled edge to edge, no scenery, no props unless described.",
        "lighting": "Soft even front studio lighting with gentle shadows under the chin, nose and hair.",
        "avoid": (
            "Avoid: cartoon, caricature, comic exaggeration, blush marks, signature, photograph, 3D render, anime proportions, big anime eyes, chibi, "
            "different faces between panels, text, labels, captions, watermark, extra fingers, deformed hands."
        ),
    },
    "anime-cel": {
        "style": (
            "Cinematic anime character design sheet, clean crisp line art, cel shading with two-tone shadows and soft "
            "highlights, expressive anime faces with consistent design, vibrant but controlled palette, high-quality "
            "anime production model sheet."
        ),
        "background": "Plain flat light-grey background in every panel.",
        "lighting": "Even flat lighting suited to a model sheet.",
        "avoid": "Avoid: photorealism, 3D render, chibi, different faces between panels, text, labels, watermark, extra fingers.",
    },
}

# ----------------------------------------------------------------- sheet layouts

SHEETS = {
    "portrait": {
        "size": (896, 1120), "grid": (1, 1),
        "layout": "Single waist-up portrait, centered, facing the viewer",
        "panels": ["neutral calm expression, looking straight at the viewer, arms relaxed at the sides"],
        "framing": "waist-up",
    },
    "expressions": {
        "size": (1536, 1024), "grid": (3, 2),
        "layout": "Expression sheet: six equal panels in a 3-by-2 grid separated by thin light-grey gutters, each panel a head-and-shoulders close-up",
        "panels": [
            "neutral, serious, looking straight at the viewer",
            "head turned three-quarters to the left, glancing sideways with a doubtful look",
            "warm friendly smile, looking at the viewer",
            "angry, head tilted down, glaring from under a deep frown",
            "thinking, hand on chin, eyes looking up to the side",
            "surprised, eyebrows raised, eyes wide, mouth slightly open",
        ],
        "framing": "head-and-shoulders",
    },
    "emotions": {
        "size": (1536, 1024), "grid": (3, 1),
        "layout": "Emotion sheet: three tall equal panels side by side separated by thin light-grey vertical lines, each panel a chest-up close-up",
        "panels": [
            "sad, head lowered, eyes looking down, lips pressed together",
            "crying, eyes squeezed shut, tears running down the cheeks, mouth open in a sob",
            "stressed and ashamed, head bowed, one hand rubbing the back of the neck",
        ],
        "framing": "chest-up",
    },
    "turnaround": {
        "size": (1536, 1024), "grid": (3, 1),
        "layout": "Character turnaround sheet: three equal panels side by side separated by thin vertical lines, the same full-body standing pose shown from head to shoes in each panel",
        "panels": [
            "front view, standing straight, hands in pockets",
            "side profile view facing left, standing, hand in pocket",
            "back view, standing, hands in back pockets",
        ],
        "framing": "full-body",
    },
}
ORDINALS = ["first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth", "ninth"]
POSITIONS = {
    (3, 2): ["top-left", "top-center", "top-right", "bottom-left", "bottom-center", "bottom-right"],
    (3, 1): ["left", "center", "right"],
    (2, 1): ["left", "right"],
    (2, 2): ["top-left", "top-right", "bottom-left", "bottom-right"],
    (1, 1): ["only"],
}


def layout_for(n: int):
    """Grid + canvas for a custom panel count."""
    return {1: ((1, 1), (896, 1120)), 2: ((2, 1), (1344, 1024)), 3: ((3, 1), (1536, 1024)),
            4: ((2, 2), (1280, 1280)), 5: ((3, 2), (1536, 1024)), 6: ((3, 2), (1536, 1024))}.get(n)


# ----------------------------------------------------------------- characters

def char_path(name: str) -> Path:
    return CHAR_DIR / f"{re.sub(r'[^a-z0-9_-]+', '-', name.lower())}.json"


def load_character(ref: str) -> dict:
    p = Path(ref)
    if not p.exists():
        p = char_path(ref)
    if not p.exists():
        sys.exit(f"character '{ref}' not found. Create it with: charsheet.py init --name {ref} --character \"...\"")
    return json.loads(p.read_text())


def stable_seed(text: str) -> int:
    return int(hashlib.sha256(text.encode()).hexdigest()[:8], 16) % 2_000_000_000


# ----------------------------------------------------------------- prompt

def sentence(s: str) -> str:
    s = s.strip()
    return s if s.endswith((".", "!", "?")) else s + "."


def build_prompt(char: dict, sheet: dict, style_key: str, extra: str | None = None) -> str:
    st = STYLES[style_key]
    panels = sheet["panels"]
    grid = tuple(sheet["grid"])
    who = f"{char['character']}, wearing {char['outfit']}" if char.get("outfit") else char["character"]
    parts = [sentence(sheet["layout"])]
    if len(panels) > 1:
        parts.append(sentence(
            f"Every panel shows the exact same character with an identical face, hairstyle, glasses, facial hair, "
            f"skin tone and clothing: {who}"))
        pos = POSITIONS.get(grid, ORDINALS)
        for i, p in enumerate(panels):
            label = pos[i] if i < len(pos) else ORDINALS[i]
            parts.append(sentence(f"{label.capitalize()} panel: {p}"))
    else:
        parts.append(sentence(f"The character: {who}"))
        parts.append(sentence(panels[0][0].upper() + panels[0][1:]))
    parts += [st["style"], st["background"], st["lighting"]]
    if extra:
        parts.append(sentence(extra))
    parts.append(st["avoid"])
    return " ".join(parts)


# ----------------------------------------------------------------- backends

def hf_token() -> str:
    return os.environ.get("HF_TOKEN") or os.environ.get("HUGGING_FACE_HUB_TOKEN") or "hf_proxyinjected"


def run_space(prompt, space, w, h, steps, seed):
    from gradio_client import Client
    from PIL import Image

    client = Client(space, headers={"Authorization": f"Bearer {hf_token()}"}, verbose=False)
    try:
        result, _ = client.predict(prompt, seed, False, w, h, 3.5, steps or 28, api_name="/infer")
    except Exception as e:
        if "ZeroGPU" in str(e) or "quota" in str(e).lower():
            sys.exit(f"Free GPU quota used up for now: {e}\nIt refills daily; or use --backend local.")
        raise
    path = result["path"] if isinstance(result, dict) else result
    return Image.open(path).convert("RGB")


def run_local(prompt, model, w, h, steps, seed):
    try:
        import torch
        from diffusers import AutoPipelineForText2Image
    except ImportError:
        sys.exit("local backend needs: pip install torch diffusers transformers accelerate sentencepiece protobuf")
    if not torch.cuda.is_available():
        sys.exit("local backend needs an NVIDIA GPU with CUDA (8 GB+ VRAM recommended).")
    pipe = AutoPipelineForText2Image.from_pretrained(model, torch_dtype=torch.bfloat16)
    pipe.enable_model_cpu_offload()
    fast = "schnell" in model.lower()
    return pipe(prompt=prompt, width=w, height=h, num_inference_steps=steps or (4 if fast else 28),
                guidance_scale=0.0 if fast else 3.5,
                generator=torch.Generator("cuda").manual_seed(seed)).images[0]


def split_panels(img, grid, out_stem: Path, gutter_frac=0.008):
    """Crop an evenly spaced grid into separate panel files."""
    cols, rows = grid
    W, H = img.size
    g = int(W * gutter_frac)
    files = []
    for r in range(rows):
        for c in range(cols):
            box = (c * W // cols + g, r * H // rows + g, (c + 1) * W // cols - g, (r + 1) * H // rows - g)
            f = out_stem.parent / f"{out_stem.name}-panel{r * cols + c + 1}.png"
            img.crop(box).save(f)
            files.append(str(f))
    return files


# ----------------------------------------------------------------- cli

def cmd_init(a):
    CHAR_DIR.mkdir(parents=True, exist_ok=True)
    data = {"name": a.name, "character": a.character.strip().rstrip("."), "outfit": (a.outfit or "").strip().rstrip("."),
            "style": a.style, "seed": a.seed if a.seed is not None else stable_seed(a.character)}
    p = char_path(a.name)
    p.write_text(json.dumps(data, indent=2) + "\n")
    print(p)


def cmd_make(a):
    if a.char:
        char = load_character(a.char)
    elif a.character:
        char = {"name": "adhoc", "character": a.character, "outfit": a.outfit or "", "style": a.style or "ink-semi-real",
                "seed": stable_seed(a.character)}
    else:
        sys.exit("give --char <saved name or json> or --character \"description\"")
    style = a.style or char.get("style") or "ink-semi-real"
    seed = a.seed if a.seed is not None else char.get("seed", stable_seed(char["character"]))

    if a.sheet == "custom":
        panels = [p.strip() for p in (a.panels or "").split(";") if p.strip()]
        lay = layout_for(len(panels))
        if not lay:
            sys.exit("--panels needs 1-6 descriptions separated by ';'")
        grid, size = lay
        sheets = {"custom": {"size": size, "grid": grid, "panels": panels,
                             "layout": f"Character sheet: {len(panels)} equal panels in a {grid[0]}-by-{grid[1]} grid separated by thin light-grey gutters" if len(panels) > 1 else "Single portrait, centered"}}
    elif a.sheet == "all":
        sheets = SHEETS
    else:
        sheets = {a.sheet: SHEETS[a.sheet]}

    model = a.model or ("black-forest-labs/FLUX.1-dev" if a.backend == "space" else "black-forest-labs/FLUX.1-schnell")
    out = Path(a.out)
    for key, sheet in sheets.items():
        prompt = build_prompt(char, sheet, style, a.extra)
        w, h = sheet["size"]
        if a.dry_run:
            print(f"# sheet={key} style={style} size={w}x{h} seed={seed} backend={a.backend} model={model}\n\n{prompt}\n")
            continue
        print(f"Generating {key} sheet ({w}x{h}, seed {seed})...", file=sys.stderr)
        img = (run_space if a.backend == "space" else run_local)(prompt, model, w, h, a.steps, seed)
        out.mkdir(parents=True, exist_ok=True)
        stem = out / f"{char['name']}-{key}-{dt.datetime.now():%Y%m%d-%H%M%S}"
        img.save(f"{stem}.png")
        meta = {"character": char, "sheet": key, "style": style, "seed": seed, "size": [w, h], "model": model, "prompt": prompt}
        if a.split and tuple(sheet["grid"]) != (1, 1):
            meta["panels"] = split_panels(img, tuple(sheet["grid"]), stem)
        Path(f"{stem}.json").write_text(json.dumps(meta, indent=2))
        print(f"{stem}.png")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)

    i = sub.add_parser("init", help="save a reusable character")
    i.add_argument("--name", required=True)
    i.add_argument("--character", required=True, help="face, hair, glasses, facial hair, age, skin tone, build")
    i.add_argument("--outfit", help="clothing and accessories, kept identical in every sheet")
    i.add_argument("--style", choices=STYLES, default="ink-semi-real")
    i.add_argument("--seed", type=int)
    i.set_defaults(fn=cmd_init)

    m = sub.add_parser("make", help="generate sheets")
    m.add_argument("--char", help="saved character name or path to its json")
    m.add_argument("--character", help="one-off description instead of --char")
    m.add_argument("--outfit")
    m.add_argument("--sheet", choices=[*SHEETS, "all", "custom"], default="expressions")
    m.add_argument("--panels", help="custom sheet: 1-6 panel descriptions separated by ';'")
    m.add_argument("--style", choices=STYLES)
    m.add_argument("--extra", help="extra details appended to the prompt")
    m.add_argument("--seed", type=int, help="default: the character's saved seed")
    m.add_argument("--backend", choices=["space", "local"], default="space")
    m.add_argument("--model")
    m.add_argument("--steps", type=int)
    m.add_argument("--split", action="store_true", help="also save each panel as its own PNG")
    m.add_argument("--out", default="charsheet-out")
    m.add_argument("--dry-run", action="store_true")
    m.set_defaults(fn=cmd_make)

    a = ap.parse_args()
    a.fn(a)


if __name__ == "__main__":
    main()
