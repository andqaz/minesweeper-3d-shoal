/* Декоративные эффекты витрины. Раскладка примера показывает две мины и соседние числа без запуска движка. */
const motion = window.matchMedia("(prefers-reduced-motion: reduce)");

// Координаты берём с неподвижной области карточки. Наклоняется только фон,
// поэтому ссылки не смещаются под указателем при наведении на край.
function trackSystemCard(card) {
  let frame;
  function reset() {
    window.cancelAnimationFrame(frame);
    card.classList.remove("tracking");
  }
  function follow(event) {
    if (event.pointerType === "touch" || motion.matches) return;
    window.cancelAnimationFrame(frame);
    frame = window.requestAnimationFrame(() => {
      const bounds = card.getBoundingClientRect();
      card.style.setProperty(
        "--pointer-x",
        (event.clientX - bounds.left) / bounds.width,
      );
      card.style.setProperty(
        "--pointer-y",
        (event.clientY - bounds.top) / bounds.height,
      );
      card.classList.add("tracking");
    });
  }
  card.addEventListener("pointerenter", follow);
  card.addEventListener("pointermove", follow);
  card.addEventListener("pointerleave", reset);
  card.addEventListener("pointercancel", reset);
  window.addEventListener("blur", reset);
  motion.addEventListener("change", reset);
}

/** Подготавливает частицы и демонстрационное поле. Наблюдатель останавливает эффекты вне экрана. */
export function setupEffects() {
  document.querySelectorAll(".systems article").forEach(trackSystemCard);
  const dust = document.querySelector(".dust");
  for (let i = 0; i < 35; i++) {
    const mote = document.createElement("i");
    mote.style.left = ((i * 37) % 100) + "%";
    mote.style.top = ((i * 43) % 100) + "%";
    mote.style.animationDelay = -(i % 13) + "s";
    mote.style.animationDuration = 6 + (i % 7) + "s";
    dust.append(mote);
  }
  const board = document.querySelector(".board");
  const mines = [6, 18];
  for (let i = 0; i < 25; i++) {
    const tile = document.createElement("span");
    const count = mines.filter(
      (m) =>
        Math.abs((m % 5) - (i % 5)) <= 1 &&
        Math.abs(Math.floor(m / 5) - Math.floor(i / 5)) <= 1,
    ).length;
    const flag = mines.includes(i);
    tile.className = flag ? "marked" : "n" + count;
    tile.textContent = flag ? "⚑" : count || "";
    tile.style.setProperty(
      "--delay",
      (flag
        ? 1.9 + i / 25
        : Math.hypot((i % 5) - 4, Math.floor(i / 5)) * 0.21) + "s",
    );
    board.append(tile);
  }
  const observer = new window.IntersectionObserver((entries) => {
    for (const entry of entries) {
      entry.target.classList.toggle("visible", entry.isIntersecting);
      if (entry.isIntersecting) entry.target.classList.add("arrived");
    }
  });
  document
    .querySelectorAll(".hero,.block,.island")
    .forEach((el) => observer.observe(el));
}

/** Показывает новую сцену после загрузки кадра, игнорирует устаревшие запросы. */
export async function switchScene(scene, source, index) {
  const hero = document.querySelector(".hero");
  hero.dataset.world = index;
  if (scene.src === source.src) return;
  try {
    await source.decode();
  } catch (error) {
    console.warn(error);
    return;
  }
  if (hero.dataset.world !== String(index)) return;
  scene.src = source.src;
  if (!motion.matches)
    scene.animate(
      [
        { opacity: 0.2, transform: "scale(1.08)" },
        { opacity: 1, transform: "scale(1)" },
      ],
      { duration: 650, easing: "ease-out" },
    );
}
