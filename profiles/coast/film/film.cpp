#include "coast.hpp"
#include "geology.hpp"
#include "drive.hpp"

using namespace coast;

Frame carriage(double time){
    return {{1.54*(time-3),.045*sin(3*time),0},rz(.029*sin(2.3*time))*rx(.041*cos(2.9*time))};
}

void buildSet(Scene& scene){
    for(unsigned index=0;index<46;index++){
        double east=-32+1.44*index,depth=-6-14*noise(index+76);
        double height=1.8+8*noise(index+710);
        mass(scene,{{east,-1,depth},ry(index*.73)},{2.1+noise(index+44),height,2.7},
            index%5?blueIce:basalt,index+14,52,15,.34*(noise(index+49)-.5));
    }
    for(unsigned index=0;index<110;index++){
        double size=.22+1.6*noise(index+42);
        V center{-16+32*noise(index+823),-4.7+noise(index+492),-8+13*noise(index+83)};
        mass(scene,{center,ry(index*1.3)},{size*1.32,size,size},index%2?stone:slate,index+195,28,8);
    }
    scene.box({},{0,-5.4,0},{54,.3,40},basalt);
    mass(scene,{{9.41,-1.2,.1},ry(-.44)},{1.2,3.48,2.1},oldIce,18,72,26);
    mass(scene,{{-7.58,.08,2.85},ry(.23)},{1.3,.61,1.15},firn,56,52,14);
    mass(scene,{{5.3,-.16,-2.8},ry(.13)},{2.6,.6,1.6},oldIce,79,56,18);
    mass(scene,{{3.61,-1.42,1.82},ry(.42)},{.46,1.66,.16},thinIce,238,60,22,-.26);
    scene.group=1;
    for(int side:{-1,1}){
        Frame runner{{0,-.045,.68*side},{X,Y,Z*side}};
        block(scene,runner.at({0,0,-.24}),4.32,.65,.48,.21,navy);
        block(scene,runner.at({0,.14,.239}),4.19,.24,.048,.075,enamel);
        for(int index=-4;index<=4;index++){
            Frame pad=runner.at({.43*index,.06,.28});
            block(scene,pad,.12,.44,.04,.033,seal);
            for(double height:{-.14,.14})bolt(scene,pad.at(Y*height+Z*.04),.023);
        }
    }
    block(scene,{{0,.32,-.91}},4.04,.18,1.82,.066,titanium);
    for(int index=-9;index<=9;index++)scene.box({},{.201*index,.423,0},{.183,.031,1.72},iron);
    Frame housing{{-.86,1.07,-.66}};
    casting(scene,housing,{{-.94,-.62},{.87,-.62},{.87,.21},{.48,.59},{-.67,.59},{-.94,.33}},1.29,.04,enamel);
    Frame front=housing.at(Z*1.29);
    block(scene,front.at({-.45,-.035,0}),.82,.84,.048,.085,navy);
    exchanger(scene,front.at({-.45,-.03,.049}),.69,.63,16);
    block(scene,front.at({.35,-.08,0}),.72,.94,.041,.086,vermilion);
    panel(scene,front.at({.35,-.08,.041}),.666,.888,.066,.026,enamel);
    for(int side:{-1,1}){
        latch(scene,front.at({.49,.31*side-.08,.068}),1.24);
        linkFlange(scene,front.at({.2,.17*side-.08,.068}),.065);
    }
    for(int index=0;index<3;index++)block(scene,front.at({-.69+.22*index,-.494,.001}),.19,.069,.013,.013,bone);
    Frame wheel{{-.87,1.66,0},ry(-.68)};
    for(int side:{-1,1})channel(scene,wheel,{.51*side,-.06,0},{.38*side,.43,0},.09,.12,iron);
    collar(scene,wheel.at({0,.49,-.1}),.485,.424,.23,.015,navy,72);
    collar(scene,wheel.at({0,.49,.118}),.488,.431,.027,.009,enamel,72);
    studs(scene,wheel.at({0,.49,.145}),.459,.014,16);
    for(int side:{-1,1}){
        Frame frame{{.83,.44,.42*side},{X,Y,Z*side}};
        casting(scene,frame,{{-.67,0},{.67,0},{.21,.66},{-.21,.66}},.075,.017,iron);
        for(double offset:{-.52,.52})bolt(scene,frame.at({offset,.068,.079}),.033);
    }
    for(int side:{-1,1}){
        Frame rail{{0,.44,.82*side}};
        for(double station:{-1.89,-.93,.018,1.73})scene.beam(rail,X*station,{station,.38,0},.026,.026,nickel,12);
        scene.beam(rail,{-1.89,.38,0},{.018,.38,0},.027,.027,bone,16);
        scene.beam(rail,{.018,.38,0},{.16,0,0},.027,.027,bone,12);
        scene.beam(rail,{1.73,.38,0},{1.49,0,0},.027,.027,bone,12);
    }
    scene.beam({},V{.47,.41,0},{.47,1.21,0},.054,.054,iron,24);
    scene.ball({},{.47,1.212,0},{.075,.098,.075},amber,{},16);
    for(int side:{-1,1}){
        Frame head{{1.61,-.42,.57*side},{Z,Y,X}};
        collar(scene,head,.17,.113,.331,.013,iron,40);
        collar(scene,head.at(Z*.304),.176,.12,.049,.009,nickel,40);
        scene.beam(head,{0,0,.316},{0,0,.342},.114,.114,bulb,32);
        studs(scene,head.at(Z*.353),.15,.012,12);
    }
}

void stage(Scene& scene,Beat& beat){
    double time=beat.seconds;
    scene.group=1;
    rotor(scene,{{-.87,2.15,0},ry(-.68)},.411,6.2*time,nickel);
    winch(scene,{{.83,.958,0}},.35,1.026,-1.8*time,enamel);
    cable(scene,{},[&](double phase){return V{.83+1.41*sin(phase*pi*.5),1.326-1.008*phase*phase,.01};},.031);
    double drop=1.48+.58*sin(1.15*time);
    V hook{2.24-.29*drop,-drop,.01};
    cable(scene,{},[&](double phase){return mix(V{2.24,.318,.01},hook,phase)+X*(.1*sin(pi*phase));},.031);
    Frame weight{hook,rz(-.23)};
    collar(scene,weight.at({0,-.14,-.06}),.164,.082,.12,.014,nickel,36);
    block(scene,weight.at({0,-.43,-.19}),.65,.464,.38,.078,enamel);
    for(int index=-1;index<=1;index++)block(scene,weight.at({index*.17,-.43,.191},rz(-.29)),.073,.37,.016,.012,navy);
    V center=carriage(time).o;
    if(beat.shot==0)scene.camera(center+V{-5.6+3*beat.u,2.89-.69*beat.u,7.3},center+V{-.45,.81,0},39);
    if(beat.shot==1)scene.camera(center+V{1.92-1.31*beat.u,1.83,3.08},center+V{.14+.59*beat.u,.96,0},49);
    if(beat.shot==2)scene.camera(center+V{4.36-3.74*beat.u,-2.84,5.31},center+V{1.54,-1.26,0},36);
}

void lighting(Constants& params,const Beat& beat){
    Frame model=carriage(beat.seconds);
    Environment env;
    env.halfLength=2.16;env.halfWidth=.91;env.wake=.93;
    env.lamp=model({1.699,-.42,0});env.direction=model.b*V{1,-.2,0};
    env.power=.68;env.separation=.57;
    setup(params,model,env);
}

const Film film{24,{{"Channel",48,stage},{"Drum",48,stage},{"Below",48,stage}}};
