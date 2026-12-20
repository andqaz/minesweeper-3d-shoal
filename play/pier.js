// Сбрасывает бочки к ближайшему краю настила. После приводнения включаются дрейф, пена и погружение.
import { splash } from "./audio.js";
import * as T from "./three.module.min.js";

/** Создаёт контроллер грузов и разрушения палубы с повторным использованием буферов. */
export function pier(scene) {
  const pose = new T.Object3D();
  const boards = new T.InstancedMesh(
    new T.BoxGeometry(0.46, 0.124, 0.042),
    new T.MeshStandardMaterial({ color: 0x874119 }),
    1024,
  );
  const foam = new T.InstancedMesh(
    new T.RingGeometry(0.96, 1, 28),
    new T.MeshBasicMaterial({
      color: 0xbbfaff,
      transparent: true,
      opacity: 0.55,
    }),
    1200,
  );
  boards.count = foam.count = 0;
  boards.frustumCulled = foam.frustumCulled = false;
  scene.add(foam, boards);
  let batch,
    w,
    h,
    lastSplash = -10;
  function clear() {
    if (batch) {
      scene.remove(batch);
      batch.dispose();
      batch = null;
    }
    boards.count = foam.count = 0;
  }
  function attach(template, width, height) {
    clear();
    w = width;
    h = height;
    batch = new T.InstancedMesh(template.geometry, template.material, w * h);
    batch.frustumCulled = false;
    batch.count = 0;
    batch.receiveShadow = true;
    batch.castShadow = w * h < 301;
    scene.add(batch);
  }
  function update(t, tiles) {
    if (!batch) return;
    batch.count = boards.count = foam.count = 0;
    const sea = (-0.29 * Math.max(w, h)) / 9;
    for (let i = 0; i < tiles.length; i++) {
      const { position: p, userData: d } = tiles[i];
      const age = t - (d.ignition ?? d.open ?? Infinity);
      if (age > 6.7) continue;
      let x = p.x,
        y = p.y,
        z = 0.38,
        tilt = 0;
      if (age >= 0) {
        const a = w / 2 - Math.abs(x),
          b = h / 2 - Math.abs(y),
          axis = a < b || (a === b && i % 2 === 0);
        const sx = axis ? (x < 0 ? -1 : 1) : 0,
          sy = axis ? 0 : y < 0 ? -1 : 1;
        const lane = Math.floor(Math.min(a, b));
        const length =
          Math.min(a, b) + 0.57 + lane * 0.68 + ((i * 17) % 15) / 100;
        const travel = 0.54 + Math.sqrt(length) * 0.24;
        const afloat = age - travel;
        if (afloat >= 4.9) continue;
        const u = Math.min(1, age / travel);
        const across = (((i * 73) % 27) - 13 + (lane % 2) * 36) / 100;
        x += u * (sx * length + sy * across);
        y += u * (sy * length - sx * across);
        z = z * (1 - u) + sea * u + 4.9 * travel * travel * u * (1 - u);
        tilt = 1.6 * u;
        if (afloat >= 0) {
          if (afloat < 0.09 && t - lastSplash > 0.19) {
            splash();
            lastSplash = t;
          }
          const phase = afloat * 4 + i,
            sink = Math.max(0, (afloat - 1.5) / 3.4);
          x += sx * 0.24 * afloat + sy * 0.12 * Math.sin(phase * 0.5);
          y += sy * 0.24 * afloat - sx * 0.12 * Math.sin(phase * 0.5);
          z +=
            0.07 * Math.cos(phase) +
            0.17 * Math.exp(-afloat * 3) * Math.sin(afloat * 12) -
            0.78 * sink * sink;
          tilt += 0.21 * Math.sin(phase * 0.75);
          pose.position.set(x, y, sea + 0.022);
          pose.rotation.set(0, 0, 0);
          pose.scale.setScalar(0.24 + (afloat % 0.99) * 0.53);
          pose.updateMatrix();
          foam.setMatrixAt(foam.count++, pose.matrix);
        }
        if (d.ignition !== undefined && age < 1.34) {
          for (
            let k = 0;
            k < 12 && boards.count < boards.instanceMatrix.count;
            k++
          ) {
            const angle = k * 2.4 + i,
              r = age * (0.8 + k * 0.17),
              lift = 0.09 + age * (2.82 + 0.23 * k) - 4.9 * age * age;
            if (lift < sea) continue;
            pose.position.set(
              p.x + r * Math.cos(angle),
              p.y + r * Math.sin(angle),
              lift,
            );
            pose.rotation.set(age * 11 + k, age * 6, angle);
            pose.scale.setScalar(1);
            pose.updateMatrix();
            boards.setMatrixAt(boards.count++, pose.matrix);
          }
        }
      }
      pose.position.set(x, y, z);
      pose.rotation.set(
        tilt,
        age >= 0 ? Math.sin(age * 4) * 0.26 : 0,
        (((i * 73) % 180) * Math.PI) / 180,
      );
      const radius = 0.9 + ((i * 47) % 19) * 0.01;
      pose.scale.set(radius, radius, 1);
      pose.updateMatrix();
      batch.setMatrixAt(batch.count++, pose.matrix);
    }
    for (const layer of [batch, boards, foam])
      layer.instanceMatrix.needsUpdate = true;
  }
  return { clear, attach, update };
}
