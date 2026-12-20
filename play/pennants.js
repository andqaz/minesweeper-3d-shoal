// Объёмные флажки с волнами ткани и общим с Unreal рисунком четырёх гербов.
import * as T from "./three.module.min.js";
const cloth = await (await fetch("./cloth.glsl")).text();
const noise = await (await fetch("./noise.glsl")).text();
/** Содержит только установленные и снимаемые флаги. На перезапуске удаляет их со сцены. */
export function pennants(scene, camera) {
  const pool = new Map();
  const fabric = new T.ShaderMaterial({
    side: T.DoubleSide,
    uniforms: { level: { value: 0 } },
    vertexShader: `varying vec2 tex;varying float fold;
 void main(){tex=vec2(uv.x,1.-uv.y);fold=position.y;
 gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader: `varying vec2 tex; varying float fold;uniform float level;
 ${noise}
 ${cloth}
 void main(){
 gl_FragColor=shade(tex,0.,vec3(1.),level);
 gl_FragColor.rgb*=.85+.18*sin(fold*24.);
 #include <colorspace_fragment>
 }`,
  });
  const gold = new T.MeshStandardMaterial({
    color: 0xffc55c,
    roughness: 0.34,
    metalness: 0.33,
  });
  const shaft = new T.CylinderGeometry(0.018, 0.026, 0.7, 8);
  const finial = new T.OctahedronGeometry(0.054);
  const base = new T.CylinderGeometry(0.064, 0.09, 0.081, 9);
  function remove(i) {
    const flag = pool.get(i);
    scene.remove(flag.group);
    flag.mesh.geometry.dispose();
    pool.delete(i);
  }
  function reset(theme) {
    for (const i of pool.keys()) remove(i);
    fabric.uniforms.level.value = (24 + theme * 64) / 255;
  }
  function toggle(i, placed) {
    if (!pool.has(i)) {
      const group = new T.Group();
      const mesh = new T.Mesh(new T.PlaneGeometry(1, 1, 15, 3), fabric);
      mesh.frustumCulled = false;
      const stick = new T.Mesh(shaft, gold),
        tip = new T.Mesh(finial, gold),
        foot = new T.Mesh(base, gold);
      stick.rotation.x = foot.rotation.x = Math.PI / 2;
      stick.position.z = 0.35;
      tip.position.z = 0.71;
      group.add(stick, mesh, tip, foot);
      scene.add(group);
      pool.set(i, { group, mesh });
    }
    Object.assign(pool.get(i), { placed, start: performance.now() / 1000 });
  }
  function update(t, tiles, theme) {
    const yaw = Math.atan2(
      camera.matrixWorld.elements[1],
      camera.matrixWorld.elements[0],
    );
    const wind = theme === 3 ? 1.6 : theme === 1 ? 0.82 : 1;
    for (const [i, { group, mesh, placed, start }] of pool) {
      const tile = tiles[i];
      const age = Math.max(0, t - start),
        u = Math.min(1, age / 0.44);
      if (
        tile.userData.wrong ||
        (!placed && u === 1) ||
        tile.userData.ignition <= t
      ) {
        remove(i);
        continue;
      }
      const f = placed ? 1 - (1 - u) ** 3 : 1 - u * u;
      const height = placed
        ? 0.88 * Math.max(0, 1 - age / 0.17) ** 2
        : 0.66 * u * u;
      const offset = tile.userData.found ? 0.37 : 0.21,
        near = tile.userData.found ? -0.1 : theme === 0 ? 0.34 : 0;
      const pole = tile.userData.found ? 0.82 : theme === 0 ? 0.87 : 0.68;
      const shaft = group.children[0],
        tip = group.children[2];
      shaft.scale.y = pole / 0.7;
      shaft.position.z = pole / 2;
      tip.position.z = pole + 0.02;
      group.rotation.z = yaw;
      group.position.set(
        tile.position.x - offset * Math.cos(yaw) + near * Math.sin(yaw),
        tile.position.y - offset * Math.sin(yaw) - near * Math.cos(yaw),
        (theme === 0 ? 0.05 : 0.08) + height,
      );
      group.scale.setScalar(f * (tile.userData.found ? 0.62 : 1));
      const { position, uv } = mesh.geometry.attributes;
      for (let j = 0; j < position.count; j++) {
        const a = uv.getX(j),
          b = 1 - uv.getY(j),
          phase = t * wind * 5.1 + i * 0.27;
        const wave =
          a *
          wind *
          (0.07 * Math.sin(phase - 6 * a + 0.61 * b) +
            0.024 * Math.sin(phase * 1.61 - 12 * a));
        const shape = theme % 2 ? 1 - 0.21 * a * (1 - Math.abs(2 * b - 1)) : 1;
        const span =
          (tile.userData.found ? 0.56 : 0.61) *
          (placed ? 1 + 0.16 * Math.sin(u * Math.PI * 3) * (1 - u) : 1 - u);
        position.setXYZ(
          j,
          span * a * shape,
          (0.5 - b) * 0.34 + wave,
          pole - 0.01 - 0.38 * b + wave * 0.36 - 0.04 * a,
        );
      }
      position.needsUpdate = true;
    }
  }
  return { toggle, reset, update };
}
