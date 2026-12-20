// Орбитальная камера Three.js. Фокус, азимут, наклон и дистанция независимы от состояния поля.
import * as T from "./three.module.min.js";
/** Создаёт контроллер с плавным масштабированием и перетаскиванием вокруг текущего фокуса. */
export function orbit(camera, canvas) {
  const focus = new T.Vector3();
  let training = false,
    flight;
  const destination = new T.Vector3();
  // Оставляем место для реплики со стороны ближайшего края поля.
  function guide(clue, wide) {
    flight = {
      clue,
      wide,
      origin: focus.clone(),
      start: performance.now(),
      zoom,
      duration: window.matchMedia("(prefers-reduced-motion: reduce)").matches
        ? 0
        : 780,
    };
  }
  let distance = 1,
    bound = 1,
    yaw = 0,
    pitch = 0,
    zoom = 1,
    targetYaw = 0,
    targetPitch = 0,
    targetZoom = 1,
    last = 0;
  camera.up.set(0, 0, 1);
  function reset() {
    targetZoom = 1;
    targetPitch = 0;
    targetYaw = yaw - Math.atan2(Math.sin(yaw), Math.cos(yaw));
    focus.set(0, 0, 0);
  }
  function resize(size, extent) {
    distance = size / (2 * Math.tan(Math.PI / 10));
    bound = extent * 1.4;
    camera.far = Math.max(500, distance * 6);
    camera.updateProjectionMatrix();
  }
  function update(ms) {
    const weight = 1 - Math.exp(-Math.max(0, ms - last) * 0.016);
    last = ms;
    yaw += (targetYaw - yaw) * weight;
    pitch += (targetPitch - pitch) * weight;
    let arc = 0;
    if (training && flight) {
      yaw = 0;
      const { clue, wide, duration } = flight;
      const t = duration
        ? T.MathUtils.clamp((ms - flight.start) / duration, 0, 1)
        : 1;
      const ease = t * t * t * (10 + t * (6 * t - 15));
      const index = clue ?? 12;
      const side = index % 5 > 2 ? 1 : -1;
      const offset = wide.matches
        ? side * (clue === undefined ? 1.65 : 1.35)
        : 0;
      destination.set((index % 5) - 2 + offset, 2 - Math.floor(index / 5), 0);
      focus.lerpVectors(flight.origin, destination, ease);
      arc = Math.sin(Math.PI * t) ** 2;
      zoom =
        T.MathUtils.lerp(flight.zoom, clue === undefined ? 1 : 1.48, ease) -
        0.12 * arc;
    } else zoom += (targetZoom - zoom) * weight;
    const elevation = training
      ? 1.4 - 0.17 * arc
      : T.MathUtils.clamp(
          (camera.aspect < 1 ? 1.36 : 1.08) + pitch,
          0.59,
          1.53,
        );
    const radius = distance / zoom;
    camera.position
      .set(
        Math.sin(yaw) * Math.cos(elevation),
        -Math.cos(yaw) * Math.cos(elevation),
        Math.sin(elevation),
      )
      .multiplyScalar(radius)
      .add(focus);
    camera.lookAt(focus);
    camera.updateMatrixWorld();
  }
  function move(dx, dy, pan) {
    if (pan) {
      const factor = (distance * 0.65) / (zoom * canvas.clientHeight);
      focus.x += (-dx * Math.cos(yaw) - dy * Math.sin(yaw)) * factor;
      focus.y += (-dx * Math.sin(yaw) + dy * Math.cos(yaw)) * factor;
      focus.clampLength(0, bound);
    } else {
      targetYaw -= (4.2 * dx) / canvas.clientWidth;
      const base = camera.aspect < 1 ? 1.36 : 1.08;
      targetPitch = T.MathUtils.clamp(
        targetPitch + (1.66 * dy) / canvas.clientHeight,
        0.59 - base,
        1.53 - base,
      );
    }
  }
  function scale(factor) {
    if (training) return;
    targetZoom = T.MathUtils.clamp(targetZoom * factor, 0.63, 3.7);
  }
  canvas.addEventListener(
    "wheel",
    (event) => {
      event.preventDefault();
      scale(Math.exp(-event.deltaY * (event.deltaMode === 0 ? 0.0016 : 0.047)));
    },
    { passive: false },
  );
  return {
    reset,
    resize,
    move,
    update,
    scale,
    guide,
    train(value) {
      if (!value) flight = undefined;
      training = value;
    },
  };
}
