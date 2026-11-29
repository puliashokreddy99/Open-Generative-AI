---
name: mythic-epic-art
description: Generate images and short animated clips in a "mythic epic" painterly look — stylized 2.5D digital painting of Indian epic / mythological heroes (archers, warriors, sages, deities) with glowing golden divine weapons, fire VFX, intense amber eyes, and cool misty mountain backdrops. Use when the user asks for art "in this style", Mahabharata/Ramayana-style hero art, epic archer/warrior key art, mythological anime reels, or wants to restyle a photo or character into this look. Generates via MuAPI (nano-banana-pro by default) and can animate the still into a reel with an image-to-video model.
---

# Mythic Epic Art

A reusable recipe for one specific look: **painterly, cel-shaded 2.5D key art of mythological heroes** —
the kind used for "divine archer" reels. Think premium animated-series key frame, not anime screenshot
and not photoreal.

## When to use

- "Make art in this style" with a reference like a glowing-bow archer / epic warrior.
- Hero shots of characters from Indian epics (Arjuna, Karna, Rama, Bhishma, Eklavya, Hanuman, Parashurama…)
  or original mythic characters in the same visual language.
- Restyling a user's photo/character into this look (use `--ref`).
- Turning a still into a short 9:16 or 16:9 reel (use `--animate`).

## How to work

1. **Pin the subject.** Who, what weapon/artifact, what emotional beat (fury, resolve, grief, calm before
   battle), and what moment (drawing the bow, release, kneeling, roaring). If the user gave only a vague
   idea, pick a strong single moment yourself — this style lives on one decisive gesture.
2. **Build the prompt with the script** (or by hand from `references/style-guide.md`). The script wraps
   the subject in the style block so every image stays on-model. Always run `--dry-run` first if you
   are composing a non-trivial subject, and read the prompt back.
3. **Generate.** Default: `nano-banana-pro`, `16:9`, `2k`. Use `9:16` for Reels/Shorts framing.
4. **Check the result against the checklist** below. Regenerate with a tweaked `--extra` rather than
   rewriting the whole style block.
5. **Optionally animate** with `--animate` (Kling 2.6 Pro I2V) using the motion presets.

## Script

`scripts/mythic-art.mjs` — Node 18+, no dependencies. Needs `MUAPI_API_KEY` (except `--dry-run`).

```bash
# Preview the exact prompt that will be sent (no API call, no key needed)
node skills/mythic-epic-art/scripts/mythic-art.mjs --dry-run \
  --subject "a fierce bearded archer with a topknot drawing a glowing golden bow, flaming arrow nocked"

# Generate a 16:9 still
MUAPI_API_KEY=... node skills/mythic-epic-art/scripts/mythic-art.mjs \
  --subject "Karna in golden armour and kundala earrings, drawing the Vijaya bow" \
  --mood fury --aspect 16:9 --resolution 2k --out ./out

# Reels framing + animate into a 5s clip
MUAPI_API_KEY=... node skills/mythic-epic-art/scripts/mythic-art.mjs \
  --subject "Arjuna on a cliff edge, Gandiva drawn, arrow igniting" \
  --aspect 9:16 --animate --motion draw-release --out ./out

# Restyle a reference image (public URL) into this look
MUAPI_API_KEY=... node skills/mythic-epic-art/scripts/mythic-art.mjs \
  --ref https://example.com/me.jpg --subject "the person as an epic archer, keep their face" --out ./out
```

| Flag | Default | Notes |
|---|---|---|
| `--subject` | required | Who/what/action. Keep style words out — the script adds them. |
| `--mood` | `fury` | `fury`, `resolve`, `sorrow`, `divine-calm`, `war-cry` — swaps expression + lighting cues. |
| `--palette` | `gold-fire` | `gold-fire`, `blue-divine`, `crimson-war`, `dusk-saffron` — swaps the weapon glow / accent color. |
| `--shot` | `closeup` | `closeup` (chest-up, weapon foreshortened), `medium`, `wide` (hero small against mountains). |
| `--hero-look` | `on` | `on` adds the reference hero's look (topknot, beard, bare torso, dhoti, rudraksha). Use `off` for heroines, Hanuman, elders, armoured characters — describe them in `--subject`. |
| `--extra` | — | Extra details appended (e.g. "rain", "broken chariot wheel behind him"). |
| `--aspect` | `16:9` | Any ratio nano-banana-pro accepts (`9:16`, `4:5`, `21:9`…). |
| `--resolution` | `2k` | `1k`, `2k`, `4k`. |
| `--model` | `nano-banana-pro` | Any MuAPI text-to-image endpoint that takes `prompt` + `aspect_ratio`. |
| `--ref` | — | Public image URL(s), comma-separated; switches to `nano-banana-pro-edit`. |
| `--animate` | off | Runs image-to-video on the result. |
| `--motion` | `draw-release` | `draw-release`, `ignite`, `breathing-hold`, `orbit`, `wind`. |
| `--video-model` | `kling-v2.6-pro-i2v` | Any MuAPI I2V endpoint taking `image_url` + `prompt`. |
| `--duration` | `5` | Seconds (5 or 10 for Kling 2.6). |
| `--out` | `./mythic-out` | Where files + `prompt.txt` + `result.json` are saved. |
| `--dry-run` | off | Print the prompt(s) and exit. |

## Style checklist (what makes it read as *this* style)

- [ ] **Rendering:** painterly 2.5D — clean cel-shaded shapes with visible brush texture on top; not glossy 3D, not flat anime.
- [ ] **Face:** angular, heavy brow, gritted teeth or set jaw, **glowing amber/gold eyes**, thick dark lashes/brows.
- [ ] **Hair:** jet-black, wild strands, **topknot / jata bun**, beard or stubble.
- [ ] **Costume:** bare muscular torso with defined, stylized anatomy; white/ivory dhoti or angavastram; **rudraksha bead mala**; gold ornaments.
- [ ] **Hero object:** oversized ornate **golden bow/weapon with glowing filigree**, crystalline or blade-like tips.
- [ ] **VFX:** fire igniting at the arrow/hands, embers, light bloom — the warmest, most saturated thing in frame.
- [ ] **Background:** desaturated cool blue-grey sky, soft misty Himalayan peaks, low detail, atmospheric perspective.
- [ ] **Color script:** cool background vs. warm gold/orange focal glow; skin warm bronze.
- [ ] **Composition:** dramatic foreshortening toward camera, diagonal action line (bowstring / arrow), hero fills frame.

If a result drifts (too photoreal, too "anime", plastic 3D, muddy background, no glow), see
**Fixing drift** in `references/style-guide.md`.

## Respectful depiction

These are figures of living faith for many people. Keep depictions heroic and dignified; avoid
sexualizing deities or putting them in mocking contexts. If the user wants an original character,
prefer that over a named deity when the request is comedic.
