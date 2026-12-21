/**
 * Управляет холстом атмосферы в hero.js. Согласует появление эффекта
 * с переходом между мирами и останавливает отрисовку вне экрана.
 */
import { landscape } from "./landscape.js";
import { weather } from "./weather.js";

const worlds = ["bay", "farm", "winter", "egypt", "steppe"];
const frameInterval = 1000 / 30;

/** Возвращает обработчики смены снимка и видимости. Без Canvas остаётся обычный фон. */
export function atmosphere(canvas) {
  const ctx = canvas.getContext("2d");
  const reduced = window.matchMedia("(prefers-reduced-motion: reduce)");
  let image,
    world,
    draw,
    frame,
    visible = false,
    last = 0,
    elapsed = 0,
    swap;
  function resize() {
    draw = null;
  }
  function prepare() {
    const w = canvas.clientWidth,
      h = canvas.clientHeight;
    if (!w || !h) return;
    // Не выделяем полноэкранный буфер с тройной плотностью на телефонах.
    const ratio = Math.min(
      window.devicePixelRatio,
      1.5,
      Math.sqrt(2100000 / (w * h)),
    );
    canvas.width = Math.round(w * ratio);
    canvas.height = Math.round(h * ratio);
    ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
    draw =
      world === "bay" || world === "steppe"
        ? landscape(image, world === "bay", w, h)
        : weather(world, w, h);
  }
  function paint(now) {
    frame = window.requestAnimationFrame(paint);
    if (now - last < frameInterval - 1) return;
    if (!draw) prepare();
    if (!draw) return;
    elapsed += Math.min(0.08, (now - last) / 1000);
    last = now;
    ctx.save();
    ctx.resetTransform();
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.restore();
    ctx.save();
    draw(ctx, elapsed);
    ctx.restore();
  }
  function schedule() {
    window.cancelAnimationFrame(frame);
    if (!ctx || !image || !visible || document.hidden || reduced.matches)
      return;
    last = window.performance.now() - frameInterval;
    frame = window.requestAnimationFrame(paint);
  }
  function select(index, source) {
    clearTimeout(swap);
    canvas.classList.remove("lit");
    swap = setTimeout(
      () => {
        image = source;
        world = worlds[index];
        canvas.dataset.effect = world;
        draw = null;
        canvas.classList.add("lit");
        schedule();
      },
      image && !reduced.matches ? 420 : 0,
    );
  }
  new ResizeObserver(resize).observe(canvas);
  document.addEventListener("visibilitychange", schedule);
  reduced.addEventListener("change", schedule);
  return {
    select,
    setVisible(value) {
      visible = value;
      schedule();
    },
  };
}
