// Mythic Epic Art — SVG drawing kit.
// Pure functions that return SVG strings for the reusable parts of the style:
// painterly filters, cool misty sky, layered mountains, mist, divine glow, fire, embers, grain.
// The character itself is drawn per piece (see ../examples/*.mjs). No dependencies.

// ---------------------------------------------------------------- utils

/** Deterministic RNG so a piece renders the same every time. */
export function rng(seed = 1) {
  let s = seed >>> 0 || 1;
  return () => {
    s ^= s << 13; s >>>= 0;
    s ^= s >> 17;
    s ^= s << 5; s >>>= 0;
    return s / 4294967296;
  };
}

const hex = (c) => c.replace('#', '').match(/../g).map((h) => parseInt(h, 16));
/** Mix two #rrggbb colours, t = 0 → a, 1 → b. */
export function mix(a, b, t) {
  const A = hex(a), B = hex(b);
  return '#' + A.map((v, i) => Math.round(v + (B[i] - v) * t).toString(16).padStart(2, '0')).join('');
}

// ---------------------------------------------------------------- palette

export const PALETTE = {
  skyTop: '#55647f',
  skyMid: '#8494ae',
  skyHaze: '#b7c2d3',
  mountainFar: '#9aa8bf',
  mountainNear: '#5a6884',
  shadowWarm: '#2b2530',
  skinBronze: '#b06a3c',
  skinBronzeLight: '#d8915a',
  gold: '#f4c955',
  goldCore: '#fff3b0',
  goldDeep: '#b8862b',
  fire: '#ff7a1a',
  fireHot: '#ffc94a',
  cloth: '#e9e4d8',
  clothShadow: '#a9a9b8',
  hair: '#141218',
};

// ---------------------------------------------------------------- defs

/**
 * Filters + gradients every piece needs. Put once inside <svg>.
 *   filter="url(#paint)"     roughen edges like a brush (use on big shapes / groups)
 *   filter="url(#glow)"      soft bloom for gold + fire
 *   filter="url(#bigGlow)"   wide halo behind the focal object
 *   filter="url(#blur8)"     soft cast shadows / mist
 */
export function defs({ w, h } = {}) {
  return `
  <defs>
    <filter id="paint" x="-5%" y="-5%" width="110%" height="110%">
      <feTurbulence type="fractalNoise" baseFrequency="0.035" numOctaves="3" seed="7" result="n"/>
      <feDisplacementMap in="SourceGraphic" in2="n" scale="7" xChannelSelector="R" yChannelSelector="G"/>
    </filter>
    <filter id="paintSoft" x="-5%" y="-5%" width="110%" height="110%">
      <feTurbulence type="fractalNoise" baseFrequency="0.02" numOctaves="2" seed="3" result="n"/>
      <feDisplacementMap in="SourceGraphic" in2="n" scale="14" xChannelSelector="R" yChannelSelector="G"/>
      <feGaussianBlur stdDeviation="0.6"/>
    </filter>
    <filter id="glow" x="-50%" y="-50%" width="200%" height="200%">
      <feGaussianBlur in="SourceGraphic" stdDeviation="8" result="b1"/>
      <feGaussianBlur in="SourceGraphic" stdDeviation="22" result="b2"/>
      <feMerge><feMergeNode in="b2"/><feMergeNode in="b1"/><feMergeNode in="SourceGraphic"/></feMerge>
    </filter>
    <filter id="bigGlow" x="-100%" y="-100%" width="300%" height="300%">
      <feGaussianBlur stdDeviation="60"/>
    </filter>
    <filter id="blur8"><feGaussianBlur stdDeviation="8"/></filter>
    <filter id="blur3"><feGaussianBlur stdDeviation="3"/></filter>
    <filter id="grain" x="0" y="0" width="100%" height="100%">
      <feTurbulence type="fractalNoise" baseFrequency="0.85" numOctaves="2" seed="11"/>
      <feColorMatrix type="saturate" values="0"/>
      <feComponentTransfer><feFuncA type="table" tableValues="0 0.55"/></feComponentTransfer>
    </filter>
    <filter id="brush" x="0" y="0" width="100%" height="100%">
      <feTurbulence type="fractalNoise" baseFrequency="0.012 0.08" numOctaves="3" seed="5"/>
      <feColorMatrix type="saturate" values="0"/>
      <feComponentTransfer><feFuncA type="table" tableValues="0 0.35"/></feComponentTransfer>
    </filter>
    <radialGradient id="goldOrb">
      <stop offset="0" stop-color="${PALETTE.goldCore}"/>
      <stop offset="0.45" stop-color="${PALETTE.gold}"/>
      <stop offset="1" stop-color="${PALETTE.goldDeep}"/>
    </radialGradient>
    <linearGradient id="goldMetal" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0" stop-color="${PALETTE.goldCore}"/>
      <stop offset="0.35" stop-color="${PALETTE.gold}"/>
      <stop offset="0.7" stop-color="${PALETTE.goldDeep}"/>
      <stop offset="1" stop-color="#7a5414"/>
    </linearGradient>
    <radialGradient id="fireGrad">
      <stop offset="0" stop-color="#fffbe0"/>
      <stop offset="0.35" stop-color="${PALETTE.fireHot}"/>
      <stop offset="0.75" stop-color="${PALETTE.fire}"/>
      <stop offset="1" stop-color="#c2360a" stop-opacity="0"/>
    </radialGradient>
    <radialGradient id="vignette" cx="0.5" cy="0.45" r="0.75">
      <stop offset="0.6" stop-color="#000" stop-opacity="0"/>
      <stop offset="1" stop-color="#0b0d18" stop-opacity="0.55"/>
    </radialGradient>
  </defs>`;
}

