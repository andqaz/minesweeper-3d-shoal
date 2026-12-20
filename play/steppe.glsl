// Дневная степь для WebGL. Общие функции шума из noise.glsl
// связывают выгоревшие пятна с полосами колышущегося на ветру ковыля.
vec4 prairie(vec2 p,float t) {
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

// Солнцеголовая фигура, козерог и лошадь по мотивам Тамгалы.
// Считаем расстояние до борозды только для пустых открытых плит.
float rockArt(vec2 q,float seed) {
    vec2 p=q*100.;
    if(seed>.5)p.x=-p.x;
    float id=floor(fract(seed*2.)*3.);
    float d;
    if(id<1.){
        p.x=abs(p.x);
        vec2 head=p-vec2(0,17);
        float a=atan(head.y,head.x);
        d=abs(length(head)-8.);
        if(cos(12.*a)>.78)d=min(d,abs(length(head)-13.)-1.);
        d=min(d,cutLine(p,vec2(0,8),vec2(0,-14))-1.);
        d=min(d,cutLine(p,vec2(0,1),vec2(14,-4)));
        d=min(d,cutLine(p,vec2(14,-4),vec2(21,7)));
        return min(d,cutLine(p,vec2(0,-12),vec2(16,-28)));
    }
    d=cutLine(p,vec2(-14,0),vec2(11,1))-3.;
    d=min(d,cutLine(p,vec2(10,0),vec2(18,14))-1.6);
    d=min(d,cutLine(p,vec2(17,14),vec2(27,11))-1.);
    d=min(d,cutLine(p,vec2(-16,1),vec2(-23,-6)));
    d=min(d,cutLine(p,vec2(-23,-6),vec2(-19,-20)));
    d=min(d,cutLine(p,vec2(-12,-2),vec2(-1,-20)));
    d=min(d,cutLine(p,vec2(8,-2),vec2(12,-22)));
    d=min(d,cutLine(p,vec2(12,-2),vec2(24,-9)));
    if(id<2.){
        if(p.y>15.)d=min(d,abs(length(p-vec2(0,12))-18.));
        d=min(d,cutLine(p,vec2(15,13),vec2(0,23)));
        return min(d,cutLine(p,vec2(-15,1),vec2(-22,7)));
    }
    d=min(d,cutLine(p,vec2(-14,1),vec2(-30,-10)));
    d=min(d,cutLine(p,vec2(-30,-10),vec2(-31,-24)));
    return min(d,cutLine(p,vec2(18,14),vec2(15,20)));
}
vec3 grasslandTile(vec2 p,float t,float progress,float number) {
    vec2 q=fract(p)-.5;
    float seed=hash2(floor(p));
    float reveal=1.-smoothstep(-.12,.12,q.x+.7-progress*1.4);
    vec3 dry=vec3(0.);
    if(reveal<1.)dry=prairie(p,t).rgb;
    if(reveal<=0.)return dry;
    float grain=valueAt(p*87.);
    float edge=max(abs(q.x),abs(q.y));
    vec3 rock=mix(vec3(.31,.19,.108),vec3(.63,.51,.34),layers(p*4.+seed*20.));
    rock*=.82+.24*grain+.12*seed;
    rock*=1.-.48*smoothstep(.42,.48,edge+.035*grain);
    if(number<.5){
        float d=rockArt(q,seed)+.7*grain;
        rock*=.33+.67*smoothstep(.96,3.3,d);
    }
    return mix(dry,rock,reveal);
}
