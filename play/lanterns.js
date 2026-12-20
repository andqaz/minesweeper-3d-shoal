// Создаёт мягкий ореол у стёкол фонарей Tools/worlds/ornaments.py.
// Общая текстура и материал используются во всех диорамах. Глубина скрывает огни за стенами.
import * as T from "./three.module.min.js";

let glow;

/** Помещает свет в центр каждого отдельного шестигранного плафона модели. */
export function attachLanterns(mesh, glass) {
  if (!glass.length) return;
  if (!glow) {
    const canvas = document.createElement("canvas");
    canvas.width = canvas.height = 96;
    const ctx = canvas.getContext("2d");
    const falloff = ctx.createRadialGradient(48, 48, 0, 48, 48, 48);
    falloff.addColorStop(0, "#fff3bb");
    falloff.addColorStop(0.18, "#ffaf48aa");
    falloff.addColorStop(0.48, "#ff741837");
    falloff.addColorStop(1, "#ff6b0000");
    ctx.fillStyle = falloff;
    ctx.fillRect(0, 0, 96, 96);
    glow = new T.SpriteMaterial({
      map: new T.CanvasTexture(canvas),
      depthWrite: false,
      blending: T.AdditiveBlending,
      opacity: 0.74,
    });
  }
  // У конуса с крышкой три треугольника на сектор. Берём границы вместо центра масс.
  const vertices = 6 * 3 * 3;
  for (let i = 0; i < glass.length; i += vertices * 3) {
    const halo = new T.Sprite(glow);
    const bounds = new T.Box3().setFromArray(glass.slice(i, i + vertices * 3));
    bounds.getCenter(halo.position);
    halo.scale.setScalar(0.79);
    mesh.add(halo);
  }
}