// ---------------------------------------------------------------- background

export function sky({ w, h, top = PALETTE.skyTop, mid = PALETTE.skyMid, haze = PALETTE.skyHaze, horizon = 0.72 }) {
  return `
  <linearGradient id="skyGrad" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="${top}"/>
    <stop offset="${horizon * 0.65}" stop-color="${mid}"/>
    <stop offset="${horizon}" stop-color="${haze}"/>
    <stop offset="1" stop-color="${mix(haze, top, 0.35)}"/>
  </linearGradient>
  <rect width="${w}" height="${h}" fill="url(#skyGrad)"/>
  <rect width="${w}" height="${h}" filter="url(#brush)" opacity="0.5"/>`;
}

/** Soft painted cloud masses (blurred ellipses). */
export function clouds({ w, h, count = 7, seed = 4, yMin = 0.05, yMax = 0.55, color = '#c9d2df', opacity = 0.35 }) {
  const r = rng(seed);
  let out = '';
  for (let i = 0; i < count; i++) {
    const cx = r() * w, cy = h * (yMin + r() * (yMax - yMin));
    const rx = w * (0.15 + r() * 0.3), ry = rx * (0.15 + r() * 0.15);
    out += `<ellipse cx="${cx.toFixed(1)}" cy="${cy.toFixed(1)}" rx="${rx.toFixed(1)}" ry="${ry.toFixed(1)}" fill="${color}" opacity="${(opacity * (0.5 + r() * 0.5)).toFixed(2)}" filter="url(#bigGlow)"/>`;
  }
  return out;
}

/**
 * Layered mountain ridges fading into haze (atmospheric perspective).
 * layers: far → near. baseY is where the nearest ridge sits (0–1 of h).
 */
