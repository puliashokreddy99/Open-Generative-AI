---
name: mythic-epic-art
description: Draw illustrations in a "mythic epic" painterly style — Indian epic / mythological heroes and deities (Krishna, Arjuna, Karna, Rama, Hanuman, Shiva…) with glowing golden divine weapons, fire and embers, cel-shaded figures and cool misty mountain skies. Claude draws the art itself as SVG code and renders it to PNG with a local browser — completely free, no API keys, no paid or third-party AI image services. Use when the user asks for art "in this style", mythological hero art, divine archer / chakra / trident key art, or a poster/reel frame of an epic character.
---

# Mythic Epic Art (free, Claude-drawn)

Claude draws every piece itself as **SVG code**. A small kit (`scripts/kit.mjs`) supplies the parts
every piece of the style shares: the painterly filters, cool sky, misty mountains, divine glow,
fire, embers and grain. Claude draws the character on top with hand-written paths. `scripts/render.mjs`
turns the SVG into a PNG with headless Chromium.

**Cost: zero.** No API keys and no external AI services: only Node 18+, plus Playwright/Chromium for
PNG output. If those are missing, the SVG still opens in any web browser.

Be honest with the user about the result: this is a **stylized vector illustration**. It has the
style's colour script, lighting, glow and composition, but not the dense rendered detail of an AI
image model. That gap is the trade-off for being free and fully under Claude's control.

## Workflow

1. **Pin the subject and one decisive moment**: who it is, their weapon or divine object, the emotion,
   and the pose. Examples: Krishna balancing the Sudarshana Chakra on one finger, or Arjuna at full
   draw. Use 9:16 (1080×1920) for reels and 16:9 (1920×1080) for posters.
2. **Read `references/style-guide.md`**, especially *Drawing recipe* and *Character anatomy cheats*.
3. **Copy `examples/krishna.mjs`** as the starting point. Its default export returns the SVG string.
   Keep the layer order:
   1. `sky` and `clouds`
   2. `mountains` and `mist`
   3. `halo` behind the focal object
   4. back cloth and hair
   5. torso, cloth and ornaments
   6. arms and hands
   7. the focal weapon (with `flameRing`)
   8. head, face and crown
   9. `embers`
   10. `finish`
4. **Render and look**:
   ```bash
   node skills/mythic-epic-art/scripts/render.mjs path/to/piece.mjs out.png
   ```
   Open the PNG (Claude: Read it as an image) and check it against the checklist below. Expect
   **2–4 passes**. Typical fixes: the glow washing out a limb (draw `halo` earlier), hands hidden
   behind the weapon, flat silhouettes (add a shadow shape plus a rim stroke), or a busy background.
5. Deliver the PNG (and the SVG, which is editable and resolution-independent). Use `--scale 2` for a
   2× sharper PNG.

## Kit reference (`scripts/kit.mjs`)

| Function | What it draws |
|---|---|
| `svgDoc({w,h,body})` | Wraps everything and injects `defs` (filters + gradients) |
| `sky({w,h,top,mid,haze,horizon})` | Cool blue-grey gradient with brush texture |
| `clouds({w,h,count,seed})` | Soft painted cloud masses |
| `mountains({w,h,layers,seed,baseY})` | Jagged ridges with snow caps that fade into haze |
| `mist({w,h,y,count})` | Drifting mist bands |
| `halo({cx,cy,r})` | Big warm bloom behind the focal object (draw it **before** the figure) |
| `flameRing({cx,cy,r,count,swirl})` | Ring of flame tongues (chakra, halo, burning arrowhead) |
| `flame(x,y,angle,len,wid)` | A single flame tongue |
| `embers({w,h,count,cx,cy,spread})` | Sparks and embers, clustered around a point or scattered |
| `finish({w,h,grain})` | Grain, brush texture and vignette (draw it last) |
| `PALETTE`, `mix(a,b,t)`, `rng(seed)` | Style colours, colour mixing, deterministic randomness |

Filters to use on your own shapes:
- `filter="url(#paint)"`: brushy edges, for figures and cloth.
- `url(#paintSoft)`: hair and big masses.
- `url(#glow)`: gold and fire.
- `url(#blur3)`: soft rim-light strokes.

Gradients: `url(#goldMetal)` for ornaments and weapons, `url(#goldOrb)` for glowing discs,
`url(#fireGrad)`.

## Style checklist

- [ ] **Value plan:** the cool, desaturated background is darker than the focal glow. The only
      saturated, hot, bright area is the weapon, its fire and its light on the figure.
- [ ] **Cel shading:** every body part has a base shape, a hard-edged shadow shape on the side away
      from the light, and a warm **rim stroke** (`#ffb257`-ish, blurred) on the side facing the
      divine light.
- [ ] **Hero object:** ornate gold (`goldMetal`), glow filter, flame ring, light swirl arcs and a halo.
- [ ] **Character:** black hair mass with a few lighter strands; gold ornaments (crown, earrings,
      armbands, necklace); traditional drapery with a strong diagonal fold.
- [ ] **Background:** at least three mountain layers fading into haze, plus mist, and nothing sharp
      that competes with the figure.
- [ ] **Composition:** one strong diagonal line of action, hero fills 60–80% of the frame, and the
      focal object sits in the upper third.
- [ ] **Finish:** embers around the focal object, grain and vignette.

## Respectful depiction

These are figures of living faith. Keep depictions dignified and recognisable by their traditional
iconography, such as Krishna's blue skin, peacock feather, flute and yellow pitambara, or Shiva's
trident, crescent moon and serpent. Never sexualise or mock them.
