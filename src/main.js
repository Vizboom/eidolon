// Entry point: input, camera, and the bridge from simulation to screen.
import * as THREE from 'three';
import { Sim, heroOf } from './sim.js';
import { MAPS, unlocked } from './maps.js';
import { A } from './classes.js';
import { buildWorld, buildSky } from './scene.js';
import { bodyMat, buildUnit } from './models.js';
import { bite, flinch, pose, stepTrails, strike, windUp } from './motion.js';
import { FX } from './fx.js';
import { UI, createScreen, dungeonScreen, KEYS, $ } from './ui.js';
import { initAudio, sfx, setSound, soundOn, musicStep } from './audio.js';
import { clamp, dist, floorAt, groundY, los, terrainH, zoneAt, loadMap, MAP, DOORS, free, nearestFree } from './world.js';

// Keys keep the game's first name so existing heroes still load.
const KEY = 'hollowmoor.save.v4', OPT = 'hollowmoor.opt', store = { get: k => { try { return JSON.parse(localStorage.getItem(k)); } catch { return null; } }, set: (k, v) => { try { v === null ? localStorage.removeItem(k) : localStorage.setItem(k, JSON.stringify(v)); } catch { /* storage unavailable: play without saving */ } } };
const coarse = matchMedia('(pointer: coarse)').matches, opt = { sound: true, shadows: true, invert: false, ...store.get(OPT) }; setSound(opt.sound);
let renderer, scene, camera, world, sky, fx, sim = null, ui = null, preview = null, stage = null, vista = false, ring, time = 0, shakeV = 0, started = false;
const views = new Map(), cam = { yaw: Math.PI, pitch: 0.24, dist: 9, cur: 9, x: 0, y: 0, z: 0 }, keys = {}, mouse = { l: false, r: false, moved: 0 }, stick = { x: 0, z: 0 }; let turnV = 0, autorun = false, jump = 0, jumpV = 0;

function boot() {
  try { renderer = new THREE.WebGLRenderer({ canvas: $('view'), antialias: !coarse, powerPreference: 'high-performance' }); } catch { $('loadmsg').textContent = 'This game needs WebGL, which this browser has turned off or does not support.'; return; }
  renderer.setPixelRatio(Math.min(devicePixelRatio, coarse ? 1.5 : 2)); renderer.shadowMap.enabled = opt.shadows; renderer.shadowMap.type = THREE.PCFShadowMap; renderer.toneMapping = THREE.ACESFilmicToneMapping; renderer.toneMappingExposure = 1.3;
  scene = new THREE.Scene(); camera = new THREE.PerspectiveCamera(58, 1, 0.1, 700); fx = new FX(scene);
  ring = new THREE.Mesh(new THREE.RingGeometry(0.82, 1, 40).rotateX(-Math.PI / 2), new THREE.MeshBasicMaterial({ color: 0xff5030, transparent: true, opacity: 0.85, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -6, polygonOffsetUnits: -6 })); ring.visible = false; scene.add(ring);
  addEventListener('resize', resize); showMap(goodSave(store.get(KEY))?.map || 'hollowmoor'); resize(); bindInput(); title(); requestAnimationFrame(() => { $('loading').style.opacity = 0; setTimeout(() => ($('loading').hidden = true), 650); }); requestAnimationFrame(frame);
}
/** Swap the scenery to another dungeon, freeing the old one. */
function showMap(id) {
  if (stage && MAP?.id === id) return; if (stage) { scene.remove(stage); stage.traverse(o => { if (o.isInstancedMesh) o.dispose(); o.geometry?.dispose(); if (o.shadow) o.dispose(); const m = o.material; if (m && m !== bodyMat) { m.map?.dispose(); m.dispose(); } }); }
  loadMap(MAPS[id]); stage = new THREE.Group(); world = buildWorld(stage, coarse); sky = buildSky(stage, coarse, scene); scene.add(stage); resize();
}
function resize() { const w = innerWidth, h = innerHeight; renderer.setSize(w, h, false); camera.aspect = w / h; camera.fov = w < h ? 70 : 58; camera.updateProjectionMatrix(); const px = h * renderer.getPixelRatio() * 0.9; fx.mat.uniforms.h.value = world.flames.uniforms.h.value = px; }

