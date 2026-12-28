#pragma once
#include "scene.hpp"
#include <stdexcept>

namespace coast {
constexpr double turn=2*pi;
constexpr C enamel=0x00f4641b, vermilion=0x00c73712, bone=0x00f1ebd5, navy=0x0022323c;
constexpr C nickel=0x01c3c9c9, titanium=0x0177888f, iron=0x01394951, brass=0x01d7994a;
constexpr C seal=0x0220282b, pane=0x0320424a, bulb=0x04ffedbc, amber=0x05ff7f1e;
struct Section { double depth, radius; };
void turnPart(Scene& scene,Frame axis,C color,initializer_list<Section> stations,int steps=56){
    if(stations.size()<2 || steps<3)return;
    auto point=[&](Section station,double angle){
        return axis({station.radius*cos(angle),station.radius*sin(angle),station.depth});
    };
    auto last=*stations.begin();
    for(auto next=stations.begin()+1;next!=stations.end();++next){
        for(int sector=0;sector<steps;++sector){
            double start=turn*sector/steps,finish=turn*(sector+1)/steps;
            V rear=point(last,start),front=point(*next,finish);
            if(last.radius>0)scene.tri(rear,point(last,finish),front,color);
            if(next->radius>0)scene.tri(rear,front,point(*next,start),color);
        }
        last=*next;
    }
}

void collar(Scene& scene,Frame axis,double radius,double inner,double length,double bevel,C color,int steps=56){
    turnPart(scene,axis,color,{{0,inner},{0,radius-bevel},{bevel,radius},{length-bevel,radius},
        {length-.28*bevel,radius-.28*bevel},{length,radius-bevel},{length,inner+bevel},
        {length-bevel,inner},{0,inner}},steps);
}

void bolt(Scene& scene,Frame axis,double radius){
    turnPart(scene,axis,iron,{{0,radius*1.35},{radius*.22,radius*1.35},{radius*.3,radius*1.23},{radius*.3,0}},16);
    turnPart(scene,axis,nickel,{{radius*.27,radius},{radius*.83,radius},{radius*.99,radius*.85},
        {radius*.99,radius*.43},{radius*.76,radius*.43}},6);
    turnPart(scene,axis,seal,{{radius*.77,0},{radius*.77,radius*.44}},6);
}

void panel(Scene& scene,Frame frame,double width,double height,double corner,double depth,C color){
    auto vertex=[&](int index,double inset,double offset){
        int sector=(index/7)%4;
        double angle=(sector+(index%7)/6.)*pi*.5;
        return frame({(sector==0||sector==3?1:-1)*(width*.5-corner)+(corner-inset)*cos(angle),
                      (sector<2?1:-1)*(height*.5-corner)+(corner-inset)*sin(angle),offset});
    };
    double lip=min({.012,corner*.62,depth*.62});
    for(int index=0;index<28;index++){
        V rim=vertex(index,0,depth-lip),edge=vertex(index+1,0,depth-lip);
        V top=vertex(index,lip,depth),next=vertex(index+1,lip,depth);
        scene.quad(vertex(index,0,0),vertex(index+1,0,0),edge,rim,color);
        scene.quad(rim,edge,next,top,color);
        scene.tri(top,next,frame({0,0,depth}),color);
    }
}

constexpr C darkSteel=0x01425560;
constexpr C voidBlack=0x020e171b, pewter=0x01939d9a;
C edgePaint(C coat){return coat>>24?coat:coat|0x08000000;}

void casting(Scene& scene,Frame base,initializer_list<V> outline,double depth,double bevel,C finish){
    int count=int(outline.size());
    if(count<3 || depth<=0 || bevel<0)throw invalid_argument("Invalid casting");
    double direction=0;
    auto point=[&](int index){return outline.begin()[(index+count)%count];};
    for(int index=0;index<count;index++)direction+=point(index).cross(point(index+1)).z;
    auto corner=[&](int index,double inset,double level){
        V pivot=point(index),before=(pivot-point(index-1)).unit(),after=(point(index+1)-pivot).unit();
        if(before.cross(after).z*direction<=0)throw invalid_argument("Expected a convex XY outline");
        V inward=Z.cross(before+after)*((direction<0?-1.:1.)/(1+before.dot(after)));
        return base(pivot+inward*inset+Z*level);
    };
    double roll=min(bevel,depth*.45);
    for(int index=0;index<count;index++){
        int next=index+1;
        V foot=corner(index,0,0),heel=corner(next,0,0);
        V left=corner(index,0,depth-roll),right=corner(next,0,depth-roll);
        V first=corner(index,bevel,depth),last=corner(next,bevel,depth);
        scene.quad(foot,heel,right,left,finish);
        scene.quad(left,right,last,first,edgePaint(finish));
        if(index>0 && next<count){
            scene.tri(corner(0,bevel,depth),first,last,finish);
            scene.tri(corner(0,0,0),heel,foot,finish);
        }
    }
}
void block(Scene& scene,Frame base,double width,double height,double depth,double clip,C coat){
    double half=width*.5,rise=height*.5;
    clip=min({clip,half*.9,rise*.9});
    casting(scene,base,{{-half+clip,-rise},{half-clip,-rise},{half,-rise+clip},{half,rise-clip},
        {half-clip,rise},{-half+clip,rise},{-half,rise-clip},{-half,-rise+clip}},depth,min(.014,clip*.56),coat);
}
void channel(Scene& scene,Frame base,V start,V end,double width,double thickness,C finish){
    if((end-start).len()<.00001)return;
    V dir=(end-start).unit();
    V normal=abs(dir.z)<.999?dir.cross(Z.cross(dir)).unit():dir.cross(X).unit();
    Frame face=base.at((start+end)*.5-normal*(.5*thickness),{dir,normal.cross(dir),normal});
    block(scene,face,(end-start).len(),width,thickness,min(.022,width*.22),finish);
}
void latch(Scene& scene,Frame mount,double size=1){
    block(scene,mount,.151*size,.066*size,.01*size,.013*size,voidBlack);
    block(scene,mount.at(Z*(.009*size)),.129*size,.045*size,.007*size,.009*size,iron);
    panel(scene,mount.at(V{-.015,0,.016}*size),.081*size,.021*size,.007*size,.009*size,pewter);
    bolt(scene,mount.at(V{.043,0,.016}*size),.011*size);
}
void exchanger(Scene& scene,Frame base,double width,double height,int rows){
    block(scene,base,width,height,.024,.035,iron);
    block(scene,base.at(Z*.023),width-.026,height-.027,.01,.021,voidBlack);
    for(int row=0;row<rows;row++){
        double level=(height-.06)*((row+.5)/rows-.5);
        scene.box(base,{0,level,.043},{width-.07,.009,.042},row%3?darkSteel:titanium,rx(-.42));
    }
    for(double end:{-.5,.5})block(scene,base.at({end*(width-.054),0,.03}),.021,height-.046,.034,.004,iron);
}
void linkFlange(Scene& scene,Frame mount,double radius){
    collar(scene,mount,radius*1.72,radius*.85,.026,.004,darkSteel,28);
    collar(scene,mount.at(Z*.018),radius*1.49,radius*.91,.043,.005,pewter,6);
    collar(scene,mount.at(Z*.059),radius*1.12,radius*.86,.042,.006,iron,32);
    collar(scene,mount.at(Z*.087),radius*1.15,radius*.92,.007,.001,nickel,32);
}
void studs(Scene& scene,Frame axis,double radius,double size,int count){
    for(int index=0;index<count;index++){
        double angle=turn*(index+.5)/count;
        bolt(scene,axis.at({radius*cos(angle),radius*sin(angle),0},rz(angle)),size);
    }
}
}
