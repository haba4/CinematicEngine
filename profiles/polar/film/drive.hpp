#pragma once

constexpr double endPos=3.617,endRadius=.365,endLevel=.831,contact=2.716,run=.036;
constexpr double bend=.414339130826,axle=.492,radius=.421;
const double slopeLength=hypot(endPos+endRadius*sin(bend)-contact,endLevel-endRadius*cos(bend)-run);
const double elbow=endRadius*(pi-bend),circuit=2*(contact+slopeLength+elbow+endPos);
constexpr int links=98;

double ground(double along,double across){
    return 2.87*smooth(43,66,along)-1.98*smooth(76,125,along)+.101*sin(.29*along+.12*across)
        +.062*cos(.51*along-.33*across)+.022*sin(1.16*along+.53*across)+.023*sin(.24*along+.905*across);
}

double distanceAt(double seconds){
    auto ramp=[&](double start,double duration){
        double phase=sat((seconds-start)/duration);
        return duration*phase*phase*phase*(1-.5*phase)+max(0.,seconds-start-duration);
    };
    return 2.68*seconds-.62*ramp(16.5,4.9)+.38*ramp(24.,4.6);
}

struct Ride {
    double along,height,pitch,bank,travel;
    Ride(double time){
        along=distanceAt(time);height=pitch=bank=0;
        double inertia=0;
        for(int index=-3;index<=3;index++){
            double offset=.891*index;
            double nearside=ground(along+offset,1.26),offside=ground(along+offset,-1.26);
            height+=(nearside+offside)/14;
            pitch+=(nearside+offside)*offset*.5;
            bank+=(offside-nearside)/(2.52*7);
            inertia+=offset*offset;
        }
        pitch=atan(pitch/inertia)+.0026*sin(3.52*time)+.00038*sin(47.41*time);
        bank=atan(bank)+.0039*sin(2.92*time)+.00057*sin(29.8*time);
        height+=-.053+.0017*sin(37.6*time)+.0035*sin(7.98*time);
        travel=along;
        for(int index=0;index<112;index++){
            double position=along*(index+.5)/112.;
            double grad=(ground(position+1.,0)-ground(position-1.,0))*.5;
            travel+=along/112.*(sqrt(1+grad*grad)-1);
        }
    }
    double flex(double pos,double side) const {
        return (ground(along+pos,side)-height-.053-pos*sin(pitch)+side*sin(bank))*.96;
    }
};

Frame shoe(double arc,const Ride& pose,double side){
    double along,level,angle;
    if(arc<2*contact){
        along=contact-arc;level=run+pose.flex(along,side);
        angle=pi+atan((pose.flex(along+.09,side)-pose.flex(along-.09,side))/.18);
    }else if((arc-=2*contact)<slopeLength){
        double fraction=arc/slopeLength;
        along=-contact-arc*cos(bend);level=run+arc*sin(bend)+pose.flex(-contact,side)*(1-fraction);
        angle=pi-bend+pose.flex(-contact,side)/slopeLength;
    }else if((arc-=slopeLength)<elbow){
        angle=pi-bend-arc/endRadius;
        along=-endPos-endRadius*sin(angle);level=endLevel+endRadius*cos(angle);
    }else if((arc-=elbow)<2*endPos){
        along=arc-endPos;level=endLevel+endRadius-.056*pow(sin(arc*pi/endPos),2);
        angle=-.056*pi/endPos*sin(arc*tau/endPos);
    }else if((arc-=2*endPos)<elbow){
        angle=-arc/endRadius;along=endPos-endRadius*sin(angle);level=endLevel+endRadius*cos(angle);
    }else{
        arc=elbow+slopeLength-arc;
        along=contact+arc*cos(bend);level=run+arc*sin(bend)+pose.flex(contact,side)*(1-arc/slopeLength);
        angle=bend-pi-pose.flex(contact,side)/slopeLength;
    }
    return {{along,level,side},rz(angle)};
}

void band(Scene& scene,const Ride& pose,int sign,bool close){
    double unit=circuit/links;
    for(int index=0;index<links;index++){
        Frame link=shoe(fmod(index*unit+pose.travel+circuit,circuit),pose,sign*1.262);
        scene.group=100+index+(int((link.o.x+4.6)*4096)<<8);
        scene.box(link,O,{unit*.957,.056,.978},tread);
        scene.box(link,{.031,.047,0},{.035,.046,1.012},0x0867635c,{}, {.74,1,1});
        scene.box(link,{-.033,-.064,0},{.082,.092,.049},iron,{}, {1.32,1,1});
        for(int orient:{-1,1}){
            double end=.434*orient;
            scene.box(link,{-.044,.035,.303*orient},{.026,.029,.36},tread,ry(orient*.168));
            scene.box(link,{-.027,-.023,end},{.139,.069,.103},tread);
            scene.beam(link,{unit*.48,.001,.358*orient},{unit*.48,.001,orient*.496},.035,.035,iron,close?10:6);
            scene.beam(link,{unit*.48,.001,.496*orient},{unit*.48,.001,orient*.509},.026,.022,nickel,6);
            if(close){
                scene.box(link,{.0,-.035,.217*orient},{.101,.019,.134},steel);
                for(double shift:{-.03,.03})scene.beam(link,{shift,-.035,.217*orient},{shift,-.052,.217*orient},.014,.014,nickel,6);
            }
        }
        for(int chunk=0;chunk<(close?5:2);chunk++){
            int seed=index*135+chunk*11+189;
            double size=noise(seed);
            if(size<.22)continue;
            scene.ball(link,{-.026,.031,sign*(noise(seed+8)*.94-.445)},{.068,.028*size,.138*size},snow,rz(size*.49),close?10:6);
        }
    }
}

