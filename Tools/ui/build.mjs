// Writes UI/Atlas.png, the one picture the interface is drawn from, and Source/Eidolon/Core/Atlas.inl, which says where
// everything is in it. Needs Node and Playwright's Chromium: node Tools/ui/build.mjs
import { createRequire } from 'module';
import { readFileSync, writeFileSync } from 'fs';
import { fileURLToPath } from 'url';
import { dirname, join } from 'path';
import { deflateSync } from 'zlib';

const { chromium } = createRequire(import.meta.url)('playwright');
const here = dirname(fileURLToPath(import.meta.url)), root = join(here, '../..');
const font = (family, weight, file) => `@font-face { font-family: '${family}'; font-weight: ${weight}; src: url(data:font/woff2;base64,${readFileSync(join(here, 'fonts', file)).toString('base64')}); }`;

const browser = await chromium.launch();
const page = await browser.newPage();
await page.setContent(`<style>${font('Grenze Gotisch', 700, 'grenze-gotisch-latin-700-normal.woff2')}${font('Alegreya Sans', 500, 'alegreya-sans-latin-500-normal.woff2')}${font('Alegreya Sans', 800, 'alegreya-sans-latin-800-normal.woff2')}</style>`);
await page.addScriptTag({ content: readFileSync(join(here, 'paint.js'), 'utf8') });
const art = await page.evaluate(() => paintAll());
await browser.close();

// Filtering blends in the colour of clear pixels, so give them the colour of their neighbours (white, among the letters).
const { w, h } = art, px = Buffer.from(art.rgba);
for (let y = art.glyphsFrom; y < h; y++) for (let x = 0; x < w; x++) { const i = (y * w + x) * 4; px[i] = px[i + 1] = px[i + 2] = 255; }
for (let pass = 0; pass < 3; pass++) {
  const from = Buffer.from(px), seen = i => from[i + 3] > 0 || (pass > 0 && (from[i] || from[i + 1] || from[i + 2]));
  for (let y = 1; y < art.glyphsFrom - 1; y++) for (let x = 1; x < w - 1; x++) {
    const i = (y * w + x) * 4; if (seen(i)) continue;
    let n = 0, r = 0, g = 0, b = 0;
    for (const j of [i - 4, i + 4, i - w * 4, i + w * 4]) if (seen(j)) { n++; r += from[j]; g += from[j + 1]; b += from[j + 2]; }
    if (n) { px[i] = r / n; px[i + 1] = g / n; px[i + 2] = b / n; }
  }
}

const table = Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? 0xedb88320 ^ (n >>> 1) : n >>> 1; return n >>> 0; });
const crc = b => { let c = 0xffffffff; for (const v of b) c = table[(c ^ v) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
const chunk = (type, data) => { const head = Buffer.alloc(8), tail = Buffer.alloc(4); head.writeUInt32BE(data.length); head.write(type, 4); tail.writeUInt32BE(crc(Buffer.concat([head.subarray(4), data]))); return Buffer.concat([head, data, tail]); };
const lines = Buffer.alloc(h * (w * 4 + 1));
for (let y = 0; y < h; y++) { lines[y * (w * 4 + 1)] = 2; for (let x = 0; x < w * 4; x++) lines[y * (w * 4 + 1) + 1 + x] = px[y * w * 4 + x] - (y ? px[(y - 1) * w * 4 + x] : 0); }
const head = Buffer.alloc(13); head.writeUInt32BE(w, 0); head.writeUInt32BE(h, 4); head[8] = 8; head[9] = 6;
writeFileSync(join(root, 'UI/Atlas.png'), Buffer.concat([Buffer.from('89504e470d0a1a0a', 'hex'), chunk('IHDR', head), chunk('IDAT', deflateSync(lines, { level: 9 })), chunk('IEND', Buffer.alloc(0))]));

const f = v => (Math.round(v * 100) / 100).toFixed(2) + 'f';
let inl = '// Written by Tools/ui/build.mjs. Do not edit.\n';
inl += `constexpr int AtlasWidth = ${w}, AtlasHeight = ${h};\n`;
inl += 'enum ESprite\n{\n' + art.sprites.map(s => `\tSpr${s.name},`).join('\n') + '\n\tSprCount\n};\n';
inl += 'const FSprite GSprites[] = {\n' + art.sprites.map(s => `\t{${s.x}, ${s.y}, ${s.w}, ${s.h}},`).join('\n') + '\n};\n';
inl += 'const FFace GFaces[] = {\n' + art.faces.map(a => `\t{${a.kind === 'Title' ? 0 : a.kind === 'Body' ? 1 : 2}, ${a.size}.f, ${f(a.cap)}, {\n` + a.glyphs.map(g => `\t\t{${g.x}, ${g.y}, ${g.w}, ${g.h}, ${g.ox}, ${g.oy}, ${f(g.adv)}},`).join('\n') + '\n\t}},').join('\n') + '\n};\n';
writeFileSync(join(root, 'Source/Eidolon/Core/Atlas.inl'), inl);
console.log(`UI/Atlas.png ${w}x${h}, ${art.sprites.length} pictures, ${art.faces.length} faces`);
