// Общий грунт поля. Уровень выбирает подложку, отмель, почву или снежный покров.
vec4 shade(vec2 p,float t,vec3 tint,float state,vec3 eye) {
    if(state>.32 && state<.34)return vec4(crater(p,t),1.);
    float rock=layers(p*3.7);
    float grain=valueAt(p*83.);
    float flecks=valueAt(p*31.);
    // Отражённый свет на мокром дереве и льду. Шероховатая земля остаётся матовой.
    vec3 ray=reflect(-eye,normalize(vec3(.07*(grain-.5),.19*(rock-.5),1.)));
    float rim=pow(1.-clamp(eye.z,0.,1.),3.);
    float sunDot=clamp(dot(ray,normalize(vec3(-.52,-.48,.71))),0.,1.);
    vec3 sheen=vec3(.32,.64,.93)*rim+vec3(1.,.84,.57)*pow(sunDot,52.);
    vec3 glaze=vec3(.06,.16,.24)*smoothstep(.66,.97,ray.z)+sheen*.5;
    if(state>.34 && state<.49)return vec4(carved(p,rock,grain,tint.r),1.);
    if(state>.215 && state<.32)return vec4(timber(p)+sheen*(.09+.27*rock)+glaze*.11,1.);
    if(state>.57 && state<.625)return vec4((frozen(p,grain)+glaze*(.4+.55*rock)),1.);
    if(state>.105 && state<.21){
        if(state<.14){
            float front=fract(p.x)-1.38*tint.b+.19+.26*(rock-.5)+.078*(grain-.5);
            float dust=exp(-abs(front)*16.);
            vec3 cover=duneColor(p,t,rock,grain);
            if(front>.25)return vec4(cover,1.);
            return vec4(mix(carved(p,rock,grain,tint.r),cover,smoothstep(-.028,.035,front))+dust*vec3(.44,.22,.07),1.);
        }
        float hills=layers(p*.34);
        float arc=p.y*2.5+p.x*.86+sin(p.x*.84+hills*5.)*.87+3.*hills;
        float ripple=sin(arc*12.+1.4*rock-t*.59);
        float drift=smoothstep(.24,.81,hills+.073*sin(arc-t*.19));
        vec3 sand=mix(vec3(.51,.208,.059),vec3(.97,.64,.291),drift);
        sand*=.79+.19*grain+.042*ripple+.094*rock;
        sand+=.055*pow(max(0.,sin(arc*1.9-t*.38)),9.);

        return vec4(sand*tint,1.);
    }
    if(state<.1) {
        float halo=exp(-.32*dot(p,p));
        return vec4(vec3(.008,.019,.031)*(.64+.72*halo+.12*rock+.05*grain),1.);
    }
    if(state>.63 && state<.78){
        float rows=sin(13.*p.x+layers(p*.12)*8.)*.06;
        return vec4(mix(vec3(.045,.083,.008),vec3(.38,.46,.054),rock+rows)*(.65+grain*.44),1.);
    }
    if(state>.79) {
        float drift=layers(p*vec2(2.,4.)+rock*.7);
        float ice=smoothstep(.23,.75,.65*drift+.35*rock);
        vec3 snow=mix(vec3(.32,.54,.78),vec3(.89,.97,1.),ice);
        snow*=.87+.16*grain+.09*flecks;
        snow+=smoothstep(.87,1.,grain)*(.25+1.7*pow(max(0.,sin(dot(ray.xy,vec2(28.,37.))+p.x*11.+t*.9)),8.));
        if(state<.87){
            vec2 local=fract(p)-.5;
            float front=length(local*vec2(1.,.83))+.11-.93*tint.b+.18*(rock-.5)+.047*(grain-.5);
            float rim=exp(-abs(front)*33.);
            return vec4(mix((frozen(p,grain)+glaze*(.4+.55*rock)),snow,smoothstep(-.012,.014,front))+rim*vec3(.32,.42,.47),1.);
        }
        return vec4(snow*tint,1.);
    }
    vec3 lo=state<.35?vec3(.27,.131,.043):vec3(.066,.026,.013);
    vec3 hi=state<.35?vec3(.84,.64,.32):vec3(.29,.153,.068);
    vec3 earth=mix(lo,hi,clamp(rock*.73+flecks*.42,0.,1.))*(.67+.53*grain);
    earth*=.8+.26*smoothstep(.24,.3,flecks);
    earth+=vec3(.16,.13,.09)*smoothstep(.73,.86,flecks);
    return vec4(earth*tint,1.);
}
