#define SOUTH
#include "film.hpp"
#include "cabin.hpp"
#include "drive.hpp"

double hermite(double phase,double initial,double final){
    return phase*(initial+phase*(3-2*initial-final+phase*(initial+final-2)));
}

void stage(Scene& scene,Beat& beat){
    const double time=beat.seconds,phase=beat.u;
    Ride pose(time);
    double wind=smooth(10.74,13.47,time)*(1-smooth(13.40,17.877,time));
    scene.low={pose.along,pose.height,pose.pitch};
    scene.high={time,pose.bank,pose.travel};
    scene.sun={.733,.396-.206*smooth(20,30,time),-.629};
    scene.farFog=.012+.004*sin(.48*time)+.239*wind;
    V anchor{pose.along,pose.height,0},camera{},target{};
    double lens=35,roll=0,motion=1;
    switch(beat.shot){
        case 0:{
            double delay=1.67,elapsed=max(time-.246,0.);
            double drift=2.68*(min(time,.246)+(elapsed<=delay?elapsed*(1-.5*elapsed/delay):.5*delay));
            double bias=smooth(.05,.94,phase);
            camera={5.34-drift-1.184*bias,.536+.183*bias,3.258+.641*bias};
            target={camera.x-.881-1.66*bias,.49+.118*bias,1.43};
            roll=-.023+.019*bias;motion=.46;
            break;
        }
        case 1:{
            double rise=hermite(phase,.51,.43),swing=hermite(phase,1.05,.44);
            double angle=.344+.543*swing,range=7.39+6.56*hermite(phase,.76,.69);
            camera={range*cos(angle),.984+2.084*rise,range*sin(angle)};
            target={2.797-2.023*hermite(phase,.68,.59),1.962+.427*rise,.213};lens=28;
            break;
        }
        case 2:{
            camera={1.03-2.62*sin(pi*phase)+.67*phase,2.01+.442*phase,15.67-.818*phase};
            target={.93-1.247*sin(pi*phase)+.219*phase,2.22+.126*phase,0};lens=40;
            break;
        }
        case 3:{
            double progression=hermite(phase,.16,1.22);
            camera={20.22-6.495*progression,2.22-.352*phase,3.092+1.586*phase};
            camera.y+=ground(pose.along+camera.x,camera.z)-pose.height;
            target={1.791+.616*phase,1.833+.327*phase,.221};lens=50;
            break;
        }
        case 4:{
            double lift=hermite(phase,.25,1.09);
            camera={-10.89-6.535*lift,3.175+9.802*lift,7.382-2.35*phase};
            target={.706+2.37*lift,2.107-1.27*lift,-.691-.392*phase};lens=28;motion=.7;
            break;
        }
        default:{
            double lift=hermite(phase,.531,.056);
            camera={-19.11-56.08*lift,15.48+30.46*lift,9.27+28.871*lift};
            target={5.63+21.51*lift,1.16+9.81*lift,-1.46+2.41*lift};lens=24;motion=.26;
            break;
        }
    }
    camera=anchor+camera+V{.023*sin(1.533*time),.022*sin(2.388*time)+.009*sin(5.09*time),.031*cos(1.45*time)}*motion;
    target=anchor+target+V{.026*sin(1.98*time),.027*cos(1.707*time),.023*cos(2.01*time)}*motion;
    scene.camera(camera,target,lens,roll+motion*.0026*sin(1.74*time));
    tractor(scene,pose,beat.shot,time);
}

const Film film{24,{{"The machine",96,stage},{"Hero reveal",96,stage},{"Pushing forward",120,stage},
                    {"Whiteout",120,stage},{"The ascent",144,stage},{"Against the impossible",144,stage}}};