// --------------------------------------------------------------- game flow
/** A usable save. If its dungeon no longer exists the hero is kept, and `rev` 0 sends them to the dungeon choice. */
const goodSave = s => (s && s.v === 2 && s.cls && s.spec ? (MAPS[s.map] ? s : { ...s, map: 'hollowmoor', rev: 0 }) : null), seed = () => (Math.random() * 1e9) | 0;
function title() {
  started = vista = false; $('hud').hidden = true; clearViews(); sim = ui = null; const s = goodSave(store.get(KEY));
  createScreen({ save: s, onPick(cls, spec) { if (preview) scene.remove(preview.root); preview = buildUnit({ side: 'party', cls, spec }); preview.root.position.set(1.2, groundY(1.2, 154), 154); preview.root.rotation.y = 0.35; scene.add(preview.root); strike(preview); }, onStart: h => choose({ ...h, level: 1, xp: 0, gear: {}, talents: {}, clears: {} }, 'hollowmoor'), onContinue() { if (s.won || (s.rev ?? 1) !== (MAPS[s.map].rev || 1)) return choose(heroOf(s)); /* finished, or the dungeon was rebuilt since */ try { showMap(s.map); begin(new Sim({ cls: s.cls, spec: s.spec, name: s.name, diff: s.diff, map: s.map, seed: seed(), save: s })); } catch (e) { console.error(e); title(); } } });
}
/** Dungeon choice. The hero comes along; the run in progress does not. */
function choose(hero, first) {
  started = false; $('hud').hidden = true; clearViews(); sim = ui = null; if (preview) scene.remove(preview.root); preview = null; vista = true;
  dungeonScreen({ hero, first: first || Object.keys(MAPS).filter(id => unlocked(id, hero.clears)).sort((a, b) => (hero.clears[a] || 0) - (hero.clears[b] || 0))[0], onShow: showMap, onBack: title, onGo: (map, diff) => { showMap(map); begin(new Sim({ ...hero, hero, diff, map, seed: seed() })); save(); } });
}
function clearViews() { $('fade').classList.remove('on'); for (const v of views.values()) scene.remove(v.root); views.clear(); for (const z of [...fx.zones.keys()]) fx.dropZone(z); for (const m of fx.shots.values()) scene.remove(m); fx.shots.clear(); }
function begin(s) {
  initAudio(); clearViews(); if (preview) scene.remove(preview.root); preview = null; vista = false; $('create').hidden = true; sim = s; started = true; autorun = false; cam.yaw = Math.PI; cam.pitch = 0.2; cam.dist = 9; for (const k in keys) keys[k] = false; stick.x = stick.z = 0;
  sim.resolveSoft = (u, a) => { let t = u.target; if (t?.side === 'party') t = t.target; return t?.side === 'foe' && t.alive ? t : null; }; sim.on(onEvent);
  ui = new UI(sim, { press, interact, pull, restart() { save(); ui.close(); title(); }, travel() { save(); const h = heroOf(sim.save()); ui.close(); choose(h); }, respec() { redress(); ui.party(); ui.bar(); }, settings: () => ({ ...opt }), setting(k) { opt[k] = !opt[k]; store.set(OPT, opt); if (k === 'sound') setSound(opt.sound); if (k === 'shadows') { renderer.shadowMap.enabled = opt.shadows; scene.traverse(o => { if (o.material) o.material.needsUpdate = true; }); } } });
  if (!sim.kills) { setTimeout(() => ui?.toast(MAP.intro, 'warn'), 2800); if (sim.pointsLeft() > 0) setTimeout(() => ui?.toast(coarse ? 'You have talent points to spend. Tap Talents.' : 'You have talent points to spend. Press N.', 'good'), 6500); }
}
function press(id) { if (!sim || !sim.player.alive) return; const a = A[id], t = a.tgt === 'friend' && ui.hover ? ui.hover : sim.player.target, why = sim.press(id, t); if (why && why !== 'Not ready yet' && why !== 'Already casting') ui.toast(why, 'err'); }
function interact() { sim?.interactAt()?.use(); }
function pull() { const p = sim.player, tank = sim.party.find(u => u.role === 'tank' && u !== p && u.alive); if (!tank) return ui.toast(p.role === 'tank' ? 'You are the tank. Lead on.' : 'Your tank is down', 'err'); if (p.target?.side !== 'foe' || !p.target.alive) return ui.toast('Target an enemy first', 'err'); sim.order = { type: 'pull', t: p.target }; tank.target = null; ui.toast(`${tank.name} moves in`, 'good'); }

