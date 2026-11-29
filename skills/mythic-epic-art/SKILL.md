---
name: mythic-epic-art
description: Generate cinematic anime key art of Indian epic / mythological heroes and deities (Krishna, Arjuna, Karna, Rama, Shiva, Hanuman…) in a fixed "mythic epic" style — glowing golden divine weapons, fire and embers, intense glowing eyes, dramatic close-ups, cool misty mountain skies. Free only: open-source models (FLUX.1-dev) on a free Hugging Face Space GPU, or on the user's own GPU. No paid AI services. Use when the user asks for art "in this style", mythological hero / divine archer / chakra / trident art, or a reel or poster frame of an epic character.
---

# Mythic Epic Art: cinematic anime, free

One script, `scripts/generate.py`, wraps the user's subject in a fixed style prompt and sends it to a
**free, open-source** image model. Examples: `examples/krishna.png`, `examples/arjuna.png`.

## Backends (all free)

| `--backend` | Runs on | Needs | Limits |
|---|---|---|---|
| `space` (default) | Hugging Face Space `black-forest-labs/FLUX.1-dev` on free ZeroGPU | Free HF account + a read token (`HF_TOKEN`) | Free daily GPU quota, roughly a handful of images per day; refills daily |
| `local` | The user's own NVIDIA GPU (diffusers, FLUX.1-schnell by default) | 8 GB+ VRAM, `pip install torch diffusers transformers accelerate sentencepiece protobuf` | Unlimited |
| `hf` | HF Inference Providers | HF credits | Free accounts get very little; usually fails with "purchase credits" |

Install the client for the default backend: `pip install gradio_client pillow`.

**Claude cloud sessions:** the proxy injects the token for `huggingface.co` and for the Space host
`black-forest-labs-flux-1-dev.hf.space`. Both hosts must be allowed in the environment's network
settings and have the HF token saved as a network secret. No `HF_TOKEN` variable is needed. If you
switch to another Space with `--model`, its `<owner>-<name>.hf.space` host needs the same setup.

## Workflow

1. **Pin the subject and one decisive moment**: who, the divine object, the action and the emotion.
   Use 9:16 for reels and 16:9 for posters.
2. **Dry-run** to read the full prompt:
   ```bash
   python skills/mythic-epic-art/scripts/generate.py --dry-run --subject "..."
   ```
3. **Generate**:
   ```bash
   # Arjuna, like the reference reel
   python skills/mythic-epic-art/scripts/generate.py --aspect 9:16 --mood fury --shot closeup \
     --subject "Arjuna drawing the colossal glowing golden Gandiva bow to full draw, a flaming arrow aimed straight at the viewer"

   # Krishna: --hero-look off so he doesn't get the topknot/beard default
   python skills/mythic-epic-art/scripts/generate.py --aspect 9:16 --hero-look off --mood divine-calm --shot medium \
     --subject "Lord Krishna with luminous blue skin, peacock feather in his golden crown, yellow pitambara, vaijayanti garland, the Sudarshana Chakra blazing with golden fire above his raised right index finger" \
     --extra "The Sudarshana Chakra is the brightest object in the frame"
   ```
4. **Look at the result** (Claude: Read the PNG) and check it against the checklist. Fix with
   `--extra` or a new `--seed`; see *Fixing drift* in `references/style-guide.md`. Spend quota
   carefully: dry-run first and change one thing at a time.

| Flag | Default | Notes |
|---|---|---|
| `--subject` | required | Who/what/action. Leave out style words; the script adds them |
| `--style` | `mythic-anime` | `mythic-anime` (glowing-weapon epic key art) or `ink-portrait` (clean semi-realistic comic character art: ink line work, stubble hatching, flat cel shading, plain grey background). With `ink-portrait`, describe the expression in `--subject`; `--mood`, `--palette` and `--hero-look` are ignored, and `--shot sheet` makes a multi-panel character sheet |
| `--mood` | `fury` | `fury`, `resolve`, `sorrow`, `divine-calm`, `war-cry` |
| `--palette` | `gold-fire` | `gold-fire`, `blue-divine`, `crimson-war`, `dusk-saffron` |
| `--shot` | `closeup` | `closeup`, `medium`, `wide` |
| `--hero-look` | `on` | `on` = topknot, beard, bare torso, dhoti, rudraksha (the reference hero). `off` for deities with their own iconography, heroines, Hanuman, armoured characters |
| `--extra` | none | Extra details appended to the prompt |
| `--aspect` | `16:9` | `9:16`, `1:1`, `4:5`, `3:2`, `21:9` |
| `--seed` | random | Fix it to compare prompt tweaks |
| `--out` | `mythic-out/` | Saves the PNG plus a `.json` with the prompt and settings |

## Style checklist

- [ ] Anime rendering with crisp line art and cel shading plus painted light; not photoreal, not 3D, not childish
- [ ] Glowing eyes (amber/gold) and a strong, readable expression
- [ ] Hero object: ornate gold with filigree, glowing, fire or energy, the brightest thing in the frame
- [ ] Cool, desaturated blue-grey sky and misty peaks against a warm gold/orange focal glow
- [ ] Embers and sparks; rim light on hair and shoulders
- [ ] Dramatic framing: foreshortening or a low angle, a diagonal line of action, the hero filling the frame
- [ ] Correct iconography (see the style guide)

## Respectful depiction

These are figures of living faith. Keep depictions dignified and true to their iconography; never
sexualise or mock them.
