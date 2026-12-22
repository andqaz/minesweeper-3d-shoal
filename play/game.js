// Управляет формой, временем и жестами. Все решения о допустимости ходов принимает модуль C++.
import {
  win,
  scores,
  graphics,
  mixer,
  restoreLayout,
  rememberLayout,
} from "./profile.js";
import { unlock, setTheme, sound, soundtrack, mix } from "./audio.js";
import { t, chooseLanguage, needsLanguage } from "./language.js";
import { createLesson } from "./lesson.js";
import { createResults } from "./results.js";
import { createView } from "./view.js";
const find = (selector) => document.querySelector(selector);
const [width, height, mines] = document.querySelectorAll("input");
const dialog = find("dialog"),
  canvas = find("canvas"),
  flag = find("#flag");
const status = find("#resetView");
const { instance, module: engine } = await WebAssembly.instantiate(
  await (await fetch("./field.wasm")).arrayBuffer(),
);
const board = instance.exports;
const view = createView(canvas, board);
let options,
  start = 0,
  elapsed = 0,
  press,
  paused = 0,
  hasMatch = false;
const results = createResults(
  board,
  () => restart(options),
  () => show("home"),
);
const lesson = createLesson(
  new WebAssembly.Instance(engine).exports,
  view,
  () => {
    show("home");
    results.translate();
    counter();
  },
);
find("#learn").onclick = () => {
  dialog.close();
  soundtrack(options[3]);
  flag.textContent = t("Флаг");
  lesson.start(options[3]);
};
function counter() {
  if (lesson.active) return;
  if (start && !board.result() && !dialog.open)
    elapsed = Math.floor((performance.now() - start) / 1000);
  find("#mineCount").textContent = t("Мин") + " " + board.left();
  find("#gameTime").textContent = [Math.floor(elapsed / 60), elapsed % 60]
    .map((x) => String(x).padStart(2, "0"))
    .join(":");
}
function restart(values, preview = false) {
  const [w, h, n, grass] = values;
  if (!board.reset(w, h, n, crypto.getRandomValues(new Uint32Array(1))[0]))
    return;
  options = values;
  rememberLayout(values);
  results.reset();
  paused = start = elapsed = 0;
  hasMatch = true;
  flag.classList.remove("active");
  status.textContent = t("Сброс камеры");
  view.setup(w, h, grass);
  setTheme(grass);
  if (!preview) soundtrack(grass);
  counter();
  dialog.close();
}
function limits() {
  mines.max = Number(width.value) * Number(height.value) - 9;
  rememberLayout([
    +width.value,
    +height.value,
    +mines.value,
    find("#field select").selectedIndex,
  ]);
}
width.oninput = height.oninput = mines.oninput = limits;
for (const button of document.querySelectorAll("#field [data-step]")) {
  const input = document.getElementById(button.getAttribute("aria-controls"));
  button.onclick = () => {
    input.stepUp(Number(button.dataset.step));
    limits();
  };
}
find("#field select").onchange = limits;
document
  .querySelectorAll("section:first-of-type button")
  .forEach((button, i) => {
    button.onclick = () => {
      [width.value, height.value, mines.value] = [
        [9, 9, 10],
        [16, 16, 40],
        [30, 16, 99],
      ][i];
      limits();
    };
  });
find("form").onsubmit = (event) => {
  event.preventDefault();
  restart([
    +width.value,
    +height.value,
    +mines.value,
    find("select").selectedIndex,
  ]);
};
function show(page) {
  results.pause();
  soundtrack();
  find("#credits").hidden = page !== "home";
  find("#languageBack").hidden = needsLanguage();
  if (!dialog.open) {
    if (!paused) paused = performance.now();
    dialog.showModal();
  }
  for (const child of dialog.children) child.hidden = child.id !== page;
  find("#resume").hidden = hasMatch === false;
  find("#worlds").hidden = hasMatch;
  document.querySelectorAll("#worlds button").forEach((button, i) => {
    button.classList.toggle("selected", options[3] === i);
    button.onclick = () => {
      options[3] = i;
      rememberLayout(options);
      find("#field select").selectedIndex = i;
      view.setup(options[0], options[1], i);
      setTheme(i);
      find("#worlds .selected")?.classList.remove("selected");
      button.classList.add("selected");
    };
  });
  find("#new").classList.toggle("primary", !hasMatch);
  if (page === "records") scores(options);
  dialog.dataset.page = page;
  dialog
    .querySelector(":scope > :not([hidden]) button:not([hidden])")
    ?.focus({ preventScroll: true });
}
function resume() {
  soundtrack(options[3]);
  if (start && paused) start += performance.now() - paused;
  paused = 0;
  dialog.close();
  results.resume();
}
function back() {
  if (lesson.active) return lesson.leave();
  if (dialog.open && dialog.dataset.page === "languages") {
    if (!needsLanguage()) show("preferences");
    return;
  }
  if (!dialog.open) show("home");
  else if (["graphics", "audio", "controls"].includes(dialog.dataset.page))
    show("preferences");
  else if (dialog.dataset.page !== "home") show("home");
  else if (hasMatch) resume();
  else show("quit");
}
document.addEventListener("pointerdown", unlock, { once: true });
document.addEventListener("keydown", unlock, { once: true });
dialog.oncancel = (e) => {
  e.preventDefault();
  back();
};
dialog.addEventListener("click", (e) => {
  const button = e.target.closest("button");
  if (button) {
    unlock();
    sound(false, false, false, true);
  }
  if (button?.dataset.page) show(button.dataset.page);
});
chooseLanguage((first) => {
  find("#again").textContent = t("Заново");
  results.translate();
  counter();
  status.textContent = t(
    board.result() === 0
      ? "Сброс камеры"
      : board.result() > 0
        ? "Поле очищено"
        : "Подрыв",
  );
  show(first ? "home" : "preferences");
});
find("#resume").onclick = resume;
find("#settings").onclick = () =>
  lesson.active ? lesson.leave() : show("home");
