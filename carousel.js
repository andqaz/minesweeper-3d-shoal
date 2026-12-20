/**
 * Карусель пяти игровых миров. Управляет выбором и паузой в разделе worlds,
 * сохраняя ссылки и переводы, которые подготавливает coast.js.
 */
const interval = 5500;

/** Связывает карточки с кнопками, клавиатурой и жестами. Возвращает методы выбора и перевода. */
export function worldCarousel(cards, initial) {
  const root = document.querySelector(".carousel");
  const stack = root.querySelector(".islands");
  const previous = root.querySelector(".previous");
  const next = root.querySelector(".next");
  const toggle = root.querySelector(".rotateWorlds");
  const reduced = window.matchMedia("(prefers-reduced-motion: reduce)");
  const count = cards.length;
  const wrap = (index) => (index + count) % count;
  let active = initial,
    language,
    timer,
    visible = false,
    hovering = false,
    paused = reduced.matches;
  let touch = null,
    swiped = false;
  const steps = cards.map((card, index) => {
    const button = document.createElement("button");
    button.type = "button";
    button.textContent = card.querySelector("b").textContent;
    button.onclick = () => show(index);
    root.querySelector(".worldSteps").append(button);
    card.draggable = false;
    card.querySelector("img").draggable = false;
    card.addEventListener("click", (event) => {
      if (event.detail === 0) swiped = false;
      if (swiped || index !== active) event.preventDefault();
      if (!swiped && index !== active) show(index);
      swiped = false;
    });
    return button;
  });

  function schedule() {
    clearTimeout(timer);
    if (
      !visible ||
      document.hidden ||
      paused ||
      hovering ||
      touch ||
      root.querySelector(":focus-visible")
    )
      return;
    timer = setTimeout(() => show(active + 1), interval);
  }
  function label(button, value) {
    button.title = value;
    button.setAttribute("aria-label", value);
  }
  function updateLabels() {
    label(previous, language.worlds[wrap(active - 1)]);
    label(next, language.worlds[wrap(active + 1)]);
    label(toggle, paused ? language.resumeRotation : language.pauseRotation);
    toggle.dataset.paused = String(paused);
  }
  /** Выводит карточку по индексу вперёд, вычисляя кратчайшее смещение по кругу. */
  function show(index) {
    active = wrap(index);
    const half = Math.floor(count / 2);
    cards.forEach((card, i) => {
      const offset = wrap(i - active + half) - half;
      card.dataset.offset = String(offset);
      card.tabIndex = offset === 0 ? 0 : -1;
      card.setAttribute("aria-hidden", String(offset !== 0));
      steps[i].setAttribute("aria-current", String(i === active));
    });
    updateLabels();
    schedule();
  }
  /** Обновляет доступные названия элементов управления по словарю выбранного языка. */
  function translate(text) {
    language = text;
    steps.forEach((button, i) => label(button, text.worlds[i]));
    show(active);
  }
  previous.onclick = () => show(active - 1);
  next.onclick = () => show(active + 1);
  toggle.onclick = () => {
    paused = !paused;
    updateLabels();
    schedule();
  };
  root.addEventListener("keydown", (event) => {
    if (!["ArrowLeft", "ArrowRight"].includes(event.key)) return;
    event.preventDefault();
    const onCard = stack.contains(document.activeElement);
    show(active + (event.key === "ArrowLeft" ? -1 : 1));
    if (onCard) cards[active].focus({ preventScroll: true });
    else if (steps.includes(document.activeElement))
      steps[active].focus({ preventScroll: true });
  });
  root.addEventListener("pointerenter", (event) => {
    hovering = event.pointerType === "mouse";
    schedule();
  });
  root.addEventListener("pointerleave", () => {
    hovering = false;
    schedule();
  });
  root.addEventListener("focusin", schedule);
  root.addEventListener("focusout", () => window.queueMicrotask(schedule));
  stack.addEventListener("pointerdown", (event) => {
    swiped = false;
    if (!event.isPrimary || event.button !== 0) return;
    touch = { id: event.pointerId, x: event.clientX, y: event.clientY };
    event.target.setPointerCapture(event.pointerId);
    schedule();
  });
  stack.addEventListener("pointerup", (event) => {
    if (touch?.id !== event.pointerId) return;
    const dx = event.clientX - touch.x,
      dy = event.clientY - touch.y;
    touch = null;
    swiped = Math.abs(dx) > 40 && Math.abs(dx) > Math.abs(dy);
    if (swiped) show(active - Math.sign(dx));
    schedule();
  });
  stack.addEventListener("pointercancel", () => {
    touch = null;
    schedule();
  });
  document.addEventListener("visibilitychange", schedule);
  reduced.addEventListener("change", () => {
    paused = reduced.matches;
    updateLabels();
    schedule();
  });
  new window.IntersectionObserver(([entry]) => {
    visible = entry.isIntersecting;
    schedule();
  }).observe(stack);
  return { show, translate };
}
