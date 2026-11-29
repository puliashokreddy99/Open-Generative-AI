#!/usr/bin/env node
// Mythic Epic Art — generate painterly mythological hero art (and optional reels) via MuAPI.
// Node 18+, no dependencies. See ../SKILL.md for usage.

import { mkdir, writeFile } from 'node:fs/promises';
import { join, resolve } from 'node:path';
import { parseArgs } from 'node:util';

const API_BASE = process.env.MUAPI_BASE_URL || 'https://api.muapi.ai';

// ---------------------------------------------------------------- style data

const STYLE_BLOCK =
  'Stylized 2.5D digital painting, premium animated-series key art, painterly cel shading with visible brush strokes, hand-painted textures, sharp readable silhouettes, minimal linework.';

// The reference look's default hero. Turn off with --hero-look off when the subject describes
// their own appearance (a heroine, Hanuman, an elder sage…).
const HERO_LOOK_BLOCK =
  'Indian epic mythology aesthetic: jet-black wind-swept hair tied in a topknot, short beard, glowing amber eyes, bare muscular bronze-skinned torso with stylized heroic anatomy, ivory dhoti and angavastram, rudraksha bead mala, gold armlets.';
const GENERIC_LOOK_BLOCK =
  'Indian epic mythology aesthetic: glowing amber eyes, stylized heroic proportions, traditional drapery and gold ornaments.';

const BACKGROUND_BLOCK =
  'Background: desaturated cool blue-grey sky with misty Himalayan peaks, atmospheric perspective, simplified painterly background.';

const LIGHTING_BLOCK = [
  'Lighting: warm motivated light from the divine weapon, cool ambient fill, rim light on hair and shoulders.',
  'Color contrast of cool background versus warm saturated focal glow.',
  'Dynamic diagonal composition, cinematic framing, high detail on face, hands and weapon.',
].join(' ');

const AVOID_BLOCK =
  'Avoid: photorealism, 3D render, plastic CGI skin, chibi or flat anime style, text, watermark, extra fingers, deformed hands, duplicated arrows, cluttered background.';

const MOODS = {
  fury: 'Snarling expression with gritted bared teeth, furrowed heavy brow, eyes blazing with amber light',
  resolve: 'Set jaw, narrowed focused eyes glowing amber, calm deadly concentration',
  sorrow: 'Grief-stricken expression, tears catching golden light, brow knotted, jaw clenched',
  'divine-calm': 'Serene, half-closed glowing eyes, faint knowing smile, aura of stillness',
  'war-cry': 'Mouth open in a roaring war cry, veins on neck and temple, eyes flaring bright gold',
};

const PALETTES = {
  'gold-fire':
    'Oversized ornate golden divine bow glowing from within, swirling engraved filigree, crystal-like blade tips; arrowhead blazing with orange fire, golden and orange focal glow',
  'blue-divine':
    'Oversized ornate divine weapon of pale gold and sapphire, crackling with blue-white celestial energy, swirling engraved filigree; electric blue and gold focal glow',
  'crimson-war':
    'Oversized ornate dark-gold weapon with red-hot glowing engravings, arrowhead wreathed in crimson fire; deep red and molten orange focal glow',
  'dusk-saffron':
    'Oversized ornate golden weapon catching saffron sunset light, soft glowing filigree, arrowhead lit with saffron flame; saffron and rose-gold focal glow',
};

const SHOTS = {
  closeup:
    'Dramatic close-up, chest-up, weapon drawn toward the viewer with extreme foreshortening, arrow tip almost touching the lens, character fills the frame',
  medium:
    'Medium shot from the waist up, full bow visible, strong diagonal action line, clear hands',
  wide:
    'Wide heroic shot, full figure small against vast misty mountains and sky, glowing weapon still the focal point',
};

const MOTIONS = {
  'draw-release':
    'The hero slowly pulls the bowstring tighter, flames build on the arrowhead, then releases and the arrow streaks toward the camera with a burst of embers',
  ignite:
    'The arrowhead bursts into flame, fire runs along the shaft, golden light pulses through the bow filigree, the hero\'s eyes flare brighter',
  'breathing-hold':
    'The hero holds the draw perfectly still, subtle breathing, hair and cloth stir in the wind, embers drift upward, the bow glow pulses softly',
  orbit:
    'Slow cinematic push-in with a slight orbit around the hero, gentle parallax on the misty mountains, embers drifting',
  wind:
    'Strong mountain wind whips the hero\'s hair and cloth, mist rolls past the peaks, the hero holds a steady draw, sparks streaming from the arrowhead',
};

