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

## 6. Drawing recipe (SVG)

How each style trait translates into SVG, in the order you should paint:

| Layer | Technique |
|---|---|
| Sky | `sky()`, a vertical gradient from dark slate at the top to pale haze at the horizon, plus the brush-noise overlay |
| Clouds / mist | Big ellipses with `#bigGlow` blur at 0.2–0.4 opacity, never hard-edged |
| Mountains | `mountains()`: 3+ layers, the far ones lighter and closer to the haze colour, with snow caps only on the far layers |
| Focal halo | `halo()` **before** the figure, so it lights the scene without washing out limbs drawn on top |
| Back cloth / hair | Big silhouettes with `#paintSoft`, plus 2–4 lighter strand strokes (`#3b4366`) |
| Body parts | For each: (1) base shape, (2) hard-edged shadow shape on the side away from the light, (3) optional light shape, (4) warm rim stroke `stroke-width 6–9` with `#blur3`. Group with `filter="url(#paint)"` |
| Anatomy lines | Short curved strokes in the deep shadow colour at 0.45–0.7 opacity (pecs, abs, knuckles), with highlight strokes on the lit side |
| Ornaments | `url(#goldMetal)` fills with `#glow`, red `#c0263a` and green `#2a8a6a` gems, and `#fff3c4` dashed highlights |
| Focal weapon | Gold shape, then `flameRing`, then light swirl arcs (partial circles, decreasing width/opacity), then `embers` clustered around it |
| Face | Draw last so it sits on top: base, shadow side, cheek light, rim; then brows, eyes, nose, lips and tilak as strokes |
| Finish | `embers` (scattered, small) then `finish()` |

## 7. Character anatomy cheats

- **Head:** an oval about 200 × 275 px on a 1080 × 1920 canvas. Eyes sit at 45% of the head's height,
  the nose tip at 70% and the mouth at 82%.
- **Closed serene eyes:** a downward arc (`Q` curve) with two tiny lash ticks at the outer corners and
  a 2 px gold glow line underneath.
- **Fierce eyes:** an almond shape filled with `#ffcf5a`, a dark pupil, a brow pulled into a V, and
  gritted teeth drawn as a pale rectangle with vertical tick lines.
- **Fist with raised index finger:** a rounded-rect fist, 3 knuckle crease strokes, a thumb wrapping
  across the front, and the finger as a capsule. Keep the fingertip **clear of** the weapon it
  balances.
- **Arms:** build them from two tapered quads (upper arm and forearm). Make the elbow overlap and put
  the armband over the join to hide it.
- **Drapery:** one long diagonal band (angavastram) with 2–3 fold strokes in the deep colour and one
  bright edge stroke on the lit side.

## 8. Iconography quick reference

| Figure | Must-have details |
|---|---|
| Krishna | Blue skin, peacock feather, gold mukut, flute, yellow pitambara, vaijayanti garland; optional Sudarshana Chakra |
| Arjuna | Gandiva bow (golden, glowing), topknot, quiver, chariot banner with Hanuman |
| Karna | Golden kavacha armour and kundala earrings, Vijaya bow, sun motif behind |
| Rama | Green or dark-blue skin, Kodanda bow, crown, calm resolve |
| Shiva | Ash-blue skin, jata with crescent moon and Ganga, trident, serpent, third eye, rudraksha |
| Hanuman | Vermilion/orange body, gada (mace), crown, tail |

## 9. Fixing common problems

| Problem | Fix |
|---|---|
| Limb looks grey/washed out | The glow or halo is drawn after it. Move `halo()` before the figure, so only the weapon gets `#glow` |
| Figure looks flat | Add the shadow shape plus a rim stroke to every part, and raise shadow contrast (`#26407f` vs `#3f64b3`) |
| Background competes | Lower mountain contrast, add `mist()`, and push far layers toward the haze colour |
| Weapon doesn't pop | Larger `halo` radius, more `embers` around it, and swirl arcs; darken the sky top |
| Edges look too clean / vector | Wrap groups in `filter="url(#paint)"`, raise `finish` grain to 0.2 |
| Hands unclear | Keep hands outside the weapon's silhouette and add a deep-colour outline stroke |
