// Загрузка общей с Unreal таблицы. Переводит подписи без пересоздания
// формы, сохраняет язык независимо от игровой партии и таблицы рекордов.
const [catalog, version] = await Promise.all(
  ["languages.tsv", "version.txt"].map(async (file) => {
    const result = await fetch(file);
    if (!result.ok) throw new Error("Missing resource " + file);
    return (await result.text()).trim();
  }),
);
const [codes, names, ...rows] = catalog
  .split(/\r?\n/)
  .map((line) => line.split("\t"));
const original = codes.indexOf("ru");
const strings = new Map(rows.map((row) => [row[original], row]));
const key = "shoal.language";
let selected = -1;
try {
  selected = codes.indexOf(localStorage.getItem(key));
} catch (error) {
  console.warn(error);
}
const preferred = new window.URLSearchParams(window.location.search).get(
  "lang",
);
let active =
  selected >= 0
    ? selected
    : Math.max(
        0,
        codes.indexOf(
          codes.includes(preferred)
            ? preferred
            : window.navigator.language.slice(0, 2),
        ),
      );

/** Возвращает текст на текущем языке, оставляя числа и клавиши без изменений. */
export function t(value) {
  return strings.get(value)?.[active] ?? value;
}
/** Нужно ли сначала показать выбор языка. */
export function needsLanguage() {
  return selected === -1;
}

const labels = [];
for (const element of document.querySelectorAll(
  "button, h2, th, label, option, #home p, #quit p",
)) {
  for (const node of element.childNodes) {
    if (node.nodeType !== 3) continue;
    const source = node.textContent.trim();
    if (strings.has(source)) labels.push([node, source]);
  }
}
const bindings = [
  ["ЛКМ / касание", "Открыть клетку"],
  ["ПКМ / удержание", "Поставить флаг"],
  ["ЛКМ по цифре", "Открыть соседей"],
  ["Колесо", "Изменить масштаб"],
  ["Тянуть ЛКМ", "Вращать камеру"],
  ["Тянуть колесом / WASD", "Сдвинуть камеру"],
  ["F / Home", "Вернуть ракурс"],
  ["R", "Начать заново"],
  ["Esc", "Пауза / назад"],
];
function apply() {
  const code = codes[active];
  document.documentElement.lang = code;
  document.documentElement.dir = ["ar", "ur"].includes(code) ? "rtl" : "ltr";
  document.title = "SHOAL · " + t("Сапёр");
  for (const [node, source] of labels) node.textContent = t(source);
  document.querySelector("#home p").textContent = t("Сапёр") + " / 3D";
  document.querySelector("#version").textContent = t("Версия") + " " + version;
  document.querySelector("canvas").setAttribute("aria-label", t("Сапёр"));
  document.querySelector("#layout").setAttribute("aria-label", t("Новое поле"));
  document.querySelector("#controls dl").replaceChildren(
    ...bindings.flatMap((pair) =>
      pair.map((source, i) => {
        const part = document.createElement(i ? "dd" : "dt");
        part.textContent = t(source).replace(/\s*(?:\/|أو|یا)\s*WASD$/, "");
        return part;
      }),
    ),
  );
  for (const button of document.querySelectorAll("#locales button"))
    button.setAttribute("aria-pressed", String(button.lang === code));
}

/** Подключает список самоназваний и сообщает меню о первом или повторном выборе. */
export function chooseLanguage(onSelect) {
  const panel = document.querySelector("#locales");
  names.forEach((name, i) => {
    const button = document.createElement("button");
    button.lang = codes[i];
    button.dir = "auto";
    button.textContent = name;
    button.onclick = () => {
      const first = needsLanguage();
      selected = active = i;
      try {
        localStorage.setItem(key, codes[i]);
      } catch (error) {
        console.warn(error);
      }
      apply();
      onSelect(first);
    };
    panel.append(button);
  });
  apply();
}
