// Локальный рельеф открытых клеток. Символы на песчанике декоративные.
float cutLine(vec2 p,vec2 a,vec2 b){
    vec2 v=b-a;
    return length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.));
}
float engraving(vec2 q,float id){
    float d;
    if(id<1.){
        d=abs(length((q+vec2(0.,.32))*vec2(1.2,1.))-.24);
        d=min(d,cutLine(q,vec2(-.36,0.),vec2(.36,0.)));
        d=min(d,cutLine(q,vec2(0.,-.08),vec2(0.,.63)));
    }else if(id<2.){
        d=abs(length((q+vec2(0.,.1))*vec2(1.,1.75))-.54);
        d=min(d,length(q+vec2(0.,.1))-.095);
        d=min(d,cutLine(q,vec2(.16,.13),vec2(-.16,.6)));
        d=min(d,cutLine(q,vec2(-.46,-.44),vec2(.42,-.57)));
    }else if(id<3.){
        d=abs(length(q)-.46);
        d=min(d,length(q)-.08);
    }else{
        d=min(cutLine(q,vec2(0.,-.55),vec2(0.,.6)),cutLine(q,vec2(-.4,.58),vec2(.4,.58)));
        d=min(d,cutLine(vec2(abs(q.x),q.y),vec2(.41,-.5),vec2(.0,.17)));
    }
    return 1.-smoothstep(.049,.099,d);
}
// Смещённый гребень делит насыпь на пологий и крутой склоны.
vec3 duneColor(vec2 p,float t,float rock,float grain){
    vec2 q=fract(p)-.5;
    float seed=hash2(floor(p));
    float crest=q.x-.085*sin(q.y*5.+seed*6.)-.06;
    float ridge=smoothstep(-.035,.055,crest+.032*(rock-.5));
    float light=.93-.49*ridge+.42*q.y-.65*dot(q,q);
    float wave=sin(96.*(q.x+.48*q.y*q.y)+rock*7.+seed*9.-t*.65);
    vec3 color=mix(vec3(.235,.054,.009),vec3(1.,.544,.124),clamp(light,0.,1.));
    color*=.81+.22*grain+.125*rock+.046*wave;
    return color+vec3(.22,.134,.052)*exp(-abs(crest)*49.);
}
vec3 carved(vec2 p,float rock,float grain,float numbered){
    vec2 local=fract(p)-.5;
    vec2 a=abs(local);
    float edge=max(a.x,a.y);
    float h=hash2(floor(p));
    vec3 stone=vec3(.94,.796,.514)*(.78+.11*h+.16*rock+.077*grain);
    stone*=1.-.77*smoothstep(.425,.485,edge);
    vec3 inlay=vec3(.019,.137,.131);
    if(abs(edge-.404)<.019)stone=inlay;
    if(abs(edge-.367)<.009)stone*=.46;
    float id=floor(h*4.);
    vec2 q=vec2(local.x,-local.y)*2.12;
    if(numbered>.5){
        if(a.x<.193||a.y<.193)return stone;
        q=(a-.278)*8.9;
    }
    else {
        // Песок стёр края резьбы. Рисунок износа закреплён на плите и не мерцает при движении.
        float pits=valueAt(p*24.6);
        float wear=smoothstep(.29,.73,.48*pits+.32*grain+.2*rock);
        vec2 worn=q+vec2(pits-.5,grain-.5)*.046;
        float depth=(1.-.92*wear)*(.85+.15*h);
        float recess=engraving(worn,id);
        float lip=max(0.,engraving(worn-vec2(.013,.031),id)-recess);
        return stone*(1.+.12*lip*depth-recess*depth*vec3(.38,.46,.54));
    }
    float mark=engraving(q,id);
    stone+=vec3(.29,.24,.13)*engraving(q-vec2(.02,.066),id);
    return mix(stone,inlay*.56,mark);
}
// Радиальная осыпь с обугленным дном и тлеющими трещинами в стенках.
vec3 crater(vec2 p,float t){
    vec2 q=fract(p)-.5;
    float ash=layers(p*13.);
    float r=length(q)+.082*(ash-.5);
    float wall=smoothstep(.12,.38,r);
    float lip=exp(-abs(r-.37)*36.);
    float rubble=valueAt(p*53.);
    float cracks=exp(-abs(ash-.49)*61.);
    float glow=cracks*(.53+.23*sin(4.*t+17.*rubble))*exp(-abs(r-.24)*10.);
    vec3 coal=mix(vec3(.006,.003,.003),vec3(.112,.054,.026),wall)*(ash+.42*rubble);
    return coal+vec3(.133,.074,.034)*lip+vec3(2.8,.34,.012)*glow;
}
vec3 timber(vec2 p){
    vec2 uv=fract(p);
    float plank=floor(uv.y*4.);
    float y=fract(uv.y*4.);
    float h=hash2(floor(p)+plank*.41);
    float grain=layers(vec2(p.x*3.,p.y*63.+sin(p.x*12.+h)*1.43));
    vec3 wood=mix(vec3(.143,.044,.013),vec3(.644,.301,.097),.45*grain+.53*h);
    wood*=.74+.47*grain;
    if(min(y,1.-y)<.041)wood*=.24;
    if(y>.94)wood+=.067;
    float pin=length(vec2(min(uv.x,1.-uv.x)-.09,(y-.5)*.25));
    if(pin<.027)wood=pin<.019?vec3(.23,.164,.098):vec3(.025,.012,.005);
    return wood;
}
vec3 frozen(vec2 p,float grain){
    vec2 a=abs(fract(p)-.5);
    float cracks=abs(layers(p*4.7)-.51);
    vec3 ice=mix(vec3(.012,.076,.125),vec3(.074,.27,.373),layers(p*2.3));
    ice+=.18*exp(-cracks*144.)+.036*grain;
    return ice+vec3(.21,.32,.36)*smoothstep(.385,.51,max(a.x,a.y)+.048*grain);
}
