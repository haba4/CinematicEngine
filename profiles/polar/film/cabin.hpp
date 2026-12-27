#pragma once

constexpr C vermilion=0xb64b2d, enamel=0xcb5734, lip=0xd46c42, shadowRed=0x702f21;
constexpr C iron=0x01474740, nickel=0x01928c7e, seam=0x012e2926, steel=0x01615d52;
constexpr C window=0x02273539, snow=0x03deebed, glow=0x04ffde99, rubber=0x051a2022;
constexpr C stop=0x06d44220, disk=0x07555340, tread=0x084b4841, tire=0x092c2d2a;
constexpr C stripe=0x234455, bone=0xe3cfaa;
constexpr double tau=2*pi;

void plate(Scene& scene,Frame base,V center,double width,double height,double thick,double radius,C paint,int divisions=4){
    Frame panel=base.at(center);
    V front=panel(Z*(thick*.5)),back=panel(-Z*(thick*.5));
    V last{},first{};
    for(int index=0;index<=4*(divisions+1);index++){
        int sector=index/(divisions+1);
        double angle=(sector+double(index%(divisions+1))/divisions)*pi*.5;
        V offset{(sector==0||sector==3?1:-1)*(width*.5-radius)+radius*cos(angle),
                 (sector<2?1:-1)*(height*.5-radius)+radius*sin(angle),0};
        V edge=panel.b*offset;
        if(!index)first=edge;
        if(sector==4)edge=first;
        if(index){
            scene.quad(back+last,front+last,front+edge,back+edge,paint);
            scene.tri(front,front+last,front+edge,paint);
            scene.tri(back,back+edge,back+last,paint);
        }
        last=edge;
    }
}

void wire(Scene& scene,Frame base,initializer_list<V> points,double radius,C paint,int count=7){
    V prev=*points.begin();
    for(auto next=points.begin()+1;next!=points.end();++next){
        scene.beam(base,prev,*next,radius,radius,paint,count);prev=*next;
    }
}

void skin(Scene& scene){
    struct Band{double floor,tail,nose,half,round;C paint;};
    Band profiles[]={{1.34,-4.18,4.12,1.67,.085,shadowRed},{1.40,-4.23,4.20,1.73,.065,vermilion},
        {2.29,-4.23,4.20,1.73,.065,bone},{2.315,-4.23,4.20,1.73,.065,stripe},
        {2.465,-4.23,4.20,1.73,.065,bone},{2.49,-4.23,4.20,1.73,.065,enamel},
        {2.60,-4.23,4.20,1.73,.065,enamel},{3.67,-4.23,3.56,1.73,.065,vermilion},
        {3.745,-4.22,3.505,1.72,.08,lip},{3.795,-4.18,3.46,1.68,.095,enamel},
        {3.83,-4.12,3.39,1.62,.12,snow},{3.86,-3.98,3.28,1.48,.18,snow}};
    array<V,24> prev{};
    for(auto& band:profiles){
        array<V,24> row;
        for(int index=0;index<24;index++){
            int quadrant=index/6;
            double angle=(quadrant+(index%6)/5.)*.5*pi;
            row[index]={(quadrant==0||quadrant==3?band.nose-band.round:band.tail+band.round)+band.round*cos(angle),
                        band.floor,(quadrant<2?1:-1)*(band.half-band.round)+band.round*sin(angle)};
        }
        for(int index=0;index<24;index++){
            int next=(index+1)%24;
            if(&band!=profiles)scene.quad(row[index],row[next],prev[next],prev[index],(&band-1)->paint);
            if(&band==profiles||&band==end(profiles)-1)scene.tri({0,band.floor,0},row[index],row[next],band.paint);
        }
        prev=row;
    }
    scene.box({},{0,1.345,0},{8.54,.055,3.58},shadowRed);
    scene.box({},{0,1.385,0},{8.56,.025,3.59},lip);
    scene.box({},{0,1.292,0},{8.31,.082,3.39},seam);
    scene.box({},{0,.93,0},{7.17,.71,1.62},iron);
    scene.box({},{0,.57,0},{6.54,.15,1.46},seam);
}

void grip(Scene& scene, Frame base,V anchor,double width,double angle,C paint){
    Frame handle=base.at(anchor,rz(angle));
    wire(scene,handle,{{-width/2,0,0},{-width/2,0,.045},{width/2,0,.045},{width/2,0,0}},.012,paint);
}

