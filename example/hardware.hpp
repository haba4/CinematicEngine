#pragma once

constexpr double turn=2*pi;
constexpr C enamel=0x00f4641b, vermilion=0x00c73712, bone=0x00f1ebd5, navy=0x0022323c;
constexpr C nickel=0x01c3c9c9, titanium=0x0177888f, iron=0x01394951, brass=0x01d7994a;
constexpr C seal=0x0220282b, pane=0x0320424a, bulb=0x04ffedbc, amber=0x05ff7f1e;
const Basis along{Y,Z,X};

struct Section { double depth, radius; };
void turnPart(Scene& scene,Frame axis,C color,initializer_list<Section> stations,int steps=56){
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

void hose(Scene& scene,Frame frame,V start,V control,V end,double radius,C color){
    array<V,16> previous{},ring{};
    for(int step=0;step<=20;step++){
        double phase=step/20.;
        V center=mix(mix(start,control,phase),mix(control,end,phase),phase);
        V tangent=mix(control-start,end-control,phase).unit();
        V up=Z.cross(tangent).unit(),side=tangent.cross(up);
        for(int corner=0;corner<16;corner++){
            double angle=turn*corner/16;
            ring[corner]=frame(center+(up*cos(angle)+side*sin(angle))*radius);
        }
        if(step)for(int corner=0;corner<16;corner++){
            int next=(corner+1)%16;
            scene.quad(previous[corner],previous[next],ring[next],ring[corner],color);
        }
        if(step==4||step==16){
            Frame clamp=frame.at(center,{up,side,tangent}).at({0,0,-.022});
            collar(scene,clamp,radius+.009,radius-.003,.044,.004,nickel,20);
        }
        previous=ring;
    }
}

void viewport(Scene& scene,Frame axis){
    collar(scene,axis,.391,.24,.21,.022,seal,80);
    collar(scene,axis.at({0,0,.13}),.373,.247,.105,.014,titanium,80);
    collar(scene,axis.at({0,0,.214}),.364,.346,.026,.005,nickel,80);
    collar(scene,axis.at({0,0,.208}),.276,.244,.046,.007,iron,80);
    collar(scene,axis.at({0,0,.223}),.254,.235,.041,.006,brass,80);
    collar(scene,axis.at({0,0,.2}),.24,.218,.067,.007,seal,80);
    turnPart(scene,axis,pane,{{.24,.224},{.27,.219},{.293,.185},{.314,.135},{.328,.073},{.334,0}},80);
    for(int index=0;index<16;++index){
        double angle=turn*(index+.5)/16;
        bolt(scene,axis.at({.31*cos(angle),.31*sin(angle),.235},rz(index*1.9)),.024);
    }
}

void stencil(Scene& scene,Frame plate){
    for(int side:{-1,1}){
        Frame half=plate.at({-.106,.027,0},{X*side,Y,Z});
        scene.quad(half({.039,-.087}),half({.088,-.087}),half({.088,.087}),half({.039,.087}),bone);
        for(int sign:{-1,1}){
            Frame cap=half.at(O,{X,Y*sign,Z});
            scene.quad(cap({.039,.087}),cap({.088,.087}),cap({.048,.13}),cap({.039,.13}),bone);
            scene.quad(cap({.006,.087}),cap({.039,.087}),cap({.039,.13}),cap({.006,.13}),bone);
        }
    }
    scene.quad(plate({.013,.11}),plate({.192,.11}),plate({.192,.157}),plate({.013,.157}),bone);
    scene.quad(plate({.035,-.103}),plate({.094,-.103}),plate({.192,.11}),plate({.132,.11}),bone);
}

void flank(Scene& scene,Frame frame){
    viewport(scene,frame.at({.48,.072,.726}));
    Frame badge=frame.at({-.318,.092,.796});
    panel(scene,badge,.643,.543,.085,.102,seal);
    panel(scene,badge.at({0,0,.091}),.617,.514,.075,.03,vermilion);
    stencil(scene,badge.at({0,.027,.122}));
    for(int side:{-1,1})for(int vertical:{-1,1})bolt(scene,badge.at({side*.254,vertical*.196,.121}),.016);
    for(int bar=0;bar<13;bar++)scene.box(badge,{-.18+.03*bar,-.154,.122},{bar%4==0?.018:.009,.027,.003},navy);
    for(int row=0;row<2;row++){
        double height=-.27-row*.122;
        hose(scene,frame,{-1.04,height,.753},{-.24,height-.18,1.012},{.27,height-.09,.865},.035,row?seal:iron);
        hose(scene,frame,{.27,height-.09,.865},{.48,height-.069,.891},{.779,height-.066,.892},.035,row?seal:brass);
        Frame socket=frame.at({.803,height-.066,.685});
        turnPart(scene,socket,iron,{{0,.056},{.192,.056},{.21,.052},{.21,0}},6);
        scene.ball(frame,{.803,height-.066,.892},{.049,.049,.049},titanium,{},24);
        Frame fitting=frame.at({.71,height-.066,.892},along);
        collar(scene,fitting,.054,.032,.072,.006,iron,6);
        collar(scene,fitting.at({0,0,-.018}),.047,.032,.032,.005,nickel,18);
        scene.beam(frame,{.23,height-.097,.87},{.31,height-.09,.86},.047,.047,titanium,16);
    }
    Frame fan=frame.at({-1.84,-.206,1.31},along);
    scene.beam(frame,{-1.27,-.206,.49},{-1.27,-.206,.97},.182,.154,iron,24);
    collar(scene,fan,.404,.32,.975,.032,navy);
    collar(scene,fan.at({0,0,.073}),.421,.4,.785,.018,enamel);
    for(double offset:{.024,.136,.72,.852})collar(scene,fan.at({0,0,offset}),.433,.375,.042,.007,titanium);
    collar(scene,fan.at({0,0,.55}),.425,.402,.094,.004,bone);
    for(double offset:{.013,.944}){
        for(int spoke=0;spoke<5;spoke++){
            Frame guard=fan.at({0,0,offset},rz(spoke*turn/5));
            scene.beam(guard,{.06,0,0},{.32,0,0},.012,.012,titanium);
        }
    }
    turnPart(scene,fan,titanium,{{-.04,0},{0,.084},{.77,.084},{.96,.073},{1.02,0}},32);
    Frame grille=frame.at({-1.038,.444,.677},rx(-.57));
    panel(scene,grille,.419,.292,.039,.071,iron);
    for(int bar=0;bar<6;bar++){
        Frame vent=grille.at({-.151+.06*bar,0,.07},rz(-.17));
        panel(scene,vent,.036,.219,.012,.017,seal);
    }
    for(double offset:{-1.07,.82}){
        scene.beam(frame,{offset,-.52,.45},{offset+.12,-1.04,.75},.072,.066,titanium,16);
        scene.beam(frame,{offset+.085,-.885,.66},{offset+.12,-1.075,.754},.078,.078,seal,16);
    }
    scene.beam(frame,{-1.56,-1.07,.75},{1.28,-1.07,.75},.064,.064,iron,20);
    scene.beam(frame,{1.28,-1.07,.75},{1.55,-.94,.75},.064,.055,titanium,20);
    scene.beam(frame,{-.97,.66,.38},{-.8,.98,.47},.033,.033,titanium,16);
    scene.beam(frame,{-.8,.98,.47},{.87,.98,.47},.033,.033,nickel,16);
    scene.beam(frame,{.87,.98,.47},{1.11,.54,.44},.033,.033,titanium,16);
    for(double offset:{-.31,.54})scene.beam(frame,{offset,.72,.47},{offset,.98,.47},.026,.026,iron,16);
}

void surveyor(Scene& scene){
    Frame hull{O,along};
    turnPart(scene,hull,enamel,{{-1.85,0},{-1.83,.3},{-1.75,.56},{-1.55,.742},{-1.27,.832},
        {-.87,.871},{.76,.871},{1.04,.815},{1.25,.692},{1.37,.52},{1.38,0}},80);
    for(double offset:{-1.36,-.798,.952}){
        double radius=offset< -1?.844:offset>0?.873:.891;
        collar(scene,hull.at({0,0,offset}),radius,radius-.12,.066,.012,iron,80);
        collar(scene,hull.at({0,0,offset+.016}),radius+.006,radius-.05,.035,.006,nickel,80);
    }
    collar(scene,hull.at({0,0,-.72}),.875,.85,.16,.002,bone,80);
    collar(scene,hull.at({0,0,1.2}),.715,.51,.18,.03,bone,80);
    collar(scene,hull.at({0,0,1.328}),.655,.548,.099,.017,iron,80);
    collar(scene,hull.at({0,0,1.38}),.585,.53,.065,.011,nickel,80);
    turnPart(scene,hull,pane,{{1.414,.536},{1.505,.503},{1.6,.431},{1.68,.335},{1.738,.216},{1.762,.11},{1.77,0}},80);
    for(int index=0;index<24;index++){
        double angle=turn*index/24;
        bolt(scene,hull.at({.616*cos(angle),.616*sin(angle),1.427}),.02);
    }
    flank(scene,{});
    flank(scene,{{},{X,Y,-Z}});
    Frame turret{{.47,.825,0},{X,-Z,Y}};
    turnPart(scene,turret,iron,{{0,.172},{.08,.162},{.12,.111},{.28,.095},{.31,.08},{.31,0}});
    scene.ball({}, {.47,1.212,0},{.079,.115,.079},amber,{},24);
    for(double offset:{-.89,-.79})scene.tube({offset,.75,0},{offset,offset<-.85?1.52:1.32,0},.022,.012,iron,12);
    for(int side:{-1,1})scene.tube({1.1,-.46,side*.386},{1.56,-.386,side*.736},.079,.096,titanium,18);
}

void movingParts(Scene& scene,double rotorPhase,double angle){
    for(int side:{-1,1}){
        Frame head{{1.56,-.386,side*.736},rz(angle)*along};
        turnPart(scene,head,iron,{{-.17,0},{-.17,.126},{-.102,.18},{.206,.18},{.242,.151},{.242,0}},32);
        collar(scene,head.at({0,0,.12}),.192,.15,.082,.012,enamel,32);
        collar(scene,head.at({0,0,.201}),.186,.129,.053,.008,nickel,32);
        turnPart(scene,head,bulb,{{.242,.134},{.255,.104},{.259,0}},32);
        for(int blade=0;blade<7;blade++){
            Frame rotor{{-1.644,-.206,side*1.31},rx(turn*blade/7+side*rotorPhase)};
            scene.box(rotor,{0,.188,0},{.041,.237,.107},titanium,ry(.58));
        }
    }
}
