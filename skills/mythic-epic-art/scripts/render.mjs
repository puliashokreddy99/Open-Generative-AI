#!/usr/bin/env node
// Render an SVG (or a piece script that prints SVG) to PNG with a local headless Chromium.
// Free and offline: uses Playwright if installed, otherwise tells you how to view the SVG.
//
//   node render.mjs <file.svg | piece.mjs> [out.png] [--scale 1]
//
// A piece script is any .mjs whose default export is a function returning an SVG string,
// or that exports `svg` (string). The SVG is also saved next to the PNG.

import { readFile, writeFile } from 'node:fs/promises';
import { createRequire } from 'node:module';
import { resolve, basename, extname, dirname, join } from 'node:path';
import { pathToFileURL } from 'node:url';

const args = process.argv.slice(2);
const scaleIdx = args.indexOf('--scale');
const scale = scaleIdx >= 0 ? Number(args.splice(scaleIdx, 2)[1]) : 1;
const [input, outArg] = args;
if (!input) {
  console.error('usage: node render.mjs <file.svg | piece.mjs> [out.png] [--scale 1]');
  process.exit(1);
}

const inPath = resolve(input);
let svg;
if (extname(inPath) === '.svg') {
  svg = await readFile(inPath, 'utf8');
} else {
  const mod = await import(pathToFileURL(inPath).href);
  svg = typeof mod.default === 'function' ? await mod.default() : mod.svg;
  if (typeof svg !== 'string') throw new Error(`${input} must default-export a function returning an SVG string`);
}

const out = resolve(outArg || join(dirname(inPath), basename(inPath, extname(inPath)) + '.png'));
const svgOut = out.replace(/\.png$/i, '.svg');
if (svgOut !== inPath) await writeFile(svgOut, svg);

const m = svg.match(/viewBox="0 0 ([\d.]+) ([\d.]+)"/);
if (!m) throw new Error('SVG needs viewBox="0 0 W H"');
const [w, h] = [Math.round(+m[1]), Math.round(+m[2])];

let chromium;
try {
  const req = createRequire(join(process.cwd(), 'noop.js'));
  ({ chromium } = req('playwright'));
} catch {
  try { ({ chromium } = await import('playwright')); } catch {}
}
if (!chromium) {
  console.log(`SVG saved: ${svgOut}\nPlaywright not found — open the SVG in any browser, or install it free with: npm i -D playwright && npx playwright install chromium`);
  process.exit(0);
}

const browser = await chromium.launch(process.env.CHROMIUM_PATH ? { executablePath: process.env.CHROMIUM_PATH } : {});
try {
  const page = await browser.newPage({ viewport: { width: w, height: h }, deviceScaleFactor: scale });
  await page.setContent(`<!doctype html><html><body style="margin:0;background:#000">${svg}</body></html>`);
  await page.waitForTimeout(150);
  await page.locator('svg').first().screenshot({ path: out });
} finally {
  await browser.close();
}
console.log(`PNG: ${out}\nSVG: ${svgOut}`);