const at = (u, v = 1) => { if (!sim || !u) return v; const d = dist(u, sim.player); return v * clamp(1 - d / 45, 0, 1); };
function onEvent(e) {
  const V = u => views.get(u), p = sim.player;
  switch (e.type) {
    case 'fx': fx.play(e, id => { const u = sim.units.find(x => x.id === id), v = u && V(u); return v ? { x: v.root.position.x, y: v.root.position.y, z: v.root.position.z } : null; }); if (e.kind === 'burst' || e.kind === 'pillar') sfx('boom', at(e, 0.8)); if (e.kind === 'heal') sfx('heal', at(e, 0.6)); break;
    case 'hit': {
      const v = V(e.t), w = e.u && V(e.u); if (e.dot) { if (v) v.hit = 0.5; break; }
      const big = w?.act?.heavy, melee = e.u && w?.act?.melee && dist(e.u, e.t) < 7; sfx(melee && e.s === 'phys' ? (big ? 'crunch' : 'phys') : e.s, at(e.t, e.u === p || e.t === p ? 0.9 : 0.3));
      if (v) { fx.burst(v.root.position.x, v.root.position.y + v.height * 0.55, v.root.position.z, e.s === 'phys' ? 0xffc080 : { fire: 0xff7030, frost: 0x90e0ff, shadow: 0xa060ff, holy: 0xffe080, nature: 0xa0f060 }[e.s], e.crit ? 12 : 5, 4, 0.24, 0.35); if (e.u && e.u !== e.t) flinch(v, Math.atan2(e.t.x - e.u.x, e.t.z - e.u.z) - v.dir, (melee ? (big ? 3.4 : 1.9) : 1.1) * (e.crit ? 1.5 : 1) / Math.max(1, v.scale * v.scale)); }
      if (melee && (e.u === p || e.t === p)) { const stop = (big ? 0.075 : 0.04) + (e.crit ? 0.035 : 0); bite(w, stop); if (v) v.freeze = Math.max(v.freeze || 0, stop * 0.7); if (e.u === p) shakeV = Math.max(shakeV, (big ? 0.16 : 0.07) + (e.crit ? 0.08 : 0)); }
      if (e.t === p && e.v > p.max * 0.15) shakeV = Math.max(shakeV, 0.22 + (big ? 0.12 : 0)); break;
    }
    case 'use': case 'swing': { const v = V(e.u); if (v) strike(v, { ability: e.a?.id, quick: e.type === 'use' || e.big, haste: e.u.s?.haste }); if (e.type === 'use' && e.u === p && e.a.tgt === 'self') sfx('cast', 1); break; }
    case 'caststart': if (e.foe) { const w = V(e.u); if (w) windUp(w, e.a.k, e.u.cast?.dur || 1.5); if (e.u.boss && (e.a.k === 'raid' || e.a.k === 'ring' || e.a.k === 'cone')) sfx('warn', at(e.u)); } else sfx('cast', at(e.u, e.u === p ? 1 : 0.3)); break;
    case 'castdone': { const v = V(e.u); if (v && (v.hold || !v.act)) strike(v, { quick: true }); break; }
    case 'zone': fx.addZone(e.z); break; case 'zonegone': fx.dropZone(e.z); break; case 'shake': shakeV = Math.max(shakeV, e.v); break; case 'kick': sfx('kick', at(e.t)); break; case 'pull': sfx('roar'); break;
    case 'death': sfx('die', at(e.t)); break; case 'level': redress(); sfx('level'); fx.play({ kind: 'beam', x: p.x, z: p.z, c: 0xffe08a }); fx.play({ kind: 'nova', x: p.x, z: p.z, r: 6, c: 0xffe08a }); break;
    case 'door': sfx('door'); break; case 'rumble': sfx('door'); break; case 'collapse': sfx('boom', 1); sfx('door'); fx.play({ kind: 'burst', x: e.x, z: e.z, r: 6, s: 'phys' }); break; case 'won': sfx('win'); break; case 'gone': { const v = V(e.u); if (v) { scene.remove(v.root); views.delete(e.u); } break; } case 'blink': case 'teleport': for (const [u, v] of views) if (e.type === 'teleport' ? u.side === 'party' : u === e.u) v.snap = true; if (e.type === 'teleport') { if (sim.fall) cam.pitch = 0.2; cam.yaw = p.dir; cam.snap = true; } break;
    case 'gear': redress(); break; case 'loot': if (!e.t.boss) lootT = 1.4; break;
    case 'boss': setTimeout(() => ui?.nextLoot(), 1900); break; case 'save': save(); break;
  }
}
/** Rebuild the party's models after a change of clothes. */
function redress() { for (const [u, v] of views) if (u.side === 'party') { scene.remove(v.root); v.root.traverse(o => o.geometry?.dispose()); views.delete(u); } }
let lootT = 0;
function save() { if (sim && started) store.set(KEY, sim.save()); }
setInterval(save, 15000); addEventListener('pagehide', save);

