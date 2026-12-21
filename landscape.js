/**
 * Анимация поверхности бухты и степи на главном экране.
 * Выбирает точки на декорациях по цвету и координатам исходного кадра.
 * Масштаб повторяет object-fit: cover и положение снимка в hero.css.
 */
const { sin, cos, random, PI } = Math;
const width = 640,
  height = 360;
const masks = new WeakMap();

function pixels(image) {
  if (!masks.has(image)) {
    const sample = document.createElement("canvas");
    sample.width = width;
    sample.height = height;
    const ctx = sample.getContext("2d");
    ctx.drawImage(image, 0, 0, width, height);
    masks.set(image, ctx.getImageData(0, 0, width, height).data);
  }
  return masks.get(image);
}

// Исключаем поле, в том числе закрытые клетки такого же цвета, как трава.
function surfacePoints(image, bay, w, h) {
  const data = pixels(image);
  const scale = Math.max(w / width, (h * 1.3) / height);
  const left =
    ((w - width * scale) *
      parseFloat(window.getComputedStyle(image).objectPosition)) /
    100;
  const top = (h - height * scale) / 2;
  const points = [];
  const samples = Math.floor((w * h) / (bay ? 710 : 145));
  for (let i = 0; i < samples; i++) {
    const x = random() * w,
      y = random() * h;
    const u = Math.floor((x - left) / scale),
      v = Math.floor((y - top) / scale);
    if (v < 35 || v > 324) continue;
    const n = (v * width + u) * 4;
    const r = data[n],
      g = data[n + 1],
      b = data[n + 2];
    if (bay) {
      if (g < 47 || g < r * 1.6 || b < g * 0.85 || b > g * 1.42) continue;
    } else {
      if (u > 202 && u < 438 && v > 85 && v < 284) continue;
      if (
        r < 83 ||
        g < 78 ||
        b > g * 0.93 ||
        g - b < 12 ||
        Math.abs(r - g) > 27 ||
        r > 210
      )
        continue;
    }
    points.push({
      x,
      y,
      phase: random() * PI * 2,
      size: 0.45 + random() * 0.95,
    });
  }
  return points;
}

function glints(ctx, points, t) {
  ctx.lineCap = "round";
  for (const { x, y, phase, size } of points) {
    const wave =
      sin(x * 0.021 + y * 0.043 - t * 1.55) + 0.35 * sin(y * 0.02 + t * 2.1);
    const pulse = Math.max(0, sin(phase + t * 2.7 + wave)) ** 6;
    if (pulse < 0.04) continue;
    const strength = pulse * (0.64 + 0.28 * wave);
    const px = x + 3 * sin(t * 1.4 + phase),
      py = y + wave * 2;
    const length = size * (2 + 6 * strength);
    ctx.globalAlpha = strength * 0.32;
    ctx.strokeStyle = "#54faff";
    ctx.lineWidth = 4 * size;
    ctx.beginPath();
    ctx.moveTo(px - length, py);
    ctx.lineTo(px + length, py - 1);
    ctx.stroke();
    ctx.globalAlpha = strength;
    ctx.strokeStyle = "#efffff";
    ctx.lineWidth = 1.6 * size;
    ctx.beginPath();
    ctx.moveTo(px - length * 0.8, py);
    ctx.lineTo(px + length * 0.8, py - 1);
    if (strength > 0.58 && size > 1.08) {
      ctx.moveTo(px, py - 6 * strength);
      ctx.lineTo(px, py + 5 * strength);
    }
    ctx.stroke();
  }
}

function sway(ctx, points, t) {
  // Один порыв проходит через соседние пучки с небольшой задержкой.
  for (const { x, y, phase, size } of points) {
    const wind =
      0.54 +
      0.36 * sin(x * 0.012 + y * 0.016 - t * 2.1) +
      0.2 * sin(x * 0.031 - t * 3.3 + phase * 0.36);
    const tall = size * (10 + 4 * sin(phase));
    const bend = tall * (wind + 0.16 * sin(t * 4 + phase));
    ctx.globalAlpha = 0.68;
    ctx.strokeStyle = phase < 3 ? "#677046" : "#958855";
    ctx.lineWidth = 1.4 * size;
    ctx.beginPath();
    ctx.moveTo(x - 2, y);
    ctx.quadraticCurveTo(x - 2, y - tall * 0.53, x + bend - 5, y - tall * 0.8);
    ctx.moveTo(x + 1, y);
    ctx.quadraticCurveTo(x + 3, y - tall * 0.35, x + bend + 4, y - tall * 0.6);
    ctx.stroke();
    const tip = y - tall * (1 - 0.31 * wind);
    ctx.strokeStyle = phase < 2 ? "#b9c889" : "#ffe6a1";
    ctx.lineWidth = size;
    ctx.beginPath();
    ctx.moveTo(x, y);
    ctx.quadraticCurveTo(x + 1, y - tall * 0.64, x + bend, tip);
    ctx.stroke();
    if (size > 1.13) {
      ctx.lineWidth = 1.9;
      ctx.beginPath();
      ctx.moveTo(x + bend, tip);
      ctx.lineTo(x + bend + wind * 6, tip - 2 + cos(phase));
      ctx.stroke();
    }
  }
}

/** Возвращает функцию отрисовки для конкретного снимка и размера видимой области в CSS-пикселях. */
export function landscape(image, bay, w, h) {
  const points = surfacePoints(image, bay, w, h);
  return (ctx, t) => (bay ? glints(ctx, points, t) : sway(ctx, points, t));
}
