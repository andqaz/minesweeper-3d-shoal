// Салют и искры за окном итогов. Времена залпов совпадают с Tools/finale_audio.py.
// Рисование прекращается после затухания следов или закрытия карточки.
import { finaleSound } from "./audio.js";
const salvo = [
  [0.46, 0.17, 0.31, "#ffae26"],
  [0.89, 0.83, 0.27, "#3bfafa"],
  [1.42, 0.24, 0.58, "#ff407f"],
  [1.92, 0.77, 0.53, "#bc8aff"],
  [2.46, 0.13, 0.23, "#49ffba"],
  [2.72, 0.87, 0.41, "#ff6b2e"],
  [3.02, 0.5, 0.08, "#ffdf45"],
];

/** Запускает единственный финал партии и возвращает управление отменой изображения и звука. */
export function startFinale(won, best) {
  const controller = new window.AbortController();
  finaleSound(won, best, controller.signal);
  if (window.matchMedia("(prefers-reduced-motion: reduce)").matches)
    return controller;
  const layer = document.createElement("canvas");
  layer.id = "finale";
  layer.setAttribute("aria-hidden", "true");
  document.body.append(layer);
  const ctx = layer.getContext("2d");
  const start = performance.now();
  let job;
  const cleanup = () => {
    window.cancelAnimationFrame(job);
    layer.remove();
  };
  controller.signal.addEventListener("abort", cleanup, { once: true });
  function frame(now) {
    const t = (now - start) / 1000;
    if (t > (won ? 4.9 : 3.1)) return cleanup();
    const w = window.innerWidth,
      h = window.innerHeight,
      s = Math.min(w / 600, h / 620);
    if (layer.width !== w || layer.height !== h) {
      layer.width = w;
      layer.height = h;
    }
    ctx.globalCompositeOperation = "source-over";
    ctx.globalAlpha = 1;
    ctx.clearRect(0, 0, w, h);
    ctx.fillStyle = "#010b198c";
    ctx.fillRect(0, 0, w, h);
    ctx.globalCompositeOperation = "lighter";
    ctx.lineCap = "round";
    function spark(x, y, px, py, tint, alpha, size) {
      ctx.strokeStyle = tint;
      ctx.beginPath();
      ctx.moveTo(px, py);
      ctx.lineTo(x, y);
      ctx.globalAlpha = alpha * 0.25;
      ctx.lineWidth = s * size * 3.2;
      ctx.stroke();
      ctx.globalAlpha = alpha;
      ctx.lineWidth = Math.max(1.1, s * size);
      ctx.stroke();
      ctx.fillStyle = "#fff4bd";
      ctx.fillRect(x - s, y - s, 2 * s, 2 * s);
    }
    if (won) {
      for (const [at, x, y, tint] of salvo) {
        const a = t - at;
        if (a < -0.44 || a > 1.8) continue;
        const compact = w < 560;
        const cx = w * (compact ? (x < 0.5 ? 0.19 : 0.81) : x);
        const cy = h * (compact ? (y > 0.45 ? 0.94 : 0.06) : y);
        if (a < 0) {
          const u = -a / 0.44;
          const px = cx + 24 * s * u * (x - 0.5),
            py = cy + (h - cy) * (0.55 * u + 0.45 * u * u);
          spark(px, py, px, py + 34 * s, tint, 1, 3);
          continue;
        }
        const radius = s * (20 + 65 * a);
        const glow = ctx.createRadialGradient(cx, cy, 0, cx, cy, radius);
        glow.addColorStop(0, "#fff9d5");
        glow.addColorStop(0.4, tint);
        glow.addColorStop(1, tint + "00");
        ctx.globalAlpha = Math.exp(-6 * a);
        ctx.fillStyle = glow;
        ctx.fillRect(cx - radius, cy - radius, radius * 2, radius * 2);
        const b = Math.max(0, a - 0.115);
        for (let i = 0; i < 88; i++) {
          const life = 1.05 + 0.74 * Math.abs(Math.sin(i * 71.3));
          if (a >= life) continue;
          const angle = i * 2.399963 + at;
          const speed = (i % 4 ? 147 : 84) * (1 + 0.18 * Math.sin(i * 15)) * s;
          const vx = Math.cos(angle) * speed,
            vy = Math.sin(angle) * speed;
          const r = 1 - Math.exp(-2.3 * a),
            tail = 1 - Math.exp(-2.3 * b);
          const alpha =
            Math.min(1, (life - a) * 2.1) *
            (0.79 + 0.21 * Math.sin(i + 28 * a));
          spark(
            cx + vx * r,
            cy + vy * r + 49 * s * a * a,
            cx + vx * tail,
            cy + vy * tail + 49 * s * b * b,
            i % 5 ? tint : "#ffe383",
            alpha,
            1.9,
          );
        }
      }
    } else {
      ctx.globalAlpha = 0.32 * Math.exp(-5 * t);
      ctx.fillStyle = "#ff3808";
      ctx.fillRect(0, 0, w, h);
      for (let i = 0; i < 82; i++) {
        const a = t - (i % 19) * 0.052;
        if (a < 0 || a > 2.1) continue;
        const x =
          w * (i % 2 ? 0.88 : 0.12) +
          s * (104 * Math.sin(i * 38) + 24 * Math.sin(i + 3 * a));
        const y = h * (1.04 - a * (0.29 + 0.21 * Math.abs(Math.cos(i * 41))));
        spark(
          x,
          y,
          x + 3 * s * Math.sin(i + a),
          y + 8 * s,
          "#ff651b",
          1 - a / 2.1,
          1.9,
        );
      }
    }
    job = window.requestAnimationFrame(frame);
  }
  job = window.requestAnimationFrame(frame);
  return controller;
}
