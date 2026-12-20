// Стереопетли и звуковые события из общих с Unreal файлов PCM.
import { menuGroup, player } from "./music.js";
let buses,
  music,
  group = menuGroup;
let levels = { music: 40, effects: 80, environment: 55 };
let context,
  bed,
  theme = 0;
const clips = new Map();
async function play(name, loop = false, pitch = 1, volume = 0.81, signal) {
  const ctx = context;
  if (!ctx) return;
  if (!clips.has(name))
    clips.set(
      name,
      fetch(name + ".wav")
        .then((r) => r.arrayBuffer())
        .then((data) => ctx.decodeAudioData(data)),
    );
  const clip = await clips.get(name);
  if (signal?.aborted) return;
  if (loop && name !== (theme ? "Wind" : "Surf")) return;
  const src = ctx.createBufferSource();
  src.buffer = clip;
  src.loop = loop;
  src.playbackRate.value = pitch;
  const gain = ctx.createGain();
  gain.gain.value = loop ? 0.52 : volume;
  src.connect(gain).connect(loop ? buses.environment : buses.effects);
  if (loop) {
    bed?.stop();
    bed = src;
  }
  signal?.addEventListener(
    "abort",
    () => {
      gain.gain.setTargetAtTime(0, ctx.currentTime, 0.032);
      src.stop(ctx.currentTime + 0.15);
    },
    { once: true },
  );
  src.start();
}
/** Воспроизводит финал на шине эффектов. Закрытие итогов плавно гасит звук. */
export function finaleSound(won, best, signal) {
  play(
    won ? (best ? "Best" : "Salute") : "Defeat",
    false,
    1,
    0.7,
    signal,
  ).catch(console.warn);
}
/** Запускает аудиоконтекст только после пользовательского жеста. */
export function unlock() {
  if (!context) {
    context = new AudioContext();
    buses = {};
    for (const name of Object.keys(levels)) {
      buses[name] = context.createGain();
      buses[name].gain.value = levels[name] / 100;
      buses[name].connect(context.destination);
    }
    music = player(context, buses.music);
    music.select(group);
    setTheme(theme);
  }
  if (context.state === "suspended") context.resume();
}
/** Меняет только музыкальный контекст. Без номера включает меню. */
export function soundtrack(index) {
  // Подборка 4 закреплена за меню, а пятый мир использует треки M50–M52.
  group = index === 4 ? 5 : (index ?? menuGroup);
  music?.select(group);
}
/** Применяет сохранённые уровни в процентах ко всем трём шинам. */
export function mix(values) {
  levels = values;
  if (!context) return;
  for (const [name, bus] of Object.entries(buses))
    bus.gain.setTargetAtTime(levels[name] / 100, context.currentTime, 0.025);
}
/** Выбирает прибрежную или ветровую петлю по номеру темы. */
export function setTheme(index) {
  if (theme === index && bed) return;
  theme = index;
  play(
    theme ? "Wind" : "Surf",
    true,
    theme === 2 ? 0.66 : theme === 3 ? 0.81 : 1,
  ).catch(console.warn);
}
/** Озвучивает вторичную вспышку с ограниченной громкостью. */
export function cascade(strength) {
  play("Blast", false, 1.65 - strength * 0.4, 0.1 + strength * 0.13).catch(
    console.warn,
  );
}
/** Озвучивает вход бочки в воду с небольшой вариацией высоты. */
export function splash() {
  play("Splash", false, 0.84 + Math.random() * 0.31, 0.44).catch(console.warn);
}
/** Выбирает звук расчистки поверхности, установки флага или нажатия кнопки. */
export function sound(boom, flag, raised, menu = false) {
  play(
    menu
      ? "Pin"
      : boom
        ? "Blast"
        : flag
          ? raised
            ? "Hoist"
            : "Fold"
          : theme === 3
            ? "Sand"
            : theme === 2
              ? "Powder"
              : "Latch",
    false,
    boom ? 1 : 0.92 + Math.random() * 0.16,
  ).catch(console.warn);
}
