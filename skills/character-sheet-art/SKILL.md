---
name: character-sheet-art
description: Generate consistent character sheets for an original character — portrait, 6-panel expression grid, 3-panel emotion strip, front/side/back turnaround, or custom panels — in a semi-realistic inked graphic-novel style (or anime cel style). Saves characters as reusable JSON so every sheet shows the same person. Free only: open-source FLUX on a free Hugging Face ZeroGPU Space, or the user's own GPU. Use when the user wants character sheets, expression sheets, turnarounds, a recurring character for comics/reels/stories, or images "like these" character sheets.
---

# Character Sheet Art

`scripts/charsheet.py` draws **every panel of a sheet in one image**, so the face, hair, glasses and
clothes match across panels. A saved character (`characters/<name>.json`, holding the description,
outfit, style and fixed seed) keeps different sheets consistent with each other.

## Sheets

| `--sheet` | Layout | Size |
|---|---|---|
| `portrait` | Single waist-up portrait | 896×1120 |
| `expressions` | 3×2 grid of head-and-shoulders panels: neutral, side glance, smile, angry, thinking (hand on chin), surprised | 1536×1024 |
| `emotions` | 3 tall panels: sad, crying, stressed (hand on neck) | 1536×1024 |
| `turnaround` | Full body front / side / back, hands in pockets | 1536×1024 |
| `custom` | 1–6 panels you describe: `--panels "laughing; waving; typing on a laptop"` | auto |
| `all` | portrait + expressions + emotions + turnaround | 4 runs |

`--split` also saves each panel as its own PNG, for reels, stickers or thumbnails.

## Workflow

```bash
pip install gradio_client pillow

# 1. Save the character once. Be specific: hair length/parting, glasses shape, facial hair, skin, build, outfit.
python skills/character-sheet-art/scripts/charsheet.py init --name ravi \
  --character "a young Indian man in his late twenties with thick messy wavy black hair covering his ears, parted in the middle, round black-rimmed glasses, thin mustache and short patchy stubble, warm tan skin, slim build" \
  --outfit "a plain olive-green long-sleeve crew-neck t-shirt, dark-wash blue jeans, white sneakers and a black wristwatch"

# 2. Check the prompt, then generate
python skills/character-sheet-art/scripts/charsheet.py make --char ravi --sheet expressions --dry-run
python skills/character-sheet-art/scripts/charsheet.py make --char ravi --sheet expressions --split
```

Claude: after each sheet, Read the PNG and check (1) the same face in every panel, (2) the style
matches the preset, (3) each panel shows the asked expression, and (4) hands look right. Fix one
thing at a time; each run uses free GPU quota.

## Styles

- `ink-semi-real` (default): realistic adult face and anatomy painted digitally, thin inked outlines,
  hatching for stubble and hair strands, warm golden-tan skin, muted earthy palette, plain grey
  background.
- `anime-cel`: an anime production model sheet.

Override per run with `--style`, or save one on the character.

## Backends (free)

- `space` (default): the free Hugging Face Space `black-forest-labs/FLUX.1-dev` on ZeroGPU. Needs a
  free HF read token (`HF_TOKEN`). In Claude cloud sessions the proxy injects it, and
  `black-forest-labs-flux-1-dev.hf.space` must be allowed with the token saved for it. There's a free
  daily GPU quota, and each sheet costs one run.
- `local`: your own NVIDIA GPU (8 GB+), `pip install torch diffusers transformers accelerate sentencepiece protobuf`.
  Unlimited.

## Known limits (tested)

- **Consistency within a sheet works:** the same face, hair, glasses and shirt in all panels.
- **FLUX drifts cartoony on multi-panel prompts**, with bigger eyes and simplified shading, even with
  "realistic" wording. Single portraits stay closer to the semi-real style.
- **Text alone can't lock a real person's exact face**, and a small fake signature sometimes appears
  in a corner. For an exact match to an existing sheet, use a reference-image model such as
  FLUX.1 Kontext. That's not built in yet.
- Only make sheets of original characters, or of people who have agreed to it.

## Sheets to reel (video, free)

`scripts/sheet2reel.py` turns sheets into a vertical 1080×1920 MP4. It needs only Pillow, numpy and
ffmpeg: no AI, no GPU and no quota. It cuts each sheet into panels at the detected divider lines and
plays them as a montage. Each shot gets a slow push-in and a punch-in on the cut, with a shake on
angry, crying and surprised beats. It adds labels, film grain, a whoosh plus low pulse on every cut,
and an end card.

```bash
python skills/character-sheet-art/scripts/sheet2reel.py --portrait portrait.png \
  --expressions expressions.png --emotions emotions.png --turnaround turnaround.png \
  --duration 10 --out reel.mp4
```

Any subset of sheets works. Grids default to 3x2 / 3x1 / 3x1; override with `--expressions-grid` and
similar. Other options: `--title`, `--fade 0.12` (crossfades instead of hard cuts), `--no-audio`.
This is motion-graphics animation of still panels, not AI character motion.
