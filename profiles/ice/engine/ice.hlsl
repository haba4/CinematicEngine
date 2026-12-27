cbuffer Camera : register(b0){
    float4 origin,forward,horizontal,vertical,body,axisX,axisY,axisZ,lamp,aim,portal,grip,rings[6];
    uint4 opt;
};
Texture2D<float> cells:register(t0);
Texture2D<float> shadeMap:register(t1);
Texture2D<float4> source:register(t2);
SamplerState filtering:register(s0);
SamplerComparisonState pcf:register(s1);
static const float2 canvas=float2(1920,1080);
static const float3 cyan=float3(.083,.91,.8),gold=float3(1,.307,.055);
static const float PI=3.14159265;
#define seconds vertical.w
#define focal horizontal.w
float sq(float value){return value*value;}
float grain(float2 seed){return frac(52.982*frac(dot(seed,float2(.06711056,.00583715))));}
float noise(float2 pos){return cells.SampleLevel(filtering,(pos+.5)/1024,0);}
float tex(float2 pos){return cells.Sample(filtering,(pos+.5)/1024);}
float fbm(float2 pos){
    float total=0,amp=.52;
    [unroll]for(int oct=0;oct<5;oct++){
        float2 part=frac(pos);total+=amp*noise(floor(pos)+part*part*(3-2*part));
        pos=float2(pos.x*1.85+pos.y*1.08,pos.y*1.85-pos.x*1.08)+32.4;amp*=.51;
    }
    return total;
}
float2 jitter(){
    if(opt.w==1)return 0;
    return float2(frac(.5+(opt.z-(opt.w-1)*.5)*.618034)-.5,frac((opt.z+.5)/opt.w*5)-.5);
}
float4 project(float3 pos){
    float3 relative=pos-origin.xyz;
    float depth=dot(relative,forward.xyz);
    float2 projected=focal*float2(dot(relative,horizontal.xyz),dot(relative,vertical.xyz));
    return float4(2*(projected+jitter()*depth)/canvas,forward.w,depth);
}
float3 viewRay(float2 pixel){
    float2 centered=(pixel-canvas*.5)*float2(1,-1)-jitter();
    return forward.xyz+(horizontal.xyz*centered.x+vertical.xyz*centered.y)/focal;
}
float3 vessel(float3 pos){return body.xyz+axisX.xyz*pos.x+axisY.xyz*pos.y+axisZ.xyz*pos.z;}
float3 world(float3 pos,uint group){
    return group==1?vessel(pos):pos;
}
float4 shadowSpace(float3 pos){
    float3 from=pos-lamp.xyz-aim.xyz*.269;
    return float4(dot(from,axisZ.xyz),dot(from,cross(axisZ.xyz,aim.xyz)),.04,dot(from,aim.xyz));
}
float shadow(float3 pos){
    float4 projected=shadowSpace(pos);
    float3 local=projected.xyz/max(projected.w,.01);
    float2 uv=local.xy*float2(.5,-.5)+.5;
    return shadeMap.SampleCmpLevelZero(pcf,uv,local.z*1.004+.000008);
}
float spot(float3 pos){
    float3 ray=pos-lamp.xyz;
    float span=dot(ray,aim.xyz),width=max(.01,.151+.197*span);
    float2 transversal=float2(abs(dot(ray,axisZ.xyz))-lamp.w,dot(ray,cross(axisZ.xyz,aim.xyz)));
    float angle=dot(transversal,transversal)/sq(width);
    float intensity=.82*exp2(-1.69*angle)+.18*exp2(-.38*angle);
    return intensity*smoothstep(.258,.36,span)*exp(-abs(span)*.046)/(1+.039*span*span);
}
struct Input{float3 first:A;uint paint:PAINT;float3 second:B;uint group:GROUP;float3 third:C;uint3 normals:NORMAL;uint index:SV_VertexID;};
struct Facet{
    float4 clip:SV_POSITION;
    float3 pos:TEXCOORD0;
    float3 normal:TEXCOORD1;
    nointerpolation uint2 type:TEXCOORD2;
    float3 local:TEXCOORD3;
};
float3 corner(Input vertex){return vertex.index==0?vertex.first:vertex.index==1?vertex.second:vertex.third;}
float4 Cast(Input vertex):SV_POSITION{return shadowSpace(world(corner(vertex),vertex.group));}
Facet Draw(Input vertex){
    Facet result;result.local=corner(vertex);result.pos=world(result.local,vertex.group);result.clip=project(result.pos);
    float3 normal=cross(vertex.second-vertex.first,vertex.third-vertex.first);
    uint packed=vertex.normals[vertex.index];
    if(packed)normal=float3(packed&1023,(packed>>10)&1023,packed>>20)*(2./1023.)-1;
    normal=normal/max(.0000001,length(normal));
    result.normal=vertex.group==0?normal:world(normal,vertex.group)-world(0,vertex.group);
    result.type=uint2(vertex.paint,vertex.group);return result;
}
float4 Screen(uint index:SV_VertexID):SV_POSITION{return float4(index==2?3:-1,index==1?3:-1,.000001,1);}
float4 Sky(float4 screen:SV_POSITION):SV_TARGET{return float4(0,0,0,800);}
struct Finish {float3 base;float metal;float roughness;float relief;float3 emission;};
Finish material(uint kind,float3 swatch){
    Finish paint;
    paint.base=pow(swatch,2.2);
    paint.metal=kind==1?.91:0;
    paint.roughness=kind==1?.31:kind==2?.78:kind==3?.095:.39;
    paint.relief=kind==1?.019:kind==2?.062:kind==3?.001:.027;
    paint.emission=kind==4?swatch*6.4:kind==5?gold*5.1:0;
    return paint;
}
float3 fresnel(float3 base,float cosine){return base+(1-base)*pow(1-saturate(cosine),5);}
float3 direct(Finish paint,float3 normal,float3 eye,float3 light){
    float3 halfway=normalize(eye+light);
    float nl=saturate(dot(normal,light)),nv=max(.004,dot(normal,eye));
    float nh=saturate(dot(normal,halfway));
    float alpha=sq(paint.roughness),factor=sq(paint.roughness+1)*.125;
    float distribution=sq(alpha)/(PI*sq(1+sq(nh)*(sq(alpha)-1)));
    float visibility=.25/(lerp(nl,1,factor)*lerp(nv,1,factor));
    float3 reflectance=fresnel(lerp(.037,paint.base,paint.metal),dot(eye,halfway));
    float3 diffuse=(1-reflectance)*(1-paint.metal)*paint.base/PI;
    return nl*(diffuse+reflectance*distribution*visibility);
}
float3 roofLight(float3 pos,float3 ray,float blur){
    float2 ceiling=pos.xz+ray.xz*(5.4-pos.y)/max(.14,ray.y);
    float warp=fbm(ceiling*.36);
    float seam=abs(ceiling.y+3+1.8*sin(.48*ceiling.x)+warp*1.7);
    float slit=exp2(-sq(seam/(.42+blur*3.2)));
    float3 tint=float3(.17,.54,.76)*(.15+warp*.94)+float3(1.0,1.71,1.95)*slit*(1.26-blur);
    return lerp(float3(.012,.043,.058),tint,smoothstep(-.12,.81,ray.y));
}
float3 iceField(float3 pos,float3 normal,float3 eye,float3 base,float3 beam){
    float2 map=float2(pos.x-.61*pos.z,pos.y+.34*pos.z+.22*pos.x);
    float2 crosscut=float2(pos.z+.48*pos.x,pos.y-.51*pos.x+pos.z*.26);
    float cloud=.67*fbm(map*.72)+.33*fbm(crosscut*1.26);
    float grainIce=.57*fbm(map*9.14)+.43*fbm(crosscut*6.61);
    float2 warp=float2(cloud,fbm(map*.55+17.1));
    float depth=1.3+3.74*cloud+.18*grainIce;
    float cut=abs(.72*fbm(map*1.3+warp*.63)+.28*fbm(crosscut*.92)-.491);
    float crack=(1-smoothstep(.002,.014,cut))*smoothstep(.36,.73,grainIce);
    float layer=abs(frac(pos.y*1.93+pos.z*.23+.81*cloud+.115*grainIce+pos.x*.1)-.5);
    float sediment=(1-smoothstep(.012,.062,layer))*smoothstep(.31,.62,warp.y);
    float bubble=smoothstep(.83,.986,tex(map*92))*smoothstep(.44,.68,cloud);
    float height=saturate(.55+.090*pos.y);
    float3 ice=exp(-float3(.64,.23,.145)*depth)*base;
    float3 face=normalize(normal+.18*(float3(grainIce,tex(map*14),cloud)-.5));
    float incidence=saturate(dot(face,normalize(lamp.xyz-pos)));
    float3 key=normalize(float3(.33,.81,.52));
    float tilt=.35+.65*saturate(dot(face,key));
    float3 bloom=float3(.23,.77,.91)*sq(height)*(.04+.92*pow(saturate(cloud+.2),4));
    float opening=fbm(float2(pos.x*.155+pos.y*.065,pos.z*.13));
    float skyFlux=(.089+1.12*smoothstep(.36,.77,opening))*(.18+.95*sq(height));
    float3 result=(ice*(.036+tilt*(.09+height*.54))+bloom*(.1+.9*tilt))*skyFlux;
    result+=(crack*.279+sediment*.052+bubble*.17)*float3(.38,.81,.97)*(.039+skyFlux+beam);
    result+=beam*(.18+1.6*incidence)*(.08+ice*2.42+cloud*.16);
    result+=float3(.06,.18,.21)*pow(1-saturate(dot(face,eye)),4)*(.26+height);
    return result*(.58+.8*grainIce);
}
float4 Surface(Facet facet):SV_TARGET{
    float3 pos=facet.pos,eye=normalize(origin.xyz-pos);
    float depth=dot(pos-origin.xyz,forward.xyz);
    float3 normal=normalize(facet.normal);
    if(dot(eye,normal)<0)normal=-normal;
    uint code=facet.type.x,kind=code>>24;
    float3 swatch=float3(code>>16&255,code>>8&255,code&255)/255;
    float3 delta=lamp.xyz-pos;
    float range=max(.001,length(delta));
    float3 lampDir=delta/range;
    float3 beam=spot(pos)*(.09+.91*shadow(pos+.004*normal))*lerp(float3(1,.904,.72),float3(.36,.81,1),smoothstep(.3,14,range));
    if(kind==6)return float4(iceField(pos,normal,eye,swatch,beam*3.1),depth);
    float3 local=facet.local;
    float2 uv=float2(local.x+.54*local.z,local.y+.73*local.z);
    float3 key=normalize(float3(.33,.81,.52));
    if(kind==7){
        uv=pos.xz+float2(.41,-.55)*pos.y;
        float rock=.71*fbm(uv*3.16)+.29*fbm(pos.xy*5.4),pits=tex(uv*67);
        float seam=abs(fbm(uv*1.73+rock*.37)-.49);
        float3 granite=swatch*swatch*(.43+.88*rock+.32*pits)*(.51+.49*smoothstep(.01,.06,seam));
        float3 shine=float3(.097,.236,.31)*(.14+.98*saturate(dot(normal,key)));
        float frost=pow(saturate(normal.y),4)*smoothstep(.41,.76,rock);
        return float4(granite*(shine+beam*(.47+5*saturate(dot(normal,lampDir))))+float3(.015,.04,.051)*frost,depth);
    }
    Finish paint=material(kind,swatch);
    if(kind==4||kind==5)return float4(paint.emission,depth);
    float stain=fbm(uv*12.5),fleck=tex(uv*555),fine=tex(uv*927.7);
    float scrape=smoothstep(.69,.91,tex(uv*float2(85,1200)))*smoothstep(.51,.73,stain);
    float chip=smoothstep(.68,.79,fbm(uv*68.7+.1*stain))*smoothstep(.43,.79,stain);
    float damage=kind==0?saturate(.83*scrape+chip):0;
    paint.base=lerp(paint.base*(.77+.38*stain+.074*fleck),float3(.147,.155,.147),damage);
    paint.metal=lerp(paint.metal,.79,damage);
    paint.roughness=clamp(paint.roughness+.135*(stain-.5)+.09*(fine-.5)+.14*damage,.085,.92);
    float3 brush=float3(fleck,tex(uv*float2(92,1570)),fine)-.5;
    normal=normalize(normal+paint.relief*brush+.037*damage*float3(.1,1,.12));
    float3 mirror=reflect(-eye,normal);
    float facing=saturate(dot(eye,normal));
    float3 sky=roofLight(pos,mirror,paint.roughness);
    if(kind==3){
        float3 reflected=sky+float3(.56,.79,.92)*pow(saturate(dot(mirror,key)),105)*2.4;
        float3 tint=float3(.005,.027,.035)*(.48+.63*facing);
        float3 back=roofLight(pos,normalize(mirror+float3(.056,-.079,.018)),.25);
        float3 glass=tint+reflected*(.165+.74*pow(1-facing,4))+back*.042;
        float2 view=float2(dot(eye,axisX.xyz),dot(eye,axisY.xyz));
        float2 lens=(local.xy-rings[0].xy-view*.061)/max(.001,rings[0].w);
        float radius=length(lens);
        float iris=1-smoothstep(.52,.56,radius);
        float grooves=exp2(-sq((radius-.63)*54))+.24*exp2(-sq((radius-.72)*77));
        float3 barrel=float3(.017,.041,.05)*(.65+.28*sin(radius*84))*(1-iris);
        barrel+=float3(.046,.114,.12)*grooves+float3(.059,.108,.138)*exp2(-sq(length(lens+float2(.24,-.23))*7.6));
        float edge=(1-smoothstep(.74,.92,radius))*step(rings[0].z,abs(local.z));
        glass+=edge*barrel+float3(.02,.14,.19)*pow(1-facing,2)+beam*.071;
        return float4(glass,depth);
    }
    float3 albedo=paint.base*(1-paint.metal);
    float3 fill=albedo*float3(.088,.167,.214)*(.56+.45*normal.y);
    float3 rim=normalize(float3(-.51,.65,-.72));
    float3 light=direct(paint,normal,eye,key)*float3(2.38,2.28,2.13);
    light+=direct(paint,normal,eye,rim)*float3(.82,2.08,2.86);
    light+=direct(paint,normal,eye,lampDir)*beam*18;
    float3 beacon=vessel(float3(.47,1.212,0))-pos;
    light+=gold*.088*direct(paint,normal,eye,normalize(beacon))/(.13+dot(beacon,beacon));
    float3 reflection=sky*fresnel(lerp(.036,paint.base,paint.metal),facing)*(1-.71*paint.roughness);
    return float4(fill+light+reflection,depth);
}
float4 loadAt(float2 pixel){return source.Load(int3(clamp(int2(pixel),int2(0,0),int2(1919,1079)),0));}
float occlusion(float2 pixel,float depth,float spin){
    float radius=clamp(.27*focal/depth,9,88);
    float2 dir=float2(cos(spin),sin(spin));float block=0;
    [unroll]for(int idx=0;idx<10;idx++){
        float extent=radius*(.071+.094*idx);
        float dz=depth-loadAt(pixel+dir*extent).a;
        float radiusWorld=depth*extent/focal;
        block+=saturate((dz-.24*radiusWorld)/(.004+radiusWorld))*(1-smoothstep(.12,.75+depth*.026,dz));
        dir=float2(-.73737*dir.x-.67549*dir.y,.67549*dir.x-.73737*dir.y);
    }
    return 1-.097*block;
}
float3 transmit(float dist){return exp(-float3(.075,.037,.028)*dist);}
float3 halo(float3 center,float radius,float3 ray,float depth){
    float3 delta=center-origin.xyz;
    float lengthAlong=dot(delta,ray);
    float miss=length(delta-lengthAlong*ray)/max(radius,.0011*lengthAlong);
    float occluded=saturate(.5+(depth-lengthAlong)/(radius*2));
    return (exp2(-miss*1.67)+.054*exp2(-miss*.28))*smoothstep(0,1,lengthAlong)*occluded;
}
float4 Water(float4 screen:SV_POSITION):SV_TARGET{
    float2 pixel=screen.xy;float4 sampleValue=loadAt(pixel);
    float3 ray=viewRay(pixel);float depth=sampleValue.a*length(ray);ray=normalize(ray);
    float dither=frac(grain(pixel)+.618034*opt.z);
    float3 color=sampleValue.rgb*occlusion(pixel,sampleValue.a,6.28*dither)*transmit(depth);
    float3 water=lerp(float3(.001,.006,.011),float3(.013,.093,.142),saturate(.39+.83*ray.y));
    float3 coord=origin.xyz+ray*min(35.,depth);
    water*=.61+.72*fbm(coord.xy*.084+coord.z*.045+seconds*.009);
    color+=water*(1-transmit(depth));
    float span=dot(lamp.xyz-origin.xyz,ray);
    float first=max(0,span-16),last=min(depth,span+23);
    float3 light=0;
    if(last>first&&length(origin.xyz+ray*span-lamp.xyz)<23){
        float stepSize=(last-first)/24;
        [loop]for(int idx=0;idx<24;idx++){
            float distanceAlong=first+stepSize*(idx+dither);
            float3 pos=origin.xyz+ray*distanceAlong;
            float cone=spot(pos);
            if(cone>.001){
                float density=noise(pos.xy*1.62+pos.z*.92+seconds*.14);
                float falloff=smoothstep(.5,8,dot(pos-lamp.xyz,aim.xyz));
                float3 hue=lerp(float3(1,.93,.72),float3(.41,.79,1),falloff);
                light+=stepSize*cone*(.66+.65*density)*(.17+.83*shadow(pos))*transmit(distanceAlong)*hue;
            }
        }
    }
    color+=light*(.193+.13*sq(saturate(-dot(ray,aim.xyz))));
    [unroll]for(int side=-1;side<=1;side+=2){
        float3 head=lamp.xyz+axisZ.xyz*lamp.w*side+aim.xyz*.257;
        color+=float3(1,.88,.65)*halo(head,.148,ray,depth)*(.14+1.23*saturate(-dot(ray,aim.xyz)))*transmit(max(0,span));
    }
    color+=gold*halo(vessel(float3(.47,1.212,0)),.104,ray,depth)*.71*transmit(max(0,span));
    return float4(color,sampleValue.a);
}
uint hash(uint key){key^=key>>16;key*=0x7feb352d;key^=key>>15;key*=0x846ca68b;return key^(key>>16);}
float dice(uint seed){return float(hash(seed)&0x00ffffff)/16777216.;}
struct Particle{float4 clip:SV_POSITION;float2 uv:TEXCOORD0;float4 ink:TEXCOORD1;float depth:TEXCOORD2;};
Particle Drift(uint index:SV_VertexID,uint instance:SV_InstanceID){
    float3 random=float3(dice(instance+67),dice(instance+67001),dice(instance+133471));
    float seed=dice(instance+197513),size=.003+.013*seed*seed,alpha=.19;
    float3 pos,ink=float3(.34,.57,.65);
    float time=seconds;
    if(instance<41000){
        float scale=instance<13000?13:39;
        float3 worldPos=random*scale+float3(.076*time,.056*sin(time+seed*12)-time*(.007+.037*seed),time*.031);
        pos=origin.xyz+(frac((worldPos-origin.xyz)/scale+.5)-.5)*scale;
        float dist=length(pos-origin.xyz);
        float density=noise(pos.xz*.42+pos.y*.93);
        alpha*=(1-smoothstep(.36,.49,dist/scale))*smoothstep(.72,2.5,dist)*(.16+.77*seed)*(.32+density);
        size*=instance<13000?.54:1.16;
    }else{
        float age=frac(random.x+time*.57),side=instance%2?-1:1;
        float width=.19+.54*age,angle=random.y*2*PI+age*side*2.8;
        float radius=sqrt(random.z)*width;
        float rise=instance<43400?age*age*.85:-.12*age;
        pos=vessel(float3(-1.87-age*(3.3+2.4*body.w),-.206+sin(angle)*radius+rise,side*1.31+cos(angle)*radius));
        size=.004+seed*seed*.024;
        alpha=(.015+.134*body.w)*(1-age)*smoothstep(0,.044,age);
        ink=lerp(float3(.18,.34,.39),float3(.51,.85,.93),seed);
    }
    Particle result;
    float2 uv=float2(index==1||index==2||index==4?1:-1,index==2||index==4||index==5?1:-1);
    float4 center=project(pos);float depth=center.w;
    float width=max(size*focal,.63*depth);
    center.xy+=2*uv*width/canvas;
    if(alpha<.001||depth<.18)center=float4(2,2,0,1);
    result.clip=center;result.uv=uv;result.depth=depth;
    result.ink=float4((ink+spot(pos)*(instance<41000?1.18:.31))*transmit(max(0,depth)),alpha);
    return result;
}
float4 Dust(Particle particle):SV_TARGET{
    float block=saturate((loadAt(particle.clip.xy).a-particle.depth)*24);
    return float4(particle.ink.rgb,particle.ink.a*sq(saturate(1-dot(particle.uv,particle.uv)))*block);
}
float4 Expose(float4 screen:SV_POSITION):SV_TARGET{
    float4 color=loadAt(screen.xy);
    float spread=saturate(abs(origin.w/max(.3,color.a)-1)-.035);
    if(opt.y==0&&spread>.015){
        float3 blur=0;float2 dir=float2(1,0);
        [unroll]for(int idx=0;idx<12;idx++){
            blur+=loadAt(screen.xy+dir*sqrt((idx+.5)/12)*spread*9).rgb;
            dir=float2(-.73737*dir.x-.67549*dir.y,.67549*dir.x-.73737*dir.y);
        }
        color.rgb=lerp(color.rgb,blur/12,smoothstep(.015,.29,spread));
    }
    return float4(min(7,color.rgb),1)/opt.w;
}
float4 Grade(float4 screen:SV_POSITION):SV_TARGET{
    float2 pixel=screen.xy,offset=pixel/canvas*2-1;
    float3 color=loadAt(pixel).rgb;
    float angle=grain(pixel)*2*PI;
    float2 dir=float2(cos(angle),sin(angle));float3 glow=0;
    [loop]for(int idx=0;idx<48;idx++){
        float2 delta=dir*(1.4+.014*idx*idx);
        glow+=clamp(loadAt(pixel+delta).rgb-.43,0,1.2);
        dir=float2(-.73737*dir.x-.67549*dir.y,.67549*dir.x-.73737*dir.y);
    }
    color+=glow*.0035;
    color*=1.24*(1-.25*dot(offset,offset*float2(.76,1)));
    color=pow(saturate(color*(2.51*color+.03)/(color*(2.43*color+.59)+.14)),.455);
    color+=float3(.008,.014,.023)*(1-color);
    color+=(grain(pixel+opt.x*float2(31.14,5.12))-.5)*.017;
    return float4(color,1);
}
