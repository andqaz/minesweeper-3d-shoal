// Потоковая музыка Shoal. У каждого мира своя очередь и позиция.
// Новый вход в меню обновляет только его подборку, без перезапуска карты.
export const menuGroup = 4;
const overlap = 3;
const transition = 1.15;
const stallTimeout = 15;
const retryDelay = 2000;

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
  const lists = Array.from({ length: 6 }, () => ({
    queue: shuffle(),
    last: -1,
    track: null,
  }));
  const playing = new Set();
  let active = -1;
  let retry;

  function fade(track, level, seconds) {
    const now = ctx.currentTime;
    const volume = track.gain.gain;
    volume.cancelScheduledValues(now);
    volume.setValueAtTime(volume.value, now);
    volume.linearRampToValueAtTime(level, now + seconds);
    track.stopAt = level === 0 ? now + seconds : Infinity;
  }
  function current(track) {
    return active === track.group && lists[active].track === track;
  }
  function release(track) {
    const { audio } = track;
    playing.delete(track);
    audio.onended = audio.ontimeupdate = audio.onerror = null;
    audio.pause();
    track.input.disconnect();
    track.gain.disconnect();
    audio.removeAttribute("src");
    audio.load();
  }
  function failed(track, error) {
    if (!current(track)) return;
    console.warn("Не удалось воспроизвести трек", error);
    lists[active].track = null;
    release(track);
    // Ограничиваем попытки при обрыве сети. Смена мира отменяет ожидание.
    retry = setTimeout(() => next(active), retryDelay);
  }
  function advance(track) {
    if (!current(track)) return;
    const { audio } = track;
    if (audio.ended || audio.duration - audio.currentTime <= overlap)
      next(track.group);
  }
  function resume(track, seconds, previous) {
    playing.add(track);
    track.progressAt = ctx.currentTime;
    fade(track, 1, seconds);
    track.audio.play().catch((error) => {
      if (!current(track)) return;
      // Некоторые браузеры разрешают автозапуск только на элементе,
      // который пользователь уже запустил нажатием.
      if (
        error.name === "NotAllowedError" &&
        previous &&
        playing.has(previous)
      ) {
        const src = track.audio.src;
        lists[active].track = previous;
        release(track);
        previous.audio.src = src;
        resume(previous, transition);
      } else failed(track, error);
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
    const track = { audio, input, gain, group, stopAt: Infinity, position: 0 };
    list.track = track;
    // События продолжают работать, когда браузер ограничивает частоту таймеров.
    audio.onended = audio.ontimeupdate = () => advance(track);
    audio.onerror = () => failed(track, audio.error);
    if (previous) fade(previous, 0, overlap);
    resume(track, previous ? overlap : transition, previous);
  }
  function select(group) {
    if (group === active) return;
    clearTimeout(retry);
    const old = lists[active];
    if (old?.track) fade(old.track, 0, transition);
    if (active === menuGroup) {
      old.track = null;
      old.queue = shuffle(old.last);
    }
    active = group;
    const track = lists[active].track;
    if (track && !track.audio.ended && !track.audio.error)
      resume(track, transition);
    else {
      if (track) release(track);
      lists[active].track = null;
      next(active);
    }
  }
  function update() {
    for (const track of playing) {
      const { audio } = track;
      if (ctx.currentTime >= track.stopAt) {
        if (lists[track.group].track !== track) release(track);
        else {
          audio.pause();
          playing.delete(track);
        }
      } else if (current(track)) {
        if (audio.currentTime !== track.position) {
          track.position = audio.currentTime;
          track.progressAt = ctx.currentTime;
        }
        if (!audio.ended && ctx.currentTime - track.progressAt > stallTimeout)
          failed(track, "Поток остановился");
        else advance(track);
      }
    }
  }
  setInterval(update, 120);
  return { select };
}