find("#close").onclick = () => show("home");
find("#exit").onclick = () => {
  if (window.location.protocol === "shoal:") {
    window.location.assign("shoal://game/quit");
    return;
  }
  if (fromGallery) {
    window.location.assign(
      "../?lang=" + document.documentElement.lang + "&world=" + options[3],
    );
    return;
  }
  restart(options, true);
  hasMatch = false;
  show("home");
};
find("#again").onclick = () =>
  lesson.active ? lesson.start(options[3]) : restart(options);
status.onclick = () =>
  lesson.active && lesson.done ? lesson.leave() : view.controls.reset();
flag.onclick = () =>
  !lesson.active && board.result()
    ? results.open()
    : flag.classList.toggle("active");
document.addEventListener("keydown", (event) => {
  if (results.visible) {
    if (event.code === "KeyR") find("#retry").click();
    return;
  }
  if (dialog.open) {
    if (
      dialog.dataset.page === "home" &&
      ["ArrowUp", "ArrowDown"].includes(event.key)
    ) {
      const buttons = [
        ...document.querySelectorAll("#home > button:not([hidden])"),
      ];
      buttons[
        (buttons.indexOf(document.activeElement) +
          (event.key === "ArrowDown" ? 1 : -1) +
          buttons.length) %
          buttons.length
      ].focus();
      event.preventDefault();
    }
    return;
  }
  if (event.key === "Escape") back();
  if (event.code === "KeyR") find("#again").click();
  if (event.code === "KeyF" || event.key === "Home") view.controls.reset();
});
canvas.oncontextmenu = (event) => event.preventDefault();
const touches = new Map();
canvas.onpointerdown = (event) => {
  canvas.setPointerCapture(event.pointerId);
  const x = event.clientX,
    y = event.clientY;
  touches.set(event.pointerId, { x, y });
  press = {
    id: event.pointerId,
    index: view.pick(event),
    time: performance.now(),
    x,
    y,
    pan: event.button === 1,
    drag: event.button === 1 || touches.size > 1,
  };
  unlock();
};
canvas.onpointermove = (event) => {
  const x = event.clientX,
    y = event.clientY;
  const previous = touches.get(event.pointerId);
  if (!previous || !press) {
    view.pick(event);
    return;
  }
  const current = { x, y };
  touches.set(event.pointerId, current);
  if (lesson.active || touches.size > 2) {
    if (touches.size > 1 || Math.hypot(x - press.x, y - press.y) > 10)
      press.drag = true;
    return;
  }
  if (touches.size === 2) {
    const other = [...touches.entries()].find(
      ([id]) => id !== event.pointerId,
    )[1];
    view.controls.pinch(previous, current, other);
    return;
  }
  if (Math.hypot(x - press.x, y - press.y) > 5) press.drag = true;
  if (press.drag) view.controls.move(x - previous.x, y - previous.y, press.pan);
};
canvas.onpointercancel = (e) => {
  touches.delete(e.pointerId);
  press = null;
};
canvas.onpointerup = (event) => {
  const multi = touches.size > 1;
  touches.delete(event.pointerId);
  if (multi) {
    press = null;
    return;
  }
  if (!press || event.pointerId !== press.id) return;
  const index = view.pick(event);
  const mark =
    event.button === 2 ||
    performance.now() - press.time > 450 ||
    flag.classList.contains("active");
  const same = !press.drag && index === press.index;
  press = null;
  if (!same) return;
  if (lesson.active) return lesson.act(index, mark);
  if (mark && board.flagLimit(index)) return results.warn();
  if (!board.play(index, Number(mark))) return;
  results.clearWarning();
  if (!mark && !start) start = performance.now();
  const boom = board.result() < 0;
  view.impact(boom ? board.hit() : index, boom, mark);
  if (board.result()) {
    const duration = Math.round(performance.now() - start);
    elapsed = Math.floor(duration / 1000);
    const best = !boom && win(options, duration);
    results.finish(options, duration, best);
    status.textContent = t(boom ? "Подрыв" : "Поле очищено");
  }
  counter();
  sound(boom, mark, board.cell(index) === -2);
};
const initial = restoreLayout();
// Из витрины передаётся только номер мира. Размер поля и рекорды остаются локальными.
const galleryWorld = new window.URLSearchParams(window.location.search).get(
  "world",
);
const fromGallery = /^[0-4]$/.test(galleryWorld);
if (fromGallery) initial[3] = Number(galleryWorld);
[width.value, height.value, mines.value, find("#field select").selectedIndex] =
  initial;
limits();
restart(initial, true);
mixer(mix);
graphics(view.settings);
hasMatch = false;
show(needsLanguage() ? "languages" : "home");
setInterval(counter, 250);
