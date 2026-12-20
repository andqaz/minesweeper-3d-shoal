// Гербы миров в локальных координатах полотна. Общий код для Unreal и WebGL.
float stitch(vec2 p, vec2 a, vec2 b, float width){
    vec2 v=b-a;
    return 1.-smoothstep(width,width+.024,length(p-a-v*clamp(dot(p-a,v)/dot(v,v),0.,1.)));
}
vec4 shade(vec2 uv,float t,vec3 tint,float state){
    vec2 p=(uv-vec2(.45,.50))*vec2(2.46,2.);
    float x=abs(p.x), y=p.y;
    vec3 gold=vec3(1.,.59,.084);
    vec3 ivory=vec3(1.,.94,.73);
    vec3 dye;
    float emblem=0.;
    if(state>1.){
        dye=vec3(.004,.33,.47);
        float r=length(p);
        float ray=cos(16.*atan(p.y,p.x));
        emblem=1.-smoothstep(.30,.33,r);
        emblem=max(emblem,smoothstep(.54,.89,ray)*(1.-smoothstep(.34,.57,r))*smoothstep(.31,.37,r));
        if(uv.x<.13)emblem=smoothstep(.59,.81,cos(uv.y*52.+x*26.));
        dye=mix(dye,gold,emblem);
    }else if(state<.2){
        dye=vec3(.013,.021,.036);
        emblem=max(stitch(p,vec2(-.46,.2),vec2(.46,.60),.052),stitch(p,vec2(.46,.2),vec2(-.46,.60),.052));
        emblem=max(emblem,1.-smoothstep(.37,.40,length((p+vec2(0.,.20))*vec2(.94,1.04))));
        if(x<.225&&y>.03&&y<.28)emblem=1.;
        if(length(vec2(x-.165,y+.20))<.111||length(vec2(x,y+.02))<.056)emblem=0.;
        dye=mix(dye,ivory,emblem);
    }else if(state<.5){
        dye=vec3(.72,.033,.012);
        emblem=stitch(p,vec2(0.,-.48),vec2(0.,.64),.036);
        for(int i=0;i<3;i++){
            float h=-.24+.29*float(i);
            emblem=max(emblem,stitch(vec2(x,y),vec2(.09,h+.12),vec2(.32,h-.115),.081));
        }
        dye=mix(dye,gold,emblem);
    }else if(state<.75){
        dye=vec3(.014,.136,.53);
        for(int i=0;i<6;i++){
            float a=float(i)*1.04719755;
            vec2 q=vec2(p.x*cos(a)+p.y*sin(a),abs(-p.x*sin(a)+p.y*cos(a)));
            emblem=max(emblem,stitch(q,vec2(0.,0.),vec2(.67,0.),.041));
            emblem=max(emblem,stitch(q,vec2(.34,0.),vec2(.48,.16),.036));
        }
        dye=mix(dye,vec3(.82,.98,1.),emblem);
    }else{
        dye=vec3(.007,.206,.22);
        emblem=1.-smoothstep(.05,.08,abs(length((p+vec2(0.,.34))*vec2(1.17,1.))-.24));
        emblem=max(emblem,stitch(p,vec2(-.37,.0),vec2(.37,.0),.067));
        emblem=max(emblem,stitch(p,vec2(0.,-.073),vec2(0.,.59),.073));
        dye=mix(dye,gold,emblem);
    }
    float seam=min(uv.y,1.-uv.y);
    if(seam<.082||uv.x<.039||uv.x>.96)dye=state<.2?vec3(.93,.062,.017):gold;
    if(abs(seam-.097)<.009&&fract(uv.x*25.)<.56)dye=ivory;
    return vec4(dye*(.92+.1*valueAt(uv*147.)),1.);
}