// ------------------------------------------------------------------- input
function look(dx, dy) { cam.yaw -= dx * 0.0052; cam.pitch = clamp(cam.pitch + dy * 0.0042 * (opt.invert ? -1 : 1), -0.42, 1.25); }
function bindInput() {
  const c = $('view'), ptr = new Map(); let pinch = 0;
  c.addEventListener('contextmenu', e => e.preventDefault()); c.addEventListener('pointerdown', e => { if (!sim) return; document.activeElement?.blur?.(); initAudio(); try { c.setPointerCapture(e.pointerId); } catch { /* pointer already gone */ } ptr.set(e.pointerId, { x: e.clientX, y: e.clientY, m: 0 }); if (e.pointerType !== 'touch') { if (e.button === 0) mouse.l = true; if (e.button === 2) mouse.r = true; } });
  c.addEventListener('pointermove', e => { const q = ptr.get(e.pointerId); if (!q) return; const dx = e.clientX - q.x, dy = e.clientY - q.y; q.x = e.clientX; q.y = e.clientY; q.m += Math.abs(dx) + Math.abs(dy); if (ptr.size === 2) { const [a, b] = [...ptr.values()], d = Math.hypot(a.x - b.x, a.y - b.y); if (pinch) cam.dist = clamp(cam.dist * pinch / d, 2.5, 18); pinch = d; return; } if (q.m > 4) look(dx * (e.pointerType === 'touch' ? 1.4 : 1), dy); });
  const up = e => { const q = ptr.get(e.pointerId); ptr.delete(e.pointerId); pinch = 0; if (e.button === 0) mouse.l = false; if (e.button === 2) mouse.r = false; if (q && q.m < 7 && e.type === 'pointerup') pick(e.clientX, e.clientY, e.button === 2); }; c.addEventListener('pointerup', up); c.addEventListener('pointercancel', up);
  c.addEventListener('wheel', e => { e.preventDefault(); cam.dist = clamp(cam.dist * (1 + Math.sign(e.deltaY) * 0.1), 2.2, 18); }, { passive: false });
  const s = $('stick'), nub = s.firstElementChild; let sid = null; const mv = e => { const r = s.getBoundingClientRect(), x = (e.clientX - r.left - r.width / 2) / (r.width / 2), y = (e.clientY - r.top - r.height / 2) / (r.height / 2), l = Math.max(1, Math.hypot(x, y)); stick.x = x / l; stick.z = y / l; if (Math.hypot(x, y) < 0.18) stick.x = stick.z = 0; nub.style.transform = `translate(${stick.x * 40}px, ${stick.z * 40}px)`; };
  s.addEventListener('pointerdown', e => { sid = e.pointerId; s.setPointerCapture(sid); initAudio(); mv(e); }); s.addEventListener('pointermove', e => { if (e.pointerId === sid) mv(e); }); for (const k of ['pointerup', 'pointercancel']) s.addEventListener(k, () => { sid = null; stick.x = stick.z = 0; nub.style.transform = ''; });
  addEventListener('keydown', e => {
    if (!sim || !ui || e.target.tagName === 'INPUT' || e.ctrlKey || e.metaKey || e.altKey) return; const k = e.key.toLowerCase(), i = KEYS.indexOf(k);
    if (k === 'escape') { if (ui.open) { if (ui.win !== 'loot') ui.close(); } else if (sim.player.target) sim.player.target = null; else ui.menu(); return; }
    if (k === 'n' || k === 'c') return void (!e.repeat && ui.toggle(k === 'n' ? 'talents' : 'character')); if (ui.open) return; keys[e.code] = true;
    if (/^f[1-3]$/.test(k)) { e.preventDefault(); const u = sim.party[+k[1] - 1]; if (u) sim.player.target = u; return; } if (i >= 0) { e.preventDefault(); const id = sim.player.abilities[i]; if (id && !e.repeat) { press(id); const b = $('ab-' + id); b?.animate?.([{ scale: 0.9 }, { scale: 1 }], 130); } return; }
    if (k === 'tab') { e.preventDefault(); nextTarget(); } else if (k === ' ') { e.preventDefault(); if (jump <= 0 && sim.player.alive) jumpV = 5.6; } else if (e.repeat) return; else if (k === 'f') interact(); else if (k === 'g') pull(); else if (k === 'm') ui.toggleMeter(); else if (k === 'r') autorun = !autorun;
  }); addEventListener('keyup', e => { keys[e.code] = false; }); addEventListener('blur', () => { for (const k in keys) keys[k] = false; mouse.l = mouse.r = false; });
}
function pick(x, y, attack) { let best = null, bs = 1e9; for (const [u, v] of views) { if (u.gone || (!u.alive && u.side === 'foe') || u === sim.player) continue; const a = project(u, 0.05), b = project(u, 0.95); if (!a || !b) continue; const h = Math.max(28, a.y - b.y), cy = (a.y + b.y) / 2, dx = Math.abs(x - (a.x + b.x) / 2) / (h * 0.42 + 8), dy = Math.abs(y - cy) / (h * 0.6 + 6); if (dx > 1 || dy > 1) continue; const s = dist(u, sim.player) + dx + dy; if (s < bs) { bs = s; best = u; } } const p = sim.player; if (best) { if (best.side === 'foe' && (p.target === best || attack)) p.auto = true; else if (best !== p.target) p.auto = false; p.target = best; if (best.engaged) p.auto = true; } else if (!attack && !sim.combat) p.target = null; }
function nextTarget() { const p = sim.player, l = sim.foes.filter(f => f.alive && !f.evade && dist(f, p) < 36 && los(p, f) && project(f, 0.5)).sort((a, b) => dist(a, p) - dist(b, p)); if (!l.length) return; const i = l.indexOf(p.target), now = performance.now(); if (i < 0 || now - (nextTarget.t || 0) > 2500) nextTarget.seen = new Set(); nextTarget.t = now; if (i >= 0) nextTarget.seen.add(p.target); p.target = l.find(f => !nextTarget.seen.has(f)) || (nextTarget.seen.clear(), l[0]); if (p.target.engaged) p.auto = true; }

