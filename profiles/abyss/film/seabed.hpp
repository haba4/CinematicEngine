#pragma once
double bottom(double along,double across){
    double distance=sqrt(along*along+across*across);
    return .009+smooth(.66,3,distance)*(.065*sin(.82*along+across*.44)+.064*sin(1.95*across-.49*along)+
        .017*sin(3.1*along+6.28*across)+.011*cos(5.6*along-4.8*across))+.19*smooth(2.,8.,abs(across));
}
void crag(Scene& scene,V center,V size,unsigned seed,int sides=7,int rows=5){
    V prior[16]{};
    for(int row=0;row<=rows;row++){
        V band[16]{};
        double level=double(row)/rows,angle=noise(seed)*tau+.41*level;
        double width=pow(max(0.,1-level*level),.42);
        for(int col=0;col<sides;col++){
            double phase=angle+col*tau/sides,offset=width*(.75+.42*noise(seed+97*row+col));
            V unit{offset*sin(phase)+.25*level,level+width*(.17*noise(seed+19*row+col)-.12),offset*cos(phase)-.1*level};
            band[col]=center+size.times(unit);
        }
        if(row)for(int col=0;col<sides;col++){
            int next=(col+1)%sides;
            scene.quad(prior[col],prior[next],band[next],band[col],slate);
        }
        copy_n(band,sides,prior);
    }
}
void seabed(Scene& scene){
    auto point=[](int along,int across){
        double pos=-10+along*.2,lat=across*.2;
        return V{pos,bottom(pos,lat),lat};
    };
    for(int along=0;along<175;along++)for(int across=-75;across<75;across++)
        scene.quad(point(along,across),point(along+1,across),point(along+1,across+1),point(along,across+1),sand);
    for(int index=-5;index<520;index++){
        double along=index*.048,across=.14*sin(along*.72);
        Frame strip{{along,bottom(along,across),across},ry(-.099*cos(along*.72))};
        scene.box(strip,{0,-.003,0},{.05,.012,.064},basalt);
        scene.box(strip,{0,.004,0},{.05,.004,.015+.019*smooth(1,6,along)},trail);
        if(index%7==0){
            scene.box(strip,{0,.001,.052},{.014,.004,.076},bronze);
            scene.box(strip,{0,.001,-.052},{.014,.004,.076},bronze);
        }
    }
    for(unsigned seed=1;seed<1850;seed++){
        double pos=seed<600?noise(seed)*4-1.7:noise(seed)*31-6,lat=(noise(seed+5167)-.5)*(seed<600?3.:15.);
        if(abs(lat)<.23||abs(pos)<.98&&abs(lat)<.62)continue;
        double size=.009+pow(noise(seed+2541),3)*(seed<600?.051:.41);
        crag(scene,{pos,bottom(pos,lat)-size*.24,lat},{size,size*.84,size*.87},seed,5,2);
    }
    for(int index=0;index<124;index++){
        double pos=-9+32*noise(230+index),lat=(index%2?1:-1)*(4.7+noise(72+index)*10);
        double scale=1.04+3.73*noise(index+653);
        if(lat>0&&lat<11)scale*=.21;
        if(lat<0&&pos>12&&lat>-9)scale*=.31;
        crag(scene,{pos,-.49,lat},{scale*.95,scale*(1+noise(index) *1.26),scale},721+index,10,7);
    }
    for(int index=0;index<13;index++){
        double pos=9.8+1.23*index,lat=-5.65+2.22*smooth(9,20,pos);
        Frame block{{pos,-.21,lat},ry(-.15)*rx(-.14)};
        double high=(.63+.43*noise(index+765))*smooth(8,17,pos);
        for(int row=0;row<9;row++){
            double width=1.02+.19*noise(index*98+row);
            scene.box(block,{0,high*row*.69,-row*.19},{width,.64*high,3.7},row%3==1?bronze:alloy,{}, {.93,1,.93});
            scene.box(block,{0,high*row*.69,1.85-row*.19},{width*.83,.083,.09},basalt);
            if(row==2||row==4)scene.box(block,{0,high*row*.69,1.9-row*.19},{width*.76,.018,.018},trail);
        }
    }
    for(int index=0;index<28;index++){
        double lat=index*1.07-15;
        Frame cliff{{24.4,-.72,lat},ry(.12*sin(index))};
        for(int row=0;row<16;row++){
            double depth=2.41+.6*noise(21*row+index);
            scene.box(cliff,{-.37*row,-row*2.06,0},{depth,2.01,1.04},row%5?basalt:alloy);
        }
        crag(scene,{17,-58,lat},{7,57.2,2.42},23+index,8,8);
    }
    for(int index=0;index<86;index++){
        double along=-9+28*noise(index+321),lat=(index%2?-1:1)*(9+5.22*noise(index+1434));
        double depth=55+116*noise(index+1846),height=-2.53-18*noise(index+563);
        crag(scene,{along,-depth,lat},{4.5+noise(index+143)*8.4,depth+height,5.1+noise(index+77)*6},455+index,11,11);
    }
    for(double side:{-1.,1.}){
        V pos{38.13,-12.68,4.33+side*4.94};
        Frame tower{pos,rz(-.08)*ry(.05*side)};
        int tiers=side>0?13:16;
        for(int row=0;row<tiers;row++){
            double rise=(row-12)*1.86;
            double width=3.33+1.16*noise(301+row);
            scene.box(tower,{0,rise,0},{width,1.76,3.22},row%3?alloy:bronze,{}, {.89,1,.97});
            scene.box(tower,{0,rise+.79,0},{width+.1,.123,3.35},basalt);
            scene.box(tower,{0,rise+.76,side*1.68},{width*.89,.065,.03},amber);
        }
        scene.box(tower,{0,.91+1.86*(tiers-13),0},{3.91,.21,3.28},alloy);
        crag(scene,pos-Y*26,{3.12,19.22,2.81},side>0?331:222,9,8);
    }
}
void arc(Scene& scene,Frame frame,double inner,double outer,double front,double back,double begin,double end,C paint,int steps){
    V prev=rz(begin)*X;
    for(int index=1;index<=steps;index++){
        V dir=rz(mix(begin,end,double(index)/steps))*X;
        V left=frame(prev*outer+Z*front),right=frame(dir*outer+Z*front);
        V low=frame(prev*inner+Z*front),high=frame(dir*inner+Z*front),drop=frame.b.z*(back-front);
        scene.quad(left,right,high,low,paint);
        scene.quad(left,right,right+drop,left+drop,paint);
        scene.quad(low,high,high+drop,low+drop,paint);
        if(index==1)scene.quad(left,low,low+drop,left+drop,paint);
        if(index==steps)scene.quad(right,high,high+drop,right+drop,paint);
        prev=dir;
    }
}
void structure(Scene& scene){
    Frame plane{gate,wall};
    for(int layer=0;layer<6;layer++){
        scene.group=10+layer;
        double radius=33-layer*4.25,level=2.8-layer*1.61;
        int segments=48-layer*5;
        arc(scene,{},radius-4.12,radius,level-1.32,level-6.7,0,tau,basalt,156);
        for(int index=0;index<segments;index++){
            Frame segment{{},rz(index*tau/segments+layer*.287)};
            double extent=pi/segments-.002,high=level+.57*noise(index+86*layer);
            arc(scene,segment,radius-4,radius-.04,high,level-1.53,-extent,extent,index%4==0?bronze:alloy,4);
            arc(scene,segment,radius-3.86,radius-3.34,high+.33,high,-extent,extent,basalt,4);
            arc(scene,segment,radius-3.82,radius-3.71,high+.356,high+.31,-extent,extent*.93,layer%2?amber:vein,4);
            arc(scene,segment,radius-.43,radius-.14,high+.16,high,-extent,extent,bronze,4);
            arc(scene,segment,radius-.59,radius-.49,high+.06,high,-extent,extent*.61,layer%2?vein:amber,4);
            double chord=extent*radius;
            scene.box(segment,{radius-1.96,-.22*chord,high+.09},{2.64,chord*1.05,.38},basalt,{}, {.89,1,.88});
            scene.box(segment,{radius-1.84,-.22*chord,high+.319},{1.93,chord*.83,.106},alloy);
            for(int rib=0;rib<5;rib++){
                scene.box(segment,{radius-2.62+.365*rib,-.25*chord,high+.414},{.192,.79*chord,.123},rib==1&&index%3==1?amber:bronze);
            }
            scene.box(segment,{radius-2,chord*.55,high+.09},{2.65,.134,.186},index%3==0?vein:basalt);
            if(index%4==0)scene.box(segment,{radius-1.4,chord*.66,high+.29},{1.26,.32,.53},bronze);
        }
    }
    for(int leaf=0;leaf<18;leaf++){
        scene.group=30+leaf;
        Frame blade{{},rz(leaf*tau/18)};
        double face=-7.26-.22*(leaf%2);
        arc(scene,blade,.28,10.73,face,face-.32,-.174,.174,alloy,4);
        arc(scene,blade,.44,10.64,face+.019,face,-.164,-.147,amber,1);
        arc(scene,blade,2.34,9.99,face+.054,face,-.105,.156,basalt,4);
        for(int row=0;row<7;row++)arc(scene,blade,2.42+row,2.56+row,face+.15,face,-.1,.14,bronze,3);
    }
    scene.group=0;
    for(int level=0;level<12;level++){
        double depth=-10.8-3.37*level;
        arc(scene,plane,9.83,11,depth,depth-3.27,0,tau,basalt,104);
        arc(scene,plane,9.67,9.87,depth-.4,depth-.6,0,tau,level%2?amber:vein,104);
    }
    for(int belt=0;belt<13;belt++){
        double radius=33.12+belt*10.74;
        int count=35+3*belt;
        for(int index=0;index<count;index++){
            unsigned seed=1051+belt*134+index;
            Frame bay=plane.at(O,rz(index*tau/count+.38*belt));
            double extent=pi/count-.001,face=-4-1.33*belt+noise(seed)*(3+min(9,belt)),width=radius*extent;
            arc(scene,bay,radius,radius+10.54,face,face-16,-extent,extent,basalt,3);
            arc(scene,bay,radius+.17,radius+.72,face+1.25,face,-extent,extent,alloy,3);
            if(index%5)arc(scene,bay,radius+.38,radius+.56,face+1.31,face+1.24,-extent,extent,belt%3?vein:amber,3);
            for(int bayIndex=0;bayIndex<4;bayIndex++){
                double lat=width*(.5*bayIndex-.75),length=4.6+noise(seed+bayIndex*71)*4.58,high=.61+noise(seed+bayIndex*21)*2.37;
                scene.box(bay,{radius+5.46,lat,face+.43*high},{length,width*.46,high},bayIndex==0?bronze:alloy,{}, {.93,1,.84});
                if(index%4==1&&bayIndex<2)scene.box(bay,{radius+5.46,lat,face+.94*high},{length*.77,.103,.103},bayIndex?amber:vein);
            }
            if(index%6==0)scene.box(bay,{radius+4,0,face+3.53},{3.93,1.22*width,7.2},bronze,{}, {.76,1,.84});
            if(belt>=2&&noise(seed+429)>.62){
                double reach=4.9+18*noise(seed+335),lateral=width*.31;
                Frame fin=bay.at({radius+7.66,lateral,face});
                scene.box(fin,{0,0,reach*.42},{2.7,1.4,reach},basalt,{}, {.86,1,.83});
                for(int rib=0;rib<6;rib++){
                    double offset=reach*(.15+.127*rib);
                    scene.box(fin,{0,0,offset},{2.95,1.7,.49},rib==5?bronze:alloy);
                }
                scene.box(fin,{0,.74,.44*reach},{.21,.14,.72*reach},belt%4?vein:amber);
            }
        }
    }
    for(int channel=0;channel<4;channel++){
        Frame hub=plane.at({channel%2?-96.:94.,channel<2?-57.:72.,-6.8});
        for(int band=0;band<7;band++){
            double radius=11+5.6*band;
            for(int sector=0;sector<23;sector++){
                double begin=(sector+.08*band)*tau/23;
                double high=4.2*sin(1.66*band)+noise(131*channel+37*band+sector)*2;
                arc(scene,hub,radius,radius+5.4,high,-17,begin,begin+.267,band%2?basalt:alloy,4);
                arc(scene,hub,radius+.39,radius+.84,high+.24,high,begin,begin+.248,band%4?vein:amber,4);
            }
        }
    }
}
