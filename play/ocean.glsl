// Высота мелких волн, отражение неба и преломлённый свет над мелководьем.
float heightAt(vec2 p, float t) {
    vec2 q=vec2(.83*p.x-.56*p.y,.56*p.x+.83*p.y);
    return .65*valueAt(p*1.6+vec2(t*.42,t*.26))+
           .19*valueAt(q*vec2(4.,6.)-vec2(t*.46,t*.77))+
           .095*valueAt(p*vec2(8.,13.)+vec2(-t,t*.81))+
           .032*valueAt(q*vec2(19.,27.)+vec2(t*1.2,t*.4));
}
vec4 shade(vec2 p,float t,vec3 tint,float state,vec3 eye) {
    float h=heightAt(p,t);
    vec2 slope=vec2(heightAt(p+vec2(.012,0.),t)-h,heightAt(p+vec2(0.,.012),t)-h)*14.;
    slope+=.055*vec2(sin(3.*p.y+t),cos(2.8*p.x-t));
    float depth=smoothstep(.16,.87,layers(p*.21+4.)+.09*h);
    vec3 bottom=mix(vec3(.012,.275,.236),vec3(.001,.025,.067),depth);
    vec2 q=p*3.+slope*.6;
    float lines=abs(layers(q+t*.24)-layers(q*1.24-t*.32));
    bottom*=.72+.47*h+(.12+.6*(1.-depth))*exp(-38.*lines);
    vec2 light=slope+vec2(.16,-.18)+p*.043;
    float sparkle=exp(-240.*dot(light,light));
    float sky=smoothstep(.04,.57,length(slope+vec2(.08,-.06)));
    vec3 water=mix(bottom,vec3(.27,.55,.71),sky*sky*.64);
    water+=vec3(1.,.92,.72)*(1.85*sparkle+.095*exp(-14.*dot(light,light)));
    // Направление отражения меняется вместе с рябью и углом камеры.
    vec3 normal=normalize(vec3(-slope*.79,1.));
    vec3 ray=reflect(-eye,normal);
    float grazing=pow(1.-clamp(dot(eye,normal),0.,1.),4.);
    vec3 skyColor=mix(vec3(.77,.87,.9),vec3(.085,.34,.65),smoothstep(.05,.95,ray.z));
    float sunDot=clamp(dot(ray,normalize(vec3(-.52,-.48,.71))),0.,1.);
    float sunPath=pow(sunDot,96.)*.44+pow(sunDot,420.)*3.2;
    water=mix(water,skyColor,.055+.65*grazing);
    water+=vec3(1.,.82,.49)*sunPath;
    float foam=smoothstep(.2,.93,state+valueAt(p*12.+t)*.29);
    if(tint.r<.5)water*=vec3(.36,.57,.71);
    return vec4(mix(water,vec3(.66,.91,.93),foam),1.);
}
