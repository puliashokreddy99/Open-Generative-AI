#!/usr/bin/env python3
"""Mythic Epic Art: cinematic anime key art of Indian epic heroes and deities.

Free backends only, open-source models:
  space  free Hugging Face Space (ZeroGPU) running FLUX.1-dev, using your free daily GPU quota (default)
  hf     Hugging Face Inference Providers (uses monthly HF credits; free accounts get very few)
  local  your own NVIDIA GPU with diffusers (unlimited, no account needed)

  python generate.py --subject "Lord Krishna ..." --hero-look off --mood divine-calm --aspect 9:16
  python generate.py --dry-run --subject "..."        # print the prompt only

Env: HF_TOKEN (space/hf backends; a free read token is enough). In Claude cloud sessions the
network proxy injects it, so any placeholder works.
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import sys
from pathlib import Path

# ----------------------------------------------------------------- style

STYLE = (
    "Cinematic anime key visual, high-budget anime film still, highly detailed 2D anime illustration "
    "with painterly digital rendering, crisp clean line art, cel shading blended with soft painted gradients, "
    "dramatic volumetric lighting, glowing light bloom, depth of field, epic scale, masterpiece, best quality."
)
HERO_LOOK = (
    "Indian epic hero: jet-black wind-swept hair tied in a topknot, short beard, glowing amber eyes, "
    "muscular bronze-skinned torso with heroic anatomy, ivory dhoti and angavastram, rudraksha bead mala, gold armlets."
)
GENERIC_LOOK = (
    "Indian epic mythology aesthetic, glowing eyes, heroic proportions, ornate traditional gold jewellery and flowing silk drapery."
)
BACKGROUND = (
    "Background: desaturated cool blue-grey sky with misty Himalayan peaks and drifting clouds, atmospheric perspective, "
    "soft painted background."
)
LIGHTING = (
    "Lighting: warm golden rim light and glow cast by the divine weapon, cool ambient fill, embers and sparks drifting in the air, "
    "strong color contrast of cool background versus warm saturated gold and orange focal glow, dynamic diagonal composition."
)
AVOID = (
    "Avoid: photorealism, 3D render, plastic CGI look, chibi, childish or simple drawing, flat colors, text, watermark, "
    "extra fingers, deformed hands, duplicated weapons, cluttered background."
)

MOODS = {
    "fury": "snarling expression with gritted bared teeth, furrowed heavy brow, eyes blazing with amber light",
    "resolve": "set jaw, narrowed focused eyes glowing, calm deadly concentration",
    "sorrow": "grief-stricken expression, tears catching golden light, brow knotted",
    "divine-calm": "serene divine expression, gentle half-closed glowing eyes, faint knowing smile, aura of stillness and power",
    "war-cry": "mouth open in a roaring war cry, veins on neck and temple, eyes flaring bright gold",
}
PALETTES = {
    "gold-fire": "the divine weapon is ornate gold glowing from within with swirling engraved filigree, blazing with orange fire",
    "blue-divine": "the divine weapon is ornate pale gold and sapphire, crackling with blue-white celestial energy",
    "crimson-war": "the divine weapon is ornate dark gold with red-hot glowing engravings, wreathed in crimson fire",
    "dusk-saffron": "the divine weapon is ornate gold catching saffron sunset light, lit with saffron flame",
}
SHOTS = {
    "closeup": "dramatic close-up from chest up, weapon thrust toward the viewer with extreme foreshortening, character fills the frame",
    "medium": "medium shot from the waist up, low camera angle, the whole weapon visible, strong diagonal action line, clear hands",
    "wide": "wide heroic shot, full figure against vast misty mountains and sky, glowing weapon still the focal point",
}
ASPECTS = {"16:9": (1344, 768), "9:16": (768, 1344), "1:1": (1024, 1024), "4:5": (896, 1120), "3:2": (1216, 832), "21:9": (1536, 640)}

DEFAULT_SPACE = "black-forest-labs/FLUX.1-dev"
DEFAULT_HF_MODEL = "black-forest-labs/FLUX.1-dev"
DEFAULT_LOCAL_MODEL = "black-forest-labs/FLUX.1-schnell"


def sentence(s: str) -> str:
    s = s.strip()
    return s if s.endswith((".", "!", "?")) else s + "."


# Second preset, copied from a user-supplied character sheet: clean semi-realistic comic portraits.
INK_PORTRAIT = {
    "style": (
        "Semi-realistic digital comic illustration in a graphic-novel / editorial character-art style: "
        "clean confident black ink line art with varied line weight, fine ink hatching for stubble, eyebrows and "
        "individual hair strands, flat cel shading with soft airbrushed gradients, warm golden-tan skin with peach "
        "highlights and soft brown shadows, realistic anatomy and proportions, expressive but natural facial expression, "
        "matte finish, muted earthy palette."
    ),
    "background": "Plain flat neutral warm-grey studio background, no scenery.",
    "lighting": "Soft even front studio lighting, gentle shadows under the chin and hair, no dramatic light effects.",
    "avoid": (
        "Avoid: photorealism, photograph, 3D render, anime or manga eyes, chibi, glowing effects, heavy texture, "
        "busy background, text, watermark, extra fingers, deformed hands."
    ),
    "shots": {
        "closeup": "Head-and-shoulders portrait, centered, facing the viewer",
        "medium": "Waist-up portrait, centered",
        "wide": "Full-body standing pose, centered, whole figure visible from head to shoes",
        "sheet": "Character design sheet with several panels of the same character on a grey background, consistent design in every panel",
    },
}
STYLE_PRESETS = ["mythic-anime", "ink-portrait"]


def build_prompt(subject, mood="fury", palette="gold-fire", shot="closeup", extra=None, hero_look=True,
                 style="mythic-anime") -> str:
    if style == "ink-portrait":
        shot_text = INK_PORTRAIT["shots"].get(shot, INK_PORTRAIT["shots"]["closeup"])
        parts = [sentence(subject), sentence(shot_text), INK_PORTRAIT["style"], INK_PORTRAIT["background"],
                 INK_PORTRAIT["lighting"], sentence(extra) if extra else "", INK_PORTRAIT["avoid"]]
        return " ".join(p for p in parts if p)
    if shot == "sheet":
        shot = "medium"
    parts = [
        sentence(subject),
        sentence(MOODS[mood][0].upper() + MOODS[mood][1:]),
        sentence(SHOTS[shot][0].upper() + SHOTS[shot][1:]),
        STYLE,
        HERO_LOOK if hero_look else GENERIC_LOOK,
        sentence(PALETTES[palette][0].upper() + PALETTES[palette][1:]),
        BACKGROUND,
        LIGHTING,
        sentence(extra) if extra else "",
        AVOID,
    ]
    return " ".join(p for p in parts if p)


# ----------------------------------------------------------------- backends

def hf_token() -> str:
    return os.environ.get("HF_TOKEN") or os.environ.get("HUGGING_FACE_HUB_TOKEN") or "hf_proxyinjected"


def run_space(prompt, space, width, height, steps, seed):
    from gradio_client import Client
    from PIL import Image

    client = Client(space, headers={"Authorization": f"Bearer {hf_token()}"}, verbose=False)
    try:
        result, used_seed = client.predict(
            prompt, seed if seed is not None else 0, seed is None, width, height, 3.5, steps or 28,
            api_name="/infer",
        )
    except Exception as e:  # quota / queue errors come back as AppError text
        if "ZeroGPU" in str(e) or "quota" in str(e).lower():
            sys.exit(f"Free GPU quota used up for now: {e}\nTry again later (it refills daily), or use --backend local.")
        raise
    path = result["path"] if isinstance(result, dict) else result
    print(f"seed: {int(used_seed)}", file=sys.stderr)
    return Image.open(path).convert("RGB")


def run_hf(prompt, model, width, height, steps, seed, provider):
    from huggingface_hub import InferenceClient

    client = InferenceClient(provider=provider, api_key=hf_token())
    kwargs = dict(model=model, width=width, height=height)
    if steps:
        kwargs["num_inference_steps"] = steps
    if seed is not None:
        kwargs["seed"] = seed
    return client.text_to_image(prompt, **kwargs)


def run_local(prompt, model, width, height, steps, seed):
    try:
        import torch
        from diffusers import AutoPipelineForText2Image
    except ImportError:
        sys.exit("local backend needs: pip install torch diffusers transformers accelerate sentencepiece protobuf")
    if not torch.cuda.is_available():
        sys.exit("local backend needs an NVIDIA GPU with CUDA (8 GB+ VRAM recommended).")
    pipe = AutoPipelineForText2Image.from_pretrained(model, torch_dtype=torch.bfloat16)
    pipe.enable_model_cpu_offload()  # fits 8-12 GB cards
    gen = torch.Generator("cuda").manual_seed(seed) if seed is not None else None
    is_schnell = "schnell" in model.lower()
    return pipe(
        prompt=prompt, width=width, height=height,
        num_inference_steps=steps or (4 if is_schnell else 28),
        guidance_scale=0.0 if is_schnell else 3.5,
        generator=gen,
    ).images[0]


# ----------------------------------------------------------------- cli

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--subject", required=True, help="who / what / action; style words are added for you")
    ap.add_argument("--style", choices=STYLE_PRESETS, default="mythic-anime",
                    help="mythic-anime = glowing-weapon epic key art; ink-portrait = clean semi-realistic comic character art "
                         "(ignores --mood/--palette/--hero-look; put the expression in --subject)")
    ap.add_argument("--mood", choices=MOODS, default="fury")
    ap.add_argument("--palette", choices=PALETTES, default="gold-fire")
    ap.add_argument("--shot", choices=[*SHOTS, "sheet"], default="closeup", help="sheet = multi-panel character sheet (ink-portrait)")
    ap.add_argument("--hero-look", choices=["on", "off"], default="on",
                    help="on = topknot/beard/bare torso hero; off for Krishna, heroines, Hanuman, armoured characters")
    ap.add_argument("--extra", help="extra details appended to the prompt")
    ap.add_argument("--aspect", choices=ASPECTS, default="16:9")
    ap.add_argument("--backend", choices=["space", "hf", "local"], default="space")
    ap.add_argument("--model", help=f"default: {DEFAULT_SPACE} (space) / {DEFAULT_HF_MODEL} (hf) / {DEFAULT_LOCAL_MODEL} (local)")
    ap.add_argument("--provider", default="auto", help="hf inference provider (auto, fal-ai, wavespeed, ...)")
    ap.add_argument("--steps", type=int)
    ap.add_argument("--seed", type=int)
    ap.add_argument("--out", default="mythic-out")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()

    prompt = build_prompt(a.subject, a.mood, a.palette, a.shot, a.extra, a.hero_look == "on", a.style)
    model = a.model or {"space": DEFAULT_SPACE, "hf": DEFAULT_HF_MODEL, "local": DEFAULT_LOCAL_MODEL}[a.backend]
    w, h = ASPECTS[a.aspect]
    if a.dry_run:
        print(f"# backend={a.backend} model={model} size={w}x{h}\n\n{prompt}")
        return

    print(f"Generating {w}x{h} with {model} ({a.backend})...", file=sys.stderr)
    if a.backend == "space":
        img = run_space(prompt, model, w, h, a.steps, a.seed)
    elif a.backend == "hf":
        img = run_hf(prompt, model, w, h, a.steps, a.seed, a.provider)
    else:
        img = run_local(prompt, model, w, h, a.steps, a.seed)

    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    stem = "mythic-" + dt.datetime.now().strftime("%Y%m%d-%H%M%S")
    path = out / f"{stem}.png"
    img.save(path)
    (out / f"{stem}.json").write_text(json.dumps({**vars(a), "model": model, "size": [w, h], "prompt": prompt}, indent=2))
    print(path)


if __name__ == "__main__":
    main()
