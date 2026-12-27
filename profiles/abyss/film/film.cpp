#include "film.hpp"
constexpr double tau=pi*2;
constexpr C steel=0x01768782,chrome=0x01b0bab9,black=0x01262c30,rubber=0x02323b40,
    ivory=0x00ede9d8,yellow=0x00fba321,glass=0x0317333d,beamWhite=0x04ffeabd,nav=0x05ff761c,
    slate=0x06425557,sand=0x07776e5f,alloy=0x08627471,basalt=0x08314043,bronze=0x0878644a,
    vein=0x0957ffee,amber=0x0afb9238,trail=0x0ba7ffea,plasma=0x0cf58528;
const V gate{53,-33,0};
const double slope=.19;
const V radial{sin(slope),cos(slope),0},outward{-cos(slope),sin(slope),0};
const Basis wall{Z,radial,outward};
struct Key {double seconds;V position,velocity;};
V route(double time){
    static const Key keys[]={
        {0,{-2.79,1.51,-.53},O},{4.5,{-2.79,1.51,-.53},O},
        {6,{-3.24,1.94,-.59},{.12,.45,0}},{8,{-.35,2.64,-.41},{2.88,.1,.25}},
        {11,{8.88,2.52,.3},{3.25,-.08,.04}},{17,{24.6,2.26,0},{2.38,-.22,-.25}},
        {20,{34.9,.02,-1},{4.4,-1.97,-.15}},{24,{46.25,-8.6,-.22},{.46,-.4,.22}},
        {27,{46.83,-9.12,.11},{.06,-.09,.02}},{30,{47.7,-10.2,.12},{.92,-1.39,.09}},
        {33,{51.42,-17.77,.75},{1.07,-3.27,.69}},{35.65,{52.27,-24.4,3.2},{-.79,-.75,1.03}},
        {37.3,{49.4,-23.42,4.32},{-2.72,1.94,.21}},{40.55,{37.35,-11.6,4.42},{-4.5,4.31,-.08}},
        {43.7,{23.12,4.9,4.1},{-4.24,3.46,.03}},{47,{11.55,10.62,4.34},{-3.22,1.03,.35}},
        {52,{-4.7,16,7},{-3.09,.73,.31}},{60,{-25.66,19.55,8},{-2,.21,.06}}
    };
    for(size_t index=1;index<size(keys);++index){
        auto prev=keys[index-1],next=keys[index];
        if(time>next.seconds)continue;
        double span=next.seconds-prev.seconds,phase=sat((time-prev.seconds)/span);
        return mix(prev.position,next.position,smooth(0,1,phase))+
            (prev.velocity*(1-phase)-next.velocity*phase)*(span*phase*(1-phase));
    }
    return keys[size(keys)-1].position;
}
double power(double time){return .1+.23*smooth(5,8,time)-.2*smooth(21,25,time)+.21*smooth(27,30,time)+.65*smooth(32,37,time)-.69*smooth(41,48,time);}
Frame ship(double time){
    double sway=smooth(4.61,7,time),turn=smooth(31.15,37.84,time);
    double yaw=-pi*turn+.059*sin(.91*time)*sway;
    double pitch=.094*smooth(4.8,6,time)-.14*smooth(6.6,10,time)-.47*smooth(16.7,21,time)+.22*smooth(21.5,25,time)
        -.16*smooth(28,31.7,time)+1.1*smooth(31.8,38,time)+.13*smooth(39,42,time)-.61*smooth(42.5,46,time)-.09*smooth(51,57,time);
    double roll=sway*(.047*sin(time*1.73)+.119*sin(1.11*time)*smooth(16,18,time)*(1-smooth(21,24,time))-.49*sin(pi*turn)+.18*sin(2.72*time)*smooth(34,36,time)*(1-smooth(39,42,time)));
    return {route(time)+V{.04*cos(time*1.7),.068*sin(time*1.52),.075*cos(time)}*sway,ry(yaw)*rz(pitch+.025*sin(time*1.9)*sway)*rx(roll)};
}
V lampDirection(double time){
    double angle=-.82+.54*smooth(4,7.1,time)-.17*smooth(17.1,22,time)-.11*smooth(23,26,time)+.56*smooth(30.5,35,time);
    return rz(angle)*X;
}
V relic(double time){
    double drop=sat((time-3.62)/.88);
    return {-.37*smooth(.7,3.62,time)-.055*drop,.068+.259*(1-pow(1-sat(time/2.26),2))-.259*drop*drop,.145*smooth(1.4,3.55,time)+.031*drop};
}
void lighting(Constants& params,const Beat& beat){
    double time=beat.seconds;
    Frame vessel=ship(time);
    params.body={vessel.o,power(time)};params.axisX={vessel.b.x,smooth(26,35,time)*(1-smooth(41,47,time))};
    params.axisY={vessel.b.y,smooth(23.8,31,time)};params.axisZ={vessel.b.z,smooth(28,37.5,time)};
    params.lamp={vessel({1.72,.075,0}),.697};params.aim={vessel.b*lampDirection(time),slope};
    params.portal={gate,smooth(42,58,time)};params.grip={relic(time),smooth(.1,1.3,time)};
    for(int layer=0;layer<6;layer++){
        double start=23.84+.91*layer;
        double progress=smooth(start,start+9+layer*.48,time),drift=smooth(start+5,57,time);
        double angle=(layer%2?-1:1)*((.46+layer*.125)*progress+.4*drift);
        params.rings[layer]={V{cos(angle),sin(angle),-progress*(.7+layer*.16)},progress};
    }
}
#include "vehicle.hpp"
#include "seabed.hpp"
void buildSet(Scene& scene){
    scene.group=1;vehicle(scene);
    scene.group=0;seabed(scene);structure(scene);
}
void stage(Scene& scene,Beat& beat){
    double time=beat.seconds,phase=beat.u,ease=smooth(0,1,phase),lens=35,bank=0;
    Frame vessel=ship(time);V anchor=vessel.o,cam{},look{};
    switch(beat.shot){
        case 0:{
            lens=70;double shift=smooth(3.57,4.91,time);
            cam={.54-.405*phase,.79-.16*phase,2.82-.19*phase};
            look=mix(relic(time)*.59+V{.062,.094,0},V{-.04,.138,-.118},shift);bank=-.029+.03*ease;break;
        }
        case 1:
            cam=anchor+V{3.45-6.9*phase,.21+1.77*phase,7.8+1.64*phase};
            look=anchor+V{1.05+.19*phase,-.75,0};bank=-.046+.059*ease;break;
        case 2:
            lens=40;cam=anchor+V{-3.9-2.4*phase,-1.72+2.29*phase,8.31-.12*phase};
            look=anchor+V{1.54+1.73*phase,-.28-.15*phase,-1.36};bank=.041-.069*phase;break;
        case 3:{
            lens=24;cam=mix(V{18.6,4.96,2.4},V{15,35,24},ease);
            look=mix(anchor+V{3,-.9,0},V{53,-28.6,-3},ease);bank=.063*sin(tau*phase);break;
        }
        case 4:
            lens=50;cam={44.51+1.95*phase,-7.56-1.06*phase,11.42};
            look=anchor+V{.78,-.36-.25*phase,-.1};bank=-.02-.06*ease;break;
        case 5:
            cam=ship(time-.32).o+V{-5.42-9.86*ease,-2.85+phase,15.3+.84*phase};
            look=anchor+V{1.35-1.8*ease,-2.09-1.39*ease,0};bank=-.08+.15*ease;break;
        case 6:
            lens=40;cam=ship(time-.18).o+V{-5.18+10.75*smooth(0,.73,phase),2.61+9.62*ease,10.96-2.52*ease};
            look=anchor+V{-.72,.22,.35};bank=.09*sin(phase*tau-.51);break;
        case 7:
            lens=28;cam={22.6-24.5*phase,10.3+15.1*phase,12.12+16.9*phase};
            look=mix(anchor,V{42,-11,0},.16+.19*phase);bank=-.055*(1-ease);break;
        case 8:
            lens=24;cam={-16-15*phase,32+15*phase,83+31*phase};
            look={38+3*phase,-20-8*phase,-4};bank=.047-.032*phase;break;
        default:{
            double settle=1-pow(1-phase,4);
            cam={-65-4.5*settle,76+2*settle,199+3*settle};look={37,-29,-5};bank=.012;break;
        }
    }
    double amplitude=beat.shot==0?.004:.033;
    scene.camera(cam+V{sin(1.15*time),sin(1.39*time),cos(.72*time)}*amplitude,look,lens,bank+.0017*sin(time*1.82));
    scene.group=0;arm(scene,vessel,time);rotors(scene,vessel,time);
}
const Film film{30,{{"THE FRAGMENT",150,stage},{"FOLLOW THE LINE",180,stage},{"NOT ROCK",180,stage},
    {"THE OPENING",210,stage},{"AWAKENING",180,stage},{"THE PULL",180,stage},{"ESCAPE",180,stage},
    {"OUT OF THE CURRENT",210,stage},{"THE EYE",210,stage},{"ABYSS",120,stage}}};