void port(Scene& scene,Frame wall,V anchor,double radius){
    Frame port=wall.at(anchor);
    auto diskAt=[&](double start,double finish,double size,C paint){
        scene.beam(port,Z*start,Z*finish,size,size,paint,36);
    };
    diskAt(-.006,.016,radius+.039,shadowRed);
    diskAt(.016,.031,radius+.03,lip);
    diskAt(.031,.036,radius+.014,rubber);
    diskAt(.036,.039,radius,window);
    for(int index=0;index<10;index++){
        V bolt=rz(index*tau/10)*(X*(radius+.022));
        scene.beam(port,bolt+Z*.03,bolt+Z*.04,.006,.005,steel,5);
    }
}

void door(Scene& scene,Frame base,double pos,double width){
    Frame panel=base.at({pos,2.55,0});
    plate(scene,panel,{0,0,.013},width,1.94,.034,.139,shadowRed);
    plate(scene,panel,{0,0,.031},width-.036,1.9,.028,.126,enamel);
    scene.box(panel,{0,-.16,.046},{width-.035,.20,.005},bone);
    scene.box(panel,{0,-.16,.05},{width-.035,.15,.005},stripe);
    port(scene,panel,{0,.54,.045},.184);
    for(double level:{-.71,.0,.70}){
        scene.box(panel,{width/2-.055,level,.053},{.19,.048,.02},vermilion);
        scene.beam(panel,{width/2,level-.06,.055},{width/2,level+.06,.055},.021,.021,steel,10);
    }
    grip(scene,panel,{-.25,.04,.051},.15,.11,nickel);
    scene.box(panel,{-.313,-.052,.055},{.032,.07,.012},iron);
    grip(scene,panel,{-width*.5-.10,.09,.006},.56,pi*.5,iron);
    for(int index=0;index<4;index++)grip(scene,panel,{width/2+.096,-1.065+index*.36,.005},.156,0,steel);
}

void sides(Scene& scene){
    for(int sign:{-1,1}){
        Frame side{{0,0,sign*1.73},{X,Y,Z*sign}};
        door(scene,side,2.66,.90);
        for(double pos:{-.19,-1.05,-1.91,-2.77,-3.63})port(scene,side,{pos,3.137,0},.159);
        for(double pos:{-3.23,-2.345,-1.475,-.62,.265,1.14,2.04,3.275}){
            for(auto span:{pair{1.44,2.284},pair{2.51,3.708}}){
                scene.box(side,{pos,(span.first+span.second)*.5,.002},{.008,span.second-span.first,.006},shadowRed);
                scene.box(side,{pos+.009,(span.first+span.second)*.5,.003},{.009,span.second-span.first,.008},lip);
            }
            for(int index=0;index<16;index++){
                double height=1.46+index*.147;
                scene.beam(side,{pos+.022,height,.002},{pos+.022,height,.011},.008,.006,vermilion,5);
            }
        }
        for(double height:{1.45,3.664})scene.box(side,{-.361,height,.008},{7.73,.029,.022},vermilion);
        for(double pos:{-3.56,-2.52,-1.49,-.455,.58,1.615,3.66}){
            double width=pos>3?.77:.974;
            Frame hatch=side.at({pos,1.833,.014});
            plate(scene,hatch,O,width,.558,.017,.036,shadowRed,2);
            plate(scene,hatch,Z*.011,width-.023,.533,.013,.029,pos<0?vermilion:enamel,2);
            for(int orient:{-1,1}){
                scene.box(hatch,{.30*orient,.255,.026},{.124,.042,.022},iron);
                scene.box(hatch,{.30*orient,.245,.04},{.101,.052,.017},vermilion);
            }
            grip(scene,hatch,{0,-.169,.023},.105,0,steel);
        }
        for(int index=0;index<12;index++){
            scene.box(side,{1.41,2.726+.045*index,.02},{.79,.031,.039},shadowRed,rx(-.46));
            scene.box(side,{1.41,2.741+.045*index,.034},{.8,.016,.021},lip);
        }
        for(auto layer:{pair{.018,shadowRed},pair{.031,rubber},pair{.043,window}}){
            double expand=layer.first*2.35;
            scene.quad(side({3.28+expand,2.78+expand,layer.first}),side({4.021-expand,2.78+expand,layer.first}),
                       side({3.575-expand*.5,3.555-expand,layer.first}),side({3.28+expand,3.555-expand,layer.first}),layer.second);
        }
        wire(scene,side,{{3.223,2.59,.04},{3.223,3.48,.04},{3.18,3.54,.04},{2.25,3.54,.04}},.018,lip);
        wire(scene,side,{{3.36,2.65,0},{3.54,2.74,.27},{3.80,3.03,.28},{3.80,3.26,.28}},.018,iron);
        scene.box(side,{3.8,3.17,.283},{.055,.265,.158},rubber,ry(-.37));
        scene.box(side,{3.8,3.30,.283},{.06,.018,.164},snow,ry(-.37));
    }
}