void rim(Scene& scene,Frame wheel,double inner,double outer,double start,double finish,C color,int segments){
    V last=X;
    for(int index=1;index<=segments;index++){
        V axis=rz(tau*index/segments)*X;
        V left=wheel(last*outer+Z*finish),right=wheel(axis*outer+Z*finish);
        V first=wheel(last*inner+Z*finish),second=wheel(axis*inner+Z*finish);
        V step=wheel.b.z*(start-finish);
        scene.quad(left,right,second,first,color);
        scene.quad(left,right,right+step,left+step,color);
        scene.quad(first,second,second+step,first+step,color);
        scene.quad(left+step,right+step,second+step,first+step,color);
        last=axis;
    }
}

void gear(Scene& scene,const Ride& pose,int sign,int index,bool close){
    bool drive=abs(index)==4;
    double center=drive?copysign(endPos,index):index*.891;
    double level=drive?endLevel:axle+pose.flex(center,sign*1.262);
    double angle=-pose.travel/(drive?endRadius:radius)+index*.417;
    Frame wheel{{center,level,1.26*sign},rz(angle)*Basis{X,Y,Z*sign}};
    int steps=close?64:32;
    double size=drive?.303:radius;
    scene.group=40+index+(int(level*16384)<<8);
    scene.beam(wheel,-Z*.61,Z*.391,.131,.131,iron,steps/2);
    scene.beam(wheel,-Z*.327,-Z*.146,size*.964,size*.964,drive?disk:tire,steps);
    rim(scene,wheel,size*.819,size,.159,.352,drive?disk:tire,steps);
    rim(scene,wheel,size*.746,size*.845,.158,.36,disk,steps);
    rim(scene,wheel,size*.801,size*.848,.356,.376,steel,steps);
    rim(scene,wheel,size*.884,size*.894,.348,.358,iron,steps);
    scene.beam(wheel,Z*.178,Z*.273,size*.76,size*.76,0x072c3028,steps);
    scene.beam(wheel,Z*.269,Z*.31,size*.77,size*.739,disk,steps);
    scene.beam(wheel,Z*.301,Z*.369,size*.441,size*.325,disk,steps);
    scene.beam(wheel,Z*.363,Z*.409,.109,.093,steel,steps/2);
    scene.beam(wheel,Z*.403,Z*.429,.079,.067,disk,steps/2);
    int count=drive?12:8;
    for(int spoke=0;spoke<count;spoke++){
        Frame zone=wheel.at(O,rz(tau*spoke/count));
        V start{size*.592,0,.308};
        double port=drive?.037:.065;
        rim(scene,zone.at(start),port-.005,port+.008,-.001,.014,disk,close?24:10);
        scene.beam(zone,start,start+Z*.003,port,port,rubber,close?24:10);
        Frame rib=zone.at(O,rz(pi/count));
        scene.box(rib,{size*.528,0,.313},{size*.481,.029,.059},disk,ry(.179));
        V bolt{.119,0,.357};
        scene.beam(rib,bolt,bolt+Z*.024,.017,.015,nickel,6);
        if(drive){
            for(int half:{-1,1})scene.box(zone,{.324,0,.24*half},{.073,.061,.138},steel,{}, {.84,1,.92});
        }else if(close){
            scene.beam(zone,{.309,0,.321},{.309,0,.345},.011,.009,nickel,6);
            scene.beam(zone,{.059,0,.418},{.059,0,.441},.009,.009,nickel,6);
        }
        if(noise(index*32+spoke+501)>.67)scene.ball(zone,{size*.766,.02,.356},{.017,.043,.016},snow,{},10);
    }
    scene.beam({}, {center-.31,.874,sign*.82},{center,level,sign*1.276},.087,.12,steel,9);
}

void tractor(Scene& scene,const Ride& pose,int shot,double time){
    scene.group=4;skin(scene);sides(scene);face(scene,time);back(scene);roof(scene);
    for(int sign:{1,-1}){
        bool close=shot==0&&sign==1;
        for(int index=-4;index<=4;index++)gear(scene,pose,sign,index,close);
        band(scene,pose,sign,close);
        for(int index=-2;index<=2;index++){
            scene.group=4;
            scene.beam({}, {index*1.44,1.04,.79*sign},{index*1.44,1.04,1.42*sign},.095,.095,iron,16);
        }
    }
}
