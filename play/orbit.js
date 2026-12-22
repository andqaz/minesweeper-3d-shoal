// Орбитальная камера Three.js. Фокус, азимут, наклон и дистанция независимы от состояния поля.
import * as T from "./three.module.min.js";
/** Создаёт контроллер с плавным масштабированием и перетаскиванием вокруг текущего фокуса. */
export function orbit(camera, canvas) {
  const focus = new T.Vector3();
  const anchor = new T.Vector3();
  const previousCenter = new T.Vector3();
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
    anchor.set(0, 0, 0);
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
    } else if (zoom !== targetZoom) {
      const previous = zoom;
      zoom =
        Math.abs(targetZoom - zoom) < 1e-7
          ? targetZoom
          : zoom + (targetZoom - zoom) * weight;
      focus
        .addScaledVector(anchor, 1 / previous - 1 / zoom)
        .clampLength(0, bound);
    }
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
  // Смещение на игровой плоскости при зуме 1. Наклон меняет глубину
  // вдоль экрана, поэтому простое смещение по пикселям даёт дрейф.
  function offset(out, box, x, y) {
    const angle = T.MathUtils.clamp(
      (camera.aspect < 1 ? 1.36 : 1.08) + pitch,
      0.59,
      1.53,
    );
    const slope =
      (2 * Math.tan(T.MathUtils.degToRad(camera.fov / 2))) / camera.zoom;
    const u = ((x - box.left) / box.width - 0.5) * camera.aspect * slope;
    const v = (0.5 - (y - box.top) / box.height) * slope;
    const depth = distance / Math.max(0.15, 1 - v / Math.tan(angle));
    return out
      .set(u, v / Math.sin(angle), 0)
      .applyAxisAngle(camera.up, yaw)
      .multiplyScalar(depth);
  }
  /** Привязывает поле к движущейся середине двух касаний в координатах окна. */
  function pinch(previous, current, other) {
    if (training) return;
    const before = Math.hypot(previous.x - other.x, previous.y - other.y);
    const after = Math.hypot(current.x - other.x, current.y - other.y);
    if (Math.min(before, after) < 8) return;
    targetPitch = pitch;
    targetYaw = yaw;
    const box = canvas.getBoundingClientRect();
    offset(
      previousCenter,
      box,
      (previous.x + other.x) / 2,
      (previous.y + other.y) / 2,
    );
    offset(anchor, box, (current.x + other.x) / 2, (current.y + other.y) / 2);
    targetZoom = T.MathUtils.clamp((zoom * after) / before, 0.63, 3.7);
    focus
      .addScaledVector(previousCenter, 1 / zoom)
      .addScaledVector(anchor, -1 / targetZoom)
      .clampLength(0, bound);
    zoom = targetZoom;
  }
  canvas.addEventListener(
    "wheel",
    (event) => {
      event.preventDefault();
      if (training || !event.deltaY) return;
      offset(
        anchor,
        canvas.getBoundingClientRect(),
        event.clientX,
        event.clientY,
      );
      const factor = Math.exp(
        -event.deltaY * (event.deltaMode === 0 ? 0.0016 : 0.047),
      );
      targetZoom = T.MathUtils.clamp(targetZoom * factor, 0.63, 3.7);
    },
    { passive: false },
  );
  return {
    reset,
    resize,
    move,
    update,
    pinch,
    guide,
    train(value) {
      if (!value) flight = undefined;
      training = value;
    },
  };
}
