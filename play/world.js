// Загрузка общей геометрии диорам и анимация локальных систем координат Three.js.
import * as T from "./three.module.min.js";
import { attachLanterns } from "./lanterns.js";
import { pier } from "./pier.js";
import { miniatures } from "./miniatures.js";
import { steppeMotion } from "./steppe-motion.js";
const names = ["Bay", "Farm", "Noel", "Dunes", "Steppe"];
function decode(data) {
  const stream = new DataView(data);
  let offset = 0;
  function uint() {
    const v = stream.getUint32(offset, true);
    offset += 4;
    return v;
  }
  function real() {
    const v = stream.getFloat32(offset, true);
    offset += 4;
    return v;
  }
  const items = [];
  while (offset < data.byteLength) {
    const count = uint(),
      motion = uint(),
      x = real(),
      y = real(),
      z = real(),
      yaw = real();
    if (count > 100000 || offset + 40 * count > data.byteLength)
      throw new Error("Повреждённая модель окружения");
    const metal = motion >= 10 && motion <= 13;
    const glass = [];
    const points = [],
      colors = [];
    for (let i = 0; i < count; i++) {
      for (let j = 0; j < 9; j++) points.push(real());
      const color = uint();
      if (color === 0xefff9d2d) glass.push(...points.slice(-9));
      const rgb = new T.Color(color & 0xffffff);
      if (color >>> 24) rgb.multiplyScalar(2.2);
      else if (metal) rgb.multiplyScalar(0.9 + 0.17 * Math.sin(i * 91.27));
      for (let j = 0; j < 3; j++) colors.push(rgb.r, rgb.g, rgb.b);
    }
    const geometry = new T.BufferGeometry();
    geometry.setAttribute("position", new T.Float32BufferAttribute(points, 3));
    geometry.setAttribute("color", new T.Float32BufferAttribute(colors, 3));
    geometry.computeVertexNormals();
    const mesh = new T.Mesh(
      geometry,
      new T.MeshStandardMaterial({
        vertexColors: true,
        side: T.DoubleSide,
        roughness: metal ? 0.32 : 0.81,
        metalness: metal ? 0.28 : 0,
      }),
    );
    attachLanterns(mesh, glass);
    mesh.castShadow = motion !== 5;
    mesh.receiveShadow = true;
    items.push({ mesh, motion, x, y, z, yaw });
  }
  return items;
}
/** Устанавливает фон сцены, загружает нужный биом и возвращает обработчики партии и кадра. */
export function world(scene) {
  let items = [],
    unit = 1,
    w,
    h,
    active = -1;
  const cache = new Map();
  const animateSteppe = steppeMotion();
  const mines = miniatures(scene),
    cargo = pier(scene);
  let capacity = 0;
  const lamps = Array.from(
    { length: 4 },
    () => new T.PointLight(0xff9838, 3, 2.2),
  );
  scene.add(...lamps);
  function setup(width, height, theme, bombs) {
    if (active === theme && capacity === bombs && w === width && h === height)
      return;
    w = width;
    h = height;
    unit = Math.max(w, h) / 9;
    cargo.clear();
    capacity = bombs;
    mines.clear();

    active = theme;
    lamps.forEach((lamp, i) => {
      lamp.visible = active === 2;
      lamp.position.set(
        anchor(i < 2 ? -5.95 : 5.95, w),
        anchor(i % 2 ? 3.1 : -2.55, h),
        unit * 0.94,
      );
      lamp.distance = 2.2 * unit;
    });
    for (const { mesh } of items) scene.remove(mesh);
    items = [];
    if (!cache.has(theme))
      cache.set(
        theme,
        fetch(names[theme] + ".bin")
          .then((r) => r.arrayBuffer())
          .then(decode),
      );
    cache
      .get(theme)
      .then((models) => {
        if (theme !== active) return;
        items = models.filter((item) => item.motion < 10 || item.motion >= 14);
        const template = models.find(
          (item) => item.motion === (capacity > 105 ? 11 : 10),
        );
        const shell = models.find((item) => item.motion === 11);
        if (template)
          mines.attach(template.mesh, capacity, shell?.mesh ?? template.mesh);
        const keg = models.find(
          (item) => item.motion === (w * h > 300 ? 13 : 12),
        );
        if (keg) cargo.attach(keg.mesh, w, h);
        for (const { mesh, motion, x, y, z, yaw } of items) {
          if (motion === 0 && theme !== 4) {
            mesh.position.set(anchor(x, w), anchor(y, h), unit * (z - 0.29));
            mesh.scale.setScalar(unit);
            mesh.rotation.set(0, 0, yaw, "ZYX");
            mesh.updateMatrix();
            mesh.matrixAutoUpdate = false;
          }
          scene.add(mesh);
        }
      })
      .catch(console.error);
  }
  function anchor(x, size) {
    return Math.abs(x) < 4.5
      ? (x * size) / 9
      : Math.sign(x) * (size * 0.5 + (Math.abs(x) - 4.5) * unit);
  }
  function update(t, tiles) {
    mines.update(t, tiles, active);
    cargo.update(t, tiles);
    if (active === 2)
      lamps.forEach((lamp, i) => {
        lamp.intensity = unit * unit * (3 + 0.2 * Math.sin(t * 3 + i));
      });
    items.forEach((item, i) => {
      const { mesh, motion, x, y, z, yaw } = item;
      // Сохраняем исходный индекс для фазы движения соседних объектов.
      if (motion === 0 && active !== 4) return;
      const phase = t + i * 2.188;
      mesh.position.set(anchor(x, w), anchor(y, h), unit * (z - 0.29));
      mesh.scale.setScalar(unit);
      mesh.rotation.set(0, 0, yaw, "ZYX");
      if (active === 4) return animateSteppe(item, t, unit, phase);
      switch (motion) {
        case 1:
          mesh.position.z += unit * 0.067 * Math.sin(phase * 1.6);
          mesh.position.x += unit * 0.21 * Math.cos(phase * 0.43);
          mesh.rotation.x = 0.08 * Math.sin(phase * 1.4);
          mesh.rotation.y = 0.055 * Math.cos(phase * 1.12);
          mesh.rotation.z += 0.07 * Math.sin(phase * 0.45);
          break;
        case 2:
          mesh.rotation.y = t * 0.82;
          break;
        case 3:
          mesh.material.color.setScalar(1.4 + 0.8 * Math.sin(phase * 3.4));
          break;
        case 4: {
          const r = (t * 0.42 + i * 0.25) % 1;
          mesh.position.x += unit * 0.51 * r * r;
          mesh.position.z += unit * 1.54 * r;
          break;
        }
        case 5:
          mesh.position.z = unit * (4 - ((phase * 0.68) % 4));
          mesh.position.x = 0.3 * unit * Math.sin(phase);
          break;
        case 8:
          mesh.position.y += unit * 0.21 * Math.sin(t * 0.72);
          mesh.position.z += unit * 0.018 * Math.sin(phase * 3.8);
          mesh.rotation.z += 0.044 * Math.sin(phase * 1.2);
          break;
        case 9:
          mesh.position.x += unit * (((phase * 1.12) % 4) - 2);
          mesh.position.z += unit * (0.29 + 0.21 * Math.sin(phase * 1.5));
          break;
        case 7:
          mesh.position.y += unit * 0.16 * Math.sin(0.85 * phase);
          mesh.rotation.z += 0.36 * Math.sin(phase);
          break;
        case 6:
          mesh.position.set(
            unit * 7.6 * Math.cos(0.29 * t + i * 0.16),
            unit * 6.1 * Math.sin(0.29 * t + i * 0.16),
            unit * (2.25 + 0.21 * Math.cos(phase * 2)),
          );
          mesh.rotation.z = t * 0.29 + i * 0.16;
          mesh.rotation.y = 0.36 * Math.sin(phase * 6);
          break;
      }
    });
  }
  return { setup, update };
}