// ------------------------------------------------------------------ camera
const tmp = new THREE.Vector3();
function project(u, h) { const v = views.get(u); if (!v) return null; const p = v.root.position; tmp.set(p.x, p.y + v.height * h, p.z).project(camera); return tmp.z > 1 || tmp.z < -1 || Math.abs(tmp.x) > 1.15 || Math.abs(tmp.y) > 1.3 ? null : { x: (tmp.x * 0.5 + 0.5) * innerWidth, y: (0.5 - tmp.y * 0.5) * innerHeight }; }
function camOk(x, y, z, indoor) {
  for (const d of Object.values(DOORS)) if (!d.open && x > d.x0 && x < d.x1 && z > d.z0 - 0.3 && z < d.z1 + 0.3) return false; const f = floorAt(x, z);
  if (f && !f.open) { const g = groundY(x, z); for (const [a, b] of [[0.3, 0], [-0.3, 0], [0, 0.3], [0, -0.3]]) if (!floorAt(x + a, z + b)) return false; return y > g + 0.25 && y < g + f.h - 0.3 && (indoor || MAP.mouths.includes(f.id)); }
  if (indoor) return !!f || z > 37.4; if (f) return y > groundY(x, z) + 0.25 && !(f.id === 'gate' && y > 20); return MAP.clear(x, y, z) && y > terrainH(x, z) + 0.4;
}
function placeCamera(dt, v) {
  const p = v.root.position, zone = zoneAt(sim.player.x, sim.player.z), sink = Math.min(0, sim.player.lift || 0), hy = p.y - sink * 0.85 + (v.kind === 'quad' ? 1.45 : 1.75), k = cam.snap ? 1 : Math.min(1, dt * 16); cam.snap = false; cam.x += (p.x - cam.x) * k; cam.y += (hy - cam.y) * Math.min(1, dt * 11 + (k === 1 ? 1 : 0)); cam.z += (p.z - cam.z) * k;
  if (sink) cam.pitch += (0.95 - cam.pitch) * Math.min(1, dt * 7); // look down the hole, not through the floor
  const cp = Math.cos(cam.pitch), dx = -Math.sin(cam.yaw) * cp, dy = Math.sin(cam.pitch), dz = -Math.cos(cam.yaw) * cp; let d = 0.4; const max = cam.dist; if (sim.fall) d = max; while (d < max) { const n = Math.min(max, d + 0.25); if (!camOk(cam.x + dx * (n + 0.3), cam.y + dy * (n + 0.1), cam.z + dz * (n + 0.3), zone.indoor)) break; d = n; if (n === max) break; }
  cam.cur = d < cam.cur ? cam.cur + (d - cam.cur) * Math.min(1, dt * 18) : cam.cur + (d - cam.cur) * Math.min(1, dt * 5); if (cam.cur > d + 0.6) cam.cur = d; const s = shakeV * 0.25; shakeV = Math.max(0, shakeV - dt * 1.3);
  camera.position.set(cam.x + dx * cam.cur + (Math.random() - 0.5) * s, cam.y + dy * cam.cur + (Math.random() - 0.5) * s, cam.z + dz * cam.cur + (Math.random() - 0.5) * s); camera.lookAt(cam.x, cam.y + 0.25, cam.z); v.root.visible = cam.cur > 1; return zone;
}

