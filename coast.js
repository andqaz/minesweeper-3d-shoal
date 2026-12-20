/* Выбор языка и мира в витрине. Подписи приходят из словаря игры и каталога магазина. */
const select = document.querySelector("select");
const choices = [...document.querySelectorAll(".gallery button")];
const scene = document.querySelector(".scene img");
const start = document.querySelector("#start");
const params = new window.URLSearchParams(window.location.search);
const response = await fetch("catalog.json");
if (!response.ok) throw new Error("Missing SHOAL catalog");
const catalog = await response.json();
let world = /^[0-3]$/.test(params.get("world"))
  ? Number(params.get("world"))
  : 0;
select.replaceChildren(
  ...Object.entries(catalog).map(
    ([code, entry]) => new window.Option(entry.name, code),
  ),
);
select.value = [
  params.get("lang"),
  window.navigator.language.split("-")[0],
  "en",
].find((code) => Object.hasOwn(catalog, code));

function render() {
  const lang = select.value;
  const text = catalog[lang];
  document.documentElement.lang = lang;
  document.documentElement.dir = ["ar", "ur"].includes(lang) ? "rtl" : "ltr";
  document.title = text.title;
  select.setAttribute("aria-label", text.language);
  document.querySelector("#genre").textContent = text.title.replace(
    /\s*[:：]\s*SHOAL$/,
    "",
  );
  document.querySelector("p").textContent = text.short;
  start.querySelector("span").textContent = text.play;
  start.href = "play/?world=" + world + "&lang=" + lang;
  choices.forEach((button, index) => {
    button.setAttribute("aria-pressed", String(index === world));
    button.querySelector("span").textContent = text.worlds[index];
  });
  const src = choices[world].querySelector("img").src;
  if (scene.src !== src) {
    scene.src = src;
    if (!window.matchMedia("(prefers-reduced-motion: reduce)").matches)
      scene.animate(
        [
          { opacity: 0.3, transform: "scale(1.05)" },
          { opacity: 1, transform: "scale(1)" },
        ],
        { duration: 450, easing: "ease-out" },
      );
  }
  window.history.replaceState(null, "", "?lang=" + lang + "&world=" + world);
}
choices.forEach(
  (button, index) =>
    (button.onclick = () => {
      world = index;
      render();
    }),
);
select.onchange = render;
render();
