#include "film.hpp"
#include "hardware.hpp"
#include "channel.hpp"

Frame track(double time){
    double drive=smooth(1.6,6.5,time);
    V center{-6+1.21*time+.24*time*drive,.08+.24*sin(time*.84)-.27*drive,.37*cos(time*.72)};
    return {center,ry(.11*sin(time*.72))*rz(.042*cos(time*.84))*rx(-.056*sin(1.52*time))};
}

double sweep(double time){return -.34+.51*smooth(2.24,5.27,time)-.38*smooth(5.39,7.93,time);}

double driveCurve(double time,bool integral){
    auto ramp=[&](double start,double end){
        double phase=sat((time-start)/(end-start));
        if(!integral)return smooth(0,1,phase);
        return (end-start)*phase*phase*phase*(1-.5*phase)+max(0.,time-end);
    };
    return .13*(integral?time:1)+.36*ramp(1.45,3.46)-.28*ramp(6.25,7.96);
}

void lighting(Constants& params,const Beat& beat){
    double time=beat.seconds;
    Frame hull=track(time);
    params.body={hull.o,driveCurve(time,false)};
    params.axisX={hull.b.x,0};params.axisY={hull.b.y,0};params.axisZ={hull.b.z,0};
    params.lamp={hull({1.56,-.386,0}),.736};params.aim={hull.b*rz(sweep(time))*X,0};
    params.portal={V{180,-120,0},0};params.grip={O,0};
    for(auto& slot:params.rings)slot={X,0};
    params.rings[0]={V{.48,.072,.945},.219};
}

void buildSet(Scene& scene){
    scene.group=1;surveyor(scene);
    scene.group=0;channel(scene);
}

void stage(Scene& scene,Beat& beat){
    double time=beat.seconds,phase=beat.u,ease=smooth(0,1,phase);
    Frame hull=track(time);
    scene.group=1;movingParts(scene,6*time+28*driveCurve(time,true),sweep(time));
    if(beat.shot==0){
        V camera=hull({-1.18+2.16*phase,.38-.32*ease,3.61+.18*ease});
        scene.camera(camera,hull({-.067+.494*ease,.071-.038*phase,.925}),61,-.054+.067*ease);
    }else{
        V anchor=track(time-.34).o;
        V camera=anchor+V{4.46-6.71*phase,.47+1.81*ease,6.26+7.23*ease};
        V target=hull.o+V{.47+2.64*ease,-.07+.31*ease,-.17-.52*ease};
        scene.camera(camera,target,33,.038-.061*ease);
    }
}

const Film film{24,{{"Pressure seal",48,stage},{"Sounding the keel",144,stage}}};