void face(Scene& scene,double time){
    Frame glass{{4.20,2.60,0},{-Z,V{-.64,1.07,0}.unit(),V{1.07,.64,0}.unit()}};
    Frame nose{{4.20,0,0},{-Z,Y,X}};
    for(int index=0;index<4;index++){
        Frame pane=glass.at({(index-1.5)*.801,.605,.012});
        plate(scene,pane,O,.774,.917,.038,.088,shadowRed);
        plate(scene,pane,Z*.023,.75,.897,.032,.083,iron);
        plate(scene,pane,Z*.042,.719,.852,.019,.079,rubber);
        plate(scene,pane,Z*.053,.668,.806,.011,.072,window);
        double sweep=time-13.367-.073*(index%2);
        double cycle=sat(sweep/1.897);
        double swing=.5-.5*cos(2*tau*cycle);
        double angle=-.39+.777*swing;
        Frame pivot=pane.at({0,.405,.092},rz(angle));
        scene.beam(pivot,-Z*.04,Z*.018,.032,.026,steel,10);
        wire(scene,pivot,{{0,.011,0},{0,-.108,.021},{-.022,-.42,.013},{0,-.533,0}},.012,iron);
        scene.box(pivot,{0,-.529,-.014},{.026,.432,.022},rubber);
        scene.box(pivot,{0,-.525,0},{.016,.316,.017},steel);
        scene.box(pane,{0,.485,.072},{.769,.037,.155},vermilion);
        scene.box(pane,{0,.506,.064},{.77,.014,.168},snow);
    }
    for(int sign:{-1,1}){
        Frame lamp=nose.at({sign*1.365,2.57,.061});
        scene.beam(lamp,-Z*.12,Z*.127,.153,.139,vermilion,32);
        scene.beam(lamp,Z*.125,Z*.155,.14,.139,rubber,32);
        scene.beam(lamp,Z*.155,Z*.16,.129,.129,nickel,32);
        scene.beam(lamp,Z*.16,Z*.18,.115,.099,glow,32);
        scene.ball(lamp,Z*.18,{.097,.097,.033},glow,{},16);
        for(int index=0;index<3;index++)scene.box(lamp,{0,(index-1)*.062,.217},{.23,.006,.006},iron);
        Frame spot=glass.at({sign*1.45,1.159,.043});
        scene.beam(spot,-Z*.095,Z*.089,.102,.096,vermilion,18);
        scene.beam(spot,Z*.089,Z*.113,.1,.09,steel,18);
        scene.beam(spot,Z*.113,Z*.118,.078,.078,window,18);
        plate(scene,nose,{1.162*sign,1.854,.015},.868,.751,.035,.036,shadowRed);
        plate(scene,nose,{1.162*sign,1.854,.039},.825,.716,.023,.028,vermilion);
        grip(scene,nose,{1.16*sign,1.605,.063},.205,0,iron);
        for(double level:{1.659,2.089})scene.box(nose,{1.58*sign,level,.065},{.087,.09,.051},iron);
        scene.box(nose,{.565*sign,1.315,.125},{.125,.156,.25},iron);
        scene.beam(nose,{.565*sign,1.29,.196},{.565*sign,1.29,.295},.065,.045,nickel,12);
    }
    plate(scene,nose,{0,1.865,.021},1.327,.738,.049,.05,iron);
    plate(scene,nose,{0,1.865,.054},1.245,.68,.02,.037,rubber);
    for(int index=0;index<13;index++)scene.box(nose,{0,1.56+index*.051,.087},{1.261,.025,.072},steel,rx(-.34));
    for(int index=-2;index<=2;index++)scene.box(nose,{index*.292,1.865,.115},{.019,.673,.018},nickel);
    for(double level:{1.43,2.25})scene.box(nose,{0,level,.046},{3.24,.045,.069},lip);
    scene.beam(nose,{-1.63,1.247,.064},{1.63,1.247,.064},.067,.067,iron,14);
}

