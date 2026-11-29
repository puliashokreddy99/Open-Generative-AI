# Mythic Epic Art — Style Guide

Breakdown of the reference look (glowing-golden-bow archer, "His quiver never ran empty") so prompts,
reviews and fixes all use the same vocabulary.

## 1. Rendering

| Aspect | Description | Prompt words |
|---|---|---|
| Medium | Digital painting that *looks* hand-painted over cel-shaded forms | `stylized 2.5D digital painting`, `painterly cel shading`, `visible brush strokes`, `hand-painted textures` |
| Finish | Animated-feature key art, sharp silhouettes, soft painted gradients inside shapes | `premium animated series key art`, `concept art`, `cinematic key frame` |
| Lines | Mostly lineless; edges defined by value + colour changes, occasional dark accent lines on face | `minimal linework`, `shape-driven` |
| Detail | High on face, hands, weapon; low on background | `focal detail on face and weapon`, `simplified painterly background` |

## 2. Character design

- **Face:** angular jaw, strong cheekbones, heavy furrowed brow, flared nostrils, gritted bared teeth,
  short thick beard. Eyes glow **amber-gold** with a hot pupil highlight — the signature.
- **Hair:** jet-black, thick, wind-whipped loose strands; tied high in a **topknot / jata bun**.
- **Body:** bare, heroic, stylized anatomy (big deltoids, defined abs and forearms), warm bronze skin
  with orange bounce light from the fire.
- **Costume:** ivory/white dhoti or angavastram draped over one shoulder, **rudraksha bead mala**
  across the chest, gold armlets. Minimal — the bow is the costume's centerpiece.
- **Weapon:** massive ornate **golden divine bow** — glowing gold with swirling engraved filigree,
  tips like polished crystal/blade, inner light. Arrow shaft dark wood, head **igniting in flame**.

## 3. Color script

```
Background  : #8E9DB5 → #5C6A82  cool blue-grey sky, misty peaks (desaturated)
Mid shadows : #2B2530  warm-dark violet shadows on skin
Skin        : #A8653A → #D58A4F  bronze with orange fire bounce
Gold glow   : #F7D774 → #FFF3B0  bow + arrowhead core
Fire        : #FF7A1A → #FFC94A  flames, embers
Cloth       : #E9E4D8  off-white, cool-shadowed
```

Rule: **the only saturated, warm, high-value area is the weapon + fire + eyes.** Everything else
supports it.

## 4. Lighting

- Key light = the **divine weapon / fire itself** (motivated, warm, from below/front).
- Fill = cool ambient skylight from the background.
- Rim light on shoulder and hair edges.
- Bloom / glow around golden surfaces; embers and small sparks drifting.

## 5. Composition

- **Close-up hero shot**, chest-up, character fills 60–80% of frame.
- Bow drawn toward the viewer with **strong foreshortening** — arrow tip nearly touching the lens.
- Strong diagonal: bowstring vertical line + arrow horizontal = cross-shaped tension.
- Background: low horizon, distant snowy mountains, haze.

## 6. Prompt structure

`scripts/generate.py` assembles prompts in this order. Models weight early words most, so the
subject goes first:

1. **Subject**: who, the divine object and the action (yours).
2. **Mood**: face and emotion (`--mood`).
3. **Shot**: framing and camera (`--shot`).
4. **Style block**: cinematic anime key visual, a high-budget anime film still, crisp line art, cel
   shading blended with painted gradients, volumetric light.
5. **Look block**: the hero look from the reference (`--hero-look on`), or a generic epic look.
6. **Weapon/palette**: the colour of the divine glow (`--palette`).
7. **Background + lighting**: cool misty peaks; warm rim light from the weapon; embers.
8. **Extra**: your additions (`--extra`).
9. **Avoid line**: FLUX has no negative prompt, so the things to avoid live in the prompt.

## 7. Writing good subjects

- Name the figure **and** describe them. The model may not know the iconography, so state blue skin,
  peacock feather, kavacha armour and so on explicitly.
- Give one physical action with clear hands, such as "balanced above his raised right index finger"
  or "drawing the bow to full draw".
- Put the focal object's brightness in `--extra`: "the chakra is the brightest object in the frame".
- Keep it to 1–2 sentences. The style blocks already add about 150 words.

## 8. Iconography quick reference

| Figure | Must-have details |
|---|---|
| Krishna | Blue skin, peacock feather, gold mukut, flute, yellow pitambara, vaijayanti garland; optional Sudarshana Chakra |
| Arjuna | Gandiva bow (golden, glowing), topknot, quiver, chariot banner with Hanuman |
| Karna | Golden kavacha armour and kundala earrings, Vijaya bow, sun motif behind |
| Rama | Green or dark-blue skin, Kodanda bow, crown, calm resolve |
| Shiva | Ash-blue skin, jata with crescent moon and Ganga, trident, serpent, third eye, rudraksha |
| Hanuman | Vermilion/orange body, gada (mace), crown, tail |

## 9. Fixing drift

| Problem | Add to `--extra` / change |
|---|---|
| Too realistic / 3D | `flat anime cel shading, bold clean outlines, 2D hand-drawn anime, not 3D` |
| Too flat / cartoony | `detailed painterly lighting, volumetric god rays, rich textures` |
| Weapon not glowing | `the weapon emits intense golden light and is the brightest object in the frame` |
| Background too busy | `minimal hazy background, soft focus mountains, large negative space of sky` |
| Broken hands / bowstring | Re-run with another `--seed`, or use `--shot medium` |
| Wrong iconography | Spell it out in the subject (colours, objects, clothing) |
| Face too calm | `snarling with gritted teeth, furrowed brow, veins on temple` |

Keep the seed when you only tweak wording, so you can compare like for like.
