// Paints the game's interface art in a browser canvas: a picture for every ability, frames of black iron and old gold
// after the castle's concept art, and the lettering. Run by build.mjs, which writes UI/Atlas.png and Core/Atlas.inl.

let seed = 1;
const rnd = (a = 0, b = 1) => { seed = (seed * 16807) % 2147483647; return a + (b - a) * (seed - 1) / 2147483646; };
const canvas = (w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; };

const lin = (g, x0, y0, x1, y1, ...stops) => { const f = g.createLinearGradient(x0, y0, x1, y1); stops.forEach((c, i) => f.addColorStop(i / (stops.length - 1), c)); return f; };
const rad = (g, x, y, r0, r1, ...stops) => { const f = g.createRadialGradient(x, y, r0, x, y, r1); stops.forEach((c, i) => f.addColorStop(i / (stops.length - 1), c)); return f; };
const poly = (g, pts, close = true) => { g.beginPath(); pts.forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); if (close) g.closePath(); };
const disc = (g, x, y, r, fill) => { g.beginPath(); g.arc(x, y, r, 0, 7); g.fillStyle = fill; g.fill(); };
const shadow = (g, blur, dy = 0, colour = '#000d') => { g.shadowColor = colour; g.shadowBlur = blur; g.shadowOffsetY = dy; };
const noShadow = g => { g.shadowColor = 'transparent'; g.shadowBlur = 0; g.shadowOffsetY = 0; };
const glow = (g, x, y, r, colour, alpha = 1) => { g.save(); g.globalCompositeOperation = 'lighter'; g.globalAlpha = alpha; g.fillStyle = rad(g, x, y, 0, r, colour, colour + '00'); g.fillRect(x - r, y - r, r * 2, r * 2); g.restore(); };

/** Speckle, to stop flat colour looking like plastic. */
function grain(g, x, y, w, h, amount) {
  const c = canvas(w, h), k = c.getContext('2d'), d = k.createImageData(w, h);
  for (let i = 0; i < d.data.length; i += 4) { const v = rnd() < .5 ? 0 : 255; d.data[i] = d.data[i + 1] = d.data[i + 2] = v; d.data[i + 3] = rnd(0, amount); }
  k.putImageData(d, 0, 0); g.drawImage(c, x, y);
}

// ------------------------------------------------------------------ parts of the pictures, on a 128 square

/** A painted backdrop: a light off to one side, brush strokes, and dark corners. */
function backdrop(g, light, mid, dark) {
  g.fillStyle = rad(g, 46, 40, 4, 108, light, mid, dark); g.fillRect(0, 0, 128, 128);
  for (let i = 0; i < 90; i++) {
    const x = rnd(-20, 128), y = rnd(-20, 128), a = -0.6 + rnd(-.35, .35), l = rnd(14, 46);
    g.strokeStyle = rnd() < .5 ? light : '#000'; g.globalAlpha = rnd(.04, .13); g.lineWidth = rnd(2, 8); g.lineCap = 'round';
    g.beginPath(); g.moveTo(x, y); g.quadraticCurveTo(x + Math.cos(a) * l / 2 + rnd(-8, 8), y + Math.sin(a) * l / 2 + rnd(-8, 8), x + Math.cos(a) * l, y + Math.sin(a) * l); g.stroke();
  }
  g.globalAlpha = 1;
}
function vignette(g) { g.fillStyle = rad(g, 64, 64, 46, 94, '#00000000', '#000000cc'); g.fillRect(0, 0, 128, 128); }

/** The smear a swung edge leaves: a crescent from angle a0 to a1 that brightens towards a1. */
function sweep(g, cx, cy, r, a0, a1, width, colour) {
  g.save(); g.globalCompositeOperation = 'lighter';
  const n = 36;
  for (let i = 0; i < n; i++) {
    const k = (i + 1) / n, a = a0 + (a1 - a0) * i / n, b = a0 + (a1 - a0) * (i + 1.4) / n, w = width * Math.pow(k, .8);
    g.globalAlpha = .95 * k * k;
    g.beginPath(); g.arc(cx, cy, r, a, b); g.arc(cx, cy, r - w, b, a, true); g.closePath(); g.fillStyle = colour; g.fill();
    g.globalAlpha = k * k; g.beginPath(); g.arc(cx, cy, r, a, b); g.strokeStyle = '#fff'; g.lineWidth = 1.2; g.stroke();
  }
  g.restore();
}
function sparks(g, x, y, n, long, colour, from = 0, to = 6.28) {
  g.save(); g.globalCompositeOperation = 'lighter'; g.lineCap = 'round';
  for (let i = 0; i < n; i++) {
    const a = rnd(from, to), s = rnd(3, long * .45), l = rnd(long * .3, long);
    g.strokeStyle = rnd() < .35 ? '#fff' : colour; g.lineWidth = rnd(.7, 2.4); g.globalAlpha = rnd(.55, 1);
    g.beginPath(); g.moveTo(x + Math.cos(a) * s, y + Math.sin(a) * s); g.lineTo(x + Math.cos(a) * l, y + Math.sin(a) * l); g.stroke();
  }
  g.restore(); glow(g, x, y, long * .55, colour, .9);
}

/** A sword from the pommel end to the point. */
function sword(g, hx, hy, tx, ty, wide) {
  const len = Math.hypot(tx - hx, ty - hy), a = Math.atan2(ty - hy, tx - hx), grip = len * .23;
  g.save(); g.translate(hx, hy); g.rotate(a); shadow(g, 9, 4);
  // blade, lit on one side of the ridge
  poly(g, [[grip, -wide / 2], [len - wide * 1.5, -wide * .43], [len, 0], [len - wide * 1.5, wide * .43], [grip, wide / 2]]);
  g.fillStyle = lin(g, 0, -wide / 2, 0, wide / 2, '#f6fbff', '#aab6c2', '#56606b'); g.fill(); noShadow(g);
  poly(g, [[grip, 0], [len - wide * .9, 0]], false); g.strokeStyle = '#3b434c'; g.lineWidth = wide * .14; g.stroke();
  poly(g, [[grip, -wide * .11], [len - wide, -wide * .09]], false); g.strokeStyle = '#ffffffcc'; g.lineWidth = .9; g.stroke();
  poly(g, [[grip, -wide / 2], [len - wide * 1.5, -wide * .43], [len, 0], [len - wide * 1.5, wide * .43], [grip, wide / 2]]); g.strokeStyle = '#14181dcc'; g.lineWidth = 1.1; g.stroke();
  // crossguard, grip and pommel
  shadow(g, 6, 3);
  poly(g, [[grip - 4, -wide * 1.45], [grip + 3, -wide * 1.5], [grip + 2, -wide * .4], [grip + 4, 0], [grip + 2, wide * .4], [grip + 3, wide * 1.5], [grip - 4, wide * 1.45]]);
  g.fillStyle = lin(g, grip - 5, 0, grip + 5, 0, '#6b4a1c', '#f2d58c', '#8a6228'); g.fill();
  g.fillStyle = lin(g, 0, -wide * .34, 0, wide * .34, '#7a4a30', '#3a2014'); g.fillRect(wide * .3, -wide * .3, grip - wide * .5, wide * .6); noShadow(g);
  g.strokeStyle = '#1c0f09'; g.lineWidth = 1.4; for (let x = wide * .5; x < grip - 5; x += 4) { poly(g, [[x, -wide * .3], [x + 3, wide * .3]], false); g.stroke(); }
  disc(g, wide * .18, 0, wide * .46, rad(g, -1, -2, 0, wide * .7, '#ffe7a8', '#8a6228', '#3f2a0e'));
  g.restore();
}

/** An axe: a haft from the butt to the head, and a broad bearded blade on one side. */
function axe(g, bx, by, hx, hy, size, side = 1) {
  const len = Math.hypot(hx - bx, hy - by), a = Math.atan2(hy - by, hx - bx);
  g.save(); g.translate(bx, by); g.rotate(a); g.scale(1, side); shadow(g, 9, 4);
  g.fillStyle = lin(g, 0, -4, 0, 4, '#a87a48', '#3c2412'); g.fillRect(0, -3.6, len + size * .34, 7.2); noShadow(g);
  shadow(g, 8, 4);
  const head = () => { g.beginPath(); g.moveTo(len - size * .26, -3); g.bezierCurveTo(len - size * .3, size * .3, len - size * .52, size * .5, len - size * .68, size * .74); g.bezierCurveTo(len - size * .22, size * 1.12, len + size * .4, size * 1.0, len + size * .62, size * .62); g.bezierCurveTo(len + size * .34, size * .46, len + size * .24, size * .26, len + size * .24, -3); g.closePath(); };
  head(); g.fillStyle = lin(g, len, -4, len - size * .2, size, '#59626c', '#9aa6b1', '#e9f1f7'); g.fill(); noShadow(g);
  g.strokeStyle = '#11151acc'; g.lineWidth = 1.3; head(); g.stroke();
  g.beginPath(); g.moveTo(len - size * .63, size * .72); g.bezierCurveTo(len - size * .2, size * 1.04, len + size * .36, size * .94, len + size * .55, size * .62); g.strokeStyle = '#fffffff0'; g.lineWidth = 2.2; g.stroke();
  poly(g, [[len - size * .22, -5], [len + size * .2, -5], [len + size * .2, 6], [len - size * .22, 6]]); g.fillStyle = lin(g, 0, -5, 0, 6, '#8b939c', '#2b3138'); g.fill();
  disc(g, len - size * .08, .5, 1.8, '#e6c374'); disc(g, len + size * .07, .5, 1.8, '#e6c374');
  g.restore();
}

function drop(g, x, y, r, tilt = 0) {
  g.save(); g.translate(x, y); g.rotate(tilt); shadow(g, 3, 1);
  g.beginPath(); g.moveTo(0, -r * 2.2); g.bezierCurveTo(r * .5, -r, r, -r * .5, r, 0); g.arc(0, 0, r, 0, Math.PI); g.bezierCurveTo(-r, -r * .5, -r * .5, -r, 0, -r * 2.2);
  g.fillStyle = rad(g, -r * .3, -r * .3, 0, r * 1.6, '#ff6a50', '#a80f0a', '#4a0202'); g.fill(); noShadow(g);
  disc(g, -r * .35, -r * .2, r * .24, '#ffd0c8aa'); g.restore();
}

const METAL = ['#eef4fa', '#8d98a4', '#2f363f'];
/** A thick limb with a highlight along the top of it. */
function limb(g, pts, wide, base = '#333a43', light = '#8d98a4') {
  g.lineCap = g.lineJoin = 'round'; shadow(g, 5, 2);
  poly(g, pts, false); g.strokeStyle = '#0b0d10'; g.lineWidth = wide + 3; g.stroke(); noShadow(g);
  g.strokeStyle = base; g.lineWidth = wide; g.stroke();
  g.save(); g.translate(-wide * .12, -wide * .2); g.strokeStyle = light; g.lineWidth = wide * .28; poly(g, pts, false); g.stroke(); g.restore();
}

// ------------------------------------------------------------------ the abilities

