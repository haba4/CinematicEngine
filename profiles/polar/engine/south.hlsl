cbuffer Camera : register(b0){
    float4 origin,forward,horizontal,vertical,light,body,clock;
    uint4 opt;
};
Texture2D<float> cells:register(t0);
Texture2D<float> shadeMap:register(t1);
Texture2D<float4> source:register(t2);
SamplerState filtering:register(s0);
SamplerComparisonState pcf:register(s1);
static const float2 canvas=float2(1920,1080);
static const float3 axisY=float3(0,1,0);
static const float PI=3.14159265;
#define time clock.x
#define focus origin.w
#define focal horizontal.w
#define sun light.xyz
#define storm smoothstep(.021,.23,vertical.w)
#define thaw smoothstep(19.7,29.8,time)

float2 rot(float2 pos,float angle){
    float sine,cosine;sincos(angle,sine,cosine);
    return float2(cosine*pos.x-sine*pos.y,sine*pos.x+cosine*pos.y);
}
float noise(float2 pos){return cells.SampleLevel(filtering,(pos+.5)/1024,0);}
float value(float2 pos){float2 phase=frac(pos);return noise(floor(pos)+phase*phase*(3-2*phase));}
float tex(float2 pos){return cells.Sample(filtering,(pos+.5)/1024);}
float2 twist(float2 pointIn){return float2(pointIn.x*1.72+pointIn.y*1.15,pointIn.y*1.72-pointIn.x*1.15)+8.61;}
float fractal(float2 pos){
    float sum=.508*value(pos);pos=twist(pos);sum+=.261*value(pos);pos=twist(pos);sum+=.132*value(pos);
    pos=twist(pos);sum+=.066*noise(pos);return sum+.033*noise(twist(pos));
}
float grain(float2 seed){return frac(52.982*frac(dot(seed,float2(.06711056,.00583715))));}
float3 displacement(){return float3(body.x,body.y,0);}
float3 rotateBody(float3 pos){pos.yz=rot(pos.yz,clock.y);pos.xy=rot(pos.xy,body.z);return pos;}
float3 world(float3 pos){return rotateBody(pos)+displacement();}
float2 jitter(){
    if(opt.w==1)return 0;
    return float2((opt.z+.5)/opt.w-.5,frac(.5+(opt.z-(opt.w-1)*.5)*.61803399)-.5);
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
float3 sunSpace(float3 relative){
    float3 side=normalize(cross(axisY,sun));float3 above=cross(sun,side);
    relative.y-=1.55;
    return float3(dot(relative,side)/8,dot(relative,above)/8,.5+dot(relative,sun)/88);
}
float visible(float3 pos,float radius,float bias,float2 pixel){
    float3 coords=sunSpace(pos-displacement());float2 uv=.5+float2(.5,-.5)*coords.xy;
    if(max(abs(coords.x),abs(coords.y))>.988||coords.z<.03||coords.z>.99)return 1;
    float base=grain(pixel+opt.z*8.74)*6.283;
    float2 along=float2(cos(base),sin(base));float lit=0;
    [unroll]for(int idx=0;idx<10;idx++){
        lit+=shadeMap.SampleCmpLevelZero(pcf,uv+along*sqrt((idx+.5)*.1)*radius/3072,coords.z+bias/88);
        along=float2(-.73737*along.x-.67549*along.y,.67549*along.x-.73737*along.y);
    }
    return lerp(lit*.1,1,smoothstep(.786,.983,max(abs(coords.x),abs(coords.y))));
}
struct Input{float3 first:A;uint paint:PAINT;float3 second:B;uint group:GROUP;float3 third:C;uint index:SV_VertexID;};
struct Facet{
    float4 clip:SV_POSITION;
    float3 local:TEXCOORD0;
    nointerpolation float3 normal:TEXCOORD1;
    nointerpolation uint2 type:TEXCOORD2;
};
float3 corner(Input vertex){return vertex.index==0?vertex.first:vertex.index==1?vertex.second:vertex.third;}
float4 Cast(Input vertex):SV_POSITION{return float4(sunSpace(rotateBody(corner(vertex))),1);}
Facet Draw(Input vertex){
    Facet result;result.local=corner(vertex);result.clip=project(world(result.local));
    float3 normal=cross(vertex.second-vertex.first,vertex.third-vertex.first);
    result.normal=rotateBody(normal/max(.0000001,length(normal)));
    result.type=uint2(vertex.paint,vertex.group);return result;
}

float3 airlight(float3 ray){
    float luminance=pow(saturate(dot(ray,sun)*.5+.5),6);
    return lerp(float3(.779,.839,.875),float3(.844,.882,.902),storm)
        +luminance*(float3(.113,.081,.053)+float3(.147,.053,-.021)*thaw);
}
float3 horizon(float3 ray){
    float gloss=saturate(dot(ray,sun));float elevation=max(0,ray.y);
    float2 dome=ray.xz/(elevation+.075);float2 drift=float2(.035,-.008)*time;
    float cloud=fractal(dome*float2(.53,.831)+drift+31.2);
    float thin=fractal(dome*float2(2.13,4.3)+drift*1.84+1.41*cloud);
    float smudge=smoothstep(.21,.77,cloud*.72+thin*.28);
    float gold=thaw*pow(gloss,9);
    float3 overhead=lerp(float3(.318,.439,.533),float3(.683,.727,.752),smudge);
    overhead+=float3(.136,.129,.114)*(thin-.49)-.054*pow(1-smudge,2);
    overhead+=pow(gloss,5)*float3(.137,.123,.091)+gold*float3(.29,.15,.066);
    float fracture=1-smoothstep(.296,.677,cloud*.8+thin*.2);
    overhead+=fracture*pow(gloss,47)*float3(.51,.434,.32)*(.42+.91*thaw);
    overhead+=smoothstep(.99977,.99998,gloss)*(.06+.55*thaw)*fracture;
    float3 sky=lerp(airlight(ray),overhead,1-exp(-elevation*5.18));
    sky+=pow(gloss,23)*thaw*float3(.286,.108,-.014);
    return lerp(sky,airlight(ray),storm*.86);
}
float4 Screen(uint index:SV_VertexID):SV_POSITION{return float4(index==2?3:-1,index==1?3:-1,.0000002,1);}
float4 Sky(float4 screen:SV_POSITION):SV_TARGET{return float4(horizon(normalize(viewRay(screen.xy))),12000);}

float4 Surface(Facet facet):SV_TARGET{
    float3 local=facet.local;float3 pos=world(local);float3 eye=normalize(origin.xyz-pos);
    float3 normal=facet.normal;if(dot(normal,eye)<0)normal=-normal;
    uint paint=facet.type.x;uint kind=paint>>24;uint group=facet.type.y&255;uint datum=facet.type.y>>8;
    float3 base=float3((paint>>16)&255,(paint>>8)&255,paint&255)/255;
    float3 uvw=local;
    if(group>=36&&group<=44){
        float axleNo=float(group)-40;
        bool drive=abs(axleNo)>3.5;
        float2 hub=float2(drive?sign(axleNo)*3.617:axleNo*.891,float(datum)/16384);
        uvw.xy=rot(local.xy-hub,clock.z/(drive?.365:.421)-axleNo*.417)+hub;
    }
    if(group>=100){
        float centerX=float(datum)/4096-4.6;
        float arc=fmod(float(group-100)*.172923722+clock.z+16.94652476,16.94652476);
        float bend=.41433913,elbow=.365*(PI-bend),slope=1.144974;
        float angle=PI;
        if(arc>5.432)angle=PI-bend;
        if(arc>5.432+slope)angle=max(0,PI-bend-(arc-5.432-slope)/.365);
        if(arc>5.432+slope+elbow+7.234)angle=max(bend-PI,-(arc-5.432-slope-elbow-7.234)/.365);
        float along=(local.x-centerX)*cos(angle);
        if(abs(sin(angle))>.53){
            float level=.831+.365*cos(angle);
            along+=(local.y-level)*sin(angle);
        }
        uvw=float3(along,local.z,0)+float(group)*.317;
    }
    float2 uv=float2(uvw.x+.673*uvw.z,uvw.y-.468*uvw.z);
    if(group==4&&abs(local.x)>3.46&&abs(normal.x)>.63)uv=float2(local.z+.324*local.x,local.y+.146*local.z);
    float2 verticalUV=float2(uvw.x+.818*uvw.z,uvw.y);
    float rough=tex(uv*38.7),fine=tex(uv*223.5),medium=tex(uv*8.3);
    float pits=rough*.38+fine*.27+medium*.35;
    float stains=.52*tex(verticalUV*float2(21,1.38))+.28*tex(verticalUV*float2(124,3.34))+.2*tex(uv*7.13);
    float winter=fractal(uv*3.45+3.1)+.56*(pits-.5);
    float facing=saturate(dot(eye,normal));float fresnel=pow(1-facing,4);
    float metallic=(kind==1||kind==7||kind==8)?1:0;
    float ice=0;
    if(kind==0){
        float wear=smoothstep(.681,.84,stains*.55+pits*.45);
        float drip=1-.21*smoothstep(.539,.789,stains);
        base=lerp(base*drip,float3(.256,.187,.138),wear*.78);
        base*=(.891+.162*medium+.134*(pits-.5));
        base+=float3(.055,.064,.066)*saturate(winter-.24);
        ice=smoothstep(.692,.897,winter+.225*max(0,normal.y)+.161*saturate(1.97-local.y));
        ice=max(ice,smoothstep(3.672,3.855,local.y+.125*(rough-.5))*.63);
        float edge=min(abs(local.y-1.406),abs(local.y-2.483));
        ice=max(ice,(1-smoothstep(.0,.059,edge))*.69*smoothstep(.3,.66,winter));
    }
    if(local.y<1.32||kind==7||kind==8||kind==9){
        base*=.64+.347*rough+.36*medium;
        float packed=.153*saturate(.804-local.y)+.063*max(normal.y,0);
        ice=smoothstep(.661,.797,winter+packed+(kind==8?.067:0));
        base=lerp(base,float3(.218,.158,.119),smoothstep(.568,.787,stains)*.41);
    }
    if(kind==3)ice=1;
    base=lerp(base,float3(.829,.884,.901)*(.899+.164*pits),ice);
    float lit=visible(pos,2.95,.016+.019*(1-abs(dot(normal,sun))),facet.clip.xy);
    float skylight=.769+.215*normal.y+.052*normal.z+.068*normal.x;
    float direct=saturate(dot(sun,normal))*lit*(.367+.488*thaw)*(1-.76*storm);
    float under=lerp(.741,1,smoothstep(1.22,1.48,local.y));
    under*=1-.29*saturate((1.74-abs(local.z))*2.2)*(1-smoothstep(1.14,1.4,local.y));
    float3 ambient=lerp(float3(.862,.945,1.028),float3(.762,.857,.961),thaw)*skylight;
    float3 beam=lerp(float3(1.05,1.01,.94),float3(1.13,.91,.656),thaw);
    float3 rgb=base*(ambient+beam*direct)*under;
    float3 reflected=reflect(-eye,normal);
    float spec=pow(saturate(dot(reflected,sun)),27+58*metallic);
    rgb+=((.047+.166*metallic)*fresnel+.019*metallic+.045*saturate(reflected.y)*metallic+spec*lit*(.156+.246*metallic))*(1-ice*.78);
    if(kind==2){
        float3 reflectedSky=horizon(reflected);
        float veil=.112+.37*fresnel+.113*smoothstep(2.79,3.58,local.y);
        float3 inside=float3(.032,.064,.066);
        if(local.x>3.52&&abs(normal.x)>.58){
            float3 beyond=local-eye*.691;
            float head=length((beyond.zy-float2(.81,2.94))*float2(7.6,5.89));
            float shoulder=length((beyond.zy-float2(.81,2.67))*float2(3.54,5.59));
            float crew=1-smoothstep(.836,1.134,min(head,shoulder));
            float ceiling=smoothstep(3.11,3.16,beyond.y);
            float panel=1-smoothstep(2.703,2.719,beyond.y);
            float glint=1-smoothstep(.009,.024,abs(beyond.y-2.733));
            inside+=float3(.09,.076,.047)*(1-panel)*(1-ceiling)*(1-crew);
            inside+=float3(.092,.077,.04)*glint*(1-crew);
            inside*=1-.741*crew;
            inside*=.571+.429*smoothstep(.029,.067,abs(frac(beyond.z/.801)-.5));
        }
        rgb=inside+reflectedSky*veil+spec*.223;
        rgb*=.853+.207*stains;
        float2 bottom=abs(float2(local.y-3.118,frac(local.z/.801)*.801-.4));
        float border=local.x>3.51?max(bottom.x/.347,bottom.y/.334):.52;
        float frost=smoothstep(.727,.981,fractal(float2(local.z*12,local.y*9))+.27*(fine-.5)+.362*smoothstep(.71,1,border));
        rgb=lerp(rgb,float3(.803,.867,.894),frost*.89);
    }
    if(kind==4)rgb=float3(2.42,1.889,1.124);
    if(kind==6)rgb=float3(1.165,.228,.054);
    return float4(rgb,dot(pos-origin.xyz,forward.xyz));
}

float baseSnow(float2 pos){
    float along=pos.x,across=pos.y;
    return 2.87*smoothstep(43,66,along)-1.98*smoothstep(76,125,along)+.101*sin(.29*along+.12*across)
        +.062*cos(.51*along-.33*across)+.022*sin(1.16*along+.53*across)+.023*sin(.24*along+.905*across);
}
float rut(float2 pos){
    float edge=abs(abs(pos.y)-1.262);
    return (1-smoothstep(.422,.546,edge))*(1-smoothstep(body.x+2.493,body.x+2.982,pos.x));
}
float terrainHeight(float2 pos){
    float range=length(pos-float2(35,0));
    float open=smoothstep(1.94,7.8,abs(pos.y));
    float depth=baseSnow(pos);
    float2 swept=float2(.676*pos.x+.737*pos.y,-.737*pos.x+.676*pos.y);
    float2 drift=swept*float2(.226,.939)+.493*value(pos*.405);
    float ripple=value(drift)+.39*value(drift*2.17)+.121*value(drift*5.37);
    float sastrugi=pow(saturate(1-abs(ripple-.74)*1.72),3.8);
    depth+=(.015+.19*open)*(sastrugi-.35)+(.012+.244*open)*(ripple-.73);
    float2 longWave=pos*float2(.103,.142);float shelves=value(longWave+.433*value(pos*.21));
    depth+=open*(shelves-.5)*.981;
    float bank=exp(-.54*pow(abs(pos.y-9.47+.61*sin(pos.x*.65)),2));
    depth+=bank*(.42+1.862*value(float2(pos.x*.276,4.05)))*smoothstep(12,22,pos.x)*(1-smoothstep(35,42,pos.x));
    depth+=smoothstep(41,150,range)*((fractal(pos*.018)-.48)*12-1.3);
    float cut=abs(abs(pos.y)-1.262);
    depth+=.053*exp(-75*(cut-.555)*(cut-.555))*(1-smoothstep(body.x+2,body.x+3,pos.x));
    depth-=.064*rut(pos);
    if(range>120){
        float2 region=pos*.0067;
        float massif=fractal(region+46.655);
        float peaks=abs(fractal(region*2.2)-.5);
        float distant=smoothstep(130,462,range);
        depth+=distant*(4+127*pow(saturate(massif-.305),1.54)+15*peaks);
        depth+=distant*(smoothstep(.472,.54,massif+.11*peaks)*9+4.4*value(pos*.206));
    }
    return depth;
}
struct Landscape{float4 clip:SV_POSITION;float3 pos:TEXCOORD0;float3 normal:TEXCOORD1;};
Landscape Field(uint index:SV_VertexID){
    float2 cell=float2(int(index%1141)-570,int(index/1141)-332);
    float2 excess=max(abs(cell)-float2(420,160),0);
    float2 pos=float2(35,0)+cell*.105+sign(cell)*excess*excess*excess*.000733;
    float height=terrainHeight(pos);
    Landscape result;result.pos=float3(pos.x,height,pos.y);result.clip=project(result.pos);
    float stepSize=.082+max(excess.x,excess.y)*max(excess.x,excess.y)*.0014;
    float across=terrainHeight(pos+float2(0,stepSize))-height;
    float along=terrainHeight(pos+float2(stepSize,0))-height;
    result.normal=normalize(float3(-along,stepSize,-across));return result;
}
float4 Ice(Landscape surface):SV_TARGET{
    float3 pos=surface.pos;float2 field=pos.xz;
    float3 ray=normalize(pos-origin.xyz);float distance=length(pos-origin.xyz);
    float2 uv=float2(dot(field,float2(.706,.708)),dot(field,float2(-.708,.706)));
    float bank=tex(uv*float2(.108,.392));
    float2 warped=uv*float2(.789,4.09)+bank*.832;
    float ice=1-smoothstep(.24,.403,bank*.681+tex(uv*.046)*.319);
    float rough=tex(warped*5.23),dust=tex(uv*142.36);
    float low=tex(warped),fine=tex(warped*19.23);
    float striation=tex(uv*float2(1.89,23.7)+low*2.22);
    float ripples=low*.33+rough*.29+striation*.19+fine*.12+dust*.07;
    float traces=rut(field);
    float side=abs(abs(field.y)-1.262);
    float travel=field.x+.231*smoothstep(43,66,field.x)+.018*smoothstep(0,43,field.x);
    float span=abs(frac(travel/.17292372+.138*side+.035*rough)-.5);
    float bar=1-smoothstep(.072,.18,span);
    float groove=lerp(bar,.237,smoothstep(.034,.198,fwidth(field.x)));
    float lip=exp(-121*pow(abs(side-.49),2))*(1-smoothstep(body.x+2,body.x+3,field.x));
    float ramp=sin(6.28318*(travel/.17292372+.138*side));
    float3 treadRelief=float3(.217*ramp,0,.177*sign(field.y)*(side-.36))*traces*(1-smoothstep(.044,.164,fwidth(field.x)));
    float closeup=1-smoothstep(1.,9.,distance);
    float2 grains=float2(tex(uv*float2(47,133)),tex(uv*float2(89,51)+fine));
    float3 normal=normalize(surface.normal+treadRelief+float3(.122*(rough-low)+.086*(striation-.5),0,.168*(low-.5)+.152*(fine-.5))
        +closeup*float3(.311*(grains.x-.5),0,.253*(grains.y-.5)));
    float shadow=visible(pos,14+13*smoothstep(2,9,length(pos-displacement())),.064,surface.clip.xy);
    float direct=saturate(dot(normal,sun));
    float clouds=fractal((field+float2(-1.43,.54)*time)*.024+18.4);
    float path=.497+.503*smoothstep(.367,.61,clouds);
    float3 diffuse=lerp(float3(.665,.753,.824),float3(.526,.638,.748),thaw);
    diffuse+=(ripples-.5)*.211+(bank-.5)*.066+(dust-.5)*.067+(normal.y-1)*.213;
    diffuse+=closeup*(.078*(grains.x-.5)+.039*(grains.y-.5));
    float3 rayColor=lerp(float3(.86,.859,.833),float3(1.302,.833,.402),thaw);
    float opening=(.35+.85*thaw)*(1-.82*storm);
    diffuse+=rayColor*path*opening*shadow*min(.66,direct)*.906;
    float shaft=thaw*smoothstep(.287,.62,clouds)*smoothstep(39,164,field.x);
    diffuse+=shaft*float3(.181,.084,.017);
    float slopeShadow=smoothstep(55,161,distance)*smoothstep(.04,.32,-dot(normal,sun));
    diffuse*=1-.32*slopeShadow;
    diffuse+=float3(.02,.026,.036)*pow(1-saturate(dot(-ray,normal)),4);
    diffuse=lerp(diffuse,diffuse*float3(.698,.835,.906)+.181*pow(saturate(dot(reflect(ray,normal),sun)),31),ice*.74);
    float2 delta=max(abs(field-float2(body.x,0))-float2(3.61,1.59),0);
    diffuse*=1-.36*exp(-dot(delta,delta)*1.71);
    diffuse*=1-.207*exp(-5.4*delta.x)*exp(-8*max(0,side-.309));
    float old=smoothstep(18,79,body.x-field.x);
    traces*=1-old*(.25+.612*bank);
    diffuse*=1-traces*(.131+.218*groove+.084*(fine-.5))-.159*lip;
    diffuse+=lip*(.046+.09*rough);
    float depth=dot(pos-origin.xyz,forward.xyz);
    return float4(diffuse,depth);
}

float4 loadAt(float2 pixel){return source.Load(int3(clamp(int2(pixel),int2(0,0),int2(1919,1079)),0));}
float ao(float2 pixel,float depth,float spin){
    float radius=clamp(.172*focal/depth,3,74);
    float2 dir=float2(cos(spin),sin(spin));float block=0;
    [unroll]for(int idx=0;idx<10;idx++){
        float extent=radius*(.155+.086*idx);
        float dz=depth-loadAt(pixel+dir*extent).a;
        float radiusWorld=depth*extent/focal;
        block+=saturate((dz-.29*radiusWorld)/(.007+radiusWorld))*(1-smoothstep(.072,.385,dz));
        dir=float2(-.73737*dir.x-.67549*dir.y,.67549*dir.x-.73737*dir.y);
    }
    return 1-.063*block;
}

float vapor(float3 pos,float3 relative){
    float2 wind=float2(6.13,-2.17)*time;
    float level=max(0,pos.y-2.87*smoothstep(43,66,pos.x)+1.98*smoothstep(76,125,pos.x));
    float2 uv=pos.xz+wind;
    float2 along=float2(uv.x*.213-uv.y*.084,uv.y*.827+uv.x*.291);
    float soft=value(along*.403+float2(.15,.72)*pos.y);
    float fold=noise(along*float2(.62,.84)+pos.y*float2(.78,2.68)+1.66*soft);
    float strands=noise(along*float2(2.1,4.72)+float2(.677,7.03)*pos.y+1.8*fold);
    float cloud=smoothstep(.265,.812,.54*soft+.279*fold+.181*strands);
    float flat=exp(-level*(1.47-.943*storm));
    float drifting=flat*(.054+.221*storm)*cloud*(.27+1.37*fold);
    float behind=saturate((-relative.x-1.3)*.43);
    float trail=exp(-.181*abs(relative.x+3.4))*behind;
    float channel=abs(abs(relative.z+.158*relative.x+.24)-1.29);
    float kicked=exp(-channel*channel/(.185+.18*abs(relative.x)))*exp(-level*2.5);
    float skirt=(1-smoothstep(3.077,4.462,abs(relative.x)))*exp(-3.51*level)*exp(-2.67*abs(abs(relative.z)-1.719));
    float plume=(trail*kicked*1.77+skirt*1.276)*(.166+1.25*cloud)*(.378+.947*strands);
    float gust=value(float2(.17*uv.x+.093*uv.y+.147*level,.31*uv.y-.043*uv.x+level*.579)+.382*soft);
    float veil=storm*(.008+.369*cloud*cloud+.071*fold)*(.31+1.327*gust*gust+.51*flat);
    return drifting*(1-.767*thaw)+plume+veil;
}

float3 lights(float3 direction,float depth,float optical){
    float3 energy=0;
    [unroll]for(int side=-1;side<=1;side+=2){
        float3 lamp=world(float3(4.493,2.57,side*1.365));
        float3 delta=lamp-origin.xyz;
        float dist=length(delta);float3 sight=delta/dist;
        float facing=dot(-sight,rotateBody(float3(1,0,0)));
        float behind=dot(delta,direction);
        float2 diff=float2(dot(direction-sight,horizontal.xyz),dot(direction-sight,vertical.xyz))*dist;
        float radius=length(diff);
        float halo=exp(-radius*3.11)*.542+exp(-radius*1.16)*(.087+.208*storm);
        float core=1-smoothstep(.074,.141,radius);
        float flare=exp(-abs(diff.x)*.928-abs(diff.y)*38)*.077;
        float transmission=exp(-min(7,optical)*.267);
        float attenuation=smoothstep(.0,.544,facing)*smoothstep(-.95,-.241,depth-behind);
        float cone=exp(-radius*.949)*storm*.182*pow(saturate(facing),3);
        energy+=(halo+core*1.27+flare+cone)*float3(1,.714,.37)*transmission*attenuation;
    }
    return energy;
}

float4 Air(float4 screen:SV_POSITION):SV_TARGET{
    float2 pixel=screen.xy;
    float4 raw=loadAt(pixel);float depth=raw.a;
    float3 ray=viewRay(pixel);float dist=depth*length(ray);ray=normalize(ray);
    float random=grain(pixel+.471*opt.z);
    float3 color=raw.rgb;
    if(dist<80)color*=lerp(ao(pixel,depth,random*6.283),1,smoothstep(24,80,dist));
    float traversal=min(35,dist);
    float integrated=0;
    [loop]for(int idx=0;idx<20;idx++){
        float fraction=(idx+random)/20;
        float3 pos=origin.xyz+ray*(traversal*fraction);
        integrated+=vapor(pos,pos-displacement());
    }
    float local=integrated*traversal/20;
    float bulk=(.00521+.00112*sin(.48*time))*(1-.464*thaw)*min(70,dist)+.00345*max(dist-70,0);
    float weather=storm*min(64,dist)*.064;
    float transmission=exp(-local-weather-(dist<8500?bulk:0));
    float3 fog=airlight(ray)+float3(.025,.026,.023)*saturate(local*.704);
    if(storm>.001){
        float3 eddy=origin.xyz+ray*min(dist,6.52);
        float2 wind=float2(5.12,-2.37)*time;
        float2 sheet=float2(eddy.z+.43*eddy.x,eddy.y+.058*eddy.x)+wind*.334;
        float coarse=fractal(sheet*float2(.963,1.981)+.14*eddy.x);
        float streak=fractal(sheet*float2(2.47,8.41)+1.024*coarse+.25*eddy.x);
        float flecks=tex(sheet*float2(6.32,36.5)+.74*streak);
        fog+=storm*float3(.956,.998,1.026)*(.207*(coarse-.545)+.11*(streak-.546)+.041*(flecks-.505));
    }
    fog+=thaw*pow(saturate(dot(ray,sun)),12)*float3(.207,.064,-.047);
    if(dist>8500)fog=lerp(color,fog,saturate(storm+.44*local));
    color=lerp(fog,color,transmission);
    color+=lights(ray,dist,local+weather+min(bulk,.56));
    return float4(color,depth);
}

uint hash(uint key){
    key^=key>>16;key*=0x7feb352d;key^=key>>15;key*=0x846ca68b;key^=key>>16;return key;
}
float dice(uint seed){return float(hash(seed)&0x00ffffff)/16777216.;}
struct Particle{
    float4 clip:SV_POSITION;
    float2 coord:TEXCOORD0;
    nointerpolation float3 strength:TEXCOORD1;
};
Particle Flake(uint index:SV_VertexID,uint instance:SV_InstanceID){
    Particle result;
    uint seed=instance*17+241;
    float3 anchor=float3(dice(seed),dice(seed+1),dice(seed+2));
    float scatter=dice(seed+3),speed=dice(seed+4),fade=dice(seed+5);
    float3 pos,velocity;float opacity,radius;
    if(instance<60000){
        float lengthBox=instance<6900?12:instance<35500?28:52;
        velocity=float3(-6.141-2.71*speed,-.156-.619*scatter,2.181+speed*.413);
        float3 offset=anchor*lengthBox+velocity*time;
        offset.y+=.272*sin(1.91*time+anchor.x*172)+.057*cos(6.66*time+anchor.y*329);
        float3 toEye=frac((offset-origin.xyz)/lengthBox+.5)-.5;
        pos=origin.xyz+toEye*lengthBox;
        float bounds=1-smoothstep(.362,.5,max(abs(toEye.x),max(abs(toEye.y),abs(toEye.z))));
        float intensity=.254+.163*smoothstep(8.9,12.68,time)+.59*storm-.341*smoothstep(17.15,23.34,time);
        opacity=(.163+.578*fade)*bounds*smoothstep(scatter-.14,scatter+.08,intensity)*(.88+.79*storm);
        radius=(.00133+.00356*speed*speed)*(1+.58*storm);
    }else{
        float lifetime=.321+.813*speed;
        float age=frac(time/lifetime+anchor.x)*lifetime;
        float side=anchor.z<.5?1:-1;
        float start=lerp(-3.36,3.18,pow(anchor.y,2.17));
        float lift=(.816+2.069*scatter)*(start< -2.3?1.19:.767);
        velocity=float3(-3.69-1.973*scatter,lift-age*7.8,side*(1.41*fade+.278));
        float3 offset=float3(start+velocity.x*age,.068+age*(lift-3.9*age),side*(1.276+.47*speed)+age*velocity.z);
        pos=world(offset);opacity=(.48+.43*fade)*(1-smoothstep(.33,1,age/lifetime))*smoothstep(-.01,.09,offset.y);
        radius=.0021+.0087*speed*speed;
    }
    float4 center=project(pos);
    float2 tail=focal*float2(dot(velocity,horizontal.xyz),dot(velocity,vertical.xyz))/max(.5,center.w);
    float2 direction=tail/max(.01,length(tail));float2 lateral=float2(direction.y,-direction.x);
    float2 uv=float2(index==1||index==4||index==5?1:-1,index==2||index==3||index==5?1:-1);
    float width=clamp(focal*radius/max(.4,center.w),.47,4.67);
    float sweep=min(22,length(tail)*(instance<60000?.0059+.0037*storm:.0018));
    float2 screen=uv.x*direction*(width+sweep)+uv.y*lateral*width;
    center.xy+=2*screen*center.w/canvas;
    opacity*=smoothstep(.235,1.19,center.w)*exp(-(.036+.067*storm)*max(0,center.w));
    if(opacity<.003)center=float4(0,0,0,-1);
    result.clip=center;result.coord=uv;result.strength=float3(opacity,center.w,.81+.47*speed+.127*storm);return result;
}
float4 Dust(Particle particle):SV_TARGET{
    float distance=dot(particle.coord,particle.coord);
    float cover=smoothstep(.0,.09,loadAt(particle.clip.xy).a-particle.strength.y);
    return float4(float3(.916,.975,1.047)*particle.strength.z,cover*particle.strength.x*saturate(1-distance));
}
float4 Expose(float4 screen:SV_POSITION):SV_TARGET{
    float4 color=loadAt(screen.xy);
    float spread=saturate(abs(focus/max(.35,color.a)-1)-.157);
    if(time<4&&spread>.038){
        float blend=smoothstep(.038,.622,spread);float3 blur=0;
        float2 step=float2(1,0);
        [unroll]for(int index=0;index<12;index++){
            float2 offset=step*sqrt((index+.5)/12)*spread*4.44;
            float4 sampleValue=loadAt(screen.xy+offset);
            blur+=sampleValue.rgb;step=float2(-.73737*step.x-.67549*step.y,.67549*step.x-.73737*step.y);
        }
        color.rgb=lerp(color.rgb,blur/12,blend*.905);
    }
    return float4(min(2.8,color.rgb),1)/opt.w;
}
float4 Grade(float4 screen:SV_POSITION):SV_TARGET{
    float2 pixel=screen.xy;float2 offset=(pixel/canvas-.5)*2;
    float3 color=loadAt(pixel).rgb;
    float3 around=(loadAt(pixel+float2(1,0)).rgb+loadAt(pixel-float2(1,0)).rgb+loadAt(pixel+float2(0,1)).rgb+loadAt(pixel-float2(0,1)).rgb)*.25;
    color+=clamp((color-around)*.294,-.031,.031);
    float vignette=dot(offset,offset*float2(.68,1));
    color*=1-.061*vignette-.032*vignette*vignette;
    float luminance=dot(color,float3(.2126,.7152,.0722));
    color=lerp(luminance.xxx,color,1.067);
    color=color*1.091-.049;
    color+=float3(.015,.03,.044)*pow(1-saturate(luminance),2);
    color=max(float3(.018,.025,.037),color);
    float3 peak=max(color-.781,0);
    color=min(color,.781)+.222*(1-exp(-peak*4.42));
    float emulsion=(grain(pixel+floor(time*24+.5)*float2(31.14,5.12))-.5)*.017;
    color+=emulsion;
    return float4(color,1);
}
