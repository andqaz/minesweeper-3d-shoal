/**
 * Воздушные эффекты фермы, зимы и пустыни для фонового холста.
 * Траектории зависят от времени и глубины, а не от частоты кадров.
 */
const { random, sin, cos, PI } = Math;
const tau = 2 * PI;
function snow(ctx, t, w, h, flakes) {
  ctx.fillStyle = "#f5fdff";
  for (const { x, y, z, a } of flakes) {
    const px =
      ((x * w + t * z * 19 + sin(a + t * 1.3) * z * 19 + w) % (w + 32)) - 16;
    const py = ((y * h + t * (26 + z * 68)) % (h + 30)) - 15;
    const r = 0.7 + z * z * 2.7;
    ctx.globalAlpha = 0.42 + 0.4 * z + 0.12 * sin(t * 2 + a);
    ctx.beginPath();
    ctx.arc(px, py, r, 0, tau);
    ctx.fill();
    if (z > 0.87) {
      ctx.globalAlpha = 0.15;
      ctx.beginPath();
      ctx.arc(px, py, r * 1.9, 0, tau);
      ctx.fill();
    }
  }
}
const palette = ["#e7bd44", "#8eb431", "#bbd34d", "#de7925", "#81b74e"];
function leaves(ctx, t, w, h, particles) {
  for (const { x, y, z, a } of particles) {
    const turn = t * (1.1 + z) + a;
    const px =
      ((x * w + t * (48 + z * 83) + sin(turn) * 18 + w) % (w + 90)) - 45;
    const py =
      ((y * h + t * (25 + 36 * z) + sin(turn * 0.85) * 34 + h) % (h + 110)) -
      55;
    ctx.save();
    ctx.translate(px, py);
    ctx.rotate(turn * 0.88 + sin(turn) * 0.78);
    const size = 0.55 + z * 0.92;
    ctx.scale(size, size * cos(turn * 1.3));
    ctx.globalAlpha = 0.65 + z * 0.33;
    ctx.fillStyle = palette[Math.floor(x * palette.length)];
    ctx.beginPath();
    ctx.moveTo(-10, 0);
    ctx.bezierCurveTo(-6, -7, 5, -7, 12, 0);
    ctx.bezierCurveTo(5, 1, -1, 10, -10, 0);
    ctx.fill();
    ctx.strokeStyle = "#ffe59c";
    ctx.lineWidth = 0.9;
    ctx.beginPath();
    ctx.moveTo(-13, 0);
    ctx.quadraticCurveTo(1, -1, 10, 0);
    ctx.stroke();
    ctx.restore();
  }
}
function sand(ctx, t, w, h, particles) {
  // Пыль в полупрозрачных порывах и более быстрые отдельные песчинки.
  for (let i = 0; i < 7; i++) {
    const x = ((i * 0.63 * w + t * (92 + i * 12)) % (w + 760)) - 380;
    const y = h * (0.12 + ((i * 0.37) % 0.78)) + sin(t * 1.4 + i) * 31;
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(-0.13 + 0.07 * cos(t + i));
    ctx.scale(1, 0.09 + 0.045 * sin(i + t));
    const plume = ctx.createRadialGradient(0, 0, 0, 0, 0, 380);
    plume.addColorStop(0, "#ffda8d50");
    plume.addColorStop(1, "#ffc66a00");
    ctx.fillStyle = plume;
    ctx.fillRect(-380, -380, 760, 760);
    ctx.restore();
  }
  ctx.strokeStyle = "#ffe398";
  for (const { x, y, z, a } of particles) {
    const px =
      ((x * w + t * (130 + 225 * z) + 35 * sin(t * 2 + a)) % (w + 60)) - 30;
    const py =
      y * h + sin(px * 0.009 - t * 2 + y * 9) * 17 + (w * 0.5 - px) * 0.09;
    ctx.globalAlpha = (0.26 + 0.62 * z) * (0.62 + 0.38 * cos(t * 2 + a));
    ctx.lineWidth = 0.6 + z;
    ctx.beginPath();
    ctx.moveTo(px, py);
    ctx.lineTo(px + 1 + z ** 7 * 20, py - z ** 5 * 2);
    ctx.stroke();
  }
}

/** Создаёт частицы один раз при выборе мира или изменении размеров фона. */
export function weather(world, w, h) {
  const [draw, area, min] = {
    farm: [leaves, 36500, 12],
    winter: [snow, 3000, 96],
    egypt: [sand, 1750, 165],
  }[world];
  const count = Math.max(min, Math.min(1300, Math.round((w * h) / area)));
  const particles = Array.from({ length: count }, () => ({
    x: random(),
    y: random(),
    z: random(),
    a: random() * tau,
  }));
  return (ctx, t) => draw(ctx, t, w, h, particles);
}
