// Общий буфер экземпляров для раскрытых мин. Использует те же вершины, что и Unreal.
import { shards } from "./shards.js";
import * as T from "./three.module.min.js";

/** Управляет выбором детализации, позой фигуры и повторным использованием её геометрии. */
export function miniatures(scene) {
  const pose = new T.Object3D();
  let batch = null,
    fragments;
  function clear() {
    if (!batch) return;
    fragments.clear();
    scene.remove(batch);
    batch.dispose();
    batch = null;
  }
  function attach(template, capacity, shell) {
    clear();
    fragments = shards(scene, shell, capacity);
    batch = new T.InstancedMesh(template.geometry, template.material, capacity);
    batch.count = 0;
    batch.frustumCulled = false;
    batch.receiveShadow = true;
    batch.castShadow = capacity <= 105;
    batch.instanceMatrix.setUsage(T.DynamicDrawUsage);
    scene.add(batch);
  }
  function update(t, tiles, theme) {
    if (!batch) return;
    fragments.update(t, tiles, theme);
    batch.count = 0;
    for (let i = 0; i < tiles.length; i++) {
      const tile = tiles[i];
      if (!tile.userData.found) continue;
      const age = Math.max(0, t - tile.userData.open);
      pose.position.set(
        tile.position.x,
        tile.position.y,
        (theme === 0 ? 0.06 : 0.01) +
          0.06 * Math.exp(-age * 6) * Math.sin(age * 15),
      );
      pose.rotation.set(0, 0, ((((i * 73) % 29) - 14) * Math.PI) / 180);
      pose.scale.setScalar(0.87 * tile.userData.progress);
      pose.updateMatrix();
      batch.setMatrixAt(batch.count++, pose.matrix);
    }
    if (batch.count) batch.instanceMatrix.needsUpdate = true;
  }
  return { clear, attach, update };
}
