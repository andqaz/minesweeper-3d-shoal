// Турбулентный фронт горения и затухающий объём сажи в координатах частицы.
vec4 shade(vec2 p,float t,vec3 tint,float state) {
    // Над обугленным основанием поднимаются четыре короткие полосы огня.
    if(p.x>18.){
        float h=.5+.5*p.y;
        float seed=tint.x*15.+tint.y*7.;
        float x=p.x-20.-h*(.35+.17*sin(t*1.6+seed+4.*h));
        vec2 drift=vec2(x*2.7+seed,h*3.3-t*.83);
        float billow=layers(drift+.83*layers(drift*1.35));
        float fade=1.-smoothstep(.15,1.,h);
        float alpha=(1.-smoothstep(.0,.42+.43*h,abs(x+.27*(billow-.5))))*fade;
        return vec4(vec3(.48,.44,.39)*(.56+.54*billow),alpha*smoothstep(.19,.72,billow)*.38);
    }
    if(p.x>14.){
        float u=p.x-16.;
        float h=.5+.5*p.y;
        float seed=tint.x*27.+tint.y*13.;
        float flicker=layers(vec2(u*6.+seed+.36*sin(5.*t+seed+h*3.),h*2.8-t*3.8));
        float heat=(flicker-.36)*1.9+.17-h;
        float alpha=smoothstep(.015,.24,heat)*(1.-smoothstep(.74,1.,h))*(1.-smoothstep(.84,1.,abs(u)));
        vec3 ember=mix(vec3(2.7,.091,.006),vec3(4.2,1.52,.092),smoothstep(.18,.75,heat));
        return vec4(ember,alpha*.87);
    }
    if(p.x>2.){
        bool sand=p.x<6.;
        p.x-=sand?4.:8.;
        vec2 wind=p*vec2(1.6,3.4)+tint.xy*19.-vec2(2.8,.33)*t;
        float cloud=layers(wind+layers(wind*.7)*2.);
        float alpha=state*smoothstep(.01,.52,.95-length(p)+.88*(cloud-.55));
        vec3 color=sand?vec3(.92,.51,.163):vec3(.74,.92,1.);
        return vec4(color*(.56+.85*cloud),alpha);
    }
    vec2 q=p*2.8+tint.xy*17.+vec2(.18,-.55)*t;
    float fog=layers(q+layers(q*.76-t*.37)*2.);
    float density=.85-length(p)+.84*(fog-.53);
    float heat=clamp(tint.z*1.7+fog*.87-.68,0.,1.);
    vec3 smoke=vec3(.037,.033,.033)*(.35+1.65*fog+.3*p.y);
    vec3 fire=vec3(3.8,.18,.008)*heat*heat+vec3(5.,2.7,.38)*pow(heat,7.);
    return vec4(smoke+fire,state*smoothstep(.0,.48,density));
}
