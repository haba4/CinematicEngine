#pragma once
#include "parts.hpp"

namespace coast {
void rotor(Scene& scene,Frame drive,double radius,double angle,C finish,int blades=7){
    Frame axle=drive.at(O,rz(angle));
    double hub=.31*radius;
    turnPart(scene,axle,titanium,{{-.19*radius,0},{-.19*radius,hub},{.16*radius,hub},
        {.22*radius,.8*hub},{.22*radius,0}},48);
    bolt(scene,axle.at(Z*(.22*radius)),.12*radius);
    for(int blade=0;blade<blades;blade++){
        Frame vane=axle.at(O,rz(turn*blade/blades));
        auto profile=[&](int row,int side,int face){
            double reach=row/9.,width=.14+.064*sin(pi*reach);
            return vane(V{side*width+.20*reach*reach,mix(.26,1.,reach),
                side*(.14-.071*reach)+face*.018*(1.22-.71*reach)}*radius);
        };
        for(int row=0;row<9;row++)for(int side:{-1,1}){
            scene.quad(profile(row,-side,side),profile(row+1,-side,side),
                profile(row+1,side,side),profile(row,side,side),finish);
            scene.quad(profile(row,side,side),profile(row+1,side,side),
                profile(row+1,side,-side),profile(row,side,-side),nickel);
        }
        scene.quad(profile(9,-1,-1),profile(9,-1,1),profile(9,1,1),profile(9,1,-1),nickel);
    }
}

void winch(Scene& scene,Frame base,double radius,double span,double angle,C coat,int laps=16){
    Frame drum=base.at(O,rz(angle));
    scene.beam(drum,-Z*(span*.5+.28*radius),Z*(span*.5+.28*radius),.83*radius,.83*radius,iron,48);
    for(int lap=0;lap<laps;lap++){
        Frame strand=drum.at(Z*(span*(double(lap)/laps-.5)));
        collar(scene,strand,radius,.82*radius,span*.98/laps,min(.055*radius,.2*span/laps),titanium,40);
    }
    for(int side:{-1,1}){
        Frame flange=drum.at(Z*(span*.5*side),{X,Y*side,Z*side});
        collar(scene,flange,1.36*radius,.6*radius,.19*radius,.034*radius,coat,64);
        collar(scene,flange.at(Z*(.16*radius)),1.36*radius,1.24*radius,.065*radius,.014*radius,nickel,64);
        for(int index=0;index<8;index++){
            Frame rib=flange.at(Z*(.18*radius),rz(turn*index/8));
            panel(scene,rib.at(X*(.86*radius)),.72*radius,.17*radius,.06*radius,.085*radius,index?coat:bone);
            bolt(scene,rib.at(V{1.09,0,.085}*radius),.057*radius);
        }
        collar(scene,flange.at(Z*(.24*radius)),.53*radius,.32*radius,.10*radius,.02*radius,nickel,40);
        studs(scene,flange.at(Z*(.34*radius)),.425*radius,.045*radius,8);
    }
}

template<class Curve> void cable(Scene& scene,Frame base,Curve path,double radius,int segments=64,C metal=titanium){
    if(segments<1 || radius<=0)return;
    array<V,24> previous{},ring{};
    V prior=path(0.),normal=Z;
    double run=0;
    for(int segment=0;segment<=segments;segment++){
        double phase=double(segment)/segments;
        V pos=path(phase),tangent=(path(min(1.,phase+.001))-path(max(0.,phase-.001))).unit();
        if(tangent.len()<.99)throw invalid_argument("Cable needs a regular curve");
        if(abs(normal.dot(tangent))>.999)normal=abs(tangent.x)<.9?X:Y;
        normal=(normal-tangent*tangent.dot(normal)).unit();
        V binormal=tangent.cross(normal);
        run+=(pos-prior).len();prior=pos;
        for(int index=0;index<24;index++){
            double angle=turn*index/24+run*5.1;
            ring[index]=base(pos+(normal*cos(angle)+binormal*sin(angle))*(index%3?radius:.92*radius));
        }
        if(segment)for(int index=0;index<24;index++){
            int next=(index+1)%24;
            C color=fmod(run,1.38)<.118?0x08ffd363:index%3?metal:iron;
            scene.quad(previous[index],previous[next],ring[next],ring[index],color);
        }
        previous=ring;
    }
}
}
