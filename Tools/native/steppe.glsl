// Дневная степь для материала Unreal M_steppe. Общие функции шума из noise.glsl
// связывают выгоревшие пятна с полосами колышущегося на ветру ковыля.
vec4 shade(vec2 p,float t,vec3 tint,float state) {
    float broad = layers(p*.39);
    float tufts = layers(p*3.6+vec2(12.3,7.1));
    float dust = smoothstep(.54,.77,.57*broad+.43*tufts);
    float wind = sin(p.y*2.3+p.x*.94-t*1.5+tufts*4.);
    vec2 stems = vec2(p.x-p.y*.65+.014*wind,p.y);
    float blades = valueAt(stems*vec2(54.,17.));
    float grain = valueAt(p*94.);
    vec3 sage = mix(vec3(.159,.208,.129),vec3(.355,.396,.244),smoothstep(.23,.8,tufts));
    vec3 dry = mix(vec3(.362,.286,.148),vec3(.53,.453,.268),broad);
    vec3 grass = mix(sage,dry,dust);
    grass *= .76 + .29*blades + .18*grain + .034*wind;
    return vec4(grass,1.);
}
