// Показывает лимит флагов и статистику завершённой партии. Окно не меняет
// музыку и не записывает рекорды повторно при возврате с осмотра поля.
import { startFinale } from "./finale.js";
import { t } from "./language.js";

/** Привязывает элементы итогов к основной модели WASM и командам игры. */
export function createResults(board, retry, menu) {
  const get = (id) => document.getElementById(id);
  const dialog = get("summary"),
    warning = get("flagWarning"),
    counter = get("mineCount"),
    flag = get("flag");
  let pending,
    hide,
    due = 0,
    stats,
    finale;
  dialog.addEventListener("close", () => finale?.abort());
  function clearWarning() {
    clearTimeout(hide);
    warning.hidden = true;
    counter.classList.remove("limit");
  }
  function warn() {
    clearWarning();
    warning.textContent = t("Флаги закончились. Снимите один.");
    warning.hidden = false;
    void counter.offsetWidth;
    counter.classList.add("limit");
    hide = setTimeout(clearWarning, 2200);
  }
  function pause() {
    clearTimeout(pending);
    clearWarning();
  }
  function translate() {
    flag.textContent = t(stats ? "Итоги" : "Флаг");
  }
  function open() {
    if (!stats || dialog.open) return;
    due = 0;
    pause();
    const { won, w, h, n, safe, opened, correct, duration } = stats;
    dialog.classList.toggle("loss", !won);
    dialog.classList.toggle("record", stats.best);
    get("outcome").dataset.record = t("Новый рекорд!");
    get("outcome").textContent = t(won ? "Поздравляем!" : "Подрыв");
    get("boardSize").textContent =
      t(won ? "Поле очищено" : "Итоги") + " · " + w + " × " + h;
    get("timeLabel").textContent = t("Время");
    const seconds = Math.floor(duration / 1000);
    get("timeValue").textContent =
      [Math.floor(seconds / 60), seconds % 60]
        .map((v) => String(v).padStart(2, "0"))
        .join(":") +
      "." +
      String(Math.floor((duration % 1000) / 10)).padStart(2, "0");
    get("openedLabel").textContent = t("Открыто клеток");
    get("openedValue").textContent = opened + " / " + safe;
    get("correctLabel").textContent = t("Верно отмечено мин");
    get("correctValue").textContent = correct + " / " + n;
    get("retry").textContent = t(won ? "Новая игра" : "Попробовать снова");
    get("retry").dataset.icon = won ? "flag" : "restart";
    dialog.showModal();
    if (!stats.played) {
      stats.played = true;
      finale = startFinale(won, stats.best);
    }
  }
  function resume() {
    if (due) pending = setTimeout(open, Math.max(0, due - performance.now()));
  }
  function finish([w, h, n], duration, best) {
    let opened = 0,
      correct = 0;
    for (let i = 0; i < w * h; i++) {
      if (board.cell(i) >= 0) opened++;
      correct += board.found(i);
    }
    stats = {
      w,
      h,
      n,
      safe: w * h - n,
      opened,
      correct,
      duration,
      won: board.result() > 0,
      best,
      played: false,
    };
    flag.classList.remove("active");
    translate();
    due = performance.now() + board.resultDelay();
    resume();
  }
  function reset() {
    pause();
    due = 0;
    stats = undefined;
    dialog.close();
    translate();
  }
  get("retry").onclick = () => {
    dialog.close();
    retry();
  };
  get("inspect").onclick = () => dialog.close();
  get("summaryMenu").onclick = () => {
    dialog.close();
    menu();
  };
  return {
    finish,
    open,
    pause,
    resume,
    reset,
    translate,
    warn,
    clearWarning,
    get visible() {
      return dialog.open;
    },
  };
}