const ICONS = {
  // A great axe coming down, a red gash, and the blood of a wound that keeps bleeding.
  mortal(g) {
    backdrop(g, '#8e2a20', '#4a0f0c', '#140404');
    sweep(g, 50, 78, 62, -2.9, -.55, 24, '#ff3a22');
    g.save(); g.lineCap = 'round'; shadow(g, 8, 0, '#ff2010');
    poly(g, [[24, 108], [52, 90], [70, 84], [108, 58]], false); g.strokeStyle = '#2a0000'; g.lineWidth = 9; g.stroke(); g.strokeStyle = '#e8261a'; g.lineWidth = 5; g.stroke(); g.strokeStyle = '#ffc2a8'; g.lineWidth = 1.4; g.stroke(); g.restore();
    axe(g, 18, 20, 80, 58, 40);
    drop(g, 100, 96, 7.5, -.4); drop(g, 82, 112, 5, -.2); drop(g, 115, 80, 3.6, -.7); drop(g, 46, 112, 3.4, .1);
    for (let i = 0; i < 16; i++) disc(g, rnd(40, 118), rnd(68, 118), rnd(.6, 1.8), '#d01a10');
  },
  // One great stroke of the sword, gold with the rage behind it.
  heroic(g) {
    backdrop(g, '#c8862c', '#5a2f0e', '#160a04');
    sweep(g, 44, 84, 74, -2.55, -.62, 30, '#ffb52e');
    sword(g, 18, 112, 106, 24, 15);
    sparks(g, 102, 30, 34, 34, '#ffd257');
  },
  // A warrior flat out, shield first, cloak and dust streaming behind.
  charge(g) {
    backdrop(g, '#b08a52', '#4c3822', '#120d09');
    g.save(); g.globalCompositeOperation = 'lighter'; g.lineCap = 'round';
    for (let i = 0; i < 26; i++) { const y = rnd(18, 106), x = rnd(-10, 44), l = rnd(20, 56); g.strokeStyle = lin(g, x, y, x + l, y, '#ffdfa600', '#ffdfa6'); g.lineWidth = rnd(.8, 2.6); g.globalAlpha = rnd(.3, .8); poly(g, [[x, y], [x + l, y]], false); g.stroke(); }
    g.restore();
    for (let i = 0; i < 26; i++) { const x = rnd(4, 74), r = rnd(3, 11) * (1 - x / 130); disc(g, x, rnd(104, 120), r, `rgba(196,164,116,${rnd(.12, .4)})`); }
    // cloak
    shadow(g, 7, 3); g.beginPath(); g.moveTo(68, 44); g.bezierCurveTo(46, 36, 30, 52, 8, 44); g.bezierCurveTo(20, 58, 16, 66, 6, 72); g.bezierCurveTo(30, 68, 34, 82, 58, 72); g.closePath(); g.fillStyle = lin(g, 10, 40, 60, 80, '#4a0c0c', '#a8231c'); g.fill(); noShadow(g);
    const steel = (x0, y0, x1, y1) => lin(g, x0, y0, x1, y1, '#dfe7ee', '#77838f', '#252b33');
    const plate = (pts, fill) => { shadow(g, 5, 2); poly(g, pts); g.fillStyle = fill; g.fill(); noShadow(g); g.strokeStyle = '#0b0d10'; g.lineWidth = 1.6; g.lineJoin = 'round'; poly(g, pts); g.stroke(); };
    // back leg, stretched out behind
    plate([[52, 68], [66, 78], [46, 92], [38, 84]], steel(48, 70, 56, 90));
    plate([[46, 82], [44, 94], [20, 92], [18, 84]], steel(30, 80, 32, 96));
    plate([[21, 82], [22, 95], [13, 102], [8, 96], [13, 82]], '#2c1b10');
    // front leg, driving forward
    plate([[58, 70], [74, 70], [90, 88], [78, 96]], steel(66, 68, 84, 96));
    plate([[78, 90], [91, 86], [86, 110], [74, 108]], steel(76, 88, 90, 108));
    plate([[74, 106], [87, 109], [100, 116], [98, 120], [72, 118]], '#2c1b10');
    // body, leaning into it
    plate([[55, 70], [66, 44], [86, 48], [88, 60], [74, 78], [60, 80]], steel(60, 44, 82, 80));
    plate([[60, 66], [72, 64], [76, 92], [68, 88], [62, 96], [56, 76]], lin(g, 56, 64, 76, 96, '#b32e22', '#4a0c0a'));
    plate([[56, 67], [75, 70], [73, 76], [57, 74]], '#4a2e18'); g.fillStyle = '#e6c374'; g.fillRect(65, 69, 5, 6);
    // helm, with its eye slit and crest
    g.save(); g.translate(86, 36); g.rotate(.2); shadow(g, 6, 2);
    g.beginPath(); g.moveTo(-11, 13); g.lineTo(-11, -3); g.quadraticCurveTo(-10, -15, 2, -15); g.quadraticCurveTo(13, -13, 13, -2); g.lineTo(14, 13); g.quadraticCurveTo(2, 17, -11, 13); g.closePath();
    g.fillStyle = steel(-12, -14, 14, 16); g.fill(); noShadow(g); g.strokeStyle = '#0b0d10'; g.lineWidth = 1.6; g.stroke();
    g.fillStyle = '#05070a'; g.fillRect(-1, -3, 15, 3.6); g.fillStyle = '#e6c374'; g.fillRect(3, -14, 2.6, 27);
    g.beginPath(); g.moveTo(0, -14); g.bezierCurveTo(-10, -26, -22, -20, -30, -10); g.bezierCurveTo(-18, -16, -12, -10, -8, -8); g.closePath(); g.fillStyle = lin(g, -30, -20, 0, -10, '#6a100c', '#c8352a'); g.fill();
    g.restore();
    // layered pauldron, and the arm behind the shield
    plate([[72, 52], [90, 62], [86, 70], [70, 62]], steel(72, 52, 88, 70));
    for (let i = 0; i < 3; i++) plate([[62 + i * 3, 48 + i * 5], [72 + i * 3, 39 + i * 5], [82 + i * 2, 48 + i * 5], [70 + i * 3, 56 + i * 4]], steel(64, 40 + i * 5, 80, 56 + i * 5));
    disc(g, 71, 46, 2, '#e6c374');
    g.save(); g.translate(96, 66); g.rotate(.22); shadow(g, 8, 3);        // shield, leading
    const kite = () => { g.beginPath(); g.moveTo(-14, -22); g.quadraticCurveTo(0, -28, 14, -22); g.quadraticCurveTo(16, 8, 0, 28); g.quadraticCurveTo(-16, 8, -14, -22); g.closePath(); };
    kite(); g.fillStyle = lin(g, -14, -24, 14, 24, '#c4392b', '#5a0f0b'); g.fill(); noShadow(g); g.strokeStyle = '#e6c374'; g.lineWidth = 3; kite(); g.stroke(); disc(g, 0, -4, 5.5, rad(g, -2, -6, 0, 8, '#ffefbf', '#a87c30')); g.restore();
    sparks(g, 113, 62, 12, 17, '#ffd99a', -1.2, 1.2);
  },
  // A gauntlet through the middle of a spell, breaking it.
  pummel(g) {
    backdrop(g, '#57408f', '#23184a', '#0a0716');
    const cx = 82, cy = 48;
    glow(g, cx, cy, 52, '#8a4dff', .9);
    g.save(); g.globalCompositeOperation = 'lighter'; g.strokeStyle = '#c9a6ff'; shadow(g, 6, 0, '#a46bff');
    for (const [r, w, a0, a1] of [[38, 3.2, -2.5, .3], [38, 3.2, .75, 1.6], [28, 1.6, -3, -1.2], [28, 1.6, -.6, 1.2]]) { g.lineWidth = w; g.beginPath(); g.arc(cx, cy, r, a0, a1); g.stroke(); }
    for (let i = 0; i < 9; i++) { const a = -2.6 + i * .5, x = cx + Math.cos(a) * 33, y = cy + Math.sin(a) * 33; g.lineWidth = 1.4; poly(g, [[x - 3, y - 2], [x + 2, y - 3], [x, y + 3], [x + 3, y + 2]], false); g.stroke(); }
    g.restore();
    for (let i = 0; i < 9; i++) { const a = -2.2 + i * .55, d = rnd(26, 46), x = cx + Math.cos(a) * d, y = cy + Math.sin(a) * d; g.save(); g.translate(x, y); g.rotate(rnd(0, 6)); poly(g, [[0, -rnd(4, 9)], [rnd(2, 5), 2], [-rnd(2, 5), 3]]); g.fillStyle = lin(g, -4, -6, 4, 4, '#f0e0ff', '#7a46d8'); g.fill(); g.restore(); }
    // the gauntlet: cuff, palm, then the knuckles
    g.save(); g.translate(62, 72); g.rotate(-.72); shadow(g, 9, 4);
    poly(g, [[-62, -15], [-20, -19], [-20, 21], [-62, 17]]); g.fillStyle = lin(g, 0, -19, 0, 21, '#aab5c0', '#39424c', '#1a1f26'); g.fill(); noShadow(g);
    for (const x of [-52, -38, -24]) { g.fillStyle = lin(g, 0, -19, 0, 21, '#e8c980', '#6b4a1c'); g.fillRect(x, -18 + (x + 24) * -.09, 4, 38 + (x + 24) * .18); }
    shadow(g, 7, 3); g.beginPath(); g.roundRect(-22, -22, 34, 45, 9); g.fillStyle = lin(g, 0, -22, 0, 23, '#d2dbe4', '#6a7581', '#252b33'); g.fill(); noShadow(g);
    for (let i = 0; i < 4; i++) { const y = -22 + i * 11.4; shadow(g, 3, 1); g.beginPath(); g.roundRect(6, y, 22, 10.6, 5); g.fillStyle = lin(g, 0, y, 0, y + 10.6, '#f4f8fc', '#77828e', '#2c333c'); g.fill(); noShadow(g); g.strokeStyle = '#10141999'; g.lineWidth = 1; g.stroke(); disc(g, 12, y + 5, 1.5, '#e6c374'); }
    g.beginPath(); g.roundRect(-10, 15, 26, 12, 6); g.fillStyle = lin(g, 0, 15, 0, 27, '#b9c3cd', '#2c333c'); g.fill(); g.strokeStyle = '#101419aa'; g.stroke();
    g.restore();
    sparks(g, 88, 44, 26, 30, '#e3ccff');
  },
  // Three blades wheeling round him at once.
  whirlwind(g) {
    backdrop(g, '#5d7f96', '#1f3342', '#070c11');
    for (let i = 0; i < 3; i++) { const a = i * 2.094 - .4; sweep(g, 64, 64, 56, a - 2.0, a, 20, '#8fd0ff'); sweep(g, 64, 64, 32, a - .6, a + 1.0, 9, '#cfeaff'); }
    for (let i = 0; i < 3; i++) { const a = i * 2.094 - .4; sword(g, 64 + Math.cos(a) * 9, 64 + Math.sin(a) * 9, 64 + Math.cos(a + .2) * 59, 64 + Math.sin(a + .2) * 59, 10.5); }
    disc(g, 64, 64, 15, rad(g, 59, 58, 1, 20, ...METAL));
    g.strokeStyle = '#e6c374'; g.lineWidth = 2.4; g.beginPath(); g.arc(64, 64, 15, 0, 7); g.stroke();
    g.fillStyle = '#7c1a14'; g.beginPath(); g.ellipse(64, 64, 4.5, 13, -.4, 0, 7); g.fill();
    sparks(g, 108, 30, 9, 22, '#bfe4ff'); sparks(g, 22, 96, 7, 18, '#bfe4ff');
  },
  // The headsman's axe over a skull that is nearly finished.
  execute(g) {
    backdrop(g, '#6e1210', '#2a0505', '#090101');
    glow(g, 64, 92, 52, '#ff2a10', .75);
    // skull
    shadow(g, 10, 4); g.beginPath(); g.moveTo(40, 88); g.bezierCurveTo(36, 56, 92, 56, 88, 88); g.bezierCurveTo(87, 98, 80, 99, 80, 104); g.lineTo(78, 116); g.quadraticCurveTo(64, 122, 50, 116); g.lineTo(48, 104); g.bezierCurveTo(48, 99, 41, 98, 40, 88); g.closePath();
    g.fillStyle = rad(g, 54, 74, 2, 52, '#fdf3da', '#c3ac84', '#5c4a30'); g.fill(); noShadow(g);
    for (const [x, t] of [[52.5, .28], [75.5, -.28]]) { g.save(); g.translate(x, 89); g.rotate(t); g.beginPath(); g.ellipse(0, 0, 8.6, 7, 0, 0, 7); g.fillStyle = '#150302'; g.fill(); g.restore(); glow(g, x, 89, 8, '#ff5a1e', 1); disc(g, x, 89, 1.9, '#ffe08a'); }
    poly(g, [[64, 93], [59.5, 103], [63, 102], [64, 104], [65, 102], [68.5, 103]]); g.fillStyle = '#1c0805'; g.fill();
    g.strokeStyle = '#2a140a'; g.lineWidth = 1.5; for (let x = 54; x <= 74; x += 5) { poly(g, [[x, 108], [x, 117]], false); g.stroke(); } poly(g, [[51, 112], [64, 114], [77, 112]], false); g.stroke();
    poly(g, [[70, 66], [66, 74], [71, 77], [68, 84]], false); g.lineWidth = 1.1; g.stroke();
    // the axe, falling
    g.save(); g.globalCompositeOperation = 'lighter'; g.lineCap = 'round';
    for (let i = 0; i < 14; i++) { const x = rnd(28, 104), y = rnd(-6, 14), l = rnd(14, 34); g.strokeStyle = lin(g, x, y, x, y + l, '#ffb09000', '#ff9070'); g.lineWidth = rnd(.8, 2.4); g.globalAlpha = rnd(.3, .75); poly(g, [[x, y], [x, y + l]], false); g.stroke(); }
    g.restore();
    axe(g, 118, 10, 58, 27, 37, -1);
    for (let i = 0; i < 22; i++) disc(g, rnd(14, 114), rnd(58, 122), rnd(.5, 1.5), rnd() < .5 ? '#ff6a2a' : '#ffb060');
  },
  // A skull roaring in flames: everything thrown into the attack.
  recklessness(g) {
    backdrop(g, '#c2401c', '#56100a', '#140302');
    for (let i = 0; i < 40; i++) { const x = rnd(14, 114), y = rnd(58, 122), h = rnd(20, 56), w = rnd(5, 13); g.save(); g.globalCompositeOperation = 'lighter'; g.globalAlpha = rnd(.18, .5); g.beginPath(); g.moveTo(x - w, y); g.quadraticCurveTo(x - w * .3, y - h * .5, x + rnd(-8, 8), y - h); g.quadraticCurveTo(x + w * .9, y - h * .4, x + w, y); g.closePath(); g.fillStyle = rnd() < .4 ? '#ffc23a' : '#ff5414'; g.fill(); g.restore(); }
    axe(g, 14, 116, 92, 36, 30); axe(g, 114, 116, 36, 36, 30, -1);
    shadow(g, 10, 4); g.beginPath(); g.moveTo(42, 62); g.bezierCurveTo(38, 30, 90, 30, 86, 62); g.bezierCurveTo(86, 72, 78, 73, 78, 78); g.lineTo(76, 86); g.lineTo(52, 86); g.lineTo(50, 78); g.bezierCurveTo(50, 73, 42, 72, 42, 62); g.closePath();
    g.fillStyle = rad(g, 56, 50, 2, 44, '#fdf3da', '#c3ac84', '#5c4a30'); g.fill(); noShadow(g);
    for (const x of [53, 75]) { g.beginPath(); g.ellipse(x, 61, 8, 6, x < 64 ? .4 : -.4, 0, 7); g.fillStyle = '#150302'; g.fill(); glow(g, x, 61, 9, '#ff8a1e', 1); disc(g, x, 61, 2, '#ffe9a0'); }
    poly(g, [[52, 88], [76, 88], [72, 104], [56, 104]]); g.fillStyle = lin(g, 52, 88, 76, 104, '#c3ac84', '#6a563a'); g.fill(); g.fillStyle = '#150302'; g.fillRect(56, 88, 16, 6);
    sparks(g, 64, 26, 16, 30, '#ffb040', 3.4, 6);
  },
  // A storm of blades from every side.
  bladestorm(g) {
    backdrop(g, '#a8561e', '#3c1808', '#0e0502');
    for (let i = 0; i < 5; i++) sweep(g, 64, 64, rnd(30, 60), i * 1.3, i * 1.3 + 2.2, rnd(8, 18), i % 2 ? '#ff7a22' : '#ffd070');
    for (let i = 0; i < 6; i++) { const a = i * 1.047 + .2; sword(g, 64 + Math.cos(a) * 14, 64 + Math.sin(a) * 14, 64 + Math.cos(a + .55) * 60, 64 + Math.sin(a + .55) * 60, 8.5); }
    glow(g, 64, 64, 26, '#ffd070', 1);
    disc(g, 64, 64, 12, rad(g, 60, 59, 1, 16, '#fff2c0', '#e08a20', '#5a1c04'));
    sparks(g, 64, 64, 30, 62, '#ffb850');
  },
  // A shield planted, holding, with light behind it.
  laststand(g) {
    backdrop(g, '#c99a3c', '#4a3010', '#120b04');
    for (let i = 0; i < 18; i++) { const a = -3.14 + i * .185; g.save(); g.globalCompositeOperation = 'lighter'; g.globalAlpha = .28; poly(g, [[64, 70], [64 + Math.cos(a - .04) * 90, 70 + Math.sin(a - .04) * 90], [64 + Math.cos(a + .04) * 90, 70 + Math.sin(a + .04) * 90]]); g.fillStyle = '#ffdc80'; g.fill(); g.restore(); }
    sword(g, 64, 4, 64, 122, 12);
    const kite = () => { g.beginPath(); g.moveTo(30, 36); g.quadraticCurveTo(64, 22, 98, 36); g.quadraticCurveTo(102, 84, 64, 116); g.quadraticCurveTo(26, 84, 30, 36); g.closePath(); };
    shadow(g, 10, 4); kite(); g.fillStyle = lin(g, 30, 30, 98, 110, '#d2dbe4', '#66717d', '#20262e'); g.fill(); noShadow(g); g.strokeStyle = '#e6c374'; g.lineWidth = 5; kite(); g.stroke(); g.strokeStyle = '#120c06'; g.lineWidth = 1.5; kite(); g.stroke();
    g.beginPath(); g.moveTo(64, 82); g.bezierCurveTo(34, 62, 44, 40, 64, 55); g.bezierCurveTo(84, 40, 94, 62, 64, 82); g.fillStyle = rad(g, 56, 54, 2, 36, '#ff8a6a', '#c0180e', '#4a0302'); g.fill(); g.strokeStyle = '#1a0500'; g.lineWidth = 1.4; g.stroke();
    for (const [x, y] of [[38, 42], [90, 42], [64, 104]]) rivet(g, x, y, 3.4);
  },
  // A blow to the ground that throws everything near off its feet.
  shockwave(g) {
    backdrop(g, '#4a78a8', '#122840', '#050a12');
    g.save(); g.globalCompositeOperation = 'lighter';
    for (const [r, w, al] of [[58, 4, .5], [43, 6, .75], [27, 8, 1]]) { g.globalAlpha = al; g.strokeStyle = '#bfe4ff'; g.lineWidth = w; g.beginPath(); g.ellipse(64, 90, r, r * .42, 0, 0, 7); g.stroke(); }
    g.restore();
    for (let i = 0; i < 16; i++) { const x = rnd(8, 120), y = rnd(52, 104), r = rnd(2, 7); shine(g, [[x, y - r], [x + r, y + rnd(-2, 2)], [x + rnd(-2, 2), y + r], [x - r, y]], lin(g, x - r, y - r, x + r, y + r, '#c9b896', '#4a3c28'), '#140d06', 1); }
    glow(g, 64, 88, 34, '#dff2ff', 1);
    g.save(); g.translate(64, 50); g.rotate(1.5708); shadow(g, 9, 4);
    poly(g, [[-52, -14], [-16, -18], [-16, 18], [-52, 14]]); g.fillStyle = lin(g, 0, -19, 0, 19, '#aab5c0', '#39424c', '#1a1f26'); g.fill(); noShadow(g);
    g.beginPath(); g.roundRect(-18, -21, 34, 42, 9); g.fillStyle = lin(g, 0, -21, 0, 21, '#d2dbe4', '#6a7581', '#252b33'); g.fill();
    for (let i = 0; i < 4; i++) { const y = -21 + i * 10.6; g.beginPath(); g.roundRect(10, y, 20, 10, 5); g.fillStyle = lin(g, 0, y, 0, y + 10, '#f4f8fc', '#77828e', '#2c333c'); g.fill(); g.strokeStyle = '#10141999'; g.lineWidth = 1; g.stroke(); }
    g.fillStyle = lin(g, 0, -18, 0, 18, '#e8c980', '#6b4a1c'); g.fillRect(-28, -18, 6, 36);
    g.restore();
    sparks(g, 64, 90, 22, 40, '#dff2ff', 3.3, 6.1);
  },
};

