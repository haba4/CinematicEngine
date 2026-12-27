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
#define flow axisX.w
#define wake axisY.w
#define opening axisZ.w
#define distant portal.w
#define gateUp float3(sin(aim.w),cos(aim.w),0)
#define gateNormal float3(-cos(aim.w),sin(aim.w),0)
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
float3 gateSpace(float3 pos){float3 delta=pos-portal.xyz;return float3(delta.z,dot(delta,gateUp),dot(delta,gateNormal));}
float3 gateWorld(float3 pos){return portal.xyz+float3(0,0,pos.x)+pos.y*gateUp+pos.z*gateNormal;}
float2 rotate(float2 offset,float2 motor){return offset* motor.x+float2(-offset.y,offset.x)*motor.y;}
float3 world(float3 pos,uint group){
    if(group==0)return pos;
    if(group==1)return vessel(pos);
    if(group>=30){
        float angle=(group-30)*PI/9;
        pos.xy=rotate(pos.xy+float2(cos(angle),sin(angle))*opening*9.17,rings[5].xy);
    }else{
        float4 motor=rings[min(group-10,5)];
        pos.xy=rotate(pos.xy,motor.xy);
        pos.z+=motor.z;
    }
    return gateWorld(pos);
}
float4 shadowSpace(float3 pos){
    float3 from=pos-lamp.xyz-aim.xyz*.17;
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
    float span=dot(ray,aim.xyz),width=max(.01,.158+.254*span);
    float2 transversal=float2(abs(dot(ray,axisZ.xyz))-lamp.w,dot(ray,cross(axisZ.xyz,aim.xyz)));
    float intensity=exp2(-1.82*dot(transversal,transversal)/sq(width));
    return intensity*smoothstep(.16,.29,span)*exp2(-abs(span)*.067)/(1+.032*span*span);
}
struct Input{float3 first:A;uint paint:PAINT;float3 second:B;uint group:GROUP;float3 third:C;uint index:SV_VertexID;};
struct Facet{
    float4 clip:SV_POSITION;
    float3 pos:TEXCOORD0;
    nointerpolation float3 normal:TEXCOORD1;
    nointerpolation uint2 type:TEXCOORD2;
    float3 local:TEXCOORD3;
};
float3 corner(Input vertex){return vertex.index==0?vertex.first:vertex.index==1?vertex.second:vertex.third;}
float4 Cast(Input vertex):SV_POSITION{return shadowSpace(world(corner(vertex),vertex.group));}
Facet Draw(Input vertex){
    Facet result;result.local=corner(vertex);result.pos=world(result.local,vertex.group);result.clip=project(result.pos);
    float3 normal=cross(vertex.second-vertex.first,vertex.third-vertex.first);
    normal=normal/max(.0000001,length(normal));
    result.normal=vertex.group==0?normal:world(normal,vertex.group)-world(0,vertex.group);
    result.type=uint2(vertex.paint,vertex.group);return result;
}
float4 Screen(uint index:SV_VertexID):SV_POSITION{return float4(index==2?3:-1,index==1?3:-1,.000001,1);}
float4 Sky(float4 screen:SV_POSITION):SV_TARGET{return float4(0,0,0,800);}
float activation(float3 relative){
    float radius=length(relative.xy);
    float start=23.9+.157*abs(radius-25)+.025*abs(relative.x)+.1*max(0,20-relative.y);
    if(radius>33.05)start=41+.103*(radius-33)+.053*abs(relative.x)+.022*relative.y;
    float phase=seconds-start;
    float fade=1-.88*smoothstep(55.55,59.33,seconds+1.03*sin(radius*.147));
    return (.19+.81*fade)*smoothstep(0,1.65,phase)*(.42+1.3*exp2(-.65*sq(phase-1.72))+.13*sin(radius*.37-seconds*1.75));
}
float4 Surface(Facet facet):SV_TARGET{
    float3 pos=facet.pos,eye=origin.xyz-pos;
    float depth=dot(-eye,forward.xyz);eye=normalize(eye);
    float3 normal=facet.normal;if(dot(eye,normal)<0)normal=-normal;
    uint code=facet.type.x,kind=code>>24;
    float3 color=float3(code>>16&255,code>>8&255,code&255)/255;
    float3 relative=gateSpace(pos);float radius=length(relative.xy);
    float awaken=activation(relative);
    float3 surface=facet.local;
    float2 coords=float2(surface.x+.53*surface.z,surface.y+.81*surface.z);
    float2 scale=coords*(kind<=5?23:(kind==7?7:1.82));
    float strata=fbm(scale),pits=tex(21*scale),dust=tex(41*scale);
    float3 rough=float3(pits,tex(scale*19+11),dust)-.5;
    float spec=.19;
    if(kind<=5||kind==12){
        float scratch=tex(coords*float2(57,691));
        float chipped=smoothstep(.6,.83,scratch)*smoothstep(.45,.73,strata);
        color=lerp(color*(.69+.46*strata+.12*rough.x),float3(.19,.23,.22),chipped);
        float oxide=smoothstep(.59,.84,fbm(coords*6.1+strata*.79));
        color=lerp(color,color*float3(.62,.47,.35),oxide*.81);
        spec=kind==1?.54:kind==2?.06:.28;
        normal=normalize(normal+.069*rough);
    }else{
        float sediment=kind==7?.64+strata*.56:.32+1.22*strata;
        color*=sediment*(.57+.57*pits+.34*dust);
        float crack=abs(fbm(scale*.48+strata*.11)-.493);
        if(kind!=7)color*=.56+.44*smoothstep(.008,.061,crack);
        if(kind==8){
            float2 joint=abs(frac(coords*float2(1.13,.478)+.11)-.5);
            color*=1-.51*smoothstep(.474,.498,max(joint.x,joint.y));
            color+=float3(.1,.059,.018)*smoothstep(.54,.86,strata);
        }
        normal=normalize(normal+rough*(kind==6?.71:kind==7?.51:.34));
        spec=kind==8?.18:.039;
    }
    float3 toKey=normalize(float3(.33,.81,.52)),reflection=reflect(-eye,normal);
    float fill=saturate(.39+.61*dot(normal,toKey));
    float rim=pow(1-saturate(dot(normal,eye)),3);
    float3 fromLamp=pos-lamp.xyz;float range=length(fromLamp);
    float incidence=saturate(-dot(normal,fromLamp)/max(range,.001));
    float lampPower=spot(pos)*(.17+.83*shadow(pos+normal*.004));
    float3 beam=lerp(float3(1,.91,.72),float3(.32,.8,1),smoothstep(.32,14,range))*lampPower;
    float3 lit=float3(.031,.088,.119)*(.12+1.13*fill);
    float3 shine=spec*(pow(saturate(dot(reflection,toKey)),12)*float3(.41,.77,.89)+rim*float3(.07,.17,.22));
    float3 toBody=pos-body.xyz;
    float localFill=1/(1+.12*dot(toBody,toBody));
    lit+=localFill*float3(.11,.16,.22)*(.18+fill);
    if(kind<6||kind==12){
        lit+=float3(.71,.49,.24)*(.027+fill*fill*.57);
        lit+=gold*.43*body.w*saturate(-dot(axisX.xyz,normal));
        float facing=saturate(dot(normal,normalize(float3(-.54,.73,-.48))));
        shine+=spec*rim*float3(.35,.63,.87)*(.35+2.9*facing);
        shine+=float3(.31,.73,.93)*facing*facing*rim;
        lit+=float3(.02,.33,.44)*wake*saturate(dot(normal,-gateNormal))*exp2(-abs(relative.z)*.16);
    }
    float leak=exp2(-abs(pos.y)*13-abs(pos.z-.14*sin(pos.x*.72))*5)*grip.w*smoothstep(-.64,.19,pos.x)*(1-smoothstep(24,26,pos.x));
    lit+=cyan*leak*1.14;
    float sleepLight=.052+.126*(1-smoothstep(29,37,radius))*(1-wake);
    lit+=float3(.11,.65,.64)*(sleepLight+awaken)*(.28+.72*fill)*exp2(-abs(relative.z)*.102);
    lit+=gold*wake*(.5+.5*sin(seconds*1.81-radius*.61))*exp2(-abs(relative.z)*.16)*.59;
    lit+=beam*(.37+incidence*6.92);
    shine+=beam*spec*pow(saturate(dot(reflection,-normalize(fromLamp))),24)*4;
    float3 result=lit*color*color+shine;
    if(kind==3){
        result=float3(.003,.017,.023)+float3(.18,.52,.67)*pow(saturate(reflection.y*.5+.5),5)*.57;
        result+=pow(saturate(dot(reflection,toKey)),42)*.85+rim*.23;
    }
    if(kind==4)result=color*6.4;
    if(kind==5)result=gold*5.1;
    if(kind==9||kind==10){
        float ember=radius<33.05?(.095+.58*pow(saturate(sin(relative.y*1.13+relative.x*.56)),8)):.004;
        float lighting=ember*(1+2.85*smoothstep(18,23,seconds)*(1-.81*wake))+awaken*(1.27+2.76*distant);
        if(pos.x<43&&facet.type.y==0&&abs(pos.z)<13&&pos.y<0)lighting=.025+1.94*wake;
        if(pos.x<2&&pos.y>-.1)lighting=.44*grip.w;
        result=(kind==9?cyan:gold)*lighting;
    }
    if(kind==11)result=cyan*(.02+3.25*smoothstep(.13,1.21,seconds-.31*pos.x));
    if(kind==12)result=gold*(.17+3.6*body.w);
    return float4(result,depth);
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
float3 transmit(float dist){return exp2(-float3(.115,.064,.057)*dist/(1+.027*dist));}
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
    float3 water=lerp(float3(.0012,.004,.007),float3(.008,.059,.083),saturate(.52+.64*ray.y));
    float3 coord=origin.xyz+ray*min(44.,depth);
    water*=.69+.65*fbm(coord.xy*.067+coord.z*.038+seconds*.016);
    color+=water*(1-exp2(-min(depth,112.)*.046));
    float span=dot(lamp.xyz-origin.xyz,ray);
    float first=max(0,span-16),last=min(depth,span+23);
    float light=0;
    if(last>first&&length(origin.xyz+ray*span-lamp.xyz)<23){
        float stepSize=(last-first)/24;
        [loop]for(int idx=0;idx<24;idx++){
            float distanceAlong=first+stepSize*(idx+dither);
            float3 pos=origin.xyz+ray*distanceAlong;
            float cone=spot(pos);
            if(cone>.001){
                float moving=noise(pos.xy*2.1+pos.z*1.13+seconds*.24);
                light+=stepSize*cone*(.74+.49*moving)*(.35+.65*shadow(pos));
            }
        }
    }
    float3 lampFog=lerp(float3(1,.95,.77),float3(.55,.86,1),smoothstep(1,10,span));
    color+=light*lampFog*(.099+.093*sq(saturate(-dot(ray,aim.xyz))))*transmit(max(0,span));
    [unroll]for(int side=-1;side<=1;side+=2){
        float3 head=lamp.xyz+axisZ.xyz*lamp.w*side+aim.xyz*.24;
        color+=float3(1,.88,.65)*halo(head,.219+.0026*max(span-40,0),ray,depth)*(.32+1.56*saturate(-dot(ray,aim.xyz)));
        color+=gold*halo(vessel(float3(-1.81,-.206,side*1.14)),.46,ray,depth)*body.w*.56;
    }
    color+=gold*halo(vessel(float3(.47,1.22,0)),.13+.004*max(0,span),ray,depth)*.73;
    float3 localGate=gateSpace(origin.xyz+ray*depth);
    float pulse=activation(localGate);
    color+=float3(.006,.054,.052)*pulse*exp2(-abs(localGate.z)*.247);
    color+=gold*halo(portal.xyz-gateNormal*5,9,ray,depth)*opening*.057;
    float3 delta=origin.xyz+ray*depth-body.xyz;
    float nextToShip=exp2(-.16*dot(delta,delta));
    color+=float3(.13,.43,.53)*nextToShip*.047;
    return float4(color,sampleValue.a);
}
uint hash(uint key){key^=key>>16;key*=0x7feb352d;key^=key>>15;key*=0x846ca68b;return key^(key>>16);}
float dice(uint seed){return float(hash(seed)&0x00ffffff)/16777216.;}
struct Particle{float4 clip:SV_POSITION;float2 uv:TEXCOORD0;float4 ink:TEXCOORD1;float depth:TEXCOORD2;};
Particle Drift(uint index:SV_VertexID,uint instance:SV_InstanceID){
    float3 random=float3(dice(instance+67),dice(instance+67001),dice(instance+133471));
    float seed=dice(instance+197513),size=.004+.012*seed*seed,alpha=.19;
    float3 pos,velocity=0,ink=float3(.38,.62,.67);
    float time=seconds;
    if(instance<24000){
        float scale=instance<10000?12:49;
        float3 worldPos=random*scale+float3(.09*time,.071*sin(1.2*time+seed*12)-time*.035,time*.026);
        pos=origin.xyz+(frac((worldPos-origin.xyz)/scale+.5)-.5)*scale;
        float3 route=normalize(portal.xyz-pos);
        float pull=smoothstep(26,33,time)*(1-smoothstep(41,47,time))*(1-smoothstep(20,39,length(pos-portal.xyz)));
        pos+=route*pull*(time-26)*.58;
        velocity=route*pull*.039;
        float dist=length(pos-origin.xyz);
        alpha*=(1-smoothstep(.36,.49,dist/scale))*smoothstep(.32,2,dist)*(.2+.67*seed);
        size*=instance<10000?.46:1.18;
    }else if(instance<29800){
        float age=time-random.z*.96-(instance<27300?0:4.24);
        float radius=(.12+.48*random.x)*(.58+age*.27);
        float angle=6.28*random.y+age*.36;
        pos=float3(radius*sin(angle)-(instance<27300?0:.42),.012+age*(.057+.11*seed),radius*cos(angle));
        pos+=float3(-.07,.035,.016)*sin(angle*4+age)*age;
        alpha=.027*smoothstep(0,.45,age)*(1-smoothstep(.31,3.51,age));size=.003+.036*seed*seed;
        ink=float3(.21,.19,.136);
    }else if(instance<44000){
        float age=frac(random.z+.079*max(0,time-26)*smoothstep(25.4,33,time));
        float radius=(1-age*age)*(6+random.x*29);
        float angle=random.y*6.283+age*1.04;
        float3 coord=float3(radius*cos(angle),radius*sin(angle),30-39*age+seed*6);
        pos=gateWorld(coord);
        velocity=normalize(portal.xyz-pos-gateNormal*9)*flow*.129;
        size=.013+.041*seed*seed;alpha=.39*flow*smoothstep(0,.17,age)*(1-smoothstep(.88,1,age));
        ink=lerp(float3(.16,.51,.53),float3(1,.48,.21),seed);
    }else if(instance<48500){
        float age=frac(random.x+time*.44),side=instance%2?-1:1;
        float width=.18+.72*age;
        pos=vessel(float3(-1.84-age*(1.14+5.4*body.w),-.21+(random.y-.5)*width*2,side*1.14+(random.z-.5)*width*2));
        velocity=-axisX.xyz*body.w*.11;
        size=.012+seed*.048;alpha=.117*body.w*(1-age);
    }else{
        float angle=random.x*6.28;
        float age=frac(random.y+max(0,time-24)*.092);
        float radius=(32-random.z*17)*(1-.65*age*age);
        pos=gateWorld(float3(cos(angle)*radius,sin(angle)*radius,1-7*random.z+age*6*seed));
        size=.03+seed*.51;alpha=.092*wake*(1-age);ink=float3(.32,.327,.221);
    }
    Particle result;
    float2 uv=float2(index==1||index==2||index==4?1:-1,index==2||index==4||index==5?1:-1);
    float4 center=project(pos);float depth=center.w;
    float width=max(size*focal,.63*depth);
    float2 travel=float2(dot(velocity,horizontal.xyz),dot(velocity,vertical.xyz))*focal;
    float2 dir=normalize(travel+float2(.0001,0));
    center.xy+=2*(uv.x*dir*(width+length(travel))+uv.y*float2(-dir.y,dir.x)*width)/canvas;
    if(alpha<.001||depth<.18)center=float4(2,2,0,1);
    result.clip=center;result.uv=uv;result.depth=depth;
    result.ink=float4((ink+spot(pos)*(instance<24000?1.18:.31))*transmit(max(0,depth)),alpha);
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
    float2 dir=float2(1,0);float3 glow=0;
    [unroll]for(int idx=0;idx<28;idx++){
        float2 delta=dir*(1.52+.069*idx*idx);
        glow+=max(0,loadAt(pixel+delta).rgb-.28);
        dir=float2(-.73737*dir.x-.67549*dir.y,.67549*dir.x-.73737*dir.y);
    }
    color+=glow*.009;
    color*=1.24*(1-.25*dot(offset,offset*float2(.76,1)));
    color=pow(saturate(color*(2.51*color+.03)/(color*(2.43*color+.59)+.14)),.455);
    color+=float3(.008,.014,.023)*(1-color);
    color+=(grain(pixel+opt.x*float2(31.14,5.12))-.5)*.017;
    return float4(color,1);
}
