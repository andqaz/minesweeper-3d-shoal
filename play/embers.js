// Общая геометрия следов подрыва. Рисует лёгкий дым и четыре наклонных края
// одним вызовом WebGL для всех сработавших мин, используя материал дыма.
import * as T from "./three.module.min.js";

/** Подключает слой к сцене и возвращает обновление по времени подрыва клеток. */
export function embers(scene, uniforms, shader) {
  const points = [],
    coords = [],
    sides = [];
  function strip(corners, offset, side) {
    for (const i of [0, 1, 2, 0, 2, 3]) {
      points.push(...corners[i]);
      coords.push(offset + (i === 0 || i === 3 ? -1 : 1), i < 2 ? -1 : 1);
      sides.push(side);
    }
  }
  for (let i = 0; i < 2; i++) {
    const x = i === 0 ? 0.31 : 0,
      y = i === 1 ? 0.31 : 0;
    strip(
      [
        [-x, -y, 0],
        [x, y, 0],
        [x + 0.13, y + 0.08, 0.81],
        [-x + 0.13, -y + 0.08, 0.81],
      ],
      20,
      i,
    );
  }
  for (let k = 0; k < 4; k++) {
    const a = (k * Math.PI) / 2,
      x = Math.cos(a),
      y = Math.sin(a);
    function corner(sign, high) {
      const r = high ? 0.2 : 0.34,
        span = sign * 0.35;
      return [x * r - y * span, y * r + x * span, high ? 0.25 : 0];
    }
    strip(
      [corner(-1, false), corner(1, false), corner(1, true), corner(-1, true)],
      16,
      k,
    );
  }
  const geo = new T.BufferGeometry();
  geo.setAttribute("position", new T.Float32BufferAttribute(points, 3));
  geo.setAttribute("uv", new T.Float32BufferAttribute(coords, 2));
  geo.setAttribute("edgeId", new T.Float32BufferAttribute(sides, 1));
  const material = new T.ShaderMaterial({
    uniforms,
    transparent: true,
    depthWrite: false,
    side: T.DoubleSide,
    vertexShader: `attribute float edgeId;
      varying vec2 coords; varying vec3 pigment;
      void main(){
        coords=uv;
        pigment=instanceColor;
        pigment.y=fract(pigment.y+edgeId*.231);
        gl_Position=projectionMatrix*modelViewMatrix*instanceMatrix*vec4(position,1.);
      }`,
    fragmentShader: `uniform float clock; varying vec2 coords; varying vec3 pigment;
      ${shader}
      void main(){
        gl_FragColor=shade(coords,clock,pigment,1.);
        #include <colorspace_fragment>
      }`,
  });
  const batch = new T.InstancedMesh(geo, material, 40 * 30);
  batch.frustumCulled = false;
  batch.count = 0;
  batch.visible = false;
  scene.add(batch);
  const matrix = new T.Matrix4(),
    tint = new T.Color();
  return (time, tiles) => {
    batch.count = 0;
    for (let i = 0; i < tiles.length; i++) {
      const { position, userData } = tiles[i];
      if (!(userData.ignition <= time)) continue;
      batch.setMatrixAt(
        batch.count,
        matrix.makeTranslation(position.x, position.y, 0.07),
      );
      batch.setColorAt(
        batch.count++,
        tint.setRGB(
          ((i * 73) % 256) / 255,
          ((i * 31) % 256) / 255,
          uniforms.theme.value === 0 ? 1 : 0,
        ),
      );
    }
    batch.visible = batch.count > 0;
    if (batch.count) {
      batch.instanceMatrix.needsUpdate = true;
      batch.instanceColor.needsUpdate = true;
    }
  };
}
