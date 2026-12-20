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
    if (overlay.dataset.step !== String(step)) {
      overlay.replaceChildren();
      overlay.dataset.step = String(step);
    }
    for (let i = 0; i < 25; i++) {
      const role = board.lessonRole(step, i);
      if (!role) continue;
      let ring = overlay.querySelector('[data-cell="' + i + '"]');
      if (!ring) {
        ring = document.createElementNS("http://www.w3.org/2000/svg", "image");
        ring.setAttribute("href", role === 3 ? "focus.png" : "neighbor.png");
        ring.setAttribute("preserveAspectRatio", "none");
        ring.dataset.role = role;
        ring.dataset.cell = i;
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
    draw();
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
    board.reset(5, 5, 3, 8);
    view.setup(5, 5, previous.theme, board);
    show();
  }
  function leave() {
    clearTimeout(timer);
    document.body.classList.remove("training");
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
    if (step === total) return;
    const error = text(3, index, mark);
    if (error) {
      clearTimeout(timer);
      message.textContent = error;
      message.classList.add("mistake");
      timer = setTimeout(showMessage, 2300);
      return;
    }
    if (step !== 1) {
      if (!board.play(index, Number(mark))) return;
      view.impact(index, false, mark);
    }
    sound(false, mark, board.cell(index) === -2);
    step++;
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