const MOTION_SUFFIX =
  'Maintain the original painterly 2D style, colors, lighting and character design; no 3D look, no morphing.';

// ---------------------------------------------------------------- args

function usage(msg) {
  if (msg) console.error(`Error: ${msg}\n`);
  console.error(`Usage: mythic-art.mjs --subject "<who/what/action>" [options]

  --mood ${Object.keys(MOODS).join('|')}   (default fury)
  --palette ${Object.keys(PALETTES).join('|')}   (default gold-fire)
  --shot ${Object.keys(SHOTS).join('|')}   (default closeup)
  --hero-look on|off   off = don't force topknot/beard/bare torso (default on)
  --extra "<more details>"
  --aspect 16:9   --resolution 1k|2k|4k   --model nano-banana-pro
  --ref <url[,url]>     restyle reference image(s) via nano-banana-pro-edit
  --animate             image-to-video after the still
  --motion ${Object.keys(MOTIONS).join('|')}   (default draw-release)
  --video-model kling-v2.6-pro-i2v   --duration 5
  --out ./mythic-out    --dry-run

Env: MUAPI_API_KEY (required unless --dry-run)`);
  process.exit(msg ? 1 : 0);
}

const { values: opt } = parseArgs({
  options: {
    subject: { type: 'string' },
    mood: { type: 'string', default: 'fury' },
    palette: { type: 'string', default: 'gold-fire' },
    shot: { type: 'string', default: 'closeup' },
    'hero-look': { type: 'string', default: 'on' },
    extra: { type: 'string' },
    aspect: { type: 'string', default: '16:9' },
    resolution: { type: 'string', default: '2k' },
    model: { type: 'string' },
    ref: { type: 'string' },
    animate: { type: 'boolean', default: false },
    motion: { type: 'string', default: 'draw-release' },
    'video-model': { type: 'string', default: 'kling-v2.6-pro-i2v' },
    duration: { type: 'string', default: '5' },
    out: { type: 'string', default: './mythic-out' },
    'dry-run': { type: 'boolean', default: false },
    help: { type: 'boolean', short: 'h', default: false },
  },
});

if (opt.help) usage();
if (!opt.subject?.trim()) usage('--subject is required');
if (!['on', 'off'].includes(opt['hero-look'])) usage('--hero-look must be on or off');
for (const [flag, table] of [['mood', MOODS], ['palette', PALETTES], ['shot', SHOTS], ['motion', MOTIONS]]) {
  if (!table[opt[flag]]) usage(`unknown --${flag} "${opt[flag]}" (choose: ${Object.keys(table).join(', ')})`);
}

// ---------------------------------------------------------------- prompts

const sentence = (s) => {
  const t = s.trim();
  return /[.!?]$/.test(t) ? t : `${t}.`;
};

export function buildImagePrompt({ subject, mood, palette, shot, extra, 'hero-look': heroLook = 'on' }) {
  return [
    sentence(subject),
    sentence(MOODS[mood]),
    sentence(SHOTS[shot]),
    STYLE_BLOCK,
    heroLook === 'off' ? GENERIC_LOOK_BLOCK : HERO_LOOK_BLOCK,
    sentence(PALETTES[palette]) + ' Embers, sparks and soft light bloom.',
    BACKGROUND_BLOCK,
    LIGHTING_BLOCK,
    extra ? sentence(extra) : '',
    AVOID_BLOCK,
  ].filter(Boolean).join(' ');
}

export function buildMotionPrompt({ motion }) {
  return `${sentence(MOTIONS[motion])} ${MOTION_SUFFIX}`;
}

const refs = opt.ref ? opt.ref.split(',').map((s) => s.trim()).filter(Boolean) : [];
const imageModel = opt.model || (refs.length ? 'nano-banana-pro-edit' : 'nano-banana-pro');
let imagePrompt = buildImagePrompt(opt);
if (refs.length) {
  imagePrompt = `Repaint the reference image in this style, keeping the subject's identity, face and pose recognizable. ${imagePrompt}`;
}
const motionPrompt = opt.animate ? buildMotionPrompt(opt) : null;

if (opt['dry-run']) {
  console.log(`# image model: ${imageModel}  aspect: ${opt.aspect}  resolution: ${opt.resolution}`);
  if (refs.length) console.log(`# references: ${refs.join(', ')}`);
  console.log(`\n${imagePrompt}\n`);
  if (motionPrompt) console.log(`# video model: ${opt['video-model']}  duration: ${opt.duration}s\n\n${motionPrompt}\n`);
  process.exit(0);
}