function paintIcon(name) {
  const c = canvas(128, 128), g = c.getContext('2d'); seed = 977 + [...name].reduce((n, ch) => n * 31 + ch.charCodeAt(0), 7) % 100000;
  ICONS[name](g); noShadow(g); vignette(g); grain(g, 0, 0, 128, 128, 9);
  return c;
}

// ------------------------------------------------------------------ frames and fittings

const GOLD = ['#f6dc9a', '#b08a45', '#5a4018'], IRON = ['#6a625c', '#2c2724', '#14110f'];

/** A forged band round a rectangle: dark outline, a bevel, and a thin gold line inside it. */
function band(g, x, y, w, h, r, thick, metal = IRON, line = '#a9813f') {
  const ring = (inset, style, width) => { g.beginPath(); g.roundRect(x + inset, y + inset, w - 2 * inset, h - 2 * inset, Math.max(1, r - inset)); g.strokeStyle = style; g.lineWidth = width; g.stroke(); };
  ring(thick / 2, lin(g, 0, y, 0, y + h, ...metal), thick);
  ring(.75, '#000', 1.5); ring(1.9, '#ffffff30', 1);
  ring(thick - .2, '#000b', 1.6);
  if (line) ring(thick + 1.3, line, 1.4);
}
function rivet(g, x, y, r) { disc(g, x, y + 1, r + 1, '#000a'); disc(g, x, y, r, rad(g, x - r * .4, y - r * .4, 0, r * 1.4, '#fff0c0', '#a77d35', '#3b2708')); }

/** The gold work in the corners of a window. */
function filigree(g, x, y, sx, sy) {
  g.save(); g.translate(x, y); g.scale(sx, sy); g.lineCap = 'round'; shadow(g, 3, 1);
  g.strokeStyle = lin(g, 0, 0, 40, 40, ...GOLD); g.lineWidth = 2.6;
  g.beginPath(); g.moveTo(8, 46); g.lineTo(8, 17); g.quadraticCurveTo(8, 8, 17, 8); g.lineTo(46, 8); g.stroke();
  g.lineWidth = 1.7;
  g.beginPath(); g.moveTo(15, 34); g.bezierCurveTo(15, 20, 20, 15, 34, 15); g.stroke();
  g.beginPath(); g.moveTo(19, 30); g.bezierCurveTo(30, 34, 34, 24, 27, 22); g.bezierCurveTo(22, 22, 23, 28, 27, 27); g.stroke();
  g.beginPath(); g.moveTo(30, 19); g.bezierCurveTo(34, 30, 24, 34, 22, 27); g.stroke();
  poly(g, [[13, 4], [22, 13], [13, 22], [4, 13]]); g.fillStyle = lin(g, 4, 4, 22, 22, ...GOLD); g.fill(); noShadow(g);
  disc(g, 13, 13, 3.4, rad(g, 12, 12, 0, 5, '#ff8a6a', '#8c140e', '#3a0302'));
  g.restore();
}

