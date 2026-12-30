// Low-poly building blocks shared by characters, gear and scenery.
import * as THREE from 'three';
const { Matrix4, Euler, Quaternion, Vector3, Color } = THREE;
const box = new THREE.BoxGeometry(1, 1, 1), cyl = new THREE.CylinderGeometry(0.5, 0.5, 1, 9), cone = new THREE.ConeGeometry(0.5, 1, 8), ball = new THREE.IcosahedronGeometry(0.5, 1), orb = new THREE.IcosahedronGeometry(0.5, 2);
const taper = new THREE.CylinderGeometry(0.36, 0.5, 1, 8), flare = new THREE.CylinderGeometry(0.5, 0.34, 1, 8), torus = new THREE.TorusGeometry(0.5, 0.08, 5, 14), gem = new THREE.OctahedronGeometry(0.5);
export const SHAPES = { box, cyl, cone, ball, orb, taper, flare, torus, gem };

/** Merge [shape, colour, position, scale, rotation?] rows into one flat-shaded geometry. */
export function bake(rows) {
  const pos = [], nor = [], col = [], m = new Matrix4(), v = new Vector3(), a = new Vector3(), b = new Vector3(), c = new Color();
  for (const [shape, color, p, s, r] of rows) {
    const g = shape.index ? shape.toNonIndexed() : shape, P = g.attributes.position; const sc = typeof s === 'number' ? [s, s, s] : s;
    m.compose(new Vector3(...p), new Quaternion().setFromEuler(new Euler(...(r || [0, 0, 0]))), new Vector3(...sc)); c.set(color);
    for (let i = 0; i < P.count; i += 3) {
      const tri = [0, 1, 2].map(k => v.fromBufferAttribute(P, i + k).applyMatrix4(m).clone()); a.subVectors(tri[1], tri[0]); b.subVectors(tri[2], tri[0]); a.cross(b).normalize();
      const j = 0.94 + ((i * 7919) % 13) / 100; for (const t of tri) { pos.push(t.x, t.y, t.z); nor.push(a.x, a.y, a.z); col.push(c.r * j, c.g * j, c.b * j); }
    }
  }
  const out = new THREE.BufferGeometry(); out.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3)); out.setAttribute('normal', new THREE.Float32BufferAttribute(nor, 3)); out.setAttribute('color', new THREE.Float32BufferAttribute(col, 3)); return out;
}
export const bodyMat = new THREE.MeshLambertMaterial({ vertexColors: true });
export const glowMat = new THREE.MeshBasicMaterial({ vertexColors: true });
export const mix = (a, b, t) => new Color(a).lerp(new Color(b), t).getHex();