export function mountains({ w, h, layers = 3, seed = 9, baseY = 0.78, far = PALETTE.mountainFar, near = PALETTE.mountainNear, haze = PALETTE.skyHaze, snow = true }) {
  const r = rng(seed);
  let out = '';
  for (let L = 0; L < layers; L++) {
    const t = layers === 1 ? 1 : L / (layers - 1);
    const color = mix(far, near, t);
    const y0 = h * (baseY - 0.12 * (1 - t));
    const amp = h * (0.08 + 0.07 * (1 - t) + r() * 0.03);
    // midpoint displacement → natural jagged ridgeline
    let pts = [[-w * 0.05, y0 - amp * r()], [w * 1.05, y0 - amp * r()]];
    let rough = amp * 1.6;
    for (let pass = 0; pass < 6; pass++) {
      const next = [pts[0]];
      for (let i = 1; i < pts.length; i++) {
        const [ax, ay] = pts[i - 1], [bx, by] = pts[i];
        next.push([(ax + bx) / 2 + (r() - 0.5) * (bx - ax) * 0.2, (ay + by) / 2 + (r() - 0.55) * rough], pts[i]);
      }
      pts = next; rough *= 0.52;
    }
    let d = `M${-20},${h} L${pts[0][0].toFixed(1)},${pts[0][1].toFixed(1)}`;
    for (let i = 1; i < pts.length; i++) d += ` L${pts[i][0].toFixed(1)},${pts[i][1].toFixed(1)}`;
    d += ` L${w + 20},${h} Z`;
    out += `<path d="${d}" fill="${color}" filter="url(#paintSoft)"/>`;
    if (snow && L < layers - 1) {
      // snow caps on the highest local peaks
      const peaks = pts.map((p, i) => [p, i]).filter(([p, i]) => i > 0 && i < pts.length - 1 && p[1] < pts[i - 1][1] && p[1] < pts[i + 1][1])
        .sort((a, b) => a[0][1] - b[0][1]).slice(0, 4);
      for (const [[px, py]] of peaks) {
        const sw = 30 + r() * 40, sh = 30 + r() * 35;
        out += `<path d="M${px.toFixed(1)},${py.toFixed(1)} L${(px - sw).toFixed(1)},${(py + sh).toFixed(1)} Q${(px - sw * 0.4).toFixed(1)},${(py + sh * 0.7).toFixed(1)} ${(px - sw * 0.1).toFixed(1)},${(py + sh * 1.05).toFixed(1)} Q${(px + sw * 0.25).toFixed(1)},${(py + sh * 0.6).toFixed(1)} ${(px + sw * 0.7).toFixed(1)},${(py + sh * 0.95).toFixed(1)} Z" fill="${mix(haze, '#ffffff', 0.45)}" opacity="${(0.6 - 0.2 * t).toFixed(2)}" filter="url(#paintSoft)"/>`;
      }
    }
    // haze band between layers
    out += `<rect x="0" y="${(y0 - amp * 0.2).toFixed(1)}" width="${w}" height="${(h * 0.25).toFixed(1)}" fill="${haze}" opacity="${(0.28 * (1 - t) + 0.1).toFixed(2)}" filter="url(#bigGlow)"/>`;
  }
  return out;
}

/** Horizontal mist drifting in front of the mountains. */
export function mist({ w, h, y = 0.8, count = 5, seed = 2, opacity = 0.35 }) {
  const r = rng(seed);
  let out = '';
  for (let i = 0; i < count; i++) {
    const cy = h * (y + (r() - 0.5) * 0.08);
    out += `<ellipse cx="${(r() * w).toFixed(1)}" cy="${cy.toFixed(1)}" rx="${(w * (0.3 + r() * 0.3)).toFixed(1)}" ry="${(h * 0.02 + r() * h * 0.02).toFixed(1)}" fill="#e3e8f0" opacity="${(opacity * (0.5 + r() * 0.5)).toFixed(2)}" filter="url(#bigGlow)"/>`;
  }
  return out;
}

// ---------------------------------------------------------------- light + fire

/** Large warm halo behind the focal object. Draw BEFORE the object. */
export function halo({ cx, cy, r, color = PALETTE.fireHot, opacity = 0.75 }) {
  return `<circle cx="${cx}" cy="${cy}" r="${r}" fill="${color}" opacity="${opacity}" filter="url(#bigGlow)"/>
  <circle cx="${cx}" cy="${cy}" r="${r * 0.45}" fill="${PALETTE.goldCore}" opacity="${opacity * 0.6}" filter="url(#bigGlow)"/>`;
}