function paintPanel() {
  const c = canvas(192, 192), g = c.getContext('2d'); seed = 5;
  g.beginPath(); g.roundRect(0, 0, 192, 192, 10); g.clip();
  g.fillStyle = '#1b1613'; g.fillRect(0, 0, 192, 192); // flat, since the middle is stretched and any grain would turn to blocks
  band(g, 0, 0, 192, 192, 10, 9);
  filigree(g, 2, 2, 1, 1); filigree(g, 190, 2, -1, 1); filigree(g, 2, 190, 1, -1); filigree(g, 190, 190, -1, -1);
  return c;
}
/** A small window for bars and tooltips. */
function paintPlate() {
  const c = canvas(96, 96), g = c.getContext('2d'); seed = 11;
  g.beginPath(); g.roundRect(0, 0, 96, 96, 9); g.fillStyle = '#17120ff0'; g.fill();
  band(g, 0, 0, 96, 96, 9, 5);
  for (const [x, y] of [[7, 7], [89, 7], [7, 89], [89, 89]]) rivet(g, x, y, 2.6);
  return c;
}
function paintButton(face, edge, line) {
  const c = canvas(96, 64), g = c.getContext('2d'); seed = 23;
  g.beginPath(); g.roundRect(1, 1, 94, 62, 8); g.fillStyle = lin(g, 0, 0, 0, 64, ...face); g.fill(); grain(g, 4, 4, 88, 56, 18);
  g.fillStyle = lin(g, 0, 4, 0, 30, '#ffffff22', '#ffffff00'); g.fillRect(6, 5, 84, 24);
  band(g, 1, 1, 94, 62, 8, 4, edge, line);
  return c;
}
/** The iron surround of an ability button. The middle stays clear for its picture. */
function paintSlot() {
  const c = canvas(96, 96), g = c.getContext('2d');
  band(g, 0, 0, 96, 96, 11, 8, ['#8a7f74', '#38312c', '#191513'], '#c39a52');
  for (const [x, y] of [[7.5, 7.5], [88.5, 7.5], [7.5, 88.5], [88.5, 88.5]]) rivet(g, x, y, 4);
  return c;
}
function paintEmptySlot() {
  const c = canvas(96, 96), g = c.getContext('2d'); seed = 31;
  g.beginPath(); g.roundRect(2, 2, 92, 92, 9); g.fillStyle = rad(g, 48, 48, 4, 66, '#1c1714', '#0b0908'); g.fill(); grain(g, 4, 4, 88, 88, 16);
  g.strokeStyle = '#6d5434'; g.globalAlpha = .45; g.lineWidth = 2; poly(g, [[48, 30], [66, 48], [48, 66], [30, 48]]); g.stroke();
  return c;
}
/** A soft light to put behind a button that is worth pressing. */
function paintGlow() {
  const c = canvas(128, 128), g = c.getContext('2d');
  g.shadowColor = '#fff'; g.shadowBlur = 20; g.fillStyle = '#fff';
  for (let i = 0; i < 3; i++) { g.beginPath(); g.roundRect(26, 26, 76, 76, 10); g.fill(); }
  g.shadowBlur = 0; g.globalCompositeOperation = 'destination-out'; g.beginPath(); g.roundRect(30, 30, 68, 68, 8); g.fill();
  return c;
}
/** The fill of a health or rage bar: light from above, tinted when drawn. */
function paintFill() {
  const c = canvas(16, 32), g = c.getContext('2d');
  g.fillStyle = lin(g, 0, 0, 0, 32, '#ffffff', '#cfcfcf', '#8a8a8a', '#6a6a6a'); g.fillRect(0, 0, 16, 32);
  g.fillStyle = '#ffffff55'; g.fillRect(0, 4, 16, 3);
  return c;
}
function paintBarFrame() {
  const c = canvas(96, 40), g = c.getContext('2d');
  g.beginPath(); g.roundRect(1, 1, 94, 38, 7); g.fillStyle = '#080605'; g.fill();
  return c;
}
function paintBarEdge() {
  const c = canvas(96, 40), g = c.getContext('2d');
  band(g, 0, 0, 96, 40, 8, 4, ['#d8b670', '#7d5c28', '#3d2a0e'], null);
  return c;
}
function paintKnob() {
  const c = canvas(48, 48), g = c.getContext('2d');
  shadow(g, 5, 2); poly(g, [[24, 3], [42, 24], [24, 45], [6, 24]]); g.fillStyle = lin(g, 6, 3, 42, 45, ...GOLD); g.fill(); noShadow(g);
  g.strokeStyle = '#1a1005'; g.lineWidth = 2; g.stroke(); disc(g, 24, 24, 7, rad(g, 22, 22, 0, 10, '#ff8a6a', '#8c140e', '#3a0302'));
  return c;
}
/** A thin gold rule with a jewel in the middle. */
function paintRule() {
  const c = canvas(256, 16), g = c.getContext('2d');
  g.fillStyle = lin(g, 0, 0, 256, 0, '#a9813f00', '#e6c374', '#a9813f00'); g.fillRect(0, 7, 256, 2);
  poly(g, [[128, 1], [135, 8], [128, 15], [121, 8]]); g.fillStyle = lin(g, 121, 1, 135, 15, ...GOLD); g.fill(); disc(g, 128, 8, 2.4, '#9a1a12');
  return c;
}
function paintRound(draw) {
  const c = canvas(96, 96), g = c.getContext('2d'); seed = 41;
  disc(g, 48, 48, 46, rad(g, 40, 34, 2, 62, '#3a2c22', '#17110d', '#0a0807')); g.save(); g.beginPath(); g.arc(48, 48, 44, 0, 7); g.clip(); draw(g); g.restore();
  g.lineWidth = 6; g.strokeStyle = lin(g, 0, 0, 0, 96, ...GOLD); g.beginPath(); g.arc(48, 48, 44, 0, 7); g.stroke();
  g.lineWidth = 1.6; g.strokeStyle = '#000'; g.beginPath(); g.arc(48, 48, 47, 0, 7); g.stroke(); g.beginPath(); g.arc(48, 48, 41, 0, 7); g.stroke();
  return c;
}
const emblemWarrior = g => { g.fillStyle = '#4a0f0c'; g.fillRect(0, 0, 96, 96); sword(g, 20, 80, 78, 18, 9); sword(g, 76, 80, 18, 18, 9); };
const emblemPaladin = g => {
  g.fillStyle = '#3a2c12'; g.fillRect(0, 0, 96, 96);
  const s = () => { g.beginPath(); g.moveTo(24, 22); g.quadraticCurveTo(48, 14, 72, 22); g.quadraticCurveTo(74, 58, 48, 80); g.quadraticCurveTo(22, 58, 24, 22); g.closePath(); };
  shadow(g, 6, 3); s(); g.fillStyle = lin(g, 24, 16, 72, 80, '#f4f0e4', '#b6ae98', '#6a624e'); g.fill(); noShadow(g); g.strokeStyle = '#d8b160'; g.lineWidth = 4; s(); g.stroke();
  g.fillStyle = lin(g, 0, 26, 0, 70, '#ffdf8a', '#a87a24'); g.fillRect(43, 26, 10, 42); g.fillRect(31, 36, 34, 10);
};
function paintGear() {
  const c = canvas(64, 64), g = c.getContext('2d');
  g.translate(32, 32); shadow(g, 4, 2); g.beginPath();
  for (let i = 0; i < 8; i++) { const a = i * Math.PI / 4; for (const [r, d] of [[19, -.26], [27, -.15], [27, .15], [19, .26]]) g.lineTo(Math.cos(a + d) * r, Math.sin(a + d) * r); }
  g.closePath(); g.moveTo(9, 0); g.arc(0, 0, 9, 0, 7, true); g.fillStyle = lin(g, -20, -26, 20, 26, ...GOLD); g.fill('evenodd'); noShadow(g); g.strokeStyle = '#1a1005'; g.lineWidth = 1.5; g.stroke();
  return c;
}
function paintWhite() { const c = canvas(8, 8), g = c.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, 8, 8); return c; }

// ------------------------------------------------------------------ money, and what enemies carry

/** A struck coin: a milled rim and a crown. */
function paintCoin(face, edge) {
  const c = canvas(48, 48), g = c.getContext('2d');
  shadow(g, 4, 2); disc(g, 24, 24, 21, lin(g, 6, 4, 42, 44, ...edge)); noShadow(g);
  g.strokeStyle = '#0007'; g.lineWidth = 1; for (let i = 0; i < 36; i++) { const a = i / 36 * 6.283; poly(g, [[24 + Math.cos(a) * 18.5, 24 + Math.sin(a) * 18.5], [24 + Math.cos(a) * 21, 24 + Math.sin(a) * 21]], false); g.stroke(); }
  disc(g, 24, 24, 16.5, rad(g, 18, 16, 1, 30, ...face)); g.strokeStyle = '#0008'; g.lineWidth = 1.4; g.beginPath(); g.arc(24, 24, 16.5, 0, 7); g.stroke();
  poly(g, [[14, 31], [12.5, 17], [19, 23], [24, 14], [29, 23], [35.5, 17], [34, 31]]); g.fillStyle = edge[2]; g.fill(); g.strokeStyle = face[0]; g.lineWidth = 1.2; g.stroke();
  g.fillStyle = edge[2]; g.fillRect(14, 33, 20, 3);
  g.strokeStyle = '#1009'; g.lineWidth = 1.6; g.beginPath(); g.arc(24, 24, 21, 0, 7); g.stroke();
  return c;
}
/** A drawstring sack with coins at its foot. */
function paintBag() {
  const c = canvas(64, 64), g = c.getContext('2d');
  shadow(g, 5, 2); g.beginPath(); g.moveTo(25, 20); g.bezierCurveTo(6, 32, 4, 58, 20, 59); g.lineTo(44, 59); g.bezierCurveTo(60, 58, 58, 32, 39, 20); g.closePath(); g.fillStyle = rad(g, 24, 32, 2, 42, '#b9884f', '#6f4522', '#2c180a'); g.fill(); noShadow(g); g.strokeStyle = '#170c04'; g.lineWidth = 1.8; g.stroke();
  poly(g, [[24, 20], [17, 7], [27, 11], [32, 5], [37, 11], [47, 7], [40, 20]]); g.fillStyle = lin(g, 17, 5, 47, 20, '#a87a45', '#4a2c14'); g.fill(); g.stroke();
  g.fillStyle = lin(g, 0, 17, 0, 24, ...GOLD); g.fillRect(22, 18, 20, 5); g.strokeRect(22, 18, 20, 5);
  for (const [x, y] of [[46, 55], [53, 50]]) { disc(g, x, y, 7, rad(g, x - 2, y - 2, 0, 9, ...GOLD)); g.strokeStyle = '#2a1a04'; g.lineWidth = 1.2; g.beginPath(); g.arc(x, y, 7, 0, 7); g.stroke(); }
  return c;
}
/** The way out: an open arch with daylight beyond, and an arrow leading through. */
function paintExit() {
  const c = canvas(96, 96), g = c.getContext('2d');
  disc(g, 48, 48, 45, rad(g, 48, 48, 4, 46, '#10301c', '#06140b'));
  g.lineWidth = 5; g.strokeStyle = lin(g, 0, 0, 0, 96, ...GOLD); g.beginPath(); g.arc(48, 48, 44, 0, 7); g.stroke();
  const arch = () => { g.beginPath(); g.moveTo(29, 76); g.lineTo(29, 42); g.arc(48, 42, 19, Math.PI, 0); g.lineTo(67, 76); g.closePath(); };
  arch(); g.fillStyle = lin(g, 0, 22, 0, 76, '#f4ffe4', '#9fe37a', '#2f7a34'); g.fill(); g.strokeStyle = '#8a8076'; g.lineWidth = 6; arch(); g.stroke(); g.strokeStyle = '#120d08'; g.lineWidth = 1.5; arch(); g.stroke();
  shadow(g, 4, 2); poly(g, [[48, 34], [61, 50], [53, 50], [53, 70], [43, 70], [43, 50], [35, 50]]); g.fillStyle = '#10301c'; g.fill(); noShadow(g); g.strokeStyle = '#f4ffe4'; g.lineWidth = 1.5; g.stroke();
  return c;
}
function paintLock() {
  const c = canvas(48, 48), g = c.getContext('2d');
  g.strokeStyle = lin(g, 14, 6, 34, 24, '#b8aea4', '#4a423c'); g.lineWidth = 5; g.beginPath(); g.moveTo(15, 24); g.lineTo(15, 17); g.arc(24, 17, 9, Math.PI, 0); g.lineTo(33, 24); g.stroke();
  shadow(g, 4, 2); g.beginPath(); g.roundRect(10, 22, 28, 21, 4); g.fillStyle = lin(g, 10, 22, 38, 43, '#a89070', '#5e4a30', '#2c2014'); g.fill(); noShadow(g); g.strokeStyle = '#120c06'; g.lineWidth = 1.5; g.stroke();
  disc(g, 24, 30, 3.4, '#120c06'); g.fillStyle = '#120c06'; g.fillRect(22.5, 31, 3, 7);
  return c;
}

