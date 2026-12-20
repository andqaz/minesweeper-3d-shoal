// Общая непрерывная функция шума для материалов Unreal и WebGL.
float hash2(vec2 p) {
    vec3 q = fract(vec3(p.xyx) * vec3(.1031,.1030,.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float valueAt(vec2 p) {
    vec2 f = fract(p);
    vec2 i = floor(p);
    f = f*f*(3.0-2.0*f);
    return mix(mix(hash2(i),hash2(i+vec2(1.,0.)),f.x),
               mix(hash2(i+vec2(0.,1.)),hash2(i+vec2(1.,1.)),f.x),f.y);
}
float layers(vec2 p) {
    return .53*valueAt(p)+.27*valueAt(p*2.13+7.)+.14*valueAt(p*4.4)+.06*valueAt(p*9.5);
}
