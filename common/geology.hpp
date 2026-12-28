#pragma once
#include "scene.hpp"

namespace coast {
constexpr C thinIce=0x0684d3ef;
constexpr C oldIce=0x0693d0df,blueIce=0x066bb1c9,firn=0x06d4e8ee;
constexpr C basalt=0x076c6c66,shale=0x0749575f,stone=0x078b8273,slate=0x0759686c;
double strata(double east,double level,unsigned seed){
    int column=int(floor(east)),row=int(floor(level));
    double phase=smooth(0,1,east-column),rise=smooth(0,1,level-row);
    unsigned key=seed+column*19489u+row*230003u;
    return mix(mix(noise(key),noise(key+19489),phase),mix(noise(key+230003),noise(key+249492),phase),rise)-.5;
}
double relief(double east,double level,unsigned seed){
    return strata(east,level,seed)+.44*strata(2.53*east,level*2.28,seed+252)+.21*strata(east*6.01,level*5.36,seed+127)+.098*strata(east*14,level*15,seed+743);
}
template<class Point> void patch(Scene& scene,int columns,int rows,C color,Point vertex){
    vector<V> first(columns+1),second(columns+1);
    for(int row=0;row<=rows;row++){
        for(int column=0;column<=columns;column++)second[column]=vertex(double(column)/columns,double(row)/rows);
        if(row)for(int column=0;column<columns;column++){
            if((row+column)%2)scene.quad(first[column],first[column+1],second[column+1],second[column],color);
            else scene.quad(first[column+1],second[column+1],second[column],first[column],color);
        }
        swap(first,second);
    }
}
void mass(Scene& scene,Frame base,V scale,C color,unsigned seed,int sides=32,int tiers=10,double skew=.19){
    if(scale.x<=0 || scale.y<=0 || scale.z<=0 || tiers<1)return;
    bool ice=color>>24==6;
    int steps=max(2,sides/4);
    double bevel=.53+.29*noise(seed+18),cant=.38*(noise(seed+42)-.5);
    double slope=.26*(noise(seed+23)-.5),tilt=noise(seed+38)-.5;
    double split=(noise(seed+177)-.5)*1.15;
    auto shape=[&](V coord){
        double east=coord.x,up=coord.y,across=coord.z;
        double clip=max({1.,(abs(east+cant*up)+abs(across))/(1.22+bevel*.48),
            (abs(up+slope*across)+abs(east))/(1.07+bevel),
            (abs(across)+abs(up+tilt*east*.37))/(1.12+bevel),
            (.83*east-.6*across+up*tilt)/(.91+bevel*.31)});
        V rock=coord*(1/clip);
        double run=rock.x+.47*rock.z,grain=rock.y+.12*run;
        double rough=relief(run*1.94+rock.y*.52,rock.z*1.52-grain*1.81,seed+212);
        double strataLine=grain+.076*rough;
        double joint=rock.x+rock.z*.24+rock.y*(.1+cant)+rough*.094-split;
        double seam=1-smooth(.008,.142,abs(joint));
        double erosion=strata(run*1.44,grain*8.73,seed+8);
        double flute=strata((run+.08*rough)*6.31,rock.y*1.5-rock.z,seed+43);
        double width=.94+.16*rough+(ice?.123*flute:.174*erosion)-seam*(ice?.17:.11);
        double ledge=smooth(-.044,.031,strataLine+split*.5);
        width+=(ice?.13:.055)*up+.064*(ledge-.5);
        V point{rock.x*width+skew*rock.y,rock.y*.91+rock.x*cant+rock.z*slope+.088*rough,rock.z*width};
        if(ice){
            double aspect=sat(scale.x/scale.y);
            point.y=rock.y*.91+(point.y-rock.y*.91+.21*tilt*rock.x+.081*flute)*(.24+.76*aspect);
            point.y-=seam*(.043+.16*smooth(.24,.91,rock.y))*(.33+.67*aspect);
            if(scale.y<1.1)point.y+=rough*.31+.1*erosion;
        }else point.y+=.055*erosion;
        return base(scale.times(point));
    };
    for(double side:{-1.,1.}){
        patch(scene,steps,tiers,color,[&](double along,double rise){return shape({side*(2*along-1),2*rise-1,side});});
        patch(scene,steps,tiers,color,[&](double along,double rise){return shape({side,2*rise-1,side*(1-2*along)});});
        patch(scene,steps,steps,color,[&](double along,double depth){return shape({2*along-1,side,side*(1-2*depth)});});
    }
}
}