const SILVER = ['#ffffff', '#b9c2cc', '#565f69'], PEWTER = ['#dfe2e0', '#8f9693', '#3d4341'], BRASS = ['#ffe9a8', '#c79a3e', '#5e3f10'], COPPER = ['#ffc9a0', '#c46a38', '#57240c'];
const shine = (g, pts, fill, edge = '#140d06', wide = 1.6) => { shadow(g, 6, 3); poly(g, pts); g.fillStyle = fill; g.fill(); noShadow(g); g.strokeStyle = edge; g.lineWidth = wide; g.lineJoin = 'round'; poly(g, pts); g.stroke(); };
function goblet(g, metal, jewel) {
  shadow(g, 7, 3); g.beginPath(); g.moveTo(24, 16); g.lineTo(72, 16); g.bezierCurveTo(72, 42, 62, 52, 52, 54); g.lineTo(52, 68); g.bezierCurveTo(52, 74, 70, 76, 70, 84); g.lineTo(26, 84); g.bezierCurveTo(26, 76, 44, 74, 44, 68); g.lineTo(44, 54); g.bezierCurveTo(34, 52, 24, 42, 24, 16); g.closePath();
  g.fillStyle = lin(g, 24, 0, 72, 0, metal[2], metal[0], metal[1], metal[2]); g.fill(); noShadow(g); g.strokeStyle = '#140d06'; g.lineWidth = 1.6; g.stroke();
  g.fillStyle = lin(g, 0, 12, 0, 20, '#3a0606', '#8c140e'); g.beginPath(); g.ellipse(48, 16, 24, 5, 0, 0, 7); g.fill(); g.strokeStyle = metal[0]; g.lineWidth = 2; g.stroke();
  if (jewel) for (const [x, r] of [[34, 4], [48, 5.5], [62, 4]]) disc(g, x, 32, r, rad(g, x - 1, 30, 0, r + 1, '#ffd0d0', jewel, '#300'));
  g.fillStyle = metal[0]; g.fillRect(43, 61, 10, 3);
}
/** In the order of Loot::EPicture. */
const LOOT = {
  Spoon(g) {
    g.save(); g.translate(48, 48); g.rotate(.7); shadow(g, 6, 3);
    g.beginPath(); g.ellipse(0, -24, 15, 20, 0, 0, 7); g.fillStyle = lin(g, -15, -44, 15, -4, ...PEWTER); g.fill(); noShadow(g); g.strokeStyle = '#141615'; g.lineWidth = 1.6; g.stroke();
    g.beginPath(); g.ellipse(-1, -25, 9, 13, 0, 0, 7); g.fillStyle = lin(g, 9, -12, -9, -38, '#e8ecea', '#5d6462'); g.fill();
    shine(g, [[-3, -5], [3, -5], [5, 34], [9, 42], [0, 47], [-9, 42], [-5, 34]], lin(g, -6, 0, 6, 0, ...PEWTER)); g.restore();
  },
  Candle(g) {
    glow(g, 48, 17, 22, '#ffb040', .9);
    shine(g, [[36, 78], [60, 78], [68, 86], [28, 86]], lin(g, 28, 0, 68, 0, ...BRASS));
    shine(g, [[44, 50], [52, 50], [51, 62], [56, 66], [51, 70], [52, 78], [44, 78], [45, 70], [40, 66], [45, 62]], lin(g, 40, 0, 56, 0, ...BRASS));
    shine(g, [[37, 44], [59, 44], [54, 51], [42, 51]], lin(g, 37, 0, 59, 0, ...BRASS));
    shine(g, [[43, 25], [53, 25], [53, 44], [43, 44]], lin(g, 43, 0, 53, 0, '#fff6dc', '#d9c9a0', '#8a7a58'));
    g.beginPath(); g.moveTo(48, 6); g.bezierCurveTo(55, 15, 55, 23, 48, 24); g.bezierCurveTo(41, 23, 42, 15, 48, 6); g.fillStyle = rad(g, 48, 19, 1, 12, '#fffbe0', '#ffc23a', '#e0560a'); g.fill();
  },
  Ring(g) {
    shadow(g, 7, 3); g.lineWidth = 11; g.strokeStyle = lin(g, 22, 30, 74, 86, ...BRASS); g.beginPath(); g.ellipse(48, 58, 26, 24, 0, 0, 7); g.stroke(); noShadow(g);
    g.lineWidth = 1.5; g.strokeStyle = '#1a1005'; for (const r of [31.5, 20.5]) { g.beginPath(); g.ellipse(48, 58, r, r - 2, 0, 0, 7); g.stroke(); }
    g.strokeStyle = '#fff4c8aa'; g.lineWidth = 2; g.beginPath(); g.ellipse(48, 58, 27, 25, 0, 3.4, 4.6); g.stroke();
    shine(g, [[32, 26], [40, 14], [56, 14], [64, 26], [56, 40], [40, 40]], lin(g, 32, 14, 64, 40, ...BRASS));
    disc(g, 48, 27, 8.5, rad(g, 45, 24, 1, 12, '#ffb0a0', '#b0140e', '#3a0302')); g.strokeStyle = '#1a1005'; g.lineWidth = 1.2; g.beginPath(); g.arc(48, 27, 8.5, 0, 7); g.stroke();
  },
  Goblet(g) { goblet(g, SILVER, '#c01818'); },
  Medal(g) {
    g.lineCap = 'round'; shadow(g, 5, 2); g.strokeStyle = '#7a1a14'; g.lineWidth = 9; poly(g, [[24, 6], [44, 42]], false); g.stroke(); poly(g, [[72, 6], [52, 42]], false); g.stroke(); noShadow(g);
    g.strokeStyle = '#e6c374'; g.lineWidth = 1.5; poly(g, [[24, 6], [44, 42]], false); g.stroke(); poly(g, [[72, 6], [52, 42]], false); g.stroke();
    shadow(g, 7, 3); disc(g, 48, 62, 25, lin(g, 23, 37, 73, 87, ...SILVER)); noShadow(g); g.strokeStyle = '#141615'; g.lineWidth = 1.6; g.beginPath(); g.arc(48, 62, 25, 0, 7); g.stroke();
    disc(g, 48, 62, 18, rad(g, 42, 54, 2, 30, '#e9eef2', '#8a939c', '#3a4148'));
    shine(g, [[48, 47], [52, 57], [63, 58], [54, 65], [58, 76], [48, 69], [38, 76], [42, 65], [33, 58], [44, 57]], lin(g, 33, 47, 63, 76, ...BRASS), '#2a1a04', 1.2);
  },
  Gem(g) {
    glow(g, 48, 50, 40, '#d01830', .5);
    shine(g, [[30, 20], [66, 20], [84, 40], [48, 84], [12, 40]], lin(g, 12, 20, 84, 84, '#ff8090', '#c01028', '#4a020c'), '#1a0004', 2);
    g.strokeStyle = '#ffd0d8aa'; g.lineWidth = 1.3;
    for (const l of [[[30, 20], [38, 40], [12, 40]], [[66, 20], [58, 40], [84, 40]], [[38, 40], [58, 40], [48, 84], [38, 40], [48, 20], [58, 40]]]) { poly(g, l, false); g.stroke(); }
    poly(g, [[31, 22], [46, 22], [37, 38], [17, 38]]); g.fillStyle = '#ffffff44'; g.fill();
    sparks(g, 33, 27, 6, 14, '#ffc0c8');
  },
  Tome(g) {
    shine(g, [[24, 16], [72, 12], [76, 80], [28, 86]], '#e8dcc0');
    shine(g, [[18, 12], [66, 8], [70, 76], [22, 82]], lin(g, 18, 8, 70, 82, '#8a2a20', '#561410', '#2a0806'));
    shine(g, [[18, 12], [27, 11], [31, 81], [22, 82]], '#3a0c08');
    g.strokeStyle = lin(g, 30, 14, 66, 74, ...BRASS); g.lineWidth = 2.6; poly(g, [[33, 17], [60, 15], [63, 70], [36, 73]]); g.stroke();
    poly(g, [[47, 28], [56, 43], [48, 60], [39, 44]]); g.fillStyle = lin(g, 39, 28, 56, 60, ...BRASS); g.fill(); disc(g, 47.5, 44, 4.5, rad(g, 46, 42, 0, 6, '#9fd0ff', '#1a4aa0'));
    for (const [x, y] of [[34, 18], [59, 16], [62, 68], [37, 71]]) rivet(g, x, y, 3);
  },
  Wood(g) {
    const log = (x0, y0, x1, y1, w) => { g.lineCap = 'round'; shadow(g, 5, 3); poly(g, [[x0, y0], [x1, y1]], false); g.strokeStyle = '#1c0f06'; g.lineWidth = w + 3; g.stroke(); noShadow(g); g.strokeStyle = lin(g, x0, y0 - w, x0, y0 + w, '#a87a45', '#5a3618'); g.lineWidth = w; g.stroke(); disc(g, x1, y1, w / 2, '#c9a070'); g.strokeStyle = '#6a4420'; g.lineWidth = 1; g.beginPath(); g.arc(x1, y1, w * .26, 0, 7); g.stroke(); };
    log(16, 70, 76, 62, 15); log(20, 52, 80, 42, 15); log(14, 86, 72, 82, 14);
    for (const [x, y] of [[30, 44], [56, 34], [44, 74], [66, 56]]) { poly(g, [[x, y], [x + 4, y - 9], [x + 7, y - 2]]); g.fillStyle = '#4a6a24'; g.fill(); }
    g.strokeStyle = lin(g, 40, 30, 50, 90, ...BRASS); g.lineWidth = 5; poly(g, [[44, 36], [48, 92]], false); g.stroke();
  },
  Iron(g) {
    shine(g, [[14, 58], [62, 48], [84, 60], [36, 72]], lin(g, 14, 48, 84, 72, '#d8e0e8', '#7d8894', '#3a424c'));
    shine(g, [[14, 58], [36, 72], [36, 86], [14, 70]], '#3a424c'); shine(g, [[36, 72], [84, 60], [84, 74], [36, 86]], lin(g, 36, 60, 84, 86, '#8b96a2', '#2c333c'));
    shine(g, [[24, 20], [44, 16], [50, 40], [30, 44]], lin(g, 24, 16, 50, 44, '#aab5c0', '#4a525c'));
    for (const [x, y] of [[32, 24], [38, 36]]) rivet(g, x, y, 3.4);
    for (const [x, y] of [[62, 30], [74, 40], [70, 18]]) { disc(g, x, y, 7, lin(g, x - 7, y - 7, x + 7, y + 7, '#e8eef4', '#4a525c')); g.strokeStyle = '#14181d'; g.lineWidth = 1.3; g.beginPath(); g.arc(x, y, 7, 0, 7); g.stroke(); g.fillStyle = '#20262e'; g.fillRect(x - 4, y - 1, 8, 2); }
  },
  Linen(g) {
    const fold = (y, c0, c1) => shine(g, [[16, y + 8], [56, y - 4], [82, y + 8], [42, y + 22]], lin(g, 16, y - 4, 82, y + 22, c0, c1), '#4a4232', 1.4);
    fold(52, '#cfc4a8', '#8d8268'); fold(40, '#e2d9c0', '#a89c80'); fold(28, '#fbf7ea', '#cfc4a8');
    g.strokeStyle = '#8d826866'; g.lineWidth = 1; for (let i = 0; i < 6; i++) { poly(g, [[24 + i * 7, 38 - i * 2], [50 + i * 5, 50 - i * 2]], false); g.stroke(); }
    g.strokeStyle = '#7a1a14'; g.lineWidth = 4; poly(g, [[34, 32], [62, 44], [62, 70]], false); g.stroke();
  },
  Wax(g) {
    shine(g, [[24, 22], [38, 16], [62, 66], [48, 73]], lin(g, 24, 16, 62, 73, '#d8382a', '#8c140e', '#4a0402'), '#1a0200');
    shine(g, [[24, 22], [38, 16], [35, 9], [23, 14]], lin(g, 23, 9, 38, 22, '#fff0c0', '#a77d35'), '#2a1a04');
    g.beginPath(); for (let i = 0; i <= 16; i++) { const a = i / 16 * 6.283, r = 19 + rnd(-3, 4); g.lineTo(62 + Math.cos(a) * r, 70 + Math.sin(a) * r * .8); } g.closePath(); shadow(g, 6, 3); g.fillStyle = rad(g, 56, 62, 2, 28, '#e8503a', '#a01810', '#4a0402'); g.fill(); noShadow(g);
    g.strokeStyle = '#5a0a04'; g.lineWidth = 2.4; g.beginPath(); g.arc(62, 70, 10, 0, 7); g.stroke(); poly(g, [[62, 63], [62, 77], [62, 70], [56, 70], [68, 70]], false); g.stroke();
  },
  Stitching(g) {
    shine(g, [[24, 24], [66, 24], [66, 32], [24, 32]], lin(g, 24, 0, 66, 0, '#b9884f', '#6f4522')); shine(g, [[24, 68], [66, 68], [66, 76], [24, 76]], lin(g, 24, 0, 66, 0, '#b9884f', '#6f4522'));
    shine(g, [[30, 32], [60, 32], [60, 68], [30, 68]], lin(g, 30, 0, 60, 0, '#2c2118', '#6a5038', '#2c2118'));
    g.strokeStyle = '#d8c8a0'; g.lineWidth = 2; for (let y = 36; y < 68; y += 5) { poly(g, [[30, y], [60, y + 3]], false); g.stroke(); }
    g.lineWidth = 2.2; g.beginPath(); g.moveTo(60, 50); g.bezierCurveTo(84, 56, 62, 86, 46, 86); g.stroke();
    shine(g, [[58, 58], [84, 12], [88, 14], [62, 60]], lin(g, 58, 12, 88, 60, '#f4f8fc', '#8d98a4'), '#14181d', 1);
    g.strokeStyle = '#14181d'; g.lineWidth = 1.6; g.beginPath(); g.ellipse(83, 19, 1.4, 4, .5, 0, 7); g.stroke();
  },
  Jelly(g) {
    glow(g, 48, 58, 40, '#70e040', .45);
    g.beginPath(); g.moveTo(48, 18); g.bezierCurveTo(58, 40, 82, 46, 82, 66); g.bezierCurveTo(82, 84, 62, 84, 48, 82); g.bezierCurveTo(30, 85, 14, 82, 15, 66); g.bezierCurveTo(16, 48, 40, 40, 48, 18); g.closePath(); shadow(g, 7, 3);
    g.fillStyle = rad(g, 38, 52, 3, 52, '#d8ff9a', '#5ab828', '#163a08'); g.fill(); noShadow(g); g.strokeStyle = '#0e2404'; g.lineWidth = 1.8; g.stroke();
    disc(g, 36, 56, 6, '#f0ffd088'); disc(g, 60, 66, 4, '#f0ffd055'); disc(g, 52, 46, 2.4, '#f0ffd088');
  },
  Trophy(g) {
    glow(g, 48, 46, 44, '#ffd060', .5);
    shine(g, [[20, 16], [76, 16], [72, 62], [48, 86], [24, 62]], lin(g, 20, 16, 76, 86, '#8a5a32', '#4a2c14', '#241206'));
    g.strokeStyle = lin(g, 20, 16, 76, 86, ...BRASS); g.lineWidth = 3; poly(g, [[26, 21], [70, 21], [67, 60], [48, 79], [29, 60]]); g.stroke();
    g.beginPath(); g.moveTo(35, 46); g.bezierCurveTo(33, 24, 63, 24, 61, 46); g.lineTo(56, 51); g.lineTo(55, 60); g.lineTo(41, 60); g.lineTo(40, 51); g.closePath(); g.fillStyle = rad(g, 43, 36, 2, 28, '#fff4d0', '#d8b060', '#6a4a18'); g.fill(); g.strokeStyle = '#1a1005'; g.lineWidth = 1.4; g.stroke();
    for (const x of [42, 54]) disc(g, x, 45, 4, '#2a1202');
    shine(g, [[34, 26], [22, 6], [40, 20]], lin(g, 22, 6, 40, 26, ...BRASS), '#2a1a04', 1); shine(g, [[62, 26], [74, 6], [56, 20]], lin(g, 74, 6, 56, 26, ...BRASS), '#2a1a04', 1);
  },
  Dust(g) {
    glow(g, 48, 56, 40, '#a070ff', .55);
    shine(g, [[30, 40], [66, 40], [78, 74], [64, 86], [32, 86], [18, 74]], rad(g, 40, 56, 2, 46, '#c8b0ff', '#6a48b8', '#241448'), '#150a2a');
    g.strokeStyle = lin(g, 30, 30, 66, 40, ...BRASS); g.lineWidth = 6; poly(g, [[32, 38], [64, 38]], false); g.stroke();
    shine(g, [[34, 34], [40, 20], [56, 20], [62, 34]], lin(g, 34, 20, 62, 34, '#b9884f', '#6f4522'), '#170c04', 1.4);
    sparks(g, 48, 60, 12, 24, '#f0e4ff');
  },
  Ruby(g) {
    glow(g, 48, 48, 38, '#c01828', .55);
    shine(g, [[34, 20], [62, 20], [80, 40], [48, 84], [16, 40]], lin(g, 16, 20, 80, 84, '#ffb0b0', '#c01828', '#3a0208'), '#3a0208', 2);
    shine(g, [[34, 20], [62, 20], [64, 40], [32, 40]], lin(g, 32, 20, 64, 40, '#ffffff', '#ffb0b0', '#c01828'), '#3a0208', 1.2);
    g.strokeStyle = '#ffffff66'; g.lineWidth = 1.2; poly(g, [[16, 40], [80, 40]], false); g.stroke(); poly(g, [[32, 40], [48, 84], [64, 40]], false); g.stroke();
    sparks(g, 40, 32, 4, 12, '#ffffff');
  },
  Sapphire(g) {
    glow(g, 48, 48, 38, '#2050d0', .55);
    shine(g, [[34, 20], [62, 20], [80, 40], [48, 84], [16, 40]], lin(g, 16, 20, 80, 84, '#b8d0ff', '#2050d0', '#081848'), '#081848', 2);
    shine(g, [[34, 20], [62, 20], [64, 40], [32, 40]], lin(g, 32, 20, 64, 40, '#ffffff', '#b8d0ff', '#2050d0'), '#081848', 1.2);
    g.strokeStyle = '#ffffff66'; g.lineWidth = 1.2; poly(g, [[16, 40], [80, 40]], false); g.stroke(); poly(g, [[32, 40], [48, 84], [64, 40]], false); g.stroke();
    sparks(g, 40, 32, 4, 12, '#ffffff');
  },
  Emerald(g) {
    glow(g, 48, 48, 38, '#18a050', .55);
    shine(g, [[34, 20], [62, 20], [80, 40], [48, 84], [16, 40]], lin(g, 16, 20, 80, 84, '#b8ffc8', '#18a050', '#043818'), '#043818', 2);
    shine(g, [[34, 20], [62, 20], [64, 40], [32, 40]], lin(g, 32, 20, 64, 40, '#ffffff', '#b8ffc8', '#18a050'), '#043818', 1.2);
    g.strokeStyle = '#ffffff66'; g.lineWidth = 1.2; poly(g, [[16, 40], [80, 40]], false); g.stroke(); poly(g, [[32, 40], [48, 84], [64, 40]], false); g.stroke();
    sparks(g, 40, 32, 4, 12, '#ffffff');
  },
  Topaz(g) {
    glow(g, 48, 48, 38, '#e0a010', .55);
    shine(g, [[34, 20], [62, 20], [80, 40], [48, 84], [16, 40]], lin(g, 16, 20, 80, 84, '#fff0a8', '#e0a010', '#5a3404'), '#5a3404', 2);
    shine(g, [[34, 20], [62, 20], [64, 40], [32, 40]], lin(g, 32, 20, 64, 40, '#ffffff', '#fff0a8', '#e0a010'), '#5a3404', 1.2);
    g.strokeStyle = '#ffffff66'; g.lineWidth = 1.2; poly(g, [[16, 40], [80, 40]], false); g.stroke(); poly(g, [[32, 40], [48, 84], [64, 40]], false); g.stroke();
    sparks(g, 40, 32, 4, 12, '#ffffff');
  },
  Fury(g) {
    glow(g, 48, 58, 36, '#d8301a', .45);
    const flask = () => { g.beginPath(); g.moveTo(40, 18); g.lineTo(56, 18); g.lineTo(56, 36); g.bezierCurveTo(80, 46, 80, 86, 48, 86); g.bezierCurveTo(16, 86, 16, 46, 40, 36); g.closePath(); };
    shadow(g, 6, 3); flask(); g.fillStyle = '#cfe4ec55'; g.fill(); noShadow(g);
    g.save(); flask(); g.clip(); g.fillStyle = rad(g, 38, 56, 3, 44, '#ffb090', '#d8301a', '#4a0602'); g.fillRect(12, 46, 72, 44); g.restore();
    g.strokeStyle = '#101418'; g.lineWidth = 2; flask(); g.stroke();
    shine(g, [[38, 10], [58, 10], [56, 20], [40, 20]], lin(g, 38, 0, 58, 0, '#b9884f', '#6f4522'), '#170c04', 1.2);
    g.strokeStyle = '#ffffff99'; g.lineWidth = 3.4; g.beginPath(); g.moveTo(30, 58); g.bezierCurveTo(29, 68, 34, 76, 42, 78); g.stroke();
    disc(g, 54, 60, 3, '#ffffff66'); disc(g, 46, 70, 2, '#ffffff55');
  },
  Stoneskin(g) {
    glow(g, 48, 58, 36, '#8a7a62', .45);
    const flask = () => { g.beginPath(); g.moveTo(40, 18); g.lineTo(56, 18); g.lineTo(56, 36); g.bezierCurveTo(80, 46, 80, 86, 48, 86); g.bezierCurveTo(16, 86, 16, 46, 40, 36); g.closePath(); };
    shadow(g, 6, 3); flask(); g.fillStyle = '#cfe4ec55'; g.fill(); noShadow(g);
    g.save(); flask(); g.clip(); g.fillStyle = rad(g, 38, 56, 3, 44, '#e8e0d0', '#8a7a62', '#332a1c'); g.fillRect(12, 46, 72, 44); g.restore();
    g.strokeStyle = '#101418'; g.lineWidth = 2; flask(); g.stroke();
    shine(g, [[38, 10], [58, 10], [56, 20], [40, 20]], lin(g, 38, 0, 58, 0, '#b9884f', '#6f4522'), '#170c04', 1.2);
    g.strokeStyle = '#ffffff99'; g.lineWidth = 3.4; g.beginPath(); g.moveTo(30, 58); g.bezierCurveTo(29, 68, 34, 76, 42, 78); g.stroke();
    disc(g, 54, 60, 3, '#ffffff66'); disc(g, 46, 70, 2, '#ffffff55');
  },
  Quicksilver(g) {
    glow(g, 48, 58, 36, '#9ab4c8', .45);
    const flask = () => { g.beginPath(); g.moveTo(40, 18); g.lineTo(56, 18); g.lineTo(56, 36); g.bezierCurveTo(80, 46, 80, 86, 48, 86); g.bezierCurveTo(16, 86, 16, 46, 40, 36); g.closePath(); };
    shadow(g, 6, 3); flask(); g.fillStyle = '#cfe4ec55'; g.fill(); noShadow(g);
    g.save(); flask(); g.clip(); g.fillStyle = rad(g, 38, 56, 3, 44, '#ffffff', '#9ab4c8', '#384a5a'); g.fillRect(12, 46, 72, 44); g.restore();
    g.strokeStyle = '#101418'; g.lineWidth = 2; flask(); g.stroke();
    shine(g, [[38, 10], [58, 10], [56, 20], [40, 20]], lin(g, 38, 0, 58, 0, '#b9884f', '#6f4522'), '#170c04', 1.2);
    g.strokeStyle = '#ffffff99'; g.lineWidth = 3.4; g.beginPath(); g.moveTo(30, 58); g.bezierCurveTo(29, 68, 34, 76, 42, 78); g.stroke();
    disc(g, 54, 60, 3, '#ffffff66'); disc(g, 46, 70, 2, '#ffffff55');
  },
  RageElixir(g) {
    glow(g, 48, 58, 36, '#e0700a', .45);
    const flask = () => { g.beginPath(); g.moveTo(40, 18); g.lineTo(56, 18); g.lineTo(56, 36); g.bezierCurveTo(80, 46, 80, 86, 48, 86); g.bezierCurveTo(16, 86, 16, 46, 40, 36); g.closePath(); };
    shadow(g, 6, 3); flask(); g.fillStyle = '#cfe4ec55'; g.fill(); noShadow(g);
    g.save(); flask(); g.clip(); g.fillStyle = rad(g, 38, 56, 3, 44, '#ffd080', '#e0700a', '#4a1c02'); g.fillRect(12, 46, 72, 44); g.restore();
    g.strokeStyle = '#101418'; g.lineWidth = 2; flask(); g.stroke();
    shine(g, [[38, 10], [58, 10], [56, 20], [40, 20]], lin(g, 38, 0, 58, 0, '#b9884f', '#6f4522'), '#170c04', 1.2);
    g.strokeStyle = '#ffffff99'; g.lineWidth = 3.4; g.beginPath(); g.moveTo(30, 58); g.bezierCurveTo(29, 68, 34, 76, 42, 78); g.stroke();
    disc(g, 54, 60, 3, '#ffffff66'); disc(g, 46, 70, 2, '#ffffff55');
  },
  Whetstone(g) {
    shine(g, [[12, 60], [62, 34], [86, 46], [36, 74]], lin(g, 12, 34, 86, 74, '#d8d4cc', '#8a857c', '#45423c'), '#1c1a17');
    shine(g, [[12, 60], [36, 74], [36, 84], [12, 70]], '#55524b', '#1c1a17'); shine(g, [[36, 74], [86, 46], [86, 56], [36, 84]], lin(g, 36, 46, 86, 84, '#8a857c', '#45423c'), '#1c1a17');
    shine(g, [[40, 46], [84, 10], [88, 14], [46, 52]], lin(g, 40, 10, 88, 52, ...STEEL), '#14181d', 1.2);
    sparks(g, 44, 50, 8, 16, '#ffe8a0');
  },
};
function paintLoot(name) { const c = canvas(96, 96), g = c.getContext('2d'); seed = 301 + name.length * 17; LOOT[name](g); noShadow(g); return c; }

