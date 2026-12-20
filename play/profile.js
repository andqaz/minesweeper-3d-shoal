// Браузерный профиль. Хранит настройки и пятёрку лучших времён для каждого поля.
import { t } from "./language.js";
const storageKey = "shoal.profile.v1";
const defaults = {
  pixels: "0",
  quality: "1",
  fps: "60",
  shadow: true,
  shake: true,
};
let data = { graphics: defaults, scores: {} };
try {
  const parsed = JSON.parse(localStorage.getItem(storageKey));
  if (parsed?.graphics && parsed?.scores) data = parsed;
} catch (error) {
  console.warn("Профиль недоступен", error);
}
function save() {
  try {
    localStorage.setItem(storageKey, JSON.stringify(data));
  } catch (error) {
    console.warn("Изменения остались в памяти вкладки", error);
  }
}
const key = ([w, h, n]) => w + " × " + h + " / " + n + " мин";
/** Обновляет пятёрку поля и возвращает признак первой победы или строгого улучшения времени. */
export function win(options, ms) {
  const id = key(options);
  const rows = (data.scores[id] ??= []);
  const best = !rows.some((entry) => entry.ms <= ms);
  rows.push({ ms, day: new Date().toLocaleDateString("ru-RU") });
  data.scores[id] = rows.sort((a, b) => a.ms - b.ms).slice(0, 5);
  save();
  return best;
}
/** Заполняет таблицу и переключатель размеров. Сохранённые значения выводятся обычным текстом. */
export function scores(options) {
  const select = document.querySelector("#layout"),
    tbody = document.querySelector("tbody");
  const ids = new Set([
    key(options),
    key([9, 9, 10]),
    key([16, 16, 40]),
    key([30, 16, 99]),
    ...Object.keys(data.scores),
  ]);
  select.replaceChildren();
  for (const id of ids) {
    const opt = document.createElement("option");
    opt.value = id;
    opt.textContent = id.replace(/ мин$/, " " + t("Мин"));
    select.append(opt);
  }
  select.onchange = () => {
    tbody.replaceChildren();
    const rows = data.scores[select.value] || [];
    rows.forEach(({ ms, day }, i) => {
      const row = tbody.insertRow();
      const mins = Math.floor(ms / 60000);
      for (const value of [
        i + 1,
        day,
        mins +
          ":" +
          (Math.floor((ms % 60000) / 10) / 100).toFixed(2).padStart(5, "0"),
      ])
        row.insertCell().textContent = value;
    });
    if (!rows.length) {
      const cell = tbody.insertRow().insertCell();
      cell.colSpan = 3;
      cell.textContent = t("На этом поле пока нет побед");
    }
  };
  select.onchange();
}
/** Загружает уровни каналов и сохраняет изменения ползунков между запусками. */
export function mixer(apply) {
  const values = { music: 40, effects: 80, environment: 55 };
  for (const key of Object.keys(values)) {
    const input = document.querySelector("#" + key);
    const saved = data.audio?.[key];
    if (Number.isFinite(saved)) values[key] = Math.min(100, Math.max(0, saved));
    input.value = values[key];
    const label = input.nextElementSibling;
    label.textContent = values[key] + "%";
    input.oninput = () => {
      values[key] = Number(input.value);
      label.textContent = values[key] + "%";
      data.audio = values;
      save();
      apply(values);
    };
  }
  apply(values);
}
/** Восстанавливает настройки и передаёт последующие изменения рендереру. */
export function graphics(apply) {
  data.graphics = { ...defaults, ...data.graphics };
  const full = document.querySelector("#fullscreen");
  full.disabled = !document.fullscreenEnabled;
  full.onchange = async () => {
    try {
      if (full.checked) await document.documentElement.requestFullscreen();
      else if (document.fullscreenElement) await document.exitFullscreen();
    } catch (error) {
      full.checked = Boolean(document.fullscreenElement);
      console.warn("Полноэкранный режим недоступен", error);
    }
  };
  document.addEventListener("fullscreenchange", () => {
    full.checked = Boolean(document.fullscreenElement);
  });
  for (const [key, initial] of Object.entries(defaults)) {
    const input = document.querySelector("#" + key),
      attr = typeof initial === "boolean" ? "checked" : "value";
    input[attr] = data.graphics[key] ?? initial;
    if (!input.value) input.value = data.graphics[key] = initial;
    input.onchange = () => {
      data.graphics[key] = input[attr];
      save();
      apply(data.graphics);
    };
  }
  apply(data.graphics);
}

function validLayout(values) {
  if (
    !Array.isArray(values) ||
    values.length !== 4 ||
    !values.every(Number.isInteger)
  )
    return false;
  const [w, h, n, theme] = values;
  return (
    w >= 5 &&
    w <= 40 &&
    h >= 5 &&
    h <= 30 &&
    n > 0 &&
    n <= w * h - 9 &&
    theme >= 0 &&
    theme <= 4
  );
}
/** Восстанавливает последний корректный набор параметров, включая тему. */
export function restoreLayout() {
  return validLayout(data.layout) ? data.layout.slice() : [9, 9, 10, 0];
}
/** Сохраняет только полные значения, не перезаписывая настройки во время очистки полей формы. */
export function rememberLayout(values) {
  if (!validLayout(values)) return;
  data.layout = values.slice();
  save();
}
