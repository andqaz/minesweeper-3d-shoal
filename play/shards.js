// Делит корпус тематической мины на секторы, сохраняя цвета и нормали.
// Экземпляры секторов повторно используются для всей цепочки подрывов.
import * as T from "./three.module.min.js";

/** Подготавливает восемь групп граней модели и возвращает управление их движением и очисткой. */
export function shards(scene, model, capacity) {
  const source = model.geometry;
  const v = source.attributes.position;
  const faces = Array.from({ length: 8 }, () => []);
  for (let i = 0; i < v.count; i += 3) {
    const x = v.getX(i) + v.getX(i + 1) + v.getX(i + 2);
    const y = v.getY(i) + v.getY(i + 1) + v.getY(i + 2);
    const sector = (Math.round((Math.atan2(x, y) * 4) / Math.PI) + 8) % 8;
    faces[sector].push(i, i + 1, i + 2);
  }
  const parts = faces.map((indices, k) => {
    const angle = (k * Math.PI) / 4;
    const radial = new T.Vector3(Math.sin(angle), Math.cos(angle), 0);
    const axis = radial.clone().setZ(0.37).normalize();
    const pivot = radial.clone().multiplyScalar(0.21).setZ(0.15);
    const geo = source.clone();
    geo.setIndex(indices);
    geo.translate(-pivot.x, -pivot.y, -pivot.z);
    const batch = new T.InstancedMesh(geo, model.material, capacity);
    batch.count = 0;
    batch.frustumCulled = false;
    scene.add(batch);
    return { batch, pivot, radial, axis };
  });
  const pose = new T.Object3D();
  function update(time, tiles, theme) {
    for (const { batch } of parts) batch.count = 0;
    for (let i = 0; i < tiles.length; i++) {
      const tile = tiles[i],
        t = time - tile.userData.ignition;
      if (!(t >= 0 && t < 1.45)) continue;
      parts.forEach(({ batch, pivot, radial, axis }, k) => {
        const seed = (i * 47 + k * 31) % 97;
        const speed = 2.95 + seed * 0.022,
          flight = speed / 4.9;
        const bounce = Math.max(0, t - flight);
        if (bounce >= 0.42 || (theme === 0 && bounce > 0)) return;
        const height =
          Math.max(0, speed * t - 4.9 * t * t) +
          Math.max(0, 0.34 * speed * bounce - 4.9 * bounce * bounce);
        pose.position.set(tile.position.x, tile.position.y, height).add(pivot);
        pose.position.addScaledVector(
          radial,
          (1.35 + seed * 0.019) * (Math.min(t, flight) + bounce * 0.35),
        );
        pose.quaternion.setFromAxisAngle(
          axis,
          (k % 2 ? 1 : -1) * t * (9 + seed * 0.12),
        );
        pose.scale.setScalar(1 - T.MathUtils.smoothstep(bounce, 0, 0.42));
        pose.updateMatrix();
        batch.setMatrixAt(batch.count++, pose.matrix);
      });
    }
    for (const { batch } of parts)
      if (batch.count) batch.instanceMatrix.needsUpdate = true;
  }
  function clear() {
    for (const { batch } of parts) {
      scene.remove(batch);
      batch.geometry.dispose();
      batch.dispose();
    }
  }
  return { update, clear };
}