// ------------------------------------------------------------------ the gear places, in the order of Loot::ESlot, then a staff and a bow for weapons that are one

const STEEL = ['#eef4fa', '#8d98a4', '#2f363f'];
const WEAR = {
  Helm(g) {
    shine(g, [[22, 46], [28, 24], [48, 14], [68, 24], [74, 46], [74, 78], [60, 82], [60, 52], [36, 52], [36, 82], [22, 78]], lin(g, 22, 14, 74, 82, ...STEEL));
    g.fillStyle = '#08090b'; g.fillRect(36, 52, 24, 26);
    shine(g, [[44, 40], [52, 40], [50, 70], [46, 70]], lin(g, 44, 0, 52, 0, ...STEEL), '#14181d', 1.2);
    g.fillStyle = lin(g, 20, 0, 76, 0, '#7d5c28', '#f2d58c', '#7d5c28'); g.fillRect(22, 44, 52, 8);
    for (const x of [28, 48, 68]) rivet(g, x, 48, 2.6);
  },
  Neck(g) {
    g.strokeStyle = lin(g, 14, 10, 82, 60, ...BRASS); g.lineWidth = 4; g.setLineDash([5, 2]); g.beginPath(); g.moveTo(16, 12); g.bezierCurveTo(16, 56, 40, 60, 48, 60); g.bezierCurveTo(56, 60, 80, 56, 80, 12); g.stroke(); g.setLineDash([]);
    shine(g, [[48, 52], [64, 66], [48, 88], [32, 66]], lin(g, 32, 52, 64, 88, ...BRASS));
    disc(g, 48, 68, 8, rad(g, 45, 65, 1, 12, '#ffb0a0', '#b0140e', '#3a0302'));
  },
  Wrist(g) {
    g.save(); g.translate(48, 48); g.rotate(-.5);
    shine(g, [[-22, -34], [22, -34], [15, 34], [-15, 34]], lin(g, -22, 0, 22, 0, '#2f363f', '#eef4fa', '#5a646e'));
    for (const [y, w] of [[-34, 46], [-6, 40], [26, 34]]) { g.fillStyle = lin(g, -w / 2, 0, w / 2, 0, '#7d5c28', '#f2d58c', '#7d5c28'); g.fillRect(-w / 2, y, w, 8); g.strokeStyle = '#2a1a04'; g.lineWidth = 1; g.strokeRect(-w / 2, y, w, 8); }
    disc(g, 0, -2, 3, '#8c140e'); g.restore();
  },
  Hands(g) {
    g.save(); g.translate(46, 50); g.rotate(-.35);
    shine(g, [[-18, 16], [18, 16], [23, 40], [-23, 40]], lin(g, -23, 0, 23, 0, ...STEEL));
    for (let i = 0; i < 4; i++) { const x = -18 + i * 9.4, top = [-34, -40, -38, -28][i]; g.beginPath(); g.roundRect(x, top, 8.6, 34 - top - 30, 4); g.roundRect(x, top, 8.6, -top - 2, 4); g.fillStyle = lin(g, x, 0, x + 9, 0, '#f4f8fc', '#77828e', '#2c333c'); g.fill(); g.strokeStyle = '#101419'; g.lineWidth = 1.2; g.stroke(); }
    shine(g, [[-20, -8], [19, -8], [18, 18], [-18, 18]], lin(g, -20, -8, 20, 18, ...STEEL));
    shine(g, [[19, -2], [30, -14], [36, -8], [21, 14]], lin(g, 19, -14, 36, 14, ...STEEL));
    g.fillStyle = lin(g, -23, 0, 23, 0, '#7d5c28', '#f2d58c', '#7d5c28'); g.fillRect(-20, 15, 40, 7); g.restore();
  },
  Belt(g) {
    shine(g, [[6, 36], [90, 36], [90, 58], [6, 58]], lin(g, 0, 36, 0, 58, '#8a5a32', '#4a2c14', '#241206'));
    g.strokeStyle = '#d8b67088'; g.lineWidth = 1.2; g.setLineDash([4, 3]); for (const y of [40, 54]) { poly(g, [[8, y], [88, y]], false); g.stroke(); } g.setLineDash([]);
    for (const x of [18, 76]) rivet(g, x, 47, 3.4);
    g.lineWidth = 8; g.strokeStyle = lin(g, 32, 28, 64, 66, ...BRASS); g.beginPath(); g.roundRect(34, 30, 28, 34, 6); g.stroke(); g.lineWidth = 1.4; g.strokeStyle = '#1a1005'; g.beginPath(); g.roundRect(30, 26, 36, 42, 8); g.stroke(); g.beginPath(); g.roundRect(38, 34, 20, 26, 4); g.stroke();
    g.fillStyle = lin(g, 46, 0, 66, 0, ...BRASS); g.fillRect(46, 44, 22, 6);
  },
  Pants(g) {
    shine(g, [[24, 10], [72, 10], [76, 34], [68, 86], [54, 86], [50, 40], [46, 40], [42, 86], [28, 86], [20, 34]], lin(g, 20, 10, 76, 86, ...STEEL));
    g.fillStyle = lin(g, 22, 0, 74, 0, '#7d5c28', '#f2d58c', '#7d5c28'); g.fillRect(24, 10, 48, 8);
    for (const [x, y] of [[33, 54], [63, 54]]) { disc(g, x, y, 9, rad(g, x - 3, y - 3, 1, 12, ...STEEL)); g.strokeStyle = '#14181d'; g.lineWidth = 1.3; g.beginPath(); g.arc(x, y, 9, 0, 7); g.stroke(); disc(g, x, y, 2.6, '#e6c374'); }
    g.strokeStyle = '#14181d'; g.lineWidth = 1.4; for (const y of [70, 76]) { poly(g, [[27, y], [43, y]], false); g.stroke(); poly(g, [[53, y], [69, y]], false); g.stroke(); }
  },
  Trinket(g) {
    glow(g, 48, 56, 34, '#60a0ff', .5);
    g.strokeStyle = lin(g, 34, 6, 62, 30, ...BRASS); g.lineWidth = 4; g.beginPath(); g.arc(48, 18, 10, 0, 7); g.stroke();
    shine(g, [[34, 30], [62, 30], [68, 40], [28, 40]], lin(g, 28, 0, 68, 0, ...BRASS));
    shine(g, [[32, 40], [64, 40], [60, 74], [36, 74]], lin(g, 32, 40, 64, 74, '#dff2ff', '#3a7ac8', '#0a2448'));
    shine(g, [[30, 74], [66, 74], [62, 86], [34, 86]], lin(g, 30, 0, 66, 0, ...BRASS));
    g.strokeStyle = lin(g, 32, 40, 64, 74, ...BRASS); g.lineWidth = 3; for (const x of [40, 56]) { poly(g, [[x, 40], [x, 74]], false); g.stroke(); }
    sparks(g, 48, 56, 8, 18, '#cfe8ff');
  },
  Weapon(g) {
    g.save(); g.translate(48, 48); g.rotate(.75);
    shine(g, [[-7, -42], [0, -50], [7, -42], [6, 14], [-6, 14]], lin(g, -7, 0, 7, 0, ...STEEL), '#14181d', 1.4);
    g.strokeStyle = '#14181d88'; g.lineWidth = 1.4; poly(g, [[0, -42], [0, 12]], false); g.stroke();
    shine(g, [[-22, 14], [22, 14], [20, 22], [-20, 22]], lin(g, -22, 0, 22, 0, ...BRASS), '#2a1a04', 1.2);
    shine(g, [[-5, 22], [5, 22], [5, 40], [-5, 40]], lin(g, -5, 0, 5, 0, '#8a5a32', '#4a2c14'), '#170c04', 1.2);
    disc(g, 0, 45, 7, rad(g, -3, 42, 1, 10, ...BRASS)); disc(g, 0, 18, 3, '#b0140e'); g.restore();
  },
  Cloak(g) {
    shine(g, [[34, 14], [62, 14], [84, 80], [66, 86], [56, 74], [46, 88], [32, 76], [12, 82]], lin(g, 12, 14, 84, 88, '#c0342a', '#7a1a1e', '#3a0a0c'), '#1a0204', 1.8);
    g.strokeStyle = '#00000055'; g.lineWidth = 3; for (const [a, b] of [[40, 30], [48, 48], [56, 66]]) { g.beginPath(); g.moveTo(a, 22); g.quadraticCurveTo(a - 4, 54, b, 78); g.stroke(); }
    g.strokeStyle = lin(g, 30, 10, 66, 24, ...BRASS); g.lineWidth = 5; g.beginPath(); g.moveTo(34, 15); g.quadraticCurveTo(48, 28, 62, 15); g.stroke();
    for (const x of [34, 62]) disc(g, x, 15, 5.5, rad(g, x - 2, 13, 1, 8, ...BRASS));
  },
  Hat(g) {
    shine(g, [[8, 66], [30, 56], [66, 56], [88, 66], [70, 76], [26, 76]], lin(g, 8, 56, 88, 76, '#8a5a32', '#4a2c14', '#241206'), '#170c04', 1.6);
    shine(g, [[28, 62], [34, 26], [48, 20], [62, 26], [68, 62], [48, 68]], lin(g, 28, 20, 68, 68, '#a8703c', '#5e3818', '#2c1808'), '#170c04', 1.6);
    g.strokeStyle = lin(g, 28, 0, 68, 0, ...BRASS); g.lineWidth = 7; g.beginPath(); g.moveTo(30, 54); g.quadraticCurveTo(48, 62, 66, 54); g.stroke();
    shine(g, [[62, 50], [70, 22], [82, 8], [80, 28], [68, 52]], lin(g, 62, 8, 82, 52, '#f4f0e4', '#9fb8d8'), '#23344a', 1.2);
  },
  Staff(g) {
    g.save(); g.translate(48, 48); g.rotate(.6);
    shine(g, [[-4, -24], [4, -24], [3, 46], [-3, 46]], lin(g, -4, 0, 4, 0, '#a8703c', '#4a2c14'), '#170c04', 1.3);
    g.strokeStyle = lin(g, -16, -46, 16, -20, ...BRASS); g.lineWidth = 4; g.beginPath(); g.arc(0, -34, 13, .25 * Math.PI, .75 * Math.PI, false); g.stroke();
    g.beginPath(); g.moveTo(-9, -25); g.quadraticCurveTo(-20, -38, -8, -48); g.moveTo(9, -25); g.quadraticCurveTo(20, -38, 8, -48); g.stroke();
    glow(g, 0, -35, 20, '#60c0ff', .7); disc(g, 0, -35, 9, rad(g, -3, -38, 1, 12, '#ffffff', '#3a90e0', '#0a2448')); g.restore();
  },
  Bow(g) {
    g.save(); g.translate(48, 48); g.rotate(.6);
    g.lineCap = 'round'; g.strokeStyle = '#170c04'; g.lineWidth = 9; const limb = () => { g.beginPath(); g.moveTo(-14, -42); g.bezierCurveTo(16, -30, 16, -10, 8, 0); g.bezierCurveTo(16, 10, 16, 30, -14, 42); };
    shadow(g, 6, 3); limb(); g.stroke(); noShadow(g); g.strokeStyle = lin(g, -14, -42, 16, 42, '#c08850', '#6f4522', '#c08850'); g.lineWidth = 6; limb(); g.stroke();
    g.strokeStyle = '#e8e0c8'; g.lineWidth = 1.6; poly(g, [[-14, -42], [-14, 42]], false); g.stroke();
    g.strokeStyle = lin(g, 0, -8, 16, 8, ...BRASS); g.lineWidth = 9; poly(g, [[9, -7], [9, 7]], false); g.stroke(); g.restore();
  },
};
function paintWear(name) { const c = canvas(96, 96), g = c.getContext('2d'); seed = 401 + name.length * 13; WEAR[name](g); noShadow(g); return c; }

