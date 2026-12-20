/**
 * Движение моделей Steppe.bin в системе координат Three.js.
 * Индексы задаёт Tools/worlds/geometry.py, размеры подвеса и суставов
 * соответствуют SteppeSwing.h. Все части движутся по одним часам сцены.
 */
import * as T from "./three.module.min.js";
const { sin, cos, atan2 } = Math;
const pivot = new T.Vector3();
const radians = Math.PI / 180;

// Пересечение окружностей сохраняет длины конечностей, когда дети приседают.
function joint(a, b, r, side) {
  const dx = b.x - a.x,
    dz = b.z - a.z;
  const offset =
    side * Math.sqrt(Math.max(0, (r * r) / (dx * dx + dz * dz) - 0.25));
  return { x: (a.x + b.x) / 2 - dz * offset, z: (a.z + b.z) / 2 + dx * offset };
}
function bone(a, b) {
  return { x: a.x, z: a.z, tilt: atan2(a.x - b.x, b.z - a.z) };
}
function rider(side, angle, speed) {
  const ankle = { x: side * 0.82, z: -2.52 };
  const drive = side * (0.79 * speed + 0.72 * angle);
  const hip = {
    x: ankle.x + 0.032 * side - 0.085 * angle,
    z: ankle.z + 0.575 + 0.066 * drive,
    tilt: 0.115 * side - 0.57 * angle + 0.065 * speed,
  };
  const shoulder = {
    x: hip.x - 0.397 * sin(hip.tilt),
    z: hip.z + 0.397 * cos(hip.tilt),
  };
  const hand = { x: (side * 0.76 * 1.49) / 2.68, z: -1.49 };
  const knee = joint(ankle, hip, 0.325, side),
    elbow = joint(shoulder, hand, 0.255, side);
  return [
    hip,
    bone(ankle, knee),
    bone(knee, hip),
    bone(shoulder, elbow),
    bone(elbow, hand),
  ];
}

/** Возвращает обработчик частей диорамы. Время задаётся в секундах, масштаб в клетках. */
export function steppeMotion() {
  let last,
    angle = 0.38,
    speed = 0,
    rest = 0,
    poses = [];
  function swing(t) {
    const elapsed = t - last;
    last = t;
    if (elapsed > 0 && elapsed < 0.5) rest += elapsed;
    while (rest >= 1 / 120) {
      speed +=
        ((0.19 * Math.exp(-24 * angle * angle) - 0.092) * speed -
          (9.81 / 1.86) * sin(angle)) /
        120;
      angle += speed / 120;
      rest -= 1 / 120;
    }
    poses = [
      { x: 0, z: 0, tilt: 0 },
      ...rider(-1, angle, speed),
      ...rider(1, angle, speed),
    ];
  }
  return function animate({ mesh, motion, x, y, z, yaw }, t, unit, phase) {
    const { position, rotation } = mesh;
    position.set(x * unit, y * unit, (z - 0.29) * unit);
    if (motion >= 18) {
      if (last !== t) swing(t);
      const pose = poses[motion - 18];
      rotation.y = -angle;
      position.add(
        pivot
          .set(pose.x, 0, pose.z)
          .multiplyScalar(unit)
          .applyQuaternion(mesh.quaternion),
      );
      rotation.y -= pose.tilt;
    } else if (motion === 14) {
      const shoulder = unit * z * 0.42;
      position.add(pivot.set(shoulder, 0, 0).applyQuaternion(mesh.quaternion));
      rotation.y =
        -radians *
        (2 +
          3.3 * sin(phase * 2.25) -
          27 * (0.5 + 0.5 * sin(phase * 0.64)) ** 6);
      rotation.z -= radians * 5 * sin(phase * 1.12);
      position.sub(pivot.set(shoulder, 0, 0).applyQuaternion(mesh.quaternion));
    } else if (motion === 17) {
      rotation.x =
        radians *
        (4 * sin(phase * 2) +
          24 * sin(phase * 5.5) * (0.5 + 0.5 * cos(phase * 0.89)) ** 8);
    } else if (motion === 6 || motion === 15 || motion === 16) {
      const a = t * 0.245 + yaw,
        beat = 5.9 * t + 17 * yaw,
        spread = 0.48 * sin(29 * yaw);
      position
        .set(
          (9.35 + spread) * cos(a),
          (6.82 + spread) * sin(a),
          1.74 + 0.19 * cos(beat * 0.5),
        )
        .multiplyScalar(unit);
      rotation.z = atan2(9.35 * sin(a), 6.82 * cos(a));
      rotation.y =
        radians *
        (12 * cos(2 * a) +
          (motion === 6 ? 0 : motion === 15 ? 1 : -1) * (9 + 26 * sin(beat)));
    }
  };
}
