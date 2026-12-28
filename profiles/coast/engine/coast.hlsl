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
float3 modelPoint(float3 pos){return body.xyz+axisX.xyz*pos.x+axisY.xyz*pos.y+axisZ.xyz*pos.z;}
float3 world(float3 pos,uint group){
    return group==1?modelPoint(pos):pos;
}
float4 shadowSpace(float3 pos){
    float3 from=pos-lamp.xyz-aim.xyz*.269;
    return float4(dot(from,rings[2].xyz),dot(from,cross(rings[2].xyz,aim.xyz)),.04,dot(from,aim.xyz));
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
    float2 transversal=float2(abs(dot(ray,rings[2].xyz))-lamp.w,dot(ray,cross(rings[2].xyz,aim.xyz)));
    float angle=dot(transversal,transversal)/sq(width);
    float intensity=.82*exp2(-1.69*angle)+.18*exp2(-.38*angle);
    return aim.w*intensity*smoothstep(.258,.36,span)*exp(-abs(span)*.046)/(1+.039*span*span);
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
Texture2D<float> roofMap:register(t3);
Texture2D<float4> behindIce:register(t4);
#define sunDir grip.xyz
#define seaLevel axisY.w
float3 roofSpace(float3 pos){
    float3 relative=(pos-portal.xyz)/portal.w;
    return float3(dot(relative,rings[0].xyz),dot(relative,rings[1].xyz),dot(relative,sunDir));
}
float4 RoofCast(Input vertex):SV_POSITION{
    float3 local=roofSpace(world(corner(vertex),vertex.group));
    return float4(local.xy,.5+.5*local.z,1);
}
float skylight(float3 pos,float3 normal){
    float3 local=roofSpace(pos+normal*(.00113*portal.w));
    float mask=1-smoothstep(.82,.995,max(max(abs(local.x),abs(local.y)),abs(local.z)));
    float2 uv=local.xy*float2(.5,-.5)+.5;
    float value=0;
    float angle=2*PI*frac(.618034*opt.z);
    float2 offset=float2(cos(angle),sin(angle))*(1.45/2048.);
    [unroll]for(int tap=0;tap<5;tap++){
        value+=roofMap.SampleCmpLevelZero(pcf,uv+offset,.50042+.5*local.z);
        offset=float2(-.73737*offset.x-.67549*offset.y,.67549*offset.x-.73737*offset.y)*.81;
    }
    return lerp(1,value*.2,mask*grip.w);
}
float windWave(float2 place){
    float2 drift=place+float2(.14,-.08)*seconds;
    float warp=noise(drift*.38)-.5;
    float longWave=sin(dot(place,float2(.71,.47))-2.74*seconds+.46*warp);
    float crossSea=sin(dot(place,float2(-.56,1.15))-3.55*seconds+.52*warp);
    float2 crest=place+float2(.14*longWave,.098*crossSea);
    float ripple=.035*sin(dot(crest,float2(1.94,-.41))-4.41*seconds)
                +.019*sin(dot(crest,float2(3.76,1.71))-6.35*seconds)
                +.013*sin(dot(crest,float2(1.02,5.8))-7.6*seconds)
                +.008*sin(dot(crest,float2(-4.88,7.84))-9.53*seconds);
    return .097*longWave+.053*crossSea+.021*(longWave*longWave-.5)+ripple+.029*warp;
}
float3 breaker(float2 place){
    float2 offset=place-body.xz;
    float lengthHull=axisX.w,radius=axisZ.w;
    float level=body.w*(1-smoothstep(radius,radius+.46,abs(body.y-seaLevel)));
    float surge=body.w;
    float along=dot(offset,axisX.xz),side=abs(dot(offset,axisZ.xz));
    float endCap=max(0,abs(along)-lengthHull+radius);
    float rim=length(float2(side,endCap))-radius;
    float bow=smoothstep(-.48,.85,along/lengthHull);
    float contact=exp2(-sq((rim-.072)*3.9));
    float aft=lengthHull-along;
    float wing=side-radius*.56-.29*aft;
    float train=smoothstep(0,1.9,aft)*exp2(-.15*abs(aft));
    float bowWave=exp2(-sq(wing*2.5))-.49*exp2(-sq((wing+.49)*2.94));
    float rollers=sin(8*wing+1.03*sin(2.4*along-seconds))*exp2(-abs(wing)*1.23);
    float prop=smoothstep(lengthHull-.8,lengthHull+1.1,-along)*exp2(-sq((side-radius*.69)/max(.33,.12*aft)))*train;
    float lifted=surge*(.095*contact*(.31+bow)+train*(.095*bowWave+.031*rollers));
    return level*float3(lifted,contact*(.33+surge*(.41+.73*bow)),
        surge*train*exp2(-sq(wing*2.06))+prop*(.7+1.6*surge));
}
float surfaceHeight(float2 place){return rings[0].w*windWave(place)+breaker(place).x;}
float intersection(float3 ray,float limit,float signView){
    float slope=-signView*ray.y;
    if(slope<=.0001)return 1e5;
    float altitude=abs(origin.y-seaLevel);
    float flat=altitude/slope;
    if(flat>178 || altitude-slope*limit>.56)return flat;
    float fade=1-smoothstep(72,178,flat);
    float nearSea=max(0,(altitude-.55*fade)/slope);
    float farSea=min((altitude+.55*fade)/slope,limit);
    float travel=nearSea;
    float gap=.55*fade;
    [loop]for(int probe=0;probe<10;probe++){
        travel=min(farSea,travel+max(.018,gap/(slope+.29)));
        gap=altitude-travel*slope-signView*fade*surfaceHeight(origin.xz+ray.xz*travel);
        if(gap<=0)break;
        if(travel>=farSea)return 1e5;
        nearSea=travel;
    }
    if(gap>0){
        travel=farSea;
        if(altitude-travel*slope>signView*fade*surfaceHeight(origin.xz+ray.xz*travel))return 1e5;
    }
    [loop]for(int refine=0;refine<6;refine++){
        float middle=.5*(nearSea+travel);
        if(altitude-slope*middle>signView*fade*surfaceHeight(origin.xz+ray.xz*middle))nearSea=middle;
        else travel=middle;
    }
    return .5*(nearSea+travel);
}
float capillary(float2 place,float spread){
    float2 drift=place+seconds*float2(-.24,.13);
    float warp=(noise(drift*2.7)-.5)*1.8;
    float2 coord=place+warp*float2(.036,.053);
    float broad=sin(dot(coord,float2(9.7,5.4))-10.44*seconds)+.71*sin(dot(coord,float2(-3.8,14.7))-12.2*seconds);
    float fine=sin(dot(coord,float2(18.4,-15.6))-15.39*seconds)+.67*sin(dot(coord,float2(33.1,13.8))-18.77*seconds);
    return rings[0].w*(.0059*broad+.0028*fine*exp2(-14*spread)+.004*(noise(drift*26.7+warp)-.5)*exp2(-19*spread));
}
float3 seaNormal(float2 place,float distanceSea){
    float spread=.009+.0011*min(190,distanceSea);
    float2 slope=0;
    [unroll]for(int axis=0;axis<2;axis++){
        float2 delta=axis==0?float2(spread,0):float2(0,spread);
        float2 low=place-delta,high=place+delta;
        slope[axis]=(surfaceHeight(low)-surfaceHeight(high)+capillary(low,spread)-capillary(high,spread))/(2*spread);
    }
    return normalize(float3(slope.x,1,slope.y));
}
float3 skyColor(float3 ray){
    float height=max(.012,ray.y);
    float sun=saturate(dot(ray,normalize(sunDir)));
    float3 sky=lerp(float3(.89,1.04,1.14),float3(.052,.219,.47),pow(saturate(height*1.63),.46));
    float2 cloudUV=ray.xz/(height+.063)*float2(1.3,2.63)+seconds*.0021;
    float cloud=fbm(cloudUV)+.19*fbm(cloudUV*4.7);
    float3 overcast=lerp(float3(.38,.51,.66),float3(1.43,1.42,1.29),smoothstep(.43,.8,cloud+sun*.11));
    sky=lerp(sky,overcast,.83*smoothstep(.455,.706,cloud)*smoothstep(.002,.085,height));
    return sky+float3(1,.82,.58)*(.59*pow(sun,9)+1.42*pow(sun,73)+9*pow(sun,2400));
}
float4 Sky(float4 screen:SV_POSITION):SV_TARGET{
    return float4(origin.y>seaLevel-12?skyColor(normalize(viewRay(screen.xy))):0,800);
}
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
    float alpha=sq(paint.roughness),alpha2=sq(alpha);
    float distribution=alpha2/(PI*sq(max(.0001,1+sq(nh)*(alpha2-1))));
    float smithV=nl*sqrt(nv*nv*(1-alpha2)+alpha2);
    float smithL=nv*sqrt(nl*nl*(1-alpha2)+alpha2);
    float visibility=.5/max(.001,smithV+smithL);
    float3 reflectance=fresnel(lerp(.037,paint.base,paint.metal),dot(eye,halfway));
    float3 diffuse=(1-reflectance)*(1-paint.metal)*paint.base/PI;
    return nl*(diffuse+reflectance*distribution*visibility);
}
float3 transmit(float dist){return exp(-float3(.068,.034,.025)*dist);}
float3 iceField(float3 pos,float3 normal,float3 eye,float3 base,float3 beam){
    float2 map=float2(pos.x-.61*pos.z,(pos.y-seaLevel)+.34*pos.z+.22*pos.x);
    float2 crosscut=float2(pos.z+.48*pos.x,(pos.y-seaLevel)-.51*pos.x+pos.z*.26);
    float cloud=.67*fbm(map*.72)+.33*fbm(crosscut*1.26);
    float grainIce=.57*fbm(map*9.14)+.43*fbm(crosscut*6.61);
    float2 warp=float2(cloud,fbm(map*.55+17.1));
    float2 cleavage=float2(pos.x*.81+pos.z*.52+(pos.y-seaLevel)*.085,(pos.y-seaLevel)*.117);
    float column=fbm(cleavage+warp*.46);
    float split=abs(column+.044*grainIce-.524);
    float vein=(1-smoothstep(.002,.019,split))*smoothstep(.35,.73,warp.y);
    float depth=.94+4.21*cloud+.18*grainIce+2.2*vein;
    float cut=abs(.72*fbm(map*1.3+warp*.63)+.28*fbm(crosscut*.92)-.491);
    float crack=(1-smoothstep(.002,.014,cut))*smoothstep(.36,.73,grainIce);
    float layer=abs(frac((pos.y-seaLevel)*1.93+pos.z*.23+.81*cloud+.115*grainIce+pos.x*.1)-.5);
    float sediment=(1-smoothstep(.012,.062,layer))*smoothstep(.31,.62,warp.y);
    float bubble=smoothstep(.83,.986,tex(map*92))*smoothstep(.44,.68,cloud);
    float height=saturate(.912+.012*(pos.y-seaLevel));
    float3 ice=exp(-float3(.64,.23,.145)*depth)*base;
    float3 face=normalize(normal+.21*(float3(grainIce,tex(map*14),cloud)-.5)+float3(.45,0,.25)*(column-.5));
    float incidence=saturate(dot(face,normalize(lamp.xyz-pos)));
    float3 key=sunDir;
    float tilt=.35+.65*saturate(dot(face,key));
    float3 bloom=float3(.23,.77,.91)*sq(height)*(.04+.92*pow(saturate(cloud+.2),4));
    float opening=fbm(float2(pos.x*.155+(pos.y-seaLevel)*.065,pos.z*.13));
    float skyFlux=(.089+1.12*smoothstep(.36,.77,opening))*(.18+.95*sq(height));
    float3 result=(ice*(.036+tilt*(.09+height*.54))+bloom*(.1+.9*tilt))*skyFlux*(.42+.58*skylight(pos,normal));
    result+=(crack*.279+sediment*.052+bubble*.17)*float3(.38,.81,.97)*(.039+skyFlux+beam);
    result+=beam*(.18+1.6*incidence)*(.08+ice*2.42+cloud*.16);
    result+=float3(.06,.18,.21)*pow(1-saturate(dot(face,eye)),4)*(.26+height);
    result*=(.55+.9*grainIce)*(.52+.91*column)*(1-.46*vein);
    result+=float3(.031,.14,.21)*smoothstep(.58,.8,column)*(.18+skyFlux+beam);
    if((pos.y-seaLevel)<-3)return result*(.84+1.34*smoothstep(-40,-12,(pos.y-seaLevel)));
    float stria=fbm(float2(pos.x*.29+pos.z*.17,(pos.y-seaLevel)*2.01+warp.x*3.71));
    float snow=smoothstep(.13,.57,face.y+.71*(grainIce-.5)+.18*stria);
    float teeth=fbm(float2(map.x*.61+warp.y*.63,map.y*.084)+warp.x*.18);
    float facets=fbm(float2(pos.x*.45+pos.z*.32,(pos.y-seaLevel)*.029)+.37*cloud+.094*grainIce);
    float sun=skylight(pos,normal);
    float rough=smoothstep(.27,.73,teeth*.55+facets*.45);
    float3 core=lerp(float3(.015,.135,.235),float3(.46,.74,.82),saturate(.33*stria+.57*rough+.33*column-.17));
    float3 airIce=lerp(core,float3(.9,.94,1)*(.78+.45*grainIce),snow);
    airIce*=float3(.19,.29,.41)*(.7+.6*cloud+.4*face.y)+sun*float3(1.32,1.23,1.09)*saturate(dot(face,normalize(sunDir)));
    airIce*=(.56+.59*rough+.28*facets)*(1-.71*vein*(1-snow));
    airIce+=(.094*crack+.086*sediment+.072*pow(1-saturate(dot(face,eye)),3))*(.28+.72*sun);
    result*=.84+1.34*smoothstep(-40,-12,(pos.y-seaLevel));
    result=lerp(result,airIce*.72,smoothstep(-3,.17,(pos.y-seaLevel)));
    return lerp(result,airIce,smoothstep(-1.7,1.9,(pos.y-seaLevel)));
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
    float3 beam=spot(pos)*(.12+.88*shadow(pos+.004*normal))*lerp(float3(1,.86,.59),float3(.48,.85,1),smoothstep(.3,14,range));
    if(kind==6){
        float3 body=iceField(pos,normal,eye,swatch,beam*3.1);
        if(code==0x0684d3ef){
            float2 flow=float2(pos.x+pos.z*.83+pos.y*.12,pos.y*.18);
            float frost=fbm(flow*2.1);
            float rim=1-saturate(dot(normal,eye));
            float thickness=(.12+1.14*frost)*(1-.78*rim);
            float2 shift=float2(dot(normal,horizontal.xyz),-dot(normal,vertical.xyz))*(2+5*frost);
            int2 pixel=int2(clamp(facet.clip.xy+shift,0,canvas-1));
            float4 background=behindIce.Load(int3(pixel,0));
            float3 clear=exp(-float3(1.94,.89,.71)*thickness);
            if(background.a>depth+.012 && background.a<500){
                float3 tint=background.rgb*transmit(min(65,background.a-depth));
                body=lerp(body,tint,clear*.91);
            }
            body+=float3(.021,.19,.27)*clear*(.22+rim*rim)*(.22+1.2*frost);
        }
        return float4(body,depth);
    }
    float3 local=facet.local;
    float3 key=sunDir;
    float daylight=skylight(pos,normal);
    if(kind==7){
        float2 uv=local.xz+float2(.41,-.55)*local.y;
        float rock=.71*fbm(uv*3.16)+.29*fbm(local.xy*5.4),pits=tex(uv*67);
        float seam=abs(fbm(uv*1.33+rock*.37)-.49);
        float3 granite=swatch*swatch*(.43+.88*rock+.32*pits)*(.68+.32*smoothstep(.004,.032,seam));
        float fault=fbm(float2(local.x*.43-local.z*.31,local.y*.13)+.28*rock);
        float fold=fbm(local.xy*.11+local.z*.13);
        float sediment=fbm(float2(local.x*.61+local.z*.51,local.y*2.47+local.x*.28+rock*.37+fold*6.4+fault*1.24));
        float ledge=smoothstep(.36,.58,sediment+.18*(fault-.5));
        granite*=(.51+.71*sediment)*(.65+.29*ledge+.47*fault);
        float3 shine=float3(.21,.31,.38)*(.37+2.3*daylight*saturate(dot(normal,key)))*(.47+.91*fault);
        float frost=pow(saturate(normal.y),4)*smoothstep(.41,.76,rock);
        return float4(granite*(shine+beam*(.89+8.2*saturate(dot(normal,lampDir))))+float3(.012,.032,.042)*frost,depth);
    }
    Finish paint=material(kind,swatch);
    if(kind==4||kind==5)return float4(paint.emission,depth);
    float2 uv=float2(local.x+.347*local.z,local.y+.63*local.z);
    float2 grainUV=float2(uv.x-.18*uv.y,uv.y+.18*uv.x);
    float pixelSize=max(length(ddx(local)),length(ddy(local)));
    float macro=1-smoothstep(.002,.014,pixelSize);
    float stain=.62*tex(uv*5.4)+.38*tex(uv*23.7+3);
    float fleck=tex(uv*154),fine=tex(uv*1320);
    float drag=tex(grainUV*float2(12,625)+.28*fleck);
    float streaks=tex(uv*float2(113,6)+stain*.94);
    float pits=.53*fleck+.31*tex(uv*447)+.16*fine;
    float contact=kind==8?1:.16;
    float scratch=smoothstep(.71,.9,drag)*smoothstep(.5,.75,stain);
    float damage=0;
    float wear=rings[1].w;
    if(kind==0||kind==8){
        float flake=smoothstep(.665,.756,pits+.23*(stain-.53));
        damage=wear*saturate((flake+.69*scratch)*(.027+1.47*contact));
        paint.base*=1+wear*(-.12+.23*stain+.068*fleck-.24*contact*(1-streaks));
        paint.base=lerp(paint.base,float3(.116,.065,.029),4*damage*(1-damage)*.69);
        paint.base=lerp(paint.base,float3(.258,.256,.232)*(.62+.71*drag),damage);
        paint.metal=.89*damage;
    }else if(kind==1){
        paint.base*=1+wear*(-.29+.38*stain+.2*drag);
        paint.roughness+=wear*(.25-.28*swatch.g-.11*saturate((drag-.46)*.83));
        paint.metal-=wear*.17*smoothstep(.59,.78,stain);
    }
    float3 detail=float3(fine,kind==1?drag:tex(uv*719),tex(uv*995+5))-.5;
    detail+=float3(fleck-.5,tex(uv*289)-.5,pits-.5)*.61;
    float relief=paint.relief+damage*.069;
    if(facet.type.y==1)detail=detail.x*axisX.xyz+detail.y*axisY.xyz+detail.z*axisZ.xyz;
    normal=normalize(normal+detail*relief*macro*wear);
    paint.roughness=clamp(paint.roughness+wear*(.184*(stain-.5)+.145*(fine-.5))-.14*damage,.12,.91);
    float height=pos.y-seaLevel;
    if(abs(height)<1.7)height-=surfaceHeight(pos.xz);
    float film=rings[2].w*(1-smoothstep(.095,.77,height+.49*(streaks-.5)));
    float beads=smoothstep(.63,.85,tex(uv*286+.39*stain))*macro;
    float waterSkin=film*(.66+.38*streaks+.28*beads);
    paint.roughness=max(.12,paint.roughness*(1-.41*waterSkin));
    paint.base*=1-.24*waterSkin;
    float3 mirror=reflect(-eye,normal);
    float facing=saturate(dot(eye,normal));
    float3 sky=lerp(float3(.016,.048,.068),skyColor(mirror),smoothstep(-.18,.42,mirror.y));
    sky*=lerp(float3(.16,.46,.62),1,smoothstep(-2,.1,height))*(.54+.46*daylight);
    if(kind==3)return float4(float3(.004,.022,.033)+sky*(.16+.75*pow(1-facing,4))+beam*.08,depth);
    float3 albedo=paint.base*(1-paint.metal);
    float3 fill=albedo*float3(.122,.178,.207)*(.73+.34*normal.y);
    float3 rim=normalize(float3(-.51,.65,-.72));
    float3 light=direct(paint,normal,eye,key)*float3(2.38,2.28,2.13)*daylight;
    light+=direct(paint,normal,eye,rim)*float3(.82,2.08,2.86);
    light+=direct(paint,normal,eye,lampDir)*beam*18;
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
    return max(.08,1-.115*block);
}
float3 halo(float3 center,float radius,float3 ray,float depth){
    float3 delta=center-origin.xyz;
    float lengthAlong=dot(delta,ray);
    float miss=length(delta-lengthAlong*ray)/max(radius,.0011*lengthAlong);
    float occluded=saturate(.5+(depth-lengthAlong)/(radius*2));
    return (exp2(-miss*1.67)+.054*exp2(-miss*.28))*smoothstep(0,1,lengthAlong)*occluded;
}
float3 seaReflection(float3 hit,float3 bounce,float3 sky,float side){
    float3 color=sky;
    float stride=.19;
    [loop]for(int probe=0;probe<15;probe++){
        float3 test=hit+bounce*stride;
        float4 clip=project(test);
        float2 uv=clip.xy/max(.01,clip.w);
        float edge=max(abs(uv.x),abs(uv.y));
        if(clip.w<.15 || edge>=1)break;
        float2 coords=(.5+uv*float2(.5,-.5))*canvas;
        float4 seen=loadAt(coords);
        float gap=clip.w-seen.a;
        float tolerance=.19+.26*stride;
        if(gap>=0 && gap<tolerance){
            float level=((origin.y-seaLevel)+viewRay(coords).y*seen.a)*side;
            float valid=(1-smoothstep(.88,1,edge))*smoothstep(-.01,.27,level);
            valid*=1-smoothstep(.55,1,gap/tolerance);
            color=lerp(sky,seen.rgb,valid*(side>0?.88:.64));
            break;
        }
        stride=stride*1.39+.095;
    }
    return color;
}
float foamAt(float3 hit,float behind,float3 wake,float range){
    float2 drift=hit.xz+float2(-.136,.063)*seconds;
    float field=fbm(drift*3.28+noise(drift*1.2)*.67);
    float lace=noise(drift*36+field*3.1);
    float crest=smoothstep(.116,.239,(hit.y-seaLevel)-wake.x)*smoothstep(.5,.71,field);
    float contact=exp2(-max(0,behind)*3.8);
    float breakers=contact*.88+.72*wake.y+.67*wake.z;
    float white=smoothstep(.59,.83,field+.17*lace+.23*min(1.2,breakers));
    return saturate(.44*crest+breakers*(.083+.89*white))*(1-smoothstep(26,110,range));
}
float4 openSea(float3 ray,float depth,float3 color){
    float distanceSea=intersection(ray,depth,1);
    if(distanceSea<depth){
        float3 hit=origin.xyz+ray*distanceSea;
        float3 normal=seaNormal(hit.xz,distanceSea);
        float3 bounce=reflect(ray,normal);
        float grazing=1-saturate(dot(normal,-ray));
        float reflectance=.023+.93*pow(grazing,5);
        float3 reflection=skyColor(bounce);
        if(distanceSea<95 && bounce.y>0)reflection=seaReflection(hit,bounce,reflection,1);
        float3 wake=breaker(hit.xz);
        float sunlit=skylight(hit,normal);
        float face=saturate(dot(normal,normalize(sunDir)));
        float3 deep=float3(.004,.044,.072)*(.71+sunlit*(.29+1.19*face));
        deep+=float3(.009,.12,.127)*smoothstep(.062,.23,(hit.y-seaLevel))*(.31+sunlit);
        float behind=max(0,depth-distanceSea);
        float3 below=lerp(deep,color*float3(.65,.92,.94),exp(-behind*float3(1.63,.82,.64)));
        float foam=foamAt(hit,behind,wake,distanceSea);
        color=lerp(below,reflection,reflectance);
        color+=float3(1,.83,.61)*pow(saturate(dot(bounce,normalize(sunDir))),360)*sunlit*5.1;
        color=lerp(color,float3(.65,.85,.91)*(.46+.73*sunlit)*(.76+.45*face),foam);
        depth=distanceSea;
    }
    float mist=1-exp(-max(0,depth-9)*.0021);
    if(depth<790)color=lerp(color,float3(.54,.71,.84),mist);
    return float4(color*.78,depth*dot(ray,forward.xyz));
}
float3 ceilingSea(float3 hit,float3 ray,float3 raw,float range,float behind){
    float3 normal=seaNormal(hit.xz,range);
    float3 bounce=reflect(ray,normal);
    float cosine=saturate(dot(ray,normal));
    float window=smoothstep(.629,.707,cosine);
    float3 outside=normalize((ray-normal*cosine)*1.33+normal*sqrt(saturate(1-1.77*(1-cosine*cosine))));
    float3 above=lerp(skyColor(outside),raw,exp2(-behind*.106));
    float3 glow=float3(.016,.108,.159)*(.55+1.74*saturate(dot(normal,normalize(sunDir))));
    float3 reflected=seaReflection(hit,bounce,glow,-1);
    float3 result=lerp(reflected,above*float3(.57,.88,.97),.91*window);
    float foam=foamAt(hit,behind,breaker(hit.xz),range);
    return lerp(result,float3(.33,.68,.81),foam*.78);
}
float waterMass(float3 place){
    float2 current=place.xz-float2(.094,.045)*seconds;
    return .55*noise(current*.235+place.y*.112)+.45*noise(place.xy*.43+place.z*.29-seconds*.035);
}
float4 Water(float4 screen:SV_POSITION):SV_TARGET{
    float2 pixel=screen.xy;float4 sampleValue=loadAt(pixel);
    float3 ray=viewRay(pixel);float depth=sampleValue.a*length(ray);ray=normalize(ray);
    float dither=frac(grain(pixel)+.618034*opt.z);
    float3 raw=sampleValue.rgb*occlusion(pixel,sampleValue.a,6.28*dither);
    if(origin.y>seaLevel)return openSea(ray,depth,raw);
    if(ray.y>0){
        float sea=intersection(ray,depth,-1);
        if(sea<depth){
            raw=ceilingSea(origin.xyz+ray*sea,ray,raw,sea,depth-sea);
            depth=sea;
        }
    }
    float shallow=smoothstep(-23,-2,(origin.y-seaLevel));
    float abyss=1-smoothstep(-108,-42,(origin.y-seaLevel));
    float3 samplePos=origin.xyz+ray*min(39,depth*.73);
    float particulate=waterMass(samplePos);
    float3 trans=transmit(depth*(.88+.19*particulate+.084*abyss));
    float3 color=raw*trans;
    float up=saturate(.34+.97*ray.y);
    float3 water=lerp(float3(.00085,.004,.009),float3(.009,.087,.129),up);
    water=lerp(water,float3(.005,.163,.21)*(.63+up),shallow);
    float volume=min(depth,66);
    float radiance=0;
    [unroll]for(int layer=0;layer<5;layer++){
        float travel=volume*(layer+dither)/5;
        float3 place=origin.xyz+ray*travel;
        float2 roof=place.xz+(seaLevel-place.y)*sunDir.xz/sunDir.y;
        float slit=noise(roof*float2(.123,.061)+seconds*.008);
        float ribs=noise(roof*float2(.56,.29)+slit*.71+seconds*.019);
        float daylight=smoothstep(.38,.94,.67*slit+.33*ribs);
        float falloff=exp2(-travel*.028);
        radiance+=skylight(place,0)*falloff*daylight*daylight*(.34+1.3*ribs);
    }
    water*=.34+.29*particulate+.13*shallow;
    water+=float3(.006,.065,.089)*radiance*(.59+.58*up+.76*shallow);
    water*=1-.32*abyss;
    color+=water*(1-trans);
    float span=dot(lamp.xyz-origin.xyz,ray);
    float first=max(0,span-16),last=min(depth,span+23);
    float3 light=0;
    if(aim.w>0 && last>first&&length(origin.xyz+ray*span-lamp.xyz)<23){
        float stepSize=(last-first)/24;
        [loop]for(int idx=0;idx<24;idx++){
            float distanceAlong=first+stepSize*(idx+dither);
            float3 pos=origin.xyz+ray*distanceAlong;
            float cone=spot(pos);
            if(cone>.001){
                float density=waterMass(pos);
                float falloff=smoothstep(.5,8,dot(pos-lamp.xyz,aim.xyz));
                float3 hue=lerp(float3(1,.879,.55),float3(.37,.78,1),falloff);
                float striation=noise((pos.xy+.83*pos.z)*2.43-seconds*.17);
                float cloud=.22+1.87*density*density+.45*striation;
                light+=stepSize*cone*cloud*(.11+.89*shadow(pos))*transmit(distanceAlong)*hue;
            }
        }
    }
    float phase=saturate(-dot(ray,aim.xyz));
    color+=light*(.24+.13*phase*phase+.47*(1-sq(dot(ray,aim.xyz))));
    [unroll]for(int side=-1;side<=1;side+=2){
        float3 head=lamp.xyz+rings[2].xyz*lamp.w*side+aim.xyz*.257;
        color+=aim.w*float3(1,.84,.55)*halo(head,.148,ray,depth)*(.19+.94*phase)*transmit(max(0,span));
    }
    return float4(color,depth*dot(ray,forward.xyz));
}
uint hash(uint key){key^=key>>16;key*=0x7feb352d;key^=key>>15;key*=0x846ca68b;return key^(key>>16);}
float dice(uint seed){return float(hash(seed)&0x00ffffff)/16777216.;}
struct Particle{float4 clip:SV_POSITION;float2 uv:TEXCOORD0;float4 ink:TEXCOORD1;float depth:TEXCOORD2;};
Particle Drift(uint index:SV_VertexID,uint instance:SV_InstanceID){
    float3 random=float3(dice(instance+67),dice(instance+67001),dice(instance+133471));
    float seed=dice(instance+197513),size=.003+.013*seed*seed,alpha=.19;
    float3 pos,ink=float3(.34,.57,.65);
    float time=seconds;

    {
        float scale=instance<13000?13:39;
        float3 worldPos=random*scale+float3(.076*time,.056*sin(time+seed*12)-time*(.007+.037*seed),time*.031);
        pos=origin.xyz+(frac((worldPos-origin.xyz)/scale+.5)-.5)*scale;
        float dist=length(pos-origin.xyz);
        float density=waterMass(pos);
        pos+=float3(.14,.07,.09)*sin(pos.yzx*.93+time*.42+seed);
        alpha*=(1-smoothstep(.36,.49,dist/scale))*smoothstep(.62,2.3,dist)*(.18+.98*seed)*(.13+2.4*density*density);
        size*=instance<13000?.5:1.06;
    }
    if(origin.y>=seaLevel || pos.y>seaLevel+surfaceHeight(pos.xz))alpha=0;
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
    if(spread>.015){
        float3 blur=0;float2 dir=float2(1,0);
        [unroll]for(int idx=0;idx<12;idx++){
            blur+=loadAt(screen.xy+dir*sqrt((idx+.5)/12)*spread*5).rgb;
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
