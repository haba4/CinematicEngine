#pragma once
#include "film.hpp"

namespace coast {
struct Environment {
    double seaLevel=0, waves=1, wear=1, wetness=1;
    V sun{.33,.81,.52}, center{};
    double shadowRadius=16, shadowStrength=1;
    V lamp{}, direction=X;
    double power=0, separation=0;
    double halfLength=1, halfWidth=.45, wake=0;
};

void setup(Constants& params,Frame model={},Environment env={}){
    V sun=env.sun.unit(),aim=env.direction.unit();
    if(sun.y<.01 || aim.len()<.99 || env.shadowRadius<=0 || env.halfWidth<=0 || env.halfLength<env.halfWidth)
        throw invalid_argument("Check daylight direction, lamp, shadow radius and wake size");
    V across=(abs(sun.y)<.95?Y:X).cross(sun).unit();
    V lateral=(abs(aim.y)<.99?Y:X).cross(aim).unit();
    params.body={model.o,sat(env.wake)};
    params.axisX={model.b.x,env.halfLength};
    params.axisY={model.b.y,env.seaLevel};
    params.axisZ={model.b.z,env.halfWidth};
    params.lamp={env.lamp,env.separation};
    params.aim={aim,env.power};
    params.portal={env.center,env.shadowRadius};
    params.grip={sun,sat(env.shadowStrength)};
    params.rings[0]={across,sat(env.waves)};
    params.rings[1]={sun.cross(across),sat(env.wear)};
    params.rings[2]={lateral,sat(env.wetness)};
}
}
