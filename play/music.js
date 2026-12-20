// Потоковая музыка Shoal. У каждого мира своя очередь и позиция.
// Новый вход в меню обновляет только его подборку, без перезапуска карты.
export const menuGroup = 4;
const overlap = 3;
const transition = 1.15;

function shuffle(last) {
  const order = [0, 1, 2];
  for (let i = 2; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [order[i], order[j]] = [order[j], order[i]];
  }
  if (order[0] === last) [order[0], order[1]] = [order[1], order[0]];
  return order;
}

/** Создаёт проигрыватель в разблокированном аудиоконтексте и подключает его к музыкальной шине. */
export function player(ctx, output) {
  const lists = Array.from({ length: 5 }, () => ({
    queue: shuffle(),
    last: -1,
    track: null,
  }));
  const playing = new Set();
  let active = -1;

  function fade(track, level, seconds) {
    const now = ctx.currentTime;
    const volume = track.gain.gain;
    volume.cancelScheduledValues(now);
    volume.setValueAtTime(volume.value, now);
    volume.linearRampToValueAtTime(level, now + seconds);
    track.stopAt = level === 0 ? now + seconds : Infinity;
  }
  function resume(track, seconds) {
    playing.add(track);
    fade(track, 1, seconds);
    track.audio.play().catch((error) => {
      if (error.name !== "AbortError")
        console.warn("Не удалось начать воспроизведение", error);
    });
  }
  function next(group) {
    const list = lists[group];
    if (!list.queue.length) list.queue = shuffle(list.last);
    const previous = list.track;
    const audio = new window.Audio();
    const gain = ctx.createGain();
    gain.gain.value = 0;
    const input = ctx.createMediaElementSource(audio);
    input.connect(gain).connect(output);
    list.last = list.queue.shift();
    audio.src = "M" + group + list.last + ".mp3";
    const track = { audio, input, gain, group, stopAt: Infinity };
    list.track = track;
    if (previous) fade(previous, 0, overlap);
    resume(track, previous ? overlap : transition);
  }
  function select(group) {
    if (group === active) return;
    const old = lists[active];
    if (old?.track) fade(old.track, 0, transition);
    if (active === menuGroup) {
      old.track = null;
      old.queue = shuffle(old.last);
    }
    active = group;
    const track = lists[active].track;
    if (track && !track.audio.ended) resume(track, transition);
    else next(active);
  }
  function update() {
    for (const track of playing) {
      const { audio, group } = track;
      const current = lists[group].track === track;
      if (ctx.currentTime >= track.stopAt) {
        audio.pause();
        playing.delete(track);
        if (!current) {
          track.input.disconnect();
          track.gain.disconnect();
          audio.removeAttribute("src");
          audio.load();
        }
      } else if (
        current &&
        group === active &&
        (audio.ended || audio.duration - audio.currentTime <= overlap)
      ) {
        next(group);
      }
    }
  }
  setInterval(update, 120);
  return { select };
}