// ---------------------------------------------------------------- MuAPI

const apiKey = process.env.MUAPI_API_KEY;
if (!apiKey) usage('MUAPI_API_KEY is not set (get one at https://muapi.ai)');

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

async function submitAndPoll(endpoint, payload, { interval = 3000, maxAttempts = 400 } = {}) {
  const res = await fetch(`${API_BASE}/api/v1/${endpoint}`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json', 'x-api-key': apiKey },
    body: JSON.stringify(payload),
  });
  if (!res.ok) throw new Error(`${endpoint} submit failed: ${res.status} ${(await res.text()).slice(0, 300)}`);
  const submitted = await res.json();
  const id = submitted.request_id || submitted.id;
  if (!id) return submitted;
  process.stderr.write(`  ${endpoint} → request ${id} `);

  for (let i = 0; i < maxAttempts; i++) {
    await sleep(interval);
    const poll = await fetch(`${API_BASE}/api/v1/predictions/${id}/result`, {
      headers: { 'Content-Type': 'application/json', 'x-api-key': apiKey },
    }).catch(() => null);
    if (!poll) continue;
    if (!poll.ok) {
      if (poll.status >= 500) continue;
      throw new Error(`poll failed: ${poll.status} ${(await poll.text()).slice(0, 300)}`);
    }
    const result = await poll.json().catch(() => null);
    const status = result?.status?.toLowerCase();
    process.stderr.write('.');
    if (['completed', 'succeeded', 'success'].includes(status)) {
      process.stderr.write(' done\n');
      return { ...result, request_id: id, url: result.outputs?.[0] || result.url || result.output?.url };
    }
    if (['failed', 'error', 'cancelled', 'canceled'].includes(status)) {
      const detail = result.error?.message || result.error || result.message || 'unknown error';
      throw new Error(`generation ${id} failed: ${detail}`);
    }
  }
  throw new Error(`timed out waiting for request ${id}`);
}

async function download(url, file) {
  const res = await fetch(url);
  if (!res.ok) throw new Error(`download failed (${res.status}) for ${url}`);
  await writeFile(file, Buffer.from(await res.arrayBuffer()));
  return file;
}

const extOf = (url, fallback) => (url.split('?')[0].match(/\.(png|jpe?g|webp|mp4|webm|mov)$/i)?.[1] || fallback).toLowerCase();

// ---------------------------------------------------------------- run

const outDir = resolve(opt.out);
await mkdir(outDir, { recursive: true });
const stamp = new Date().toISOString().replace(/[:.]/g, '-');
const log = { subject: opt.subject, options: { ...opt }, image: { model: imageModel, prompt: imagePrompt } };

console.error(`Generating still with ${imageModel}…`);
const imagePayload = { prompt: imagePrompt, aspect_ratio: opt.aspect, resolution: opt.resolution };
if (refs.length) imagePayload.images_list = refs;
const image = await submitAndPoll(imageModel, imagePayload);
if (!image.url) throw new Error(`no image URL in response: ${JSON.stringify(image).slice(0, 300)}`);
const imageFile = await download(image.url, join(outDir, `mythic-${stamp}.${extOf(image.url, 'png')}`));
log.image.url = image.url;
log.image.file = imageFile;
console.log(`image: ${imageFile}\n       ${image.url}`);

if (opt.animate) {
  console.error(`Animating with ${opt['video-model']}…`);
  const video = await submitAndPoll(opt['video-model'], {
    prompt: motionPrompt,
    image_url: image.url,
    duration: Number(opt.duration),
  }, { interval: 5000, maxAttempts: 360 });
  if (!video.url) throw new Error(`no video URL in response: ${JSON.stringify(video).slice(0, 300)}`);
  const videoFile = await download(video.url, join(outDir, `mythic-${stamp}.${extOf(video.url, 'mp4')}`));
  log.video = { model: opt['video-model'], prompt: motionPrompt, url: video.url, file: videoFile };
  console.log(`video: ${videoFile}\n       ${video.url}`);
}

await writeFile(join(outDir, `mythic-${stamp}.prompt.txt`), imagePrompt + (motionPrompt ? `\n\n--- motion ---\n${motionPrompt}` : '') + '\n');
await writeFile(join(outDir, `mythic-${stamp}.result.json`), JSON.stringify(log, null, 2));