/** One flame tongue rising from (x,y) toward angle (radians), length len, width wid. */
export function flame(x, y, angle, len, wid, fill = 'url(#fireGrad)') {
  const dx = Math.cos(angle), dy = Math.sin(angle);
  const nx = -dy, ny = dx;
  const tipX = x + dx * len, tipY = y + dy * len;
  const c1x = x + dx * len * 0.45 + nx * wid, c1y = y + dy * len * 0.45 + ny * wid;
  const c2x = x + dx * len * 0.45 - nx * wid, c2y = y + dy * len * 0.45 - ny * wid;
  const curl = wid * 0.6;
  return `<path d="M${(x + nx * wid * 0.5).toFixed(1)},${(y + ny * wid * 0.5).toFixed(1)} Q${c1x.toFixed(1)},${c1y.toFixed(1)} ${(tipX + nx * curl).toFixed(1)},${(tipY + ny * curl).toFixed(1)} Q${c2x.toFixed(1)},${c2y.toFixed(1)} ${(x - nx * wid * 0.5).toFixed(1)},${(y - ny * wid * 0.5).toFixed(1)} Z" fill="${fill}"/>`;
}

/** Ring of flames around a circle (for chakras, haloes, burning arrowheads). */
export function flameRing({ cx, cy, r, count = 28, seed = 6, len = 0.45, wid = 0.12, swirl = 0.5 }) {
  const rand = rng(seed);
  let out = '';
  for (let i = 0; i < count; i++) {
    const a = (i / count) * Math.PI * 2 + rand() * 0.2;
    const x = cx + Math.cos(a) * r, y = cy + Math.sin(a) * r;
    const L = r * len * (0.5 + rand());
    out += flame(x, y, a + swirl, L, r * wid * (0.6 + rand() * 0.6));
  }
  return `<g filter="url(#glow)" opacity="0.95">${out}</g>`;
}

/** Floating embers / sparks. Draw last-ish, above the character. */
export function embers({ w, h, count = 60, seed = 13, cx, cy, spread = 0.5, minR = 1.5, maxR = 5 }) {
  const r = rng(seed);
  let out = '';
  for (let i = 0; i < count; i++) {
    let x, y;
    if (cx !== undefined) {
      const a = r() * Math.PI * 2, d = Math.pow(r(), 0.7) * spread * Math.max(w, h);
      x = cx + Math.cos(a) * d; y = cy + Math.sin(a) * d * 0.8 - r() * 80;
    } else { x = r() * w; y = r() * h; }
    const rad = minR + r() * (maxR - minR);
    const col = r() > 0.4 ? PALETTE.fireHot : PALETTE.fire;
    out += `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="${rad.toFixed(1)}" fill="${col}" opacity="${(0.55 + r() * 0.45).toFixed(2)}"/>`;
    if (r() > 0.7) { // short streak
      out += `<line x1="${x.toFixed(1)}" y1="${y.toFixed(1)}" x2="${(x + (r() - 0.5) * 20).toFixed(1)}" y2="${(y - 10 - r() * 25).toFixed(1)}" stroke="${PALETTE.fireHot}" stroke-width="${(rad * 0.6).toFixed(1)}" stroke-linecap="round" opacity="0.6"/>`;
    }
  }
  return `<g filter="url(#glow)">${out}</g>`;
}

// ---------------------------------------------------------------- finishing

/** Paper grain + brush texture + vignette. Draw LAST. */
export function finish({ w, h, grain = 0.18, vignette = true }) {
  return `
  <rect width="${w}" height="${h}" filter="url(#grain)" opacity="${grain}" style="mix-blend-mode:overlay"/>
  <rect width="${w}" height="${h}" filter="url(#brush)" opacity="0.25" style="mix-blend-mode:soft-light"/>
  ${vignette ? `<rect width="${w}" height="${h}" fill="url(#vignette)"/>` : ''}`;
}

/** Wrap layers into a complete SVG document. */
export function svgDoc({ w, h, body }) {
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}">
${defs({ w, h })}
${body}
</svg>`;
}
