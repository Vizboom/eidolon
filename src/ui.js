// HUD, windows and tooltips. Reads the sim; changes it only through its public methods.
import { A, CLASSES, RES, ROLE, TIER_REQ, autoTalents, canLearn, treeSpent, MAX_LEVEL, xpNeed } from './classes.js';
import { FOES } from './foes.js';
import { QUALITY, SLOTS } from './gear.js';
import { picture } from './armory.js';
import { MAPS, bracketOf, unlocked } from './maps.js';
import { icon } from './icons.js';
import { DIFF } from './sim.js';
import { G, SHRINES, dist, free, los } from './world.js';
import { sfx } from './audio.js';

export const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"']/g, c => `&#${c.charCodeAt(0)};`), pct = v => `${Math.round(v * 100)}%`, clock = s => `${Math.floor(s / 60)}:${String(Math.floor(s % 60)).padStart(2, '0')}`;
export const KEYS = ['1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '='];
const COARSE = matchMedia('(pointer: coarse)').matches;
const abIcon = id => icon(A[id].ic, A[id].c);
const roleIc = { tank: ['shield', 'steel'], heal: ['heart', 'wild'], dps: ['swords', 'blood'] };

export function createScreen({ save, onPick, onStart, onContinue }) {
  const el = $('create'); el.className = ''; let sure = false, cls = 'warrior', spec = 'bulwark', name = '';
  const draw = () => {
    const C = CLASSES[cls]; el.innerHTML = `<header><h1>Eidolon</h1><p>Two dungeons in the castle of Hollowmoor, and a party of three. You begin at level 1 with three abilities. Two companions fill the roles you don't.</p></header>
    <div class="classes">${Object.entries(CLASSES).map(([id, c]) => `<button data-c="${id}" aria-pressed="${id === cls}"><img alt="" src="${icon(Object.values(c.specs)[0].ic, { warrior: 'war', priest: 'holy', paladin: 'gold', mage: 'frost', ranger: 'wild', druid: 'fire' }[id])}"><span><b style="color:${c.col}">${c.n}</b><small>${c.armor[0].toUpperCase() + c.armor.slice(1)} armour</small></span></button>`).join('')}</div>
    <div class="specs">${Object.entries(C.specs).map(([id, s]) => `<button class="spec" data-s="${id}" aria-pressed="${id === spec}"><h3>${s.n} <em>${ROLE[s.role]}</em></h3><p>${s.blurb}</p><span class="kit">${s.bar.map(a => `<img alt="${A[a].n}" data-ab="${a}" src="${abIcon(a)}">`).join('')}</span></button>`).join('')}</div>
    <div class="go"><label>Name<input id="heroname" maxlength="14" autocomplete="off" placeholder="Your hero" value="${esc(name)}"></label>${save ? `<button class="plain" id="cont">Continue ${esc(save.name)}, level ${save.level | 0}</button>` : ''}<button class="big" id="start">${sure ? `Replace ${esc(save.name)} for good?` : 'Create hero'}</button></div>`;
  };
  const pick = () => { sure = false; draw(); onPick(cls, spec); };
  el.onclick = e => { const b = e.target.closest('button'); if (!b) return; sfx('click'); if (b.dataset.c) { cls = b.dataset.c; spec = Object.keys(CLASSES[cls].specs)[0]; pick(); } else if (b.dataset.s) { spec = b.dataset.s; pick(); } else if (b.id === 'start') { if (save && !sure) { sure = true; return draw(); } onStart({ cls, spec, diff: 'normal', name: name.trim() || 'Hero' }); } else if (b.id === 'cont') onContinue(); };
  el.oninput = e => { if (e.target.id === 'heroname') name = e.target.value; }; el.hidden = false; pick(); tooltips(el);
}

/** Choose where the hero goes next. Heroic waits for the level 45 endgame. */
export function dungeonScreen({ hero, first, onShow, onGo, onBack }) {
  const el = $('create'); el.className = 'travel'; let map = first, diff = DIFF[hero.diff]?.later ? 'normal' : hero.diff; const C = CLASSES[hero.cls];
  const draw = () => {
    el.innerHTML = `<header><h1>Choose a dungeon</h1><p>${esc(hero.name)}, level ${hero.level} ${C.specs[hero.spec].n} ${C.n}. ${hero.level >= MAX_LEVEL ? `Level ${MAX_LEVEL} is as far as the road goes for now.` : 'Enemies match your level.'}</p></header>
    <div class="dungeons">${Object.values(MAPS).map(m => { const open = unlocked(m.id, hero.clears), q = Object.keys(bracketOf(m).quality).map(k => `<span style="color:${QUALITY[k].col}">${QUALITY[k].n}</span>`).join(', '), n = hero.clears[m.id] || 0; return `<button data-m="${m.id}" aria-pressed="${m.id === map}"${open ? '' : ' disabled'}><img alt="" src="${icon(...m.art)}"><span><h2>${m.n}</h2><small>Levels ${m.min} to ${m.max}, ${q} loot${n ? `, cleared ${n === 1 ? 'once' : `${n} times`}` : ''}</small></span><p>${open ? m.d : `Locked. Clear ${MAPS[m.needs].n} to find the way down.`}</p><p class="bosses">${m.packs.filter(p => p.boss).map(p => FOES[p.boss].n).join(', ')}</p></button>`; }).join('')}</div>
    <div class="go"><label>Difficulty<span class="seg">${Object.entries(DIFF).filter(([, d]) => !d.later).map(([id, d]) => `<button data-d="${id}" title="${d.d}" aria-pressed="${id === diff}">${d.n}</button>`).join('')}</span></label><button class="plain" id="back">Heroes</button><button class="big" id="enter">Enter ${MAPS[map].n}</button></div>`;
  };
  el.onclick = e => { const b = e.target.closest('button'); if (!b) return; sfx('click'); if (b.dataset.m) { map = b.dataset.m; draw(); setTimeout(() => onShow(map), 30); } else if (b.dataset.d) { diff = b.dataset.d; draw(); } else if (b.id === 'back') onBack(); else if (b.id === 'enter') onGo(map, diff); };
  el.oninput = null; el.hidden = false; el.scrollTop = 0; draw(); onShow(map);
}

// ---------------------------------------------------------------- tooltips
function tipAbility(id, sim) { const a = A[id], u = sim?.player, res = u && RES[u.resType].n; return `<h3>${a.n}</h3><div class="row"><span>${a.cost ? `${u ? sim.cost(u, a) : a.cost} ${res ? res.toLowerCase() : 'resource'}` : 'No cost'}</span><span>${a.range ? `${a.range} m` : a.tgt === 'self' ? 'Self' : ''}</span></div><div class="row"><span>${a.chan ? `${a.chan} sec channel` : a.cast ? `${a.cast} sec cast` : 'Instant'}</span><span>${a.cd ? `${+(u ? sim.cdOf(u, a) : a.cd).toFixed(1)} sec cooldown` : ''}</span></div><p>${a.d}</p>`; }
let ui; function tooltips(root) {
  const show = (e, t) => { const el = $('tip'); el.innerHTML = t.dataset.ab ? tipAbility(t.dataset.ab, ui?.sim) : t.dataset.tip; el.hidden = false; const r = t.getBoundingClientRect(), w = el.offsetWidth, h = el.offsetHeight; el.style.left = Math.max(8, Math.min(innerWidth - w - 8, r.left + r.width / 2 - w / 2)) + 'px'; el.style.top = (r.top > h + 14 ? r.top - h - 8 : Math.min(innerHeight - h - 8, r.bottom + 8)) + 'px'; };
  root.addEventListener('pointerover', e => { if (e.pointerType === 'touch') return; const t = e.target.closest?.('[data-ab],[data-tip]'); if (t) show(e, t); else hideTip(); }); root.addEventListener('pointerleave', hideTip);
  let hold; root.addEventListener('pointerdown', e => { if (e.pointerType !== 'touch') return; const t = e.target.closest?.('[data-ab],[data-tip]'); clearTimeout(hold); if (t) hold = setTimeout(() => show(e, t), 380); }); for (const k of ['pointerup', 'pointercancel']) root.addEventListener(k, e => { if (e.pointerType === 'touch') { clearTimeout(hold); setTimeout(hideTip, 900); } });
}
export const hideTip = () => { $('tip').hidden = true; };

export class UI {
  constructor(sim, hooks) {
    this.sim = sim; this.h = hooks; ui = this; this.plates = new Map(); this.floats = []; this.hover = null; this.cache = new Map(); this.n = 0; this.meterOn = false;
    if (!UI.bound) { UI.bound = true; tooltips($('hud')); tooltips($('modal')); }
    $('hud').hidden = false; $('plates').innerHTML = $('floaters').innerHTML = $('toast').innerHTML = ''; $('menu').innerHTML = `<button id="b-tal">Talents<kbd>N</kbd></button><button id="b-chr">Gear<kbd>C</kbd></button><button id="b-met">Meter<kbd>M</kbd></button><button id="b-hlp">Menu<kbd>Esc</kbd></button>`;
    $('b-tal').onclick = () => this.talents(); $('b-chr').onclick = () => this.character(); $('b-met').onclick = () => this.toggleMeter(); $('b-hlp').onclick = () => this.menu(); $('prompt').onclick = () => hooks.interact();
    $('bar').onpointerdown = e => { const b = e.target.closest('.ab'); if (b && e.button === 0) { e.preventDefault(); hooks.press(b.dataset.ab); } };
    const party = $('party'); party.onclick = e => { const b = e.target.closest('.pf'); if (b) { sim.player.target = sim.units.find(u => u.id === +b.dataset.u) || null; } }; party.onpointerover = e => { const b = e.target.closest('.pf'); this.hover = b && e.pointerType !== 'touch' ? sim.units.find(u => u.id === +b.dataset.u) : null; }; party.onpointerleave = () => (this.hover = null);
    this.party(); this.bar(); this.questDraw(); this.mapBase(); sim.on(e => this.event(e));
  }
  set(key, v, fn) { if (this.cache.get(key) !== v) { this.cache.set(key, v); fn(v); } }
  event(e) {
    const s = this.sim, p = s.player;
    switch (e.type) {
      case 'hit': { if (e.t === p) this.float(e.t, e.v ? `-${e.v}` : 'Absorbed', '#ff6a4e', e.v > p.max * 0.18); else if (e.u === p || e.u?.owner === p) this.float(e.t, e.v, e.dot ? '#e8c890' : e.crit ? '#ffe25a' : '#fff', e.crit); break; }
      case 'heal': if (e.v > 0 && (e.t === p || e.u === p)) this.float(e.t, `+${e.v}`, '#8ee07a', e.crit); break;
      case 'kick': this.float(e.t, 'Interrupted', '#ffc04a', true); if (e.u === p) this.toast(`Interrupted ${e.n}`, 'good'); break;
      case 'say': this.toast(e.text, e.cls); break; case 'yell': { const y = $('yell'); y.innerHTML = e.text[0] === '(' ? esc(e.text) : `<b>${esc(e.u.name)}:</b> ${esc(e.text)}`; y.style.opacity = 1; clearTimeout(this.yt); this.yt = setTimeout(() => (y.style.opacity = 0), 5200); break; }
      case 'area': { const a = $('area'); a.textContent = e.z.name; a.style.opacity = 1; $('zone').textContent = e.z.name; clearTimeout(this.at); this.at = setTimeout(() => (a.style.opacity = 0), 2600); break; }
      case 'level': this.toast(`Level ${e.level}${e.point ? '. You have a talent point to spend' : ''}`, 'good'); for (const id of e.learned) this.toast(`New ability: ${A[id].n}`, 'good'); if (e.learned.length) this.bar(); break;
      case 'talents': this.bar(); this.party(); break; case 'party': case 'revive': this.party(); break; case 'gear': this.bar(); break;
      case 'door': this.mapBase(); this.questDraw(); break; case 'boss': case 'quest': case 'won': this.questDraw(); break; case 'journal': this.journal(); break;
      case 'fade': $('fade').classList.toggle('on', e.on); break; case 'reveal': setTimeout(() => { if (ui === this) this.nextLoot(); }, 4200); break; case 'travel': this.h.travel(); break;
      case 'gone': { const pl = this.plates.get(e.u); if (pl) { pl.remove(); this.plates.delete(e.u); } break; }
    }
  }
  toast(text, cls = 'info') { const t = $('toast'), p = document.createElement('p'); p.className = cls; p.textContent = text; for (const o of [...t.children]) if (o.textContent === text || (cls === 'err' && o.className === 'err')) o.remove(); t.append(p); while (t.children.length > 4) t.firstChild.remove(); p.onanimationend = () => p.remove(); }
  float(u, text, col, crit) { if (this.floats.length > 34) this.floats.shift().el.remove(); const el = document.createElement('div'); el.className = `fl${crit ? ' crit' : ''}`; el.textContent = text; el.style.color = col; $('floaters').append(el); this.floats.push({ el, u, t: 0, ox: (Math.random() - 0.5) * 70, oy: Math.random() * 16 }); }

  // -------------------------------------------------------------- frames
  auras(u, max = 8) { return u.auras.filter(a => a.n).sort((a, b) => (b.src === this.sim.player) - (a.src === this.sim.player)).slice(0, max).map(a => `<span class="${a.debuff ? 'neg' : ''}" data-tip="<h3>${esc(a.n)}</h3>"><img alt="${esc(a.n)}" src="${icon(a.ic, a.debuff ? 'blood' : 'gold', 48)}"><b>${a.t < 100 ? Math.ceil(a.t) : ''}</b></span>`).join(''); }
  party() {
    const s = this.sim, all = s.party.concat(s.party.map(u => u.pet).filter(Boolean)); this.cache.clear();
    $('party').innerHTML = all.map((u, i) => `<button class="pf" data-u="${u.id}" id="pf${u.id}"><img alt="" src="${u.owner ? icon('paw', 'wild') : icon(...roleIc[u.role])}"><span class="nm"><span style="color:${u.owner ? '#cfe0a8' : CLASSES[u.cls].col}">${esc(u.name)}</span><small>${u.owner ? 'Pet' : ROLE[u.role]}</small></span><span class="barline"><i></i><span></span></span>${u.owner ? '' : `<span class="barline rs" style="--c:${RES[u.resType].col}"><i></i></span>`}<span class="au"></span></button>`).join('');
  }
  bar() { const u = this.sim.player; this.cache.clear(); $('bar').innerHTML = u.abilities.map((id, i) => `<button class="ab" data-ab="${id}" id="ab-${id}" aria-label="${A[id].n}"><img alt="" src="${abIcon(id)}"><u hidden></u><b></b><kbd>${KEYS[i] || ''}</kbd></button>`).join(''); $('self').innerHTML = `<div class="au"></div><div class="barline hp"><i></i><span></span></div><div class="barline rs" style="--c:${RES[u.resType].col}"><i></i><span></span></div>`; $('combo').innerHTML = u.resType === 'energy' ? '<i></i>'.repeat(5) : ''; }
  frame(el, u) {
    const key = el.id; this.set(key + 'u', u?.id ?? 0, () => { el.hidden = !u; if (u) { el.innerHTML = `<div class="nm"><b>${esc(u.name)}</b><small>${u.side === 'foe' ? `Level ${u.lvl}${u.boss ? ' boss' : ''}` : u.owner ? 'Pet' : `${CLASSES[u.cls].specs[u.spec].n} ${CLASSES[u.cls].n}`}</small></div><div class="barline ${u.side === 'foe' ? 'foe' : ''}"><i></i><span></span></div><div class="barline cb" hidden><i></i><span></span></div><div class="au"></div>`; for (const k of ['h', 'c', 'a', 't']) this.cache.delete(key + k); } }); if (!u) return;
    this.set(key + 'h', `${u.hp}/${u.max}`, () => { const b = el.children[1]; b.children[0].style.transform = `scaleX(${u.hp / u.max})`; b.children[1].textContent = u.alive ? `${Math.ceil(u.hp)} (${pct(u.hp / u.max)})` : 'Dead'; }); this.castOn(el.children[2], u);
    this.set(key + 'a', u.auras.map(a => a.id + Math.ceil(a.t)).join(), () => (el.children[3].innerHTML = this.auras(u, 10)));
  }
  castOn(b, u) { const c = u.cast; b.hidden = !c; if (c) { b.classList.toggle('kick', !!c.kick); b.children[0].style.transform = `scaleX(${Math.min(1, c.chan ? 1 - c.t / c.dur : c.t / c.dur)})`; if (b.children[1].textContent !== c.n) b.children[1].textContent = c.n; } }
  step(dt, project) {
    const s = this.sim, p = s.player; this.n++;
    for (const u of s.party.concat(s.party.map(x => x.pet).filter(Boolean))) {
      const el = $('pf' + u.id); if (!el) continue; const sh = u.auras.reduce((n, a) => n + (a.absorb || 0), 0);
      this.set('p' + u.id, `${u.hp}|${u.max}|${sh | 0}|${u.alive}`, () => { const b = el.children[2]; b.children[0].style.transform = `scaleX(${u.hp / u.max})`; b.children[1].textContent = u.alive ? `${Math.ceil(u.hp)}${sh > 1 ? ` +${sh | 0}` : ''}` : 'Dead'; el.classList.toggle('dead', !u.alive); b.style.setProperty('--c', u.hp / u.max < 0.35 ? '#d0482e' : u.hp / u.max < 0.65 ? '#c99a2e' : 'var(--hp)'); });
      if (!u.owner) this.set('r' + u.id, u.res | 0, v => (el.children[3].children[0].style.transform = `scaleX(${v / 100})`)); this.set('s' + u.id, p.target === u, v => el.classList.toggle('sel', v));
      if (this.n % 6 === 0) { this.set('g' + u.id, s.foes.some(f => f.engaged && f.alive && f.target === u), v => el.classList.toggle('aggro', v)); if (u !== p) this.set('a' + u.id, u.auras.map(a => a.id + Math.ceil(a.t)).join(), () => (el.lastChild.innerHTML = this.auras(u, 6))); }
    }
    const me = $('self'); this.set('mh', `${p.hp}/${p.max}`, v => { me.children[1].children[0].style.transform = `scaleX(${p.hp / p.max})`; me.children[1].children[1].textContent = `${Math.ceil(p.hp)} / ${p.max}`; }); this.set('mr', p.res | 0, v => { me.children[2].children[0].style.transform = `scaleX(${v / 100})`; me.children[2].children[1].textContent = `${v} ${RES[p.resType].n.toLowerCase()}`; }); this.set('ma', p.auras.map(a => a.id + Math.ceil(a.t)).join(), () => (me.children[0].innerHTML = this.auras(p, 10))); if (p.resType === 'energy') this.set('cp', p.cp, v => [...$('combo').children].forEach((c, i) => c.classList.toggle('on', i < v)));
    this.set('xp', s.level >= MAX_LEVEL ? 1 : s.xp / xpNeed(s.level), v => ($('xp').firstChild.style.transform = `scaleX(${v})`)); const cb = $('castbar'); this.castOn(cb, p);
    if (p.target?.gone) p.target = null; this.frame($('target'), p.target); const bs = s.foes.find(f => f.boss && f.engaged && f.alive && f !== p.target); this.frame($('boss'), bs);
    for (const id of p.abilities) {
      const el = $('ab-' + id), a = A[id]; if (!el) continue; const cd = p.cds[id] || 0, g = !a.nogcd ? p.gcd : 0, m = Math.max(cd, g), full = cd >= g ? s.cdOf(p, a) : Math.max(0.8, 1.3 / p.s.haste), sw = el.children[1];
      sw.hidden = m <= 0; if (m > 0) sw.style.setProperty('--p', (1 - m / full).toFixed(3)); this.set('cd' + id, cd > 1 ? Math.ceil(cd) : '', v => (el.children[2].textContent = v));
      if (this.n % 4 === 0) { const t = a.tgt === 'enemy' ? s.resolveSoft(p, a) : p; this.set('st' + id, `${s.cost(p, a) > p.res || !p.alive || (a.finisher && !p.cp) || (a.needsPet && !p.pet?.alive) || (a.below && t && t.hp / t.max > a.below) ? 1 : 0}${t && t !== p && dist(p, t) > s.reach(p, a, t) ? 1 : 0}`, v => { el.classList.toggle('off', v[0] === '1'); el.classList.toggle('far', v === '01'); }); const proc = (id === 'pyroblast' && s.has(p, 'hotstreak')) || (id === 'icelance' && (s.has(p, 'fingers') || s.has(t, 'frozen'))) || (a.kick && t?.cast?.kick && !cd) || (a.finisher && p.cp >= 5) || (a.below && t?.alive && t.hp / t.max <= a.below); this.set('pr' + id, !!proc, v => el.classList.toggle('proc', v)); }
    }
    this.nameplates(project); this.floats = this.floats.filter(f => { f.t += dt; if (f.t > 1.15) { f.el.remove(); return false; } const q = project(f.u, 1.02); if (!q) { f.el.style.opacity = 0; return true; } f.el.style.opacity = Math.min(1, (1.15 - f.t) * 2.6); f.el.style.transform = `translate(${q.x + f.ox}px, ${q.y - 14 - f.oy - f.t * 56}px) translate(-50%, -50%)`; return true; });
    if (this.n % 5 === 0) { this.map(); const it = s.interactAt(), b = $('prompt'); this.set('it', it?.label || '', v => { b.hidden = !v; b.innerHTML = v ? `<kbd>F</kbd>${esc(v)}` : ''; }); const pts = s.pointsLeft(); this.set('tp', pts, v => { $('b-tal').classList.toggle('new', v > 0); $('b-tal').firstChild.textContent = v > 0 ? `Talents (${v})` : 'Talents'; }); }
    if (this.n % 20 === 0) { if (this.meterOn) this.meterDraw(); this.questDraw(); this.set('dead', p.alive ? 0 : s.wiped ? 2 : 1, v => { const d = $('dead'); d.hidden = !v; if (v === 1) { d.innerHTML = '<h2>You have fallen</h2><p>Your companions fight on. They will raise you if they win.</p>'; } else if (v === 2) { d.innerHTML = `<h2>The party has fallen</h2><p>Bosses you have killed stay dead. You will wake at the ${SHRINES[s.shrine].name} shrine.</p><button class="big" id="rel">Release spirit</button>`; $('rel').onclick = () => { s.releaseSpirit(); this.cache.delete('dead'); }; } }); }
  }
  nameplates(project) {
    const s = this.sim, p = s.player, seen = new Set(), used = [];
    for (const u of [...s.units].sort((a, b) => (b === p.target) - (a === p.target) || dist(a, p) - dist(b, p))) {
      if (u === p || !u.alive || u.gone) continue; const d = dist(u, p); if (d > (u.side === 'foe' ? 34 : 24) && u !== p.target) continue; if (u.side === 'foe' && !u.engaged && this.n % 10 === 0) u.vis = los(p, u); if (u.side === 'foe' && !u.engaged && !u.vis) continue; const q = project(u, 1.12); if (!q) continue; seen.add(u);
      let el = this.plates.get(u); if (!el) { el = document.createElement('div'); el.className = `plate ${u.side === 'foe' ? '' : 'ally'}`; el.innerHTML = `<div style="white-space:nowrap">${esc(u.name)}</div>${u.side === 'foe' ? '<div class="barline foe"><i></i></div><div class="barline cb" hidden><i></i><span></span></div>' : ''}`; $('plates').append(el); this.plates.set(u, el); }
      const h = u.cast && u.side === 'foe' ? 40 : u.side === 'foe' ? 25 : 16; let y = q.y; for (let t = 0; t < 6; t++) { const o = used.find(r => Math.abs(r.x - q.x) < 104 && y > r.y - r.h && y - h < r.y); if (!o) break; y = o.y - o.h; } used.push({ x: q.x, y, h });
      el.sy = el.sy === undefined ? y : el.sy + (y - el.sy) * 0.35; el.style.transform = `translate(${q.x}px, ${el.sy}px) translateY(-100%)`; el.style.zIndex = 1000 - (d | 0); if (u.side === 'foe') { el.className = `plate ${u.engaged ? 'hot' : 'idle'}${p.target === u ? ' sel' : ''}`; el.children[1].children[0].style.transform = `scaleX(${u.hp / u.max})`; this.castOn(el.children[2], u); }
    }
    for (const [u, el] of this.plates) if (!seen.has(u)) { el.remove(); this.plates.delete(u); }
  }
  questDraw() { const q = this.sim.quest(); this.set('quest', JSON.stringify(q), () => ($('quest').innerHTML = q.map(([t, d, sub]) => `<div class="${d ? 'done ' : ''}${sub ? 'sub' : 'main'}">${esc(t)}</div>`).join(''))); }
  mapBase() { const c = document.createElement('canvas'); c.width = G.w; c.height = G.h; const g = c.getContext('2d'), im = g.createImageData(G.w, G.h); for (let j = 0; j < G.h; j++) for (let i = 0; i < G.w; i++) { const x = G.x0 + i * G.c + 0.25, z = G.z0 + j * G.c + 0.25, k = (j * G.w + i) * 4, f = free(x, z), out = z > 24; im.data.set(f ? (out ? [138, 118, 82, 255] : [150, 140, 128, 255]) : out ? [46, 56, 36, 255] : [40, 33, 30, 255], k); } g.putImageData(im, 0, 0); this.base = c; }
  map() {
    const c = $('map'), g = c.getContext('2d'), s = this.sim, p = s.player, k = 3.1, W = 300; g.fillStyle = '#241c18'; g.fillRect(0, 0, W, W); g.save(); g.translate(150 - (p.x - G.x0) * k, 150 - (p.z - G.z0) * k); g.imageSmoothingEnabled = true; g.drawImage(this.base, 0, 0, G.w * G.c * k, G.h * G.c * k); g.restore();
    const dot = (x, z, r, col) => { const X = 150 + (x - p.x) * k, Y = 150 + (z - p.z) * k; if (Math.hypot(X - 150, Y - 150) > 146) return; g.fillStyle = col; g.beginPath(); g.arc(X, Y, r, 0, 7); g.fill(); };
    for (const q of SHRINES) dot(q.x, q.z, 6, '#7fd8ff'); for (const f of s.foes) if (f.alive && dist(f, p) < 34) dot(f.x, f.z, f.boss ? 9 : 5, f.engaged ? '#ff5a3a' : '#e09a5a'); for (const u of s.party) if (u !== p) dot(u.x, u.z, 6, CLASSES[u.cls].col);
    g.save(); g.translate(150, 150); g.rotate(Math.PI - p.dir); g.fillStyle = '#fff'; g.strokeStyle = '#000'; g.lineWidth = 2; g.beginPath(); g.moveTo(0, -13); g.lineTo(9, 10); g.lineTo(0, 5); g.lineTo(-9, 10); g.closePath(); g.stroke(); g.fill(); g.restore();
  }
  toggleMeter() { this.meterOn = !this.meterOn; $('meter').hidden = !this.meterOn; if (this.meterOn) this.meterDraw(); }
  meterDraw() { const s = this.sim, l = Object.values(s.meter), t = Math.max(1, s.fightT), rows = k => { const m = Math.max(1, ...l.map(x => x[k])); return l.filter(x => x[k] > 0).sort((a, b) => b[k] - a[k]).map(x => `<div class="barline" style="--c:${CLASSES[x.u.cls].col}99"><i style="transform:scaleX(${x[k] / m})"></i><span><b>${esc(x.u.name)}</b>${Math.round(x[k] / t)} per sec</span></div>`).join('') || '<p>Nothing yet.</p>'; }; $('meter').innerHTML = `<h3>Damage, last fight</h3>${rows('dmg')}<h3 style="margin-top:8px">Healing</h3>${rows('heal')}`; }

  // ------------------------------------------------------------- windows
  get open() { return !$('modal').hidden; }
  close() { this.sure = false; $('modal').hidden = true; $('modal').innerHTML = ''; this.win = null; hideTip(); this.nextLoot(); }
  show(kind, title, body, onclick, canClose = true) { hideTip(); const m = $('modal'), old = m.querySelector('.win')?.scrollTop; m.hidden = false; const same = this.win === kind; this.win = kind; m.innerHTML = `<div class="win" role="dialog" aria-label="${esc(title)}"><header><h2>${esc(title)}</h2>${canClose ? '<button class="x" data-x aria-label="Close">×</button>' : ''}</header>${body}</div>`; if (same && old) m.querySelector('.win').scrollTop = old; m.onclick = e => { if (canClose && (e.target === m || e.target.closest('[data-x]'))) return this.close(); const b = e.target.closest('button'); if (b) onclick?.(b); }; }
  toggle(kind) { if (this.win === kind) this.close(); else if (!this.open || this.win !== 'loot') this[kind](); }
  talents() {
    const s = this.sim, p = s.player, C = CLASSES[p.cls], left = s.pointsLeft();
    const tree = ([id, sp]) => `<section class="tree ${id === p.spec ? 'main' : ''}"><h3>${sp.n} <small style="font:500 16px var(--body)">${ROLE[sp.role]}, ${treeSpent(sp.tree, p.talents)} points</small></h3><p>${id === p.spec ? 'Your active role and ability bar.' : sp.blurb}</p>${TIER_REQ.map((rq, t) => `<div class="tier">${sp.tree.filter(n => n.tier === t).map(n => { const r = p.talents[n.id] || 0, why = canLearn(p.cls, id, n, p.talents, s.level); return `<button class="node ${n.ability ? 'skill' : ''} ${r ? 'has' : ''} ${why ? '' : 'can'}" data-n="${n.id}" data-t="${id}" aria-label="${esc(n.n)}, ${r} of ${n.max}" data-tip="${esc(`<h3>${n.n}</h3><div class="row"><span>Rank ${r} of ${n.max}</span></div><p>${n.ability ? A[n.ability].d : n.d}</p>${why && r < n.max ? `<p class="down">${why}</p>` : ''}`)}"><img alt="" src="${n.ability ? abIcon(n.ability) : icon(n.ic, 'steel')}"><span>${r}/${n.max}</span></button>`; }).join('')}</div>`).join('')}</section>`;
    const other = Object.keys(C.specs).find(k => k !== p.spec);
    this.show('talents', left ? `${left} talent ${left === 1 ? 'point' : 'points'} to spend` : `Talents. Next point at level ${s.level + 2 - s.level % 2}`, `<div class="trees">${Object.entries(C.specs).map(tree).join('')}</div><div class="rowb"><button class="plain" data-auto>Spend for me</button><button class="plain" data-reset>Reset points</button><button class="plain" data-swap="${other}">Switch role to ${C.specs[other].n} (${ROLE[C.specs[other].role]})</button></div><p style="color:var(--dim);margin-top:10px">You can spend in both trees. Switching role resets your points and swaps your companions so the party keeps one tank, one healer and one damage dealer.</p>`, b => {
      if (b.dataset.n) { const n = C.specs[b.dataset.t].tree.find(x => x.id === b.dataset.n), why = canLearn(p.cls, b.dataset.t, n, p.talents, s.level); if (why) return this.toast(why, 'err'); sfx('loot', 0.6); s.learn(n.id); } else if (b.dataset.auto !== undefined) { const t = autoTalents(p.cls, p.spec, s.level, { ...p.talents }); for (const k in t) while ((p.talents[k] || 0) < t[k]) s.learn(k); } else if (b.dataset.reset !== undefined || b.dataset.swap) { if (s.combat || !p.alive) return this.toast('Not during combat', 'err'); s.respec(b.dataset.swap || p.spec); this.h.respec(); } this.talents();
    });
  }
  itemHtml(it, cur) { const d = (k, f) => { const v = it[k] || 0, c = cur?.[k] || 0; if (!v && !c) return ''; const df = v - c; return `<div>${f(v)} ${cur !== undefined && df ? `<span class="${df > 0 ? 'up' : 'down'}">(${df > 0 ? '+' : '-'}${f(Math.abs(df), 1)})</span>` : ''}</div>`; }; const Q = QUALITY[it.q]; return `<img alt="" style="outline:2px solid ${Q.col}" src="${picture(it)}"><h3 style="color:${Q.col}">${esc(it.n)}</h3><small>${Q.n} ${SLOTS[it.slot].toLowerCase()}${it.kind === 'Trinket' ? '' : `, ${it.kind}`}</small><p>${d('power', (v, s) => (s ? v : `${v} power`))}${d('hp', (v, s) => (s ? v : `${v} health`))}${d('crit', (v, s) => (s ? pct(v) : `${(v * 100).toFixed(1)}% critical chance`))}${d('haste', (v, s) => (s ? pct(v) : `${(v * 100).toFixed(1)}% haste`))}<div style="color:var(--dim)">Item level ${it.lvl}</div></p>`; }
  character() { const s = this.sim, p = s.player, st = s.stats(p); this.show('character', `${p.name}, level ${s.level} ${CLASSES[p.cls].specs[p.spec].n} ${CLASSES[p.cls].n}`, `<div class="stats">${[['Health', p.max], ['Power', p.power], ['Critical chance', pct(st.crit)], ['Haste', pct(st.haste - 1)], ['Armour reduction', pct(st.armor)], ['Kills', s.kills], ['Deaths', s.deaths], ['Time', clock(s.wonAt ?? s.time)]].map(([a, b]) => `<div><b>${b}</b><span>${a}</span></div>`).join('')}</div><div class="items">${Object.entries(SLOTS).map(([k, n]) => (p.gear[k] ? `<div class="item">${this.itemHtml(p.gear[k])}</div>` : `<div class="item none"><h3>${n}</h3><small>Empty. Enemies sometimes drop gear, bosses more often.</small></div>`)).join('')}</div>`); }
  nextLoot() {
    const s = this.sim; if (this.open) return; if (!s.loot.length) { if (s.won && !this.sawWin && (!s.map.fall || s.flags.out)) this.victory(); return; }
    const l = s.loot[0], done = () => { s.loot.shift(); s.emit('save'); this.close(); }; sfx('loot');
    this.show('loot', l.boss ? `${l.from} is dead` : 'You found something', `<p style="margin-bottom:12px">${l.items.length > 1 ? 'Take what you want.' : 'It is yours if you want it.'} You put it on at once, and it replaces what you wear in that slot.</p><div class="items">${l.items.map((it, i) => `<button class="item" data-i="${i}">${this.itemHtml(it, s.player.gear[it.slot] || null)}</button>`).join('')}</div><div class="rowb"><button class="plain" data-skip>Leave ${l.items.length > 1 ? 'the rest' : 'it'}</button></div>`, b => { if (b.dataset.skip !== undefined) { sfx('click'); return done(); } if (b.dataset.i === undefined) return; s.equip(l.items.splice(+b.dataset.i, 1)[0]); sfx('loot', 0.7); if (l.items.length) { this.close(); this.nextLoot(); } else done(); }, false);
  }
  victory() {
    this.sawWin = true; const s = this.sim, M = s.map, all = M.packs.filter(p => p.boss).map(p => p.boss), left = all.filter(b => !s.bossDown[b]);
    this.show('victory', M.win.title, `<p>${M.win.text}</p><div class="stats" style="margin-top:14px">${[['Time', clock(s.wonAt ?? s.time)], ['Bosses slain', `${all.length - left.length} of ${all.length}`], ['Your deaths', s.deaths], ['Level', s.level], ['Your interrupts', s.kicks || 0], ['Difficulty', DIFF[s.diff].n]].map(([a, b]) => `<div><b>${b}</b><span>${a}</span></div>`).join('')}</div><p style="margin-top:12px">${s.level >= MAX_LEVEL ? `You are level ${MAX_LEVEL}, the top of this bracket. The next dungeons are not built yet, but you can run these again for better gear.` : 'You keep your level, talents and gear.'}${left.length ? ` Still alive in here: ${left.map(b => FOES[b].n).join(', ')}.` : ''}</p><div class="rowb"><button class="big" data-go>Choose next dungeon</button><button class="plain" data-x>Keep exploring</button></div>`, b => { if (b.dataset.go !== undefined) this.h.travel(); });
  }
  journal() { const a = this.sim.map.alt; this.show('journal', a.title, `<div class="journal">${a.text.map((t, i) => `<p${i ? ' style="margin-top:12px"' : ''}>${esc(t)}</p>`).join('')}</div>`); }
  menu() {
    const s = this.sim, st = this.h.settings(); this.show('menu', 'Menu', `${COARSE ? '<p>Drag the left stick to move and the right side of the screen to look. Tap an enemy to target it, tap a party frame to aim heals, and hold an ability to read it.</p>' : `<div class="keys"><b>W A S D</b><span>Move and turn. A and D sidestep while the right mouse button is held.</span><b>Q, E</b><span>Sidestep</span><b>Mouse</b><span>Drag to look, wheel to zoom, click to target</span><b>1 to =</b><span>Abilities</span><b>Tab</b><span>Next enemy</span><b>F1 to F3</b><span>Target a party member. You can also cast heals while pointing at a party frame.</span><b>G</b><span>Send your companion tank at your target</span><b>F</b><span>Interact</span><b>R</b><span>Auto-run</span><b>Space</b><span>Jump</span></div>`}
    <p>Step out of marked ground. An orange cast bar can be interrupted, and your interrupt lights up when it can. Stand by a blue shrine to set where you wake after a wipe. The game saves itself.</p><div class="rowb"><button class="plain" data-k="sound">Sound: ${st.sound ? 'on' : 'off'}</button><button class="plain" data-k="shadows">Shadows: ${st.shadows ? 'on' : 'off'}</button><button class="plain" data-k="invert">Vertical look: ${st.invert ? 'inverted' : 'normal'}</button><button class="plain" data-pull>Tank, pull my target</button><button class="plain" data-go>${this.sure ? 'Abandon this run? You keep your hero' : 'Change dungeon'}</button><button class="plain" data-new>Save and quit</button><button class="big" data-x>Resume</button></div>`, b => { if (b.dataset.k) { this.h.setting(b.dataset.k); this.menu(); } else if (b.dataset.pull !== undefined) { this.close(); this.h.pull(); } else if (b.dataset.new !== undefined) this.h.restart(); else if (b.dataset.go !== undefined) { if (this.sure || s.won) { this.sure = false; this.h.travel(); } else { this.sure = true; this.menu(); } } });
  }
}
