// Управляет учебными карточками и подсветкой поверх 3D-поля.
// Тексты, проверку ходов и расположение соседей получает из общей модели WASM.
import { t } from "./language.js";
import { sound } from "./audio.js";

/** Связывает тренировочный экземпляр модели с полем и кнопками урока. */
export function createLesson(board, view, finish) {
  const panel = document.querySelector("#lesson");
  const overlay = document.querySelector("#guide");
  const flag = document.querySelector("#flag");
  const status = document.querySelector("#resetView");
  const again = document.querySelector("#again");
  const message = panel.querySelector("small");
  const total = board.lessonMoves();
  const diagram = panel.querySelector("#neighbors");
  let hint = false;
  const wide = window.matchMedia(
    "(min-aspect-ratio: 7/5) and (min-width: 600px)",
  );
  let clue, frame, since;
  function neighbors() {
    diagram.replaceChildren();
    const cells = Array.from({ length: 25 }, (_, i) => i);
    clue = cells.find((i) => board.lessonRole(step, i, 0) === 2);
    diagram.hidden = clue === undefined;
    if (diagram.hidden) return;
    const flags = cells.filter(
      (i) => board.lessonRole(step, i, 0) === 1 && board.cell(i) === -2,
    ).length;
    const total = board.cell(clue);
    [total, flags, total - flags].forEach((value, i) => {
      const item = document.createElement("span");
      item.dataset.icon = i === 1 ? "flag" : "mine";
      item.textContent = value;
      if (i) diagram.append(i === 1 ? "−" : "=");
      diagram.append(item);
    });
  }
  function track() {
    draw();
    if (previous && performance.now() - since < 1000)
      frame = window.requestAnimationFrame(track);
  }
  const decoder = new TextDecoder();
  let step = 0,
    timer,
    previous;
  function text(line, index = -1, mark = false) {
    const address = board.lessonText(step, line, index, Number(mark));
    const memory = new Uint8Array(board.memory.buffer);
    return t(
      decoder.decode(memory.subarray(address, memory.indexOf(0, address))),
    );
  }
  function draw() {
    if (!previous) return;
    // При изменении размера обновляем координаты цели, не заменяя её между касаниями.
    const key = step + "-" + hint;
    if (overlay.dataset.step !== key) {
      overlay.replaceChildren();
      overlay.dataset.step = key;
    }
    const anchor = view.outline(clue ?? 12, 0);
    const rect = overlay.getBoundingClientRect();
    const side = clue % 5 > 2 ? 1 : -1;
    panel.dataset.side = side > 0 ? "right" : "left";
    if (wide.matches) {
      const width = panel.offsetWidth,
        height = panel.offsetHeight;
      const gap = view.outline(clue ?? 12, 0.5).width * 1.7;
      const left = anchor.x + side * (gap + width / 2) - width / 2;
      const top =
        anchor.y +
        (Math.floor((clue ?? 12) / 5) - 2) * rect.height * 0.1 -
        height / 2;
      panel.style.left =
        Math.max(8, Math.min(left, rect.width - width - 8)) + "px";
      panel.style.top =
        rect.top + Math.max(0, Math.min(top, rect.height - height)) + "px";
    } else {
      panel.style.removeProperty("left");
      // На телефоне опускаем реплику к верхней границе подсвеченной области.
      const radius = clue === undefined ? 2.55 : 1.6;
      const edge = view.outline(clue ?? 12, radius).y;
      panel.style.top = Math.max(0, edge) + "px";
      panel.style.setProperty(
        "--pointer",
        rect.left + anchor.x - panel.getBoundingClientRect().left + "px",
      );
    }
    for (let i = 0; i < 25; i++) {
      const role = board.lessonRole(step, i, Number(hint));
      if (!role) continue;
      let ring = overlay.querySelector('[data-cell="' + i + '"]');
      if (!ring) {
        ring = document.createElementNS("http://www.w3.org/2000/svg", "image");
        ring.setAttribute("href", role === 3 ? "focus.png" : "neighbor.png");
        ring.setAttribute("preserveAspectRatio", "none");
        ring.dataset.role = role;
        ring.dataset.cell = i;
        if (role === 1) {
          const angle = Math.atan2(
            (i % 5) - (clue % 5),
            Math.floor(clue / 5) - Math.floor(i / 5),
          );
          ring.style.animationDelay =
            460 + ((angle / (2 * Math.PI) + 1) % 1) * 540 + "ms";
          ring.style.opacity = board.cell(i) < 0 ? ".75" : ".25";
        }
        if (role === 3) overlay.append(ring);
        else overlay.prepend(ring);
      }
      const bounds = view.outline(i, role === 3 ? 0.55 : 0.574);
      for (const [key, value] of Object.entries(bounds))
        ring.setAttribute(key, String(value));
    }
  }
  new ResizeObserver(draw).observe(overlay);
  function show() {
    clearTimeout(timer);
    flag.classList.remove("active");
    flag.hidden = step === total;
    status.hidden = step !== total;
    hint = false;
    neighbors();
    panel.querySelector("b").textContent =
      step === total
        ? t("Готово")
        : t("Шаг") + " " + (step + 1) + " / " + total;
    panel.querySelector("strong").textContent = text(0);
    panel.querySelector("p").textContent = text(1);
    message.classList.remove("mistake");
    message.textContent = text(2);
    panel.querySelector("progress").value = step / total;
    status.textContent = t("В меню");
    document.querySelector("#mineCount").textContent =
      t("Мин") + " " + board.left();
    view.controls.guide(clue, wide);
    since = performance.now();
    window.cancelAnimationFrame(frame);
    if (!window.matchMedia("(prefers-reduced-motion: reduce)").matches)
      panel.animate(
        [
          { opacity: 0, transform: "scale(.78)" },
          { opacity: 1, transform: "scale(1)" },
        ],
        { duration: 350, delay: 320, fill: "backwards", easing: "ease-out" },
      );
    track();
  }
  function start(theme) {
    if (!previous) {
      previous = {
        theme,
        flag: flag.classList.contains("active"),
        status: status.textContent,
        restore: view.suspend(),
      };
    }
    step = 0;
    document.body.classList.add("training");
    panel.hidden = false;
    again.textContent = t("Сначала");
    board.lessonBegin(0);
    view.setup(5, 5, previous.theme, board);
    show();
  }
  function leave() {
    clearTimeout(timer);
    document.body.classList.remove("training");
    window.cancelAnimationFrame(frame);
    panel.hidden = true;
    overlay.replaceChildren();
    flag.hidden = false;
    status.hidden = false;
    flag.classList.toggle("active", previous.flag);
    status.textContent = previous.status;
    again.textContent = t("Заново");
    previous.restore();
    previous = undefined;
    finish();
  }
  function act(index, mark) {
    if (step === total || performance.now() - since < 580) return;
    const error = text(3, index, mark);
    if (error) {
      clearTimeout(timer);
      hint = true;
      draw();
      message.textContent = error;
      message.classList.add("mistake");
      timer = setTimeout(showMessage, 2300);
      return;
    }

    if (!board.play(index, Number(mark))) return;
    view.impact(index, false, mark);
    sound(false, mark, board.cell(index) === -2);
    step++;
    if (board.lessonBegin(step)) {
      view.setup(5, 5, previous.theme, board);
    }
    show();
  }
  function showMessage() {
    message.classList.remove("mistake");
    message.textContent = text(2);
  }
  return {
    start,
    leave,
    act,
    get active() {
      return Boolean(previous);
    },
    get done() {
      return step === total;
    },
  };
}
