// Непрерывная поверхность клеток WebGL. Карта раскрытия хранит прогресс каждого участка.
import { embers } from "./embers.js";
import * as T from "./three.module.min.js";
const [noise, ocean, soil, plume, surfaces, steppe] = await Promise.all(
  ["noise", "ocean", "panel", "plume", "surfaces", "steppe"].map(async (file) =>
    (await fetch("./" + file + ".glsl")).text(),
  ),
);
const vertexShader = `
 varying vec2 loc; varying vec3 toEye;
 void main(){loc=uv;toEye=cameraPosition-(modelMatrix*vec4(position,1.)).xyz;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}
`;
/** Создаёт общую плоскость и сетку. Возвращает контроллер анимации каждой клетки. */
export function surface(scene) {
  const uniforms = {
    clock: { value: 0 },
    theme: { value: 0 },
    grid: { value: new T.Vector2() },
    stateMap: { value: null },
  };
  const updateEmbers = embers(scene, uniforms, noise + "\n" + plume);
  const material = new T.ShaderMaterial({
    uniforms,
    vertexShader: `
 varying vec2 loc; varying vec3 toEye;
 uniform float theme;
 uniform vec2 grid;
 uniform sampler2D stateMap;
 ${noise}
 void main(){
    loc=uv;
    vec3 point=position;
    vec2 p=uv*grid;
    vec2 q=fract(p)-.5;
    vec4 data=texture2D(stateMap,vec2(uv.x,1.-uv.y));
    if(data.g>.5){
        float r=length(q);
        float lip=1.-smoothstep(.0,.14,abs(r-.36));
        point.z=-.15*(1.-smoothstep(.1,.36,r))+lip*(.07+.065*hash2(p));
    }else if(theme>2.5 && theme<3.5){
        float phase=hash2(floor(p))*6.;
        float crest=.06+.085*sin(5.*q.y+phase);
        float slope=1.-abs(q.x-crest)/(q.x>crest?.5-crest:.5+crest);
        float front=smoothstep(-.04,.32,q.x+.69-1.38*max(data.r,data.g));
        point.z=(.29+.04*sin(phase))*slope*(1.-4.*q.y*q.y)*front;
    }
    toEye=cameraPosition-(modelMatrix*vec4(point,1.)).xyz;
    gl_Position=projectionMatrix*modelViewMatrix*vec4(point,1.);
 }`,
    fragmentShader: `
 varying vec2 loc; varying vec3 toEye;
 uniform float clock,theme;
 uniform vec2 grid;
 uniform sampler2D stateMap;
 ${noise}
 ${surfaces}
  ${steppe}
  ${soil.replace("vec4 shade", "vec4 soil")}
 void main(){
 vec2 p=(loc-.5)*grid;
 vec2 a=abs(fract(loc*grid)-.5);
 float edge=max(a.x,a.y);
 vec4 status=texture2D(stateMap,vec2(loc.x,1.-loc.y));
 float u=status.g>.5?-1.:status.r;
 vec2 local=loc*grid;
 vec3 eye=normalize(toEye);
 vec3 rgb=soil(local,clock,vec3(1.),.55,eye).rgb;
 if(status.g>.5){
    rgb=crater(local,clock);
 }else if(theme<.5){
    rgb=soil(local,clock,vec3(1.),.26,eye).rgb;
 }else if(theme>3.5){
    rgb=grasslandTile(local,clock,status.r,status.b);
 }else if(theme>2.5){
    rgb=soil(local,clock,vec3(status.b,0.,max(status.r,status.g)),.12,eye).rgb;
 }else if(theme>1.5){
    rgb=soil(local,clock,vec3(0.,0.,max(status.r,status.g)),.82,eye).rgb;
 }
 float thickness=max(.024,.95*max(fwidth(p.x),fwidth(p.y)));
 if(edge>.5-thickness)rgb=vec3(.016,.018,.012);
 if(edge>.5-thickness*.45)rgb=vec3(.52,.32,.098);
 if(min(a.x,a.y)>.46)rgb=vec3(.88,.67,.28);
 gl_FragColor=vec4(rgb,1.);
 #include <colorspace_fragment>
 }`,
  });
  const plane = new T.Mesh(new T.PlaneGeometry(), material);
  const bg = new T.Mesh(
    new T.PlaneGeometry(),
    new T.ShaderMaterial({
      uniforms,
      vertexShader,
      fragmentShader: `
  varying vec2 loc; varying vec3 toEye;
  uniform float clock,theme;
  ${noise}
  ${ocean.replace("vec4 shade", "vec4 sea")}
  ${surfaces}
  ${steppe}
  ${soil.replace("vec4 shade", "vec4 soil")}
  void main(){
    vec2 p=(loc-.5)*90.;
    vec3 eye=normalize(toEye);
    if(theme<.5)gl_FragColor=sea(p,clock,vec3(0.),0.,eye);
    else if(theme<1.5)gl_FragColor=soil(p,clock,vec3(1.),.69,eye);
    else if(theme<2.5) gl_FragColor=soil(p,clock,vec3(.14,.25,.46),.96,eye);
    else if(theme>3.5)gl_FragColor=prairie(p,clock);
    else gl_FragColor=soil(p,clock,vec3(.82,.69,.53),.16,eye);
    #include <colorspace_fragment>
  }`,
    }),
  );
  const shadows = new T.Mesh(
    bg.geometry,
    new T.ShadowMaterial({ opacity: 0.44 }),
  );
  shadows.receiveShadow = true;
  scene.add(bg, shadows);
  scene.add(plane);
  // Над травой сетка должна оставаться читаемой даже при сильном порыве.
  const rails = new T.InstancedMesh(
    new T.BoxGeometry(),
    new T.MeshBasicMaterial({ color: 0x41280d }),
    72,
  );
  rails.frustumCulled = false;
  scene.add(rails);
  const pose = new T.Object3D();
  const haze = new T.InstancedMesh(
    new T.PlaneGeometry(),
    new T.ShaderMaterial({
      uniforms,
      transparent: true,
      depthWrite: false,
      vertexShader: `varying vec2 coords;varying vec3 shadeData;
    void main(){coords=uv*2.-1.;shadeData=instanceColor;gl_Position=projectionMatrix*modelViewMatrix*instanceMatrix*vec4(position,1.);}`,
      fragmentShader: `uniform float clock,theme;varying vec2 coords;varying vec3 shadeData;
    ${noise}
    ${plume}
    void main(){
      gl_FragColor=shade(coords+vec2(theme>2.5?4.:8.,0.),clock,shadeData,shadeData.z);
      #include <colorspace_fragment>
    }`,
    }),
    3600,
  );
  haze.frustumCulled = false;
  haze.visible = false;
  scene.add(haze);
  let map;
  function setup(w, h, theme) {
    uniforms.grid.value.set(w, h);
    rails.visible = theme === 1 || theme === 4;
    rails.count = 0;
    for (let i = 0; i <= w; i++)
      rails.setMatrixAt(
        rails.count++,
        new T.Matrix4()
          .makeScale(0.037, h, 0.01)
          .setPosition(i - w / 2, 0, 0.199),
      );
    for (let i = 0; i <= h; i++)
      rails.setMatrixAt(
        rails.count++,
        new T.Matrix4()
          .makeScale(w, 0.037, 0.01)
          .setPosition(0, i - h / 2, 0.199),
      );
    rails.instanceMatrix.needsUpdate = true;
    uniforms.theme.value = theme;
    // Узлы на границах клеток остаются на нулевой высоте при любом прогрессе.
    const steps = w * h > 480 ? 6 : 10;
    plane.geometry.dispose();
    plane.geometry = new T.PlaneGeometry(1, 1, steps * w, steps * h);
    plane.scale.set(w, h, 1);
    const unit = Math.max(w, h) / 9;
    bg.scale.set(90 * unit, 90 * unit, 1);
    bg.position.z = -0.29 * unit;
    shadows.scale.copy(bg.scale);
    shadows.position.z = bg.position.z + 0.001;
    map?.dispose();
    map = new T.DataTexture(new Uint8Array(w * h * 4), w, h, T.RGBAFormat);
    map.needsUpdate = true;
    uniforms.stateMap.value = map;
  }
  function update(t, tiles) {
    uniforms.clock.value = t;
    updateEmbers(t, tiles);
    haze.count = 0;
    const bytes = map.image.data;
    let dirty = false;
    tiles.forEach((tile, i) => {
      const u = tile.userData.progress;
      const offset = i * 4;
      const reveal = Math.round(u * 255);
      const blast = tile.userData.ignition <= t ? 255 : 0;
      const number = tile.userData.numbered ? 255 : 0;
      if (
        bytes[offset] !== reveal ||
        bytes[offset + 1] !== blast ||
        bytes[offset + 2] !== number
      ) {
        bytes[offset] = reveal;
        bytes[offset + 1] = blast;
        bytes[offset + 2] = number;
        dirty = true;
      }
      if (uniforms.theme.value >= 2 && u > 0 && u < 1) {
        const sand = uniforms.theme.value >= 3;
        for (let k = 0; k < 3; k++) {
          let a = k * 2.094 + i;
          pose.position.set(
            tile.position.x +
              (sand ? 1.75 * u - 0.6 : Math.sin(a) * u * 0.6 + u * 0.27),
            tile.position.y + (sand ? (k - 1) * 0.29 : Math.cos(a) * u * 0.6),
            0.12 + (sand ? 0.48 : 0.28) * Math.sin(u * Math.PI),
          );
          pose.scale.set(0.54 + 0.7 * u, 0.66, 1);
          pose.updateMatrix();
          haze.setMatrixAt(haze.count, pose.matrix);
          haze.setColorAt(
            haze.count++,
            new T.Color((i % 11) / 11, k * 0.24, 0.66 * Math.sin(u * Math.PI)),
          );
        }
      }
    });
    haze.visible = haze.count > 0;
    if (haze.count) {
      haze.instanceMatrix.needsUpdate = true;
      haze.instanceColor.needsUpdate = true;
    }
    if (dirty) map.needsUpdate = true;
  }
  return {
    setup,
    update,
  };
}
/** Добавляет полупрозрачный фронт пламени и дыма над местом подрыва. */
export function fireball(scene, count = 24) {
  const cloud = new T.Group();
  const geo = new T.PlaneGeometry();
  for (let i = 0; i < count; i++) {
    const material = new T.ShaderMaterial({
      transparent: true,
      depthWrite: false,
      uniforms: { clock: { value: 0 }, seed: { value: i / count } },
      vertexShader,
      fragmentShader: `
 varying vec2 loc; varying vec3 toEye;
 uniform float clock,seed;
 ${noise}
 ${plume}
 void main(){
 gl_FragColor=shade(loc*2.-1.,clock,vec3(seed,fract(seed*17.),clamp(1.4-clock*1.62-seed*.43,0.,1.)),.75*pow(max(0.,1.-clock/2.6),2.));
 #include <colorspace_fragment>
 }`,
    });
    cloud.add(new T.Mesh(geo, material));
  }
  scene.add(cloud);
  return (x, y, t, scale = 1) => {
    cloud.position.set(x, y, 0);
    cloud.scale.setScalar(scale);
    cloud.visible = t >= 0 && t < 2.6;
    if (!cloud.visible) return;
    cloud.children.forEach((p, i) => {
      const r = Math.sqrt(t) * (0.32 + (i % 7) * 0.25);
      p.position.set(
        r * Math.cos(i * 2.4) + t * t * 0.48,
        r * Math.sin(i * 2.4),
        0.5 + t * (0.64 + i * 0.032),
      );
      p.scale.setScalar(0.46 + Math.sqrt(t) * 1.95);
      p.material.uniforms.clock.value = t;
    });
  };
}