void back(Scene& scene){
    Frame rear{{-4.23,0,0},{Z,Y,-X}};
    door(scene,rear,.17,1.01);
    for(int sign:{-1,1}){
        port(scene,rear,{sign*1.094,3.10,0},.183);
        Frame socket=rear.at({sign*1.443,1.68,.052});
        scene.beam(socket,-Z*.056,Z*.045,.088,.088,iron,18);
        scene.beam(socket,Z*.045,Z*.072,.064,.055,stop,18);
        for(double level:{1.44,2.56,3.634})scene.box(rear,{sign*1.166,level,.017},{.947,.037,.023},lip);
        scene.box(rear,{sign*.899,1.22,.06},{.171,.32,.28},iron);
        scene.box(rear,{sign*1.334,1.087,.031},{.716,.48,.041},rubber,rx(-.12));
    }
    for(double pos:{-1.522,-1.128}){
        wire(scene,rear,{{pos,1.27,0},{pos,1.27,.162},{pos,3.91,.162},{pos,3.99,.089},{pos,3.99,-.26},{pos,3.81,-.33}},.023,steel);
    }
    for(int index=0;index<10;index++)scene.beam(rear,{-1.52,1.392+.257*index,.161},{-1.13,1.392+.257*index,.161},.018,.018,nickel);
    scene.box(rear,{0,1.27,.17},{2.23,.12,.21},iron);
    scene.box(rear,{0,1.32,.19},{2.194,.039,.19},snow);
    scene.beam(rear,{0,.78,-.83},{0,.78,.264},.098,.083,iron,12);
    wire(scene,rear,{{-.16,.78,.24},{-.15,.78,.402},{0,.78,.452},{.15,.78,.402},{.16,.78,.24}},.039,steel);
}

void roof(Scene& scene){
    for(double pos:{-3.4,-2.53,-1.67,-.79,.08,.95,1.82,2.69}){
        scene.box({},{pos,3.848,0},{.045,.042,3.19},snow);
    }
    for(double pos:{-2.24,2.671}){
        V base{pos,3.84,.698};
        scene.tube(base,base+Y*.111,.504,.49,vermilion,36);
        scene.tube(base+Y*.11,base+Y*.153,.515,.5,iron,36);
        scene.tube(base+Y*.153,base+Y*.194,.509,.458,snow,36);
        grip(scene,{{pos,4.026,.698},rx(-pi*.5)},O,.212,0,nickel);
    }
    for(double pos:{-3.18,-.18,2.2}){
        scene.box({},{pos,3.943,-.811},{.755,.202,.579},vermilion);
        scene.box({},{pos,4.053,-.811},{.809,.062,.61},snow);
        for(int index=0;index<4;index++)scene.box({},{pos,3.90+.039*index,-.51},{.65,.016,.02},iron);
    }
    V pole{-.8,3.85,.013};
    scene.tube(pole,pole+Y*.235,.125,.081,iron,16);
    scene.tube(pole,pole+Y*2.534,.036,.018,nickel,12);
    scene.tube(pole+Y*2.413,pole+Y*2.468,.062,.064,iron,12);
    scene.tube(pole+Y*2.468,pole+Y*2.555,.042,.028,stop,12);
    for(int sign:{-1,1}){
        for(double pos:{-3.34,1.94}){
            V foot{pos,3.85,sign*1.455};
            scene.tube(foot,pole+Y*1.924,.006,.005,steel,4);
            scene.tube(foot,mix(foot,pole+Y*1.924,.094),.019,.015,iron,6);
        }
        for(int index=0;index<35;index++){
            double fraction=noise(801+index);
            scene.ball({}, {-3.98+7.226*fraction,3.787,sign*(1.562+.081*noise(index+9))},
                         {.074+.384*noise(index+7),.043+.067*noise(index+81),.116},snow,{},6);
        }
    }
    wire(scene,{},{{-3.714,3.82,.961},{-3.714,4.19,.961},{-3.80,4.29,.961},{-3.98,4.29,.961}},.066,iron,12);
    scene.tube({-3.983,4.29,.961},{-3.997,4.29,.961},.055,.054,rubber,12);
}
