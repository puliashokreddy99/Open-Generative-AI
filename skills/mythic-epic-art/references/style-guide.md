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

## 6. Prompt template

```
{SUBJECT}. {MOOD_FACE}. {SHOT}.
Stylized 2.5D digital painting, premium animated-series key art, painterly cel shading with visible
brush strokes, hand-painted textures, sharp readable silhouettes, minimal linework.
Indian epic mythology aesthetic: jet-black wind-swept hair tied in a topknot, short beard, glowing
amber eyes, bare muscular bronze-skinned torso with stylized heroic anatomy, ivory dhoti and
angavastram, rudraksha bead mala, gold armlets.
{PALETTE_WEAPON}. Fire igniting at the arrowhead, embers and sparks, soft light bloom.
Background: desaturated cool blue-grey sky with misty Himalayan peaks, atmospheric perspective,
simplified painterly background.
Lighting: warm motivated light from the divine weapon, cool ambient fill, rim light on hair and shoulders.
Color contrast of cool background versus warm saturated gold and orange focal glow.
Dramatic foreshortening, dynamic diagonal composition, cinematic framing, high detail on face,
hands and weapon.
Avoid: photorealism, 3D render, plastic CGI skin, chibi or flat anime style, text, watermark,
extra fingers, deformed hands, duplicated arrows, cluttered background.
```

(Most current models ignore a separate negative prompt field, so the "Avoid" line lives in the
prompt.)

## 7. Example subjects

1. `A fierce bearded archer with a topknot drawing a colossal glowing golden bow, flaming arrow aimed straight at the viewer`
2. `Karna in golden kavacha armour and glowing kundala earrings, drawing the Vijaya bow at sunset on the Kurukshetra battlefield`
3. `Eklavya alone in a misty forest clearing, drawing a simple bamboo bow that glows with golden light, eyes closed in focus`
4. `Parashurama raising a blazing golden axe, ash-smeared skin, storm clouds over snowy peaks`
5. `Bhishma lying on a bed of arrows, serene, golden light rising from the arrows into a dawn sky` (`--mood divine-calm --shot wide`)
6. `An original warrior-sage with a trident wreathed in blue lightning, standing on a glacier` (`--palette blue-divine`)

## 8. Fixing drift

| Problem | Add to `--extra` |
|---|---|
| Too photoreal | `stylized painted illustration, not a photograph, painterly brush strokes` |
| Too flat / anime | `volumetric painterly shading, 2.5D depth, mature proportions` |
| Plastic 3D look | `hand-painted textures, matte skin, no subsurface CGI gloss` |
| Bow not glowing | `the bow emits strong golden light and is the brightest object in the frame` |
| Background too busy | `minimal hazy background, soft focus mountains, large negative space of sky` |
| Hands broken | `clear anatomically correct hands gripping the bow and string` (or switch `--shot medium`) |
| Face too calm | `snarling with gritted teeth, furrowed brow, veins on temple` |

## 9. Motion presets (image → video)

| Preset | Motion prompt idea |
|---|---|
| `draw-release` | Slowly pulls the string tighter, flames build on the arrowhead, then releases — arrow streaks toward camera with a burst of embers |
| `ignite` | Arrowhead bursts into flame, fire runs along the shaft, glow pulses through the bow's filigree, eyes flare brighter |
| `breathing-hold` | Holds the draw; subtle breathing, hair and cloth stir in wind, embers drift, bow glow pulses |
| `orbit` | Slow cinematic push-in and slight orbit around the hero, parallax on mountains, embers drift |
| `wind` | Strong mountain wind whips hair and cloth, mist rolls past the peaks, steady draw |

Always end motion prompts with "maintain the original painterly style, colors and character design"
so the video model doesn't drift to 3D.
