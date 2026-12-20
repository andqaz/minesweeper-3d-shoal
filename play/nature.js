// Анимирует поверхность и баллистические частицы на GPU и CPU браузера.
import { fireball } from "./terrain.js";
import * as T from "./three.module.min.js";
/** Создаёт окружение сцены и возвращает методы настройки темы и реакции на ход. */
export function nature(scene) {
  const fire = fireball(scene);
  const bursts = Array.from({ length: 8 }, () => ({
    fire: fireball(scene, 8),
    at: -5,
    x: 0,
    y: 0,
    strength: 0,
  }));
  let cursor = 0;
  function erupt(x, y, at, strength) {
    const b = bursts[cursor++ % bursts.length];
    Object.assign(b, { x, y, at, strength });
    light.position.set(x, y, 1.9);
  }
  const blades = new T.BufferGeometry();
  const grass = new T.Mesh(
    blades,
    new T.MeshBasicMaterial({ vertexColors: true, side: T.DoubleSide }),
  );
  const light = new T.PointLight(0xff9035, 0, 17);
  const sparks = new T.InstancedMesh(
    new T.OctahedronGeometry(0.075),
    new T.MeshBasicMaterial(),
    320,
  );
  sparks.count = 0;
  const ring = new T.Mesh(
    new T.RingGeometry(0.96, 1, 96),
    new T.MeshBasicMaterial({ color: 0xffe6b0, transparent: true }),
  );
  scene.add(ring);
  sparks.frustumCulled = false;
  scene.add(grass, light, sparks);
  let began = -5,
    ox = 0,
    oy = 0,
    power = 0;
  const vectors = [],
    roots = [];
  const dummy = new T.Object3D();
  function setup(theme, w, h) {
    const dry = theme === 4;
    grass.visible = theme === 1 || dry;
    began = -5;
    power = 0;
    for (const b of bursts) b.at = -5;
    if (!grass.visible) return;
    const vertices = [],
      colors = [];
    roots.length = 0;
    const n = Math.max(34, Math.min(520, Math.floor(68000 / (w * h))));
    for (let i = 0; i < w * h; i++)
      for (let j = 0; j < n; j++) {
        const x = (i % w) - w * 0.5 + Math.random(),
          y = h * 0.5 - Math.floor(i / w) - Math.random();
        const dx = Math.random() * 0.24 - 0.12,
          dy = Math.random() * 0.22 - 0.11;
        roots.push({ i, x, y, dx, dy, z: 0.06 + Math.random() * 0.14 });
        vertices.push(
          x - 0.027,
          y,
          0.001,
          x + 0.027,
          y + 0.018,
          0.001,
          x + dx,
          y + dy,
          0.16,
        );
        const shade = Math.random();
        if (dry) {
          const sun = 0.26 + 0.27 * shade + 0.07 * Math.sin(x * 3 + y);
          colors.push(
            0.112,
            0.115,
            0.054,
            0.19,
            0.17,
            0.074,
            sun,
            sun * 0.95,
            0.54 * sun,
          );
          continue;
        }
        colors.push(
          0.014,
          0.045,
          0.005,
          0.012,
          0.054,
          0.004,
          0.12 + 0.39 * shade,
          0.28 + 0.39 * shade,
          0.022,
        );
      }
    blades.dispose();
    blades.setAttribute("position", new T.Float32BufferAttribute(vertices, 3));
    blades.setAttribute("color", new T.Float32BufferAttribute(colors, 3));
    grass.frustumCulled = false;
  }
  function impact(x, y, boom) {
    began = performance.now() / 1000;
    ox = x;
    oy = y;
    power = boom ? 1 : 0.15;
    vectors.length = 0;
    light.position.set(x, y, 3);
    for (let i = 0; i < (boom ? 320 : 35); i++) {
      const angle = Math.random() * Math.PI * 2,
        speed = (0.4 + Math.random() * 5) * Math.sqrt(power);
      vectors.push([
        Math.cos(angle) * speed,
        Math.sin(angle) * speed,
        Math.random() * 8 * Math.sqrt(power) + 1,
      ]);
      sparks.setColorAt(
        i,
        new T.Color(boom ? (i % 2 ? 0xff7218 : 0xffdf71) : 0xd4fffc),
      );
    }
    sparks.instanceColor.needsUpdate = true;
  }
  function update(t, tiles) {
    const age = t - began;
    fire(ox, oy, power === 1 ? age : -1);
    if (grass.visible) {
      const arr = blades.attributes.position;
      roots.forEach(({ i, x, y, dx, dy, z }, j) => {
        const tile = tiles[i];
        const pressed = tile.userData.ignition <= t;
        const scale = pressed ? 0 : 1 - tile.userData.progress;
        const r = Math.hypot(x - ox, y - oy);
        const wave =
          age > 2
            ? 0
            : (power * Math.exp(-age * 1.7 - 2 * (r - 6 * age) ** 2)) /
              Math.max(0.15, r);
        const gust = 0.05 * Math.sin(x * 1.5 + y - 2.4 * t);
        arr.setXYZ(
          j * 3 + 2,
          x + scale * (dx + gust + (x - ox) * wave),
          y + scale * (dy + (y - oy) * wave),
          z * scale - (1 - scale) * 0.1,
        );
        if (scale < 1) {
          arr.setZ(j * 3, scale * 0.002 - 0.001);
          arr.setZ(j * 3 + 1, scale * 0.002 - 0.001);
        }
      });
      arr.needsUpdate = true;
    }
    ring.visible = power === 1 && age > 0 && age < 0.85;
    if (ring.visible) {
      ring.position.set(ox, oy, 0.55);
      ring.scale.setScalar(age * 6.2);
      ring.material.opacity = 1 - age / 0.85;
    }
    light.intensity = power * 180 * Math.exp(-age * 7);
    for (const b of bursts) {
      const elapsed = t - b.at;
      b.fire(b.x, b.y, elapsed * 2.35, b.strength);
      if (elapsed >= 0)
        light.intensity = Math.max(
          light.intensity,
          82 * b.strength * Math.exp(-10 * elapsed),
        );
    }
    sparks.count = 0;
    if (age < 2)
      for (const [vx, vy, vz] of vectors) {
        const z = 0.42 + vz * age - 4.9 * age * age;
        if (z < 0) continue;
        dummy.position.set(ox + vx * age, oy + vy * age, z);
        dummy.scale.set(0.7, 0.7, 1 + power * 3);
        dummy.rotation.set(age * vx, age * vy, 0);
        dummy.updateMatrix();
        sparks.setMatrixAt(sparks.count++, dummy.matrix);
      }
    sparks.instanceMatrix.needsUpdate = true;
  }
  return { setup, impact, update, erupt };
}
