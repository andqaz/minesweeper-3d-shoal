/**
 * Фоновая галерея главного экрана SHOAL. Разделяет движение слоёв и переход
 * между снимками. Выбор мира передаёт в coast.js для обновления ссылок.
 */
import { atmosphere } from "./atmosphere.js";
const period = 7000;
const motion = window.matchMedia("(prefers-reduced-motion: reduce)");

function followPointer(hero, scene) {
  let frame;
  function center() {
    window.cancelAnimationFrame(frame);
    scene.style.removeProperty("--pan-x");
    scene.style.removeProperty("--pan-y");
  }
  hero.addEventListener("pointermove", (event) => {
    if (event.pointerType !== "mouse" || motion.matches) return;
    window.cancelAnimationFrame(frame);
    frame = window.requestAnimationFrame(() => {
      const area = hero.getBoundingClientRect();
      scene.style.setProperty(
        "--pan-x",
        (2 * (event.clientX - area.left)) / area.width - 1,
      );
      scene.style.setProperty(
        "--pan-y",
        (2 * (event.clientY - area.top)) / area.height - 1,
      );
    });
  });
  hero.addEventListener("pointerleave", center);
  hero.addEventListener("pointercancel", center);
  window.addEventListener("blur", center);
  motion.addEventListener("change", center);
}

/** Запускает показ с initial. Метод choose принимает индекс миниатюры, translate обновляет подпись паузы. */
export function heroShow(choices, initial, onChange) {
  const hero = document.querySelector(".hero");
  const scene = hero.querySelector(".scene");
  const vista = scene.querySelector(".vista");
  const air = atmosphere(scene.querySelector(".atmosphere"));
  const toggle = hero.querySelector(".heroToggle");
  const controls = hero.querySelectorAll(".gallery,#start");
  let active = initial,
    visible = false,
    paused = motion.matches,
    language,
    request = 0;
  followPointer(hero, scene);

  // Индикатор и смена кадра используют одни часы, поэтому пауза сохраняет остаток времени.
  const clock = toggle
    .querySelector("circle")
    .animate([{ strokeDashoffset: 100 }, { strokeDashoffset: 0 }], {
      duration: period,
      fill: "both",
    });
  clock.pause();
  let hovering = false;
  function schedule() {
    const busy = [...controls].some(
      (el) =>
        el.matches(":focus-visible") || el.querySelector(":focus-visible"),
    );
    if (!visible || document.hidden || paused || hovering || busy)
      clock.pause();
    else clock.play();
  }

  async function display(index) {
    const token = ++request;
    const image = choices[index].querySelector("img").cloneNode();
    image.fetchPriority = "high";
    image.loading = "eager";
    try {
      await image.decode();
    } catch (error) {
      if (token === request) console.warn("Не удалось загрузить фон", error);
      return;
    }
    if (token !== request) return;
    if (image.src === vista.lastElementChild.src) {
      air.select(index, vista.lastElementChild);
      return;
    }
    air.select(index, image);
    if (motion.matches) {
      vista.replaceChildren(image);
      return;
    }
    // Старый кадр остаётся непрозрачным до конца наплыва. При быстрых
    // переключениях сохраняем максимум два слоя полноразмерной графики.
    const old = vista.lastElementChild;
    if (old.previousElementSibling) old.previousElementSibling.remove();
    old.getAnimations().forEach((animation) => animation.cancel());
    vista.append(image);
    const fade = image.animate(
      [
        { opacity: 0, transform: "scale(1.10) translateX(2%)" },
        { opacity: 1, offset: 0.76 },
        { opacity: 1, transform: "scale(1) translateX(0)" },
      ],
      { duration: 1450, easing: "cubic-bezier(.22,.6,.27,1)" },
    );
    fade.onfinish = () => old.remove();
  }
  /** Перезапускает отсчёт и передаёт выбранный индекс ссылкам запуска игры. */
  function choose(index) {
    active = index;
    hero.dataset.world = String(index);
    onChange(index);
    clock.currentTime = 0;
    schedule();
    display(index);
  }
  /** Применяет к кнопке показа подпись из текущего словаря сайта. */
  function translate(text) {
    language = text;
    const label = paused ? text.resumeRotation : text.pauseRotation;
    toggle.title = label;
    toggle.setAttribute("aria-label", label);
    toggle.dataset.paused = String(paused);
    toggle.hidden = false;
  }
  clock.onfinish = () => choose((active + 1) % choices.length);
  toggle.onclick = () => {
    paused = !paused;
    translate(language);
    schedule();
  };
  motion.addEventListener("change", () => {
    paused = motion.matches;
    translate(language);
    schedule();
  });
  controls.forEach((el) => {
    // На сенсорном экране :hover сохраняется после касания до следующего нажатия.
    el.addEventListener("pointerenter", (event) => {
      hovering = event.pointerType !== "touch";
      schedule();
    });
    el.addEventListener("pointerleave", () => {
      hovering = false;
      schedule();
    });
    el.addEventListener("focusin", schedule);
    el.addEventListener("focusout", () => window.queueMicrotask(schedule));
  });
  document.addEventListener("visibilitychange", schedule);
  new window.IntersectionObserver(
    ([entry]) => {
      visible = entry.isIntersecting;
      air.setVisible(visible);
      schedule();
    },
    { rootMargin: "-15% 0px 0px" },
  ).observe(scene);
  hero.dataset.world = String(initial);
  display(initial);
  return { choose, translate };
}
