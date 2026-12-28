// Визуализация браузерного поля. Использует общую геометрию и текстуры чисел.
import * as T from "./three.module.min.js";
import { cascade } from "./audio.js";
import { orbit } from "./orbit.js";
import { world } from "./world.js";
import { surface } from "./terrain.js";
import { pennants } from "./pennants.js";
import { nature } from "./nature.js";
/** Создаёт WebGL-сцену для переданного canvas и экспортов модели WASM. */
export function createView(canvas, board) {
  const scene = new T.Scene(),
    camera = new T.PerspectiveCamera(36, 1, 0.1, 500);
  const controls = orbit(camera, canvas);
  let shake = true,
    interval = 0,
    lastDraw = -100;
  const renderer = new T.WebGLRenderer({ canvas, antialias: true });
  renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
  const sun = new T.DirectionalLight(0xffedd6, 3);
  sun.position.set(-3, 5, 8);
  scene.add(sun, new T.HemisphereLight(0xe3faff, 0x466978, 1.75));
  const env = nature(scene),
    ray = new T.Raycaster();
  const plane = new T.Plane(new T.Vector3(0, 0, 1), 0);
  const terrain = surface(scene);
  const landscape = world(scene),
    flags = pennants(scene, camera);
  renderer.shadowMap.enabled = true;
  sun.castShadow = true;
  sun.shadow.mapSize.set(1024, 1024);
  scene.background = new T.Color(0x071824);
  const geometry = new T.PlaneGeometry();
  const colors = [
    "#163342",
    "#8de4ff",
    "#83ffc2",
    "#ff8778",
    "#d699ff",
    "#ffcb86",
    "#ffffff",
    "#ffffff",
    "#ffffff",
  ];
  const cache = new Map();
  function material(code, hover) {
    const key = [code, hover, grass].join();
    if (cache.has(key)) return cache.get(key);
    const texture = document.createElement("canvas");
    texture.width = texture.height = 128;
    const ctx = texture.getContext("2d");
    if (hover) {
      ctx.strokeStyle = "#ffcc55";
      ctx.lineWidth = 7;
      ctx.strokeRect(7, 7, 114, 114);
    }
    ctx.fillStyle =
      grass >= 3 && code > 0
        ? ["", "#093355", "#06471e", "#811606", "#411262"][code] || "#180703"
        : colors[code] || "#ffdfa1";
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";
    ctx.font = "bold 77px sans-serif";
    ctx.shadowColor = grass >= 3 ? "white" : "black";
    ctx.shadowBlur = 4;
    ctx.fillText(code < 0 ? "" : code || "", 64, 68);
    if (code === -4 || code === -5) {
      if (code === -5) ctx.translate(-38, -32);
      ctx.fillStyle = "#042128";
      ctx.beginPath();
      ctx.arc(102, 96, 20, 0, Math.PI * 2);
      ctx.fill();
      ctx.strokeStyle = code === -4 ? "#5bffae" : "#ff6049";
      ctx.lineWidth = 5;
      ctx.lineCap = "round";
      ctx.beginPath();
      if (code === -4) {
        ctx.moveTo(91, 96);
        ctx.lineTo(99, 104);
        ctx.lineTo(113, 88);
      } else {
        ctx.moveTo(94, 88);
        ctx.lineTo(110, 104);
        ctx.moveTo(94, 104);
        ctx.lineTo(110, 88);
      }
      ctx.stroke();
    }
    const map = new T.CanvasTexture(texture);
    map.colorSpace = T.SRGBColorSpace;
    map.anisotropy = 4;
    const mat = new T.MeshBasicMaterial({
      map,
      depthTest: code !== -4 && code !== -5,
      transparent: true,
      depthWrite: false,
    });
    cache.set(key, mat);
    return mat;
  }
  let tiles = [],
    w,
    h,
    grass,
    hover = -1,
    impactTime = -5;
  let audioAt = -5,
    targetPixels = 0,
    renderScale = 1;
  function resize() {
    if (!w) return;
    const { clientWidth: x, clientHeight: y } = canvas;
    const ratio = targetPixels
      ? Math.min(3, targetPixels / Math.max(x, y))
      : Math.min(devicePixelRatio, 2);
    renderer.setPixelRatio(ratio * renderScale);
    renderer.setSize(x, y, false);
    camera.aspect = x / y;
    const size = Math.max((w * 1.48) / camera.aspect, h * 1.36);
    controls.resize(size, Math.max(w, h));
    controls.update(performance.now());
  }
  function suspend() {
    const saved = { w, h, grass, board, tiles, impactTime };
    return () => {
      board = saved.board;
      setup(saved.w, saved.h, saved.grass);
      impactTime = saved.impactTime;
      tiles.forEach((tile, i) => {
        tile.userData = saved.tiles[i].userData;
        if (board.cell(i) === -2) flags.toggle(i, true);
      });
    };
  }
  function outline(index, r) {
    const p = tiles[index].position;
    const a = new T.Vector3(p.x - r, p.y + r, 0.06).project(camera);
    const b = new T.Vector3(p.x + r, p.y - r, 0.06).project(camera);
    const w = canvas.clientWidth / 2,
      h = canvas.clientHeight / 2;
    return {
      x: (a.x + 1) * w,
      y: (1 - a.y) * h,
      width: (b.x - a.x) * w,
      height: (a.y - b.y) * h,
    };
  }
  function setup(cols, rows, meadow, lessonBoard) {
    controls.train(Boolean(lessonBoard));
    if (lessonBoard) board = lessonBoard;
    impactTime = -5;
    w = cols;
    h = rows;
    grass = meadow;
    controls.reset();
    tracking = false;
    hover = -1;
    for (const mesh of tiles) scene.remove(mesh);
    tiles = Array.from({ length: w * h }, (_, i) => {
      const tile = new T.Mesh(geometry, material(-1, false));
      tile.position.set(
        (i % w) - (w - 1) * 0.5,
        (h - 1) * 0.5 - Math.floor(i / w),
        0.1,
      );
      tile.userData.code = board.cell(i);
      scene.add(tile);
      return tile;
    });
    flags.reset(grass);
    terrain.setup(w, h, grass);
    // После выхода из обучения восстанавливается и партия, где часть мин уже отмечена.
    const marked = tiles.reduce(
      (count, _, i) => count + Number(tiles[i].userData.code === -2),
      0,
    );
    landscape.setup(w, h, grass, board.left() + marked);
    const ext = Math.max(w, h) * 1.7;
    sun.position.set(-ext, -ext * 0.45, ext * 1.7);
    Object.assign(sun.shadow.camera, {
      left: -ext,
      right: ext,
      top: ext,
      bottom: -ext,
      near: 0.1,
      far: ext * 5,
    });
    sun.shadow.camera.updateProjectionMatrix();
    sun.shadow.normalBias = 0.025;
    env.setup(grass, w, h);
    resize();
    if (lessonBoard) controls.update(performance.now());
  }
  const cursor = new T.Vector2();
  let tracking = false;
  canvas.addEventListener("pointerleave", () => {
    tracking = false;
    hover = -1;
  });
  function pick(event) {
    const box = canvas.getBoundingClientRect();
    cursor.set(
      (2 * (event.clientX - box.left)) / box.width - 1,
      1 - (2 * (event.clientY - box.top)) / box.height,
    );
    tracking = true;
    return locate();
  }
  const hitPoint = new T.Vector3();
  function locate() {
    ray.setFromCamera(cursor, camera);
    const point = ray.ray.intersectPlane(plane, hitPoint);
    if (!point) return (hover = -1);
    if (grass === 0) {
      const { x, y, z } = ray.ray.direction;
      const cargo = board.pickCargo(point.x, point.y, x / z, y / z);
      if (cargo >= 0) return (hover = cargo);
    }
    const x = Math.floor(point.x + w / 2),
      y = Math.floor(h / 2 - point.y);
    hover = x >= 0 && x < w && y >= 0 && y < h ? y * w + x : -1;
    return hover;
  }
  function impact(index, boom, mark = false) {
    if (mark) flags.toggle(index, board.cell(index) === -2);
    impactTime = performance.now() / 1000;
    audioAt = impactTime;
    if (boom)
      tiles.forEach((tile, i) => {
        const delay = board.ignition(i);
        if (delay >= 0) tile.userData.ignition = impactTime + delay / 1000;
        if (delay > 0) tile.userData.due = impactTime + delay / 1000;
      });
    const p = tiles[index].position;
    const finished = board.result();
    env.impact(p.x, p.y, boom);
    for (let i = 0; i < tiles.length; i++) {
      // Модель меняется только при ходе. Сроки анимации остаются покадровыми.
      const data = tiles[i].userData;
      data.code = board.cell(i);
      if (finished) {
        data.found = Boolean(board.found(i));
        data.wrong = data.code === -2 && !data.found;
      }
      if ((data.code >= 0 || data.found) && !data.open) {
        data.open = impactTime + tiles[i].position.distanceTo(p) * 0.055;
      }
    }
  }
  function frame(ms) {
    const t = ms / 1000;
    if (!w || ms - lastDraw < interval - 0.75) return;
    lastDraw = ms;
    controls.update(ms);
    const age = t - impactTime;
    const shock =
      shake && board.result() < 0 && age > 0 && age < 3
        ? (1 - Math.exp(-20 * age)) * Math.exp(-1.65 * age)
        : 0;
    const zoom = 1 - 0.17 * shock;
    if (camera.zoom !== zoom) {
      camera.zoom = zoom;
      camera.updateProjectionMatrix();
    }
    // После зума камера продолжает двигаться даже при неподвижном курсоре.
    if (tracking) locate();
    const labelAngle = Math.atan2(
      camera.matrixWorld.elements[1],
      camera.matrixWorld.elements[0],
    );
    const result = board.result();
    tiles.forEach((tile, i) => {
      const delay = tile.userData.open;
      const due = tile.userData.due;
      const code = t < delay || t < due ? -1 : tile.userData.code;
      if (due && t >= due) {
        const { x, y } = tile.position;
        const intensity = Math.min(1, age / 4);
        env.erupt(x, y, due, 0.34 + 0.53 * intensity);
        if (t - audioAt > 0.105) {
          cascade(intensity);
          audioAt = t;
        }
        delete tile.userData.due;
      }
      const hot = hover === i && !result && code < 0;
      const u = delay
        ? Math.min(1, Math.max(0, (t - delay) / (grass >= 3 ? 0.84 : 0.44)))
        : 0;
      tile.userData.numbered = code > 0;
      tile.userData.progress = u * u * (3 - 2 * u);
      const angle = hot || code === -1 ? 0 : labelAngle;
      if (tile.rotation.z !== angle) tile.rotation.z = angle;
      if (code === -2 && result) {
        tile.visible = true;
        tile.material = material(tile.userData.found ? -4 : -5, false);
        tile.position.z = 0.13;
        tile.renderOrder = 5;
        return;
      }
      tile.visible = hot || (code > 0 && u > 0.58);
      if (tile.visible) tile.material = material(code, hot);
      tile.position.z =
        hot && grass === 0 ? 0.012 : hot && grass >= 3 ? 0.15 : 0.04;
    });
    flags.update(t, tiles, grass);
    landscape.update(t, tiles);
    terrain.update(t, tiles);
    env.update(t, tiles);
    renderer.render(scene, camera);
  }
  new ResizeObserver(resize).observe(canvas);
  renderer.setAnimationLoop(frame);
  function settings(options) {
    shake = options.shake;
    interval = +options.fps ? 1000 / +options.fps : 0;
    renderer.shadowMap.enabled = options.shadow;
    sun.castShadow = options.shadow;
    scene.traverse((obj) => {
      if (obj.material) obj.material.needsUpdate = true;
    });
    targetPixels = Number(options.pixels);
    renderScale = Number(options.quality);
    resize();
  }
  return { setup, pick, impact, controls, settings, suspend, outline };
}
