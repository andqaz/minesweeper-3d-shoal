/* Выбор языка и мира в витрине. Подписи приходят из словаря игры и каталога магазина. */
import { setupEffects } from "./effects.js?v=5";
import { heroShow } from "./hero.js?v=2";
import { worldCarousel } from "./carousel.js?v=1";
import { configureDownload } from "./download.js?v=store1";

configureDownload();
const select = document.querySelector("select");
const header = document.querySelector("header");

// На узких экранах перевод может занять несколько строк. Учитываем их при переходе по якорям.
function measureHeader() {
  document.documentElement.style.setProperty(
    "--header-height",
    header.offsetHeight + "px",
  );
}
function updateHeader() {
  header.classList.toggle("scrolled", window.scrollY > 0);
}
new ResizeObserver(measureHeader).observe(header);
window.addEventListener("scroll", updateHeader, { passive: true });
updateHeader();
const choices = [...document.querySelectorAll(".gallery button")];
const start = document.querySelector("#start");
const params = new window.URLSearchParams(window.location.search);
const response = await fetch("catalog.json?v=8");
if (!response.ok) throw new Error("Missing SHOAL catalog");
const catalog = await response.json();
let world = /^[0-4]$/.test(params.get("world"))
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

const keys = ["bay", "farm", "winter", "egypt", "steppe"];
const islands = choices.map((button, i) => {
  const link = document
    .querySelector("#island")
    .content.firstElementChild.cloneNode(true);
  link.querySelector("img").src = button.querySelector("img").src;
  link.style.setProperty("--art", "url(" + keys[i] + ".png)");
  link.querySelector("b").textContent = "0" + (i + 1);
  if (keys[i] === "steppe") link.classList.add("steppe");
  document.querySelector(".islands").append(link);
  return link;
});
const carousel = worldCarousel(islands, world);
setupEffects();

function render() {
  const lang = select.value;
  const text = catalog[lang];
  const preview = document.querySelector(".lessonPreview");
  preview.href = "lessons/" + lang + ".webp";
  const shot = preview.querySelector("img");
  shot.src = preview.href;
  shot.alt = text.about;
  document.documentElement.lang = lang;
  document.documentElement.dir = ["ar", "ur"].includes(lang) ? "rtl" : "ltr";
  document.title = text.title;
  select.setAttribute("aria-label", text.language);
  document.querySelector("#genre").textContent = text.title.replace(
    /\s*[:：]\s*SHOAL$/,
    "",
  );
  document.querySelector(".intro p").textContent = text.short;
  start.querySelector("span").textContent = text.play;
  choices.forEach((button, index) => {
    button.querySelector("span").textContent = text.worlds[index];
  });
  const section = ["ru", "kk"].includes(lang) ? lang : "en";
  document.querySelectorAll('[data-copy="licenseLabel"]').forEach((link) => {
    link.href = "license.html#" + section;
  });
  document.querySelector('meta[name="description"]').content = text.short;
  document
    .querySelectorAll("[data-copy]")
    .forEach((el) => (el.textContent = text[el.dataset.copy]));
  islands.forEach((link, i) => {
    link.href = "play/?world=" + i + "&lang=" + lang;
    link.querySelector("h3").textContent = text.worlds[i];
    link.querySelector("p").textContent = text[keys[i]];
  });
  carousel.translate(text);
  document.querySelector(".rules").replaceChildren(
    ...[0, 2, 1].map((i) => {
      const paragraph = document.createElement("p");
      paragraph.textContent = text.rules[i];
      return paragraph;
    }),
  );
  document.querySelector(".sizes").replaceChildren(
    ...[
      [9, 9, 10],
      [16, 16, 40],
      [30, 16, 99],
    ].map(([width, height, mines]) => {
      const item = document.createElement("div");
      const size = document.createElement("b");
      size.dir = "ltr";
      size.textContent = width + " × " + height;
      const count = document.createElement("span");
      count.textContent = text.mines + " · " + mines;
      item.append(size, count);
      return item;
    }),
  );
  show.translate(text);
  syncWorld(world);
}

function syncWorld(index) {
  world = index;
  const lang = select.value;
  start.href = "play/?world=" + world + "&lang=" + lang;
  document.querySelector(".playLink").href = start.href;
  choices.forEach((button, i) =>
    button.setAttribute("aria-pressed", String(i === world)),
  );
  window.history.replaceState(
    null,
    "",
    "?lang=" + lang + "&world=" + world + window.location.hash,
  );
}

const show = heroShow(choices, world, syncWorld);
choices.forEach((button, index) => {
  button.onclick = () => {
    show.choose(index);
    carousel.show(index);
  };
});
select.onchange = render;
render();
measureHeader();
// Высота разделов меняется после загрузки перевода. Восстанавливаем прямую ссылку.
if (window.location.hash) {
  document
    .getElementById(window.location.hash.slice(1))
    ?.scrollIntoView({ behavior: "instant" });
}