// ------------------------------------------------------------------ talent emblems, in the order of Loot::EGlyph

/** Each is drawn about the middle of a 64 square, filled with the pale gold set by paintGlyph. */
const fill = (g, pts) => { poly(g, pts); g.fill(); g.stroke(); };
const ring = (g, x, y, r, w) => { g.save(); g.lineWidth = w + 2.4; g.beginPath(); g.arc(x, y, r, 0, 7); g.stroke(); g.lineWidth = w; g.strokeStyle = g.fillStyle; g.beginPath(); g.arc(x, y, r, 0, 7); g.stroke(); g.restore(); };
const dot = (g, x, y, r) => { g.beginPath(); g.arc(x, y, r, 0, 7); g.fill(); g.stroke(); };
const GLYPHS = {
  Heart(g) { g.beginPath(); g.moveTo(32, 52); g.bezierCurveTo(2, 34, 12, 8, 32, 22); g.bezierCurveTo(52, 8, 62, 34, 32, 52); g.fill(); g.stroke(); },
  Shield(g) { g.beginPath(); g.moveTo(13, 13); g.quadraticCurveTo(32, 6, 51, 13); g.quadraticCurveTo(52, 40, 32, 56); g.quadraticCurveTo(12, 40, 13, 13); g.fill(); g.stroke(); g.save(); g.fillStyle = '#5a3c10'; g.fillRect(29, 17, 6, 28); g.fillRect(21, 25, 22, 6); g.restore(); },
  Horn(g) { g.beginPath(); g.moveTo(10, 40); g.bezierCurveTo(30, 40, 40, 30, 46, 12); g.lineTo(56, 20); g.bezierCurveTo(52, 44, 34, 54, 14, 50); g.closePath(); g.fill(); g.stroke(); dot(g, 12, 45, 5); },
  Eye(g) { g.beginPath(); g.moveTo(8, 32); g.quadraticCurveTo(32, 8, 56, 32); g.quadraticCurveTo(32, 56, 8, 32); g.fill(); g.stroke(); g.save(); g.fillStyle = '#8c140e'; dot(g, 32, 32, 9); g.fillStyle = '#120404'; dot(g, 32, 32, 4); g.restore(); },
  Fist(g) { g.beginPath(); g.roundRect(14, 22, 36, 24, 7); g.fill(); g.stroke(); for (let i = 0; i < 4; i++) { g.beginPath(); g.roundRect(14 + i * 9, 12, 9, 17, 4); g.fill(); g.stroke(); } g.beginPath(); g.roundRect(20, 45, 24, 11, 3); g.fill(); g.stroke(); },
  Bolt(g) { fill(g, [[38, 6], [14, 36], [29, 36], [24, 58], [50, 25], [34, 25]]); },
  Skull(g) { g.beginPath(); g.moveTo(14, 30); g.bezierCurveTo(12, 2, 52, 2, 50, 30); g.lineTo(43, 39); g.lineTo(43, 52); g.lineTo(21, 52); g.lineTo(21, 39); g.closePath(); g.fill(); g.stroke(); g.save(); g.fillStyle = '#20100a'; dot(g, 24, 29, 6); dot(g, 40, 29, 6); g.fillRect(27, 44, 2, 8); g.fillRect(35, 44, 2, 8); g.restore(); },
  Sword(g) { fill(g, [[52, 8], [50, 20], [27, 44], [20, 37], [43, 12]]); fill(g, [[14, 34], [30, 50], [26, 54], [10, 38]]); fill(g, [[16, 44], [21, 49], [12, 57], [8, 53]]); },
  Drop(g) { g.beginPath(); g.moveTo(32, 6); g.bezierCurveTo(40, 24, 50, 30, 50, 41); g.arc(32, 40, 18, 0, Math.PI); g.bezierCurveTo(14, 30, 24, 24, 32, 6); g.fill(); g.stroke(); },
  Swirl(g) { for (let i = 0; i < 3; i++) { g.save(); g.translate(32, 32); g.rotate(i * 2.094); g.beginPath(); g.moveTo(0, -6); g.bezierCurveTo(14, -26, 30, -12, 25, 6); g.bezierCurveTo(22, -8, 12, -12, 5, -1); g.closePath(); g.fill(); g.stroke(); g.restore(); } dot(g, 32, 32, 5); },
  Flame(g) { g.beginPath(); g.moveTo(32, 6); g.bezierCurveTo(40, 20, 52, 26, 50, 42); g.bezierCurveTo(48, 62, 16, 62, 14, 42); g.bezierCurveTo(14, 30, 22, 26, 22, 18); g.bezierCurveTo(30, 26, 26, 14, 32, 6); g.fill(); g.stroke(); g.save(); g.fillStyle = '#c2401c'; g.beginPath(); g.moveTo(32, 30); g.bezierCurveTo(44, 42, 42, 54, 32, 54); g.bezierCurveTo(22, 54, 20, 42, 32, 30); g.fill(); g.restore(); },
  Axe(g) { fill(g, [[44, 10], [52, 18], [18, 55], [10, 47]]); g.beginPath(); g.moveTo(34, 8); g.bezierCurveTo(16, 4, 8, 20, 12, 34); g.bezierCurveTo(18, 24, 24, 26, 30, 30); g.lineTo(44, 16); g.closePath(); g.fill(); g.stroke(); },
  Fang(g) { for (const x of [10, 25, 40]) { g.beginPath(); g.moveTo(x, 12); g.quadraticCurveTo(x + 20, 26, x + 6, 56); g.quadraticCurveTo(x + 8, 30, x - 3, 16); g.closePath(); g.fill(); g.stroke(); } },
  Hands(g) { for (const s of [-1, 1]) { g.save(); g.translate(32, 34); g.scale(s, 1); fill(g, [[2, -24], [7, -22], [14, 2], [20, 18], [8, 24], [2, 6]]); g.restore(); } },
  Moon(g) { g.beginPath(); g.arc(30, 32, 23, .9, 5.4); g.bezierCurveTo(24, 20, 24, 44, 44, 50); g.closePath(); g.fill(); g.stroke(); dot(g, 48, 20, 3.4); },
  Bubble(g) { g.save(); g.globalAlpha = .45; dot(g, 32, 32, 23); g.restore(); ring(g, 32, 32, 23, 4); dot(g, 24, 24, 4.6); },
  Leaf(g) { g.beginPath(); g.moveTo(10, 54); g.bezierCurveTo(8, 22, 30, 8, 56, 10); g.bezierCurveTo(56, 38, 40, 56, 10, 54); g.fill(); g.stroke(); poly(g, [[10, 54], [42, 24]], false); g.stroke(); },
  Wing(g) { for (let i = 0; i < 4; i++) fill(g, [[10, 50 - i * 6], [56 - i * 4, 40 - i * 10], [44 - i * 5, 48 - i * 8], [14, 54 - i * 6]]); dot(g, 13, 46, 7); },
  Sun(g) { for (let i = 0; i < 8; i++) { const a = i * .785; fill(g, [[32 + Math.cos(a - .2) * 16, 32 + Math.sin(a - .2) * 16], [32 + Math.cos(a) * 28, 32 + Math.sin(a) * 28], [32 + Math.cos(a + .2) * 16, 32 + Math.sin(a + .2) * 16]]); } dot(g, 32, 32, 13); },
  Orb(g) { dot(g, 32, 29, 19); g.save(); g.fillStyle = '#ffffff'; g.globalAlpha = .8; g.beginPath(); g.ellipse(25, 21, 6, 4, -.7, 0, 7); g.fill(); g.restore(); fill(g, [[20, 46], [44, 46], [50, 58], [14, 58]]); },
  Target(g) { ring(g, 32, 32, 22, 5); ring(g, 32, 32, 11, 4); dot(g, 32, 32, 4); for (const [x, y, w, h] of [[30, 3, 4, 12], [30, 49, 4, 12], [3, 30, 12, 4], [49, 30, 12, 4]]) g.fillRect(x, y, w, h); },
  Star(g) { const p = []; for (let i = 0; i < 10; i++) { const a = -1.571 + i * .628, r = i % 2 ? 11 : 27; p.push([32 + Math.cos(a) * r, 34 + Math.sin(a) * r]); } fill(g, p); },
  Hammer(g) { fill(g, [[31, 24], [39, 30], [18, 58], [10, 52]]); fill(g, [[24, 10], [34, 4], [56, 22], [48, 34], [44, 32]]); },
  Arrow(g) { fill(g, [[54, 10], [48, 30], [43, 25], [22, 46], [18, 42], [39, 21], [34, 16]]); fill(g, [[18, 38], [26, 46], [16, 48], [14, 56], [8, 50], [16, 48]]); fill(g, [[18, 42], [8, 44], [12, 36]]); },
  Storm(g) { g.beginPath(); g.arc(22, 24, 11, 2, 4.9); g.arc(33, 17, 13, 3.6, 5.9); g.arc(45, 25, 10, 4.9, 1.2); g.closePath(); g.fill(); g.stroke(); for (const x of [16, 30, 44]) fill(g, [[x + 6, 38], [x, 54], [x + 4, 55], [x + 11, 40]]); },
  Shard(g) { fill(g, [[32, 4], [42, 26], [32, 60], [22, 26]]); fill(g, [[14, 22], [22, 32], [22, 50], [8, 34]]); fill(g, [[50, 22], [42, 32], [42, 50], [56, 34]]); },
  Paw(g) { g.beginPath(); g.ellipse(32, 43, 15, 12, 0, 0, 7); g.fill(); g.stroke(); for (const [x, y] of [[13, 28], [24, 15], [40, 15], [51, 28]]) { g.beginPath(); g.ellipse(x, y, 6, 8, 0, 0, 7); g.fill(); g.stroke(); } },
  Trap(g) { fill(g, [[8, 40], [14, 24], [20, 38], [26, 22], [32, 38], [38, 22], [44, 38], [50, 24], [56, 40], [48, 52], [16, 52]]); },
};
function paintGlyph(name) {
  const c = canvas(64, 64), g = c.getContext('2d'); seed = 501 + name.length * 7 + name.charCodeAt(0);
  g.beginPath(); g.roundRect(0, 0, 64, 64, 9); g.fillStyle = rad(g, 24, 20, 2, 62, '#5a3424', '#2a1610', '#0e0806'); g.fill(); grain(g, 2, 2, 60, 60, 14);
  g.save(); g.translate(32, 32); g.scale(.82, .82); g.translate(-32, -32); shadow(g, 5, 2);
  g.fillStyle = lin(g, 8, 4, 52, 60, '#fff0c4', '#e0b458', '#8a5e1c'); g.strokeStyle = '#1a0e02'; g.lineWidth = 1.8; g.lineJoin = g.lineCap = 'round';
  GLYPHS[name](g); g.restore();
  return c;
}