// -------------------------------------------------------------- main loop
function control(dt) {
  const p = sim.player; if (ui.open) { p.input = null; p.steer = false; return; } const K = keys, turn = mouse.r ? 0 : (K.KeyA || K.ArrowLeft ? 1 : 0) - (K.KeyD || K.ArrowRight ? 1 : 0); turnV += (turn * 2.7 - turnV) * Math.min(1, dt * 11); cam.yaw += turnV * dt;
  let f = (K.KeyW || K.ArrowUp || autorun || (mouse.l && mouse.r) ? 1 : 0) - (K.KeyS || K.ArrowDown ? 1 : 0), r = (K.KeyE ? 1 : 0) - (K.KeyQ ? 1 : 0) + (mouse.r ? (K.KeyD ? 1 : 0) - (K.KeyA ? 1 : 0) : 0); if (K.KeyS || K.ArrowDown) autorun = false; const touch = stick.x || stick.z; if (touch) { f = -stick.z; r = stick.x; }
  const s = Math.sin(cam.yaw), c = Math.cos(cam.yaw); p.input = f || r ? { x: s * f - c * r, z: c * f + s * r, back: f < 0 && !touch } : null; p.steer = !!(f || r || turn || mouse.r);
  if (p.alive && !p.s.stun) { if (touch) p.dir = Math.atan2(p.input.x, p.input.z); else if (f || r) { const o = f ? Math.atan2(r * (f < 0 ? -1 : 1), 1) * 0.75 : r * 1.1; p.dir = cam.yaw - o; } else if (turn || mouse.r) p.dir = cam.yaw; }
}
/** Move a model to its unit with weight: it turns on a spring, leans into speed and corners, and its feet follow the ground it really covers. */
function animate(u, v, dt, p) {
  const q = v.root.position, y = groundY(u.x, u.z), k = v.snap ? 1 : 1 - Math.exp(-dt * (u === p ? 26 : 15)), ox = q.x, oz = q.z; q.x += (u.x - q.x) * k; q.z += (u.z - q.z) * k;
  if (v.snap) { v.y = y; v.dir = u.dir; v.av = v.vx = v.vz = 0; v.snap = false; } else if (dt > 0) { const c = Math.min(1, dt * 14), nx = (q.x - ox) / dt, nz = (q.z - oz) / dt, px = v.vx || 0, pz = v.vz || 0; v.vx = px + (nx - px) * c; v.vz = pz + (nz - pz) * c; v.ax = (v.ax || 0) + ((v.vx - px) / dt - (v.ax || 0)) * c; v.az = (v.az || 0) + ((v.vz - pz) / dt - (v.az || 0)) * c; }
  v.y += (y - v.y) * Math.min(1, dt * 14); const hop = u.dash ? Math.min(1, Math.hypot(u.dash.x - u.x, u.dash.z - u.z) / 5) * 0.9 : 0; v.hop = (v.hop || 0) + (hop - (v.hop || 0)) * Math.min(1, dt * 14); q.y = v.y + v.hop + (u === p ? jump : 0) + (u.lift || 0);
  const heavy = v.kind === 'brute', K = heavy ? 60 : 230, D = heavy ? 14 : 27, n = Math.ceil(dt / 0.01) || 1, h = dt / n; for (let i = 0; i < n; i++) { v.av += (Math.atan2(Math.sin(u.dir - v.dir), Math.cos(u.dir - v.dir)) * K - v.av * D) * h; v.dir += v.av * h; } v.root.rotation.y = v.dir;
  const s = Math.sin(v.dir), c = Math.cos(v.dir), vx = v.vx || 0, vz = v.vz || 0, speed = Math.min(10, Math.hypot(vx, vz)), fwd = vx * s + vz * c, side = vx * c - vz * s, af = (v.ax || 0) * s + (v.az || 0) * c, up = u.lift ? 1 : u === p ? clamp(jump * 2, 0, 1) : 0;
  if (v.hold && !u.cast) { v.hold = null; v.act = null; }
  pose(v, dt, { speed: speed < 0.15 ? 0 : speed, fwd, side, casting: !!u.cast, alive: u.alive, air: up, guard: u.alive && (u.side === 'foe' ? u.engaged : sim.combat) ? 1 : 0, leanX: clamp(af * 0.008, -0.2, 0.2), leanZ: clamp(-v.av * speed * 0.009, -0.22, 0.22) });
  if (v.whoosh) { sfx(v.whoosh > 1 ? 'heave' : 'swing', at(u, u === p ? 0.8 : 0.45)); v.whoosh = 0; }
  if (v.foot) { const near = dist(u, p) < 16 && !up; if (near && heavy) { sfx('thud', at(u, 0.8)); shakeV = Math.max(shakeV, 0.07 * at(u)); } else if (near && u === p && speed > 2) sfx('step', 0.5); if (near && speed > 4 && !zoneAt(u.x, u.z).indoor) for (let i = 0; i < 3; i++) fx.part(q.x + (Math.random() - 0.5) * 0.4, q.y + 0.08, q.z + (Math.random() - 0.5) * 0.4, -vx * 0.08, 0.5, -vz * 0.08, 0x3a3020, 0.35, 0.4, 0, 0.94); v.foot = 0; }
}
function frame(now) {
  requestAnimationFrame(frame); const dt = Math.min(0.05, (now - (frame.t || now)) / 1000); frame.t = now; step(dt);
}
function step(dt) {
  time += dt; world.step(dt, time, sim);
  if (!sim && vista) { const [a, b] = MAP.vista, k = Math.sin(time * 0.12) * 3; camera.position.set(a[0] + k, a[1] + Math.sin(time * 0.17) * 0.6, a[2]); camera.lookAt(...b); sky.step(dt, time, { x: a[0], y: a[1] - 6, z: a[2] - 22 }, { id: 'road', indoor: false }, camera); fx.step(dt, time, { shots: [] }, () => null); renderer.render(scene, camera); return; }
  if (!sim) { if (preview) { pose(preview, dt, { guard: 0.6 }); if ((preview.showT = (preview.showT ?? 3) - dt) <= 0) { preview.showT = 3.2; strike(preview); } stepTrails(dt); preview.root.position.y = groundY(1.2, 154); } const w = innerWidth < 861, a = Math.sin(time * 0.16) * 0.12; camera.position.set(w ? 1.2 + a : 0.9 + a * 2, w ? 1.6 : 1.75, w ? 160.4 : 159.1); camera.lookAt(w ? 1.2 : 1.2, w ? -0.1 : 1.5, 154); sky.step(dt, time, { x: 1, y: 0, z: 154 }, { id: 'road', indoor: false }, camera); fx.step(dt, time, { shots: [] }, () => null); renderer.render(scene, camera); return; }
  control(dt); if (!ui.open || sim.combat) sim.step(dt); if (sim.loot.length && !sim.loot[0].boss && !sim.combat && !sim.fall && !ui.open && (lootT -= dt) <= 0) ui.nextLoot(); const p = sim.player;
  if (jumpV || jump > 0) { jump += jumpV * dt; jumpV -= 16 * dt; if (jump <= 0) { const v = views.get(p); if (v) { v.land = Math.min(1, -jumpV / 5.6); sfx('step', 1); fx.ring(p.x, p.z, 0.9, 0x4a4030, 0.3); } jump = 0; jumpV = 0; } }
  for (const u of sim.units) {
    const near = dist(u, p) < 72; let v = views.get(u); if (!v) { if (!near) continue; v = buildUnit(u); v.snap = true; views.set(u, v); scene.add(v.root); } v.root.visible = near; if (!near) { v.snap = true; continue; }
    animate(u, v, dt, p); if (!u.alive && u.side === 'foe' && u.deadT > 18) v.root.position.y -= (u.deadT - 18) * 0.25;
  }
  stepTrails(dt);
  const t = p.target; ring.visible = !!t && t.alive && !!views.get(t); if (ring.visible) { const v = views.get(t), s = (t.rad || 0.5) * 1.5 + 0.35; ring.position.set(v.root.position.x, groundY(t.x, t.z) + 0.12, v.root.position.z); ring.scale.set(s, 1, s); ring.material.color.set(t.side === 'foe' ? (t.engaged ? 0xff4020 : 0xffb040) : 0x60d060); }
  const zone = placeCamera(dt, views.get(p)); sky.step(dt, time, views.get(p).root.position, zone, camera);
  fx.step(dt, time, sim, id => { for (const [u, v] of views) if (u.id === id) return v.root.position; return null; }); camera.updateMatrixWorld(); ui.step(dt, project); musicStep(sim.combat, sim.combat && sim.foes.some(f => f.boss && f.engaged), zone.indoor); renderer.render(scene, camera);
}
// Small handle for automated checks.
window.__game = { get map() { return MAP; }, showMap, get sim() { return sim; }, cam, step, begin, Sim, views, free, nearestFree, get info() { return renderer.info.render; } };
boot();