// ------------------------------------------------------------------ everything, packed

const FACES = [['Title', 'Grenze Gotisch', 700, 28], ['Title', 'Grenze Gotisch', 700, 48], ['Body', 'Alegreya Sans', 500, 16], ['Body', 'Alegreya Sans', 500, 22], ['Body', 'Alegreya Sans', 500, 32], ['Bold', 'Alegreya Sans', 800, 16], ['Bold', 'Alegreya Sans', 800, 22], ['Bold', 'Alegreya Sans', 800, 32]];

async function paintAll() {
  for (const [, family, weight, size] of FACES) await document.fonts.load(`${weight} ${size}px "${family}"`);
  const sprites = [];
  for (const n of ['mortal', 'heroic', 'charge', 'pummel', 'whirlwind', 'execute', 'recklessness', 'bladestorm', 'laststand', 'shockwave']) sprites.push(['Icon' + n[0].toUpperCase() + n.slice(1), paintIcon(n)]);
  sprites.push(['Panel', paintPanel()], ['Plate', paintPlate()],
    ['Button', paintButton(['#3b302a', '#1f1916'], IRON, '#8a6a34')], ['ButtonHover', paintButton(['#56443a', '#2c221d'], ['#8b8078', '#3a332e', '#1a1613'], '#d8b160')], ['ButtonOn', paintButton(['#8a231c', '#430d0a'], ['#d8b670', '#7d5c28', '#3d2a0e'], '#f0d08a')],
    ['Slot', paintSlot()], ['SlotEmpty', paintEmptySlot()], ['Glow', paintGlow()], ['BarBack', paintBarFrame()], ['BarFill', paintFill()], ['BarEdge', paintBarEdge()], ['Knob', paintKnob()], ['Rule', paintRule()],
    ['Warrior', paintRound(emblemWarrior)], ['Paladin', paintRound(emblemPaladin)], ['Gear', paintGear()], ['White', paintWhite()],
    ['CoinGold', paintCoin(['#fff0b0', '#e0ac3c', '#8a5e10'], BRASS)], ['CoinSilver', paintCoin(SILVER, SILVER)], ['CoinCopper', paintCoin(['#ffd0b0', '#c87040', '#6a2c10'], COPPER)],
    ['Bag', paintBag()], ['Exit', paintExit()], ['Lock', paintLock()]);
  for (const n in LOOT) sprites.push(['Item' + n, paintLoot(n)]);
  for (const n in WEAR) sprites.push(['Wear' + n, paintWear(n)]);
  for (const n in GLYPHS) sprites.push(['Glyph' + n, paintGlyph(n)]);

  const W = 1024; let x = 2, y = 2, row = 0;
  const atlas = canvas(W, 2048), a = atlas.getContext('2d');
  const place = (w, h) => { if (x + w + 2 > W) { x = 2; y += row + 4; row = 0; } const at = [x, y]; x += w + 4; row = Math.max(row, h); return at; };
  const out = { sprites: [], faces: [] };
  for (const [name, c] of sprites) { const [px, py] = place(c.width, c.height); a.drawImage(c, px, py); out.sprites.push({ name, x: px, y: py, w: c.width, h: c.height }); }
  x = 2; y += row + 4; row = 0; // the letters start on a row of their own
  for (const [kind, family, weight, size] of FACES) {
    a.font = `${weight} ${size}px "${family}"`; a.textBaseline = 'alphabetic'; a.fillStyle = '#fff';
    const face = { kind, size, cap: a.measureText('H').actualBoundingBoxAscent, glyphs: [] };
    for (let code = 32; code < 127; code++) {
      const ch = String.fromCharCode(code), m = a.measureText(ch), l = Math.ceil(m.actualBoundingBoxLeft), t = Math.ceil(m.actualBoundingBoxAscent);
      const w = Math.max(0, l + Math.ceil(m.actualBoundingBoxRight)) + 2, h = Math.max(0, t + Math.ceil(m.actualBoundingBoxDescent)) + 2;
      const [px, py] = place(w, h); a.fillText(ch, px + l + 1, py + t + 1);
      face.glyphs.push({ x: px, y: py, w, h, ox: -l - 1, oy: -t - 1, adv: m.width });
    }
    out.faces.push(face);
  }
  const used = y + row + 2; let H = 256; while (H < used) H *= 2;
  out.w = W; out.h = H; out.glyphsFrom = out.faces[0].glyphs[0].y;
  out.rgba = Array.from(a.getImageData(0, 0, W, H).data);
  return out;
}
