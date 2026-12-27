#pragma once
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
void vehicle(Scene& scene){
    Frame base{};
    scene.ball(base,{.11,0,0},{1.88,.894,.86},black,{},32);
    scene.ball(base,{1.19,.04,0},{.91,.878,.89},ivory,{},32);
    scene.ball(base,{-.53,.265,0},{1.42,.73,.97},yellow,{},32);
    auto window=base.at({1.976,.122,0},ry(1.571)*rx(-.11));
    rim(scene,window,.39,.502,-.17,.075,black,52);
    rim(scene,window,.38,.455,.072,.096,chrome,56);
    scene.ball(window,{0,0,.058},{.398,.398,.201},glass,{},32);
    for(int bolt=0;bolt<18;bolt++){
        V radialAxis=rz(tau*bolt/18)*X;
        scene.beam(window,radialAxis*.42+Z*.088,radialAxis*.42+Z*.106,.016,.016,black,6);
    }
    for(double side:{-1.,1.}){
        auto flank=base.at({0,0,0},ry(side<0?pi:0));
        double sign=side;
        for(int row=0;row<2;row++){
            V point{(.05-row*1.02)*sign,.38,.875};
            plate(scene,flank,point,.999,.618,.115,.137,black);
            plate(scene,flank,point+Z*.049,.948,.565,.11,.116,row?ivory:yellow);
            for(double along:{-.385,.385})for(double rise:{-.205,.205}){
                V fastener=point+V{along,rise,.106};
                scene.beam(flank,fastener,fastener+Z*.014,.023,.023,steel,6);
            }
            for(int slot=0;slot<7;slot++)
                scene.box(flank,point+V{(.216-.07*slot)*sign,.018,.108},{.028,.199,.011},black,rz(-.26*sign));
        }
        auto port=base.at({1.34,.206,.806*side},ry(side<0?pi:0));
        rim(scene,port,.243,.314,-.085,.071,steel,40);
        rim(scene,port,.211,.258,.069,.089,black,40);
        scene.ball(port,Z*.047,{.237,.237,.098},glass,{},32);
        for(int bolt=0;bolt<12;bolt++){
            V pos=rz(tau*bolt/12)*X*.281+Z*.071;
            scene.beam(port,pos,pos+Z*.012,.016,.015,chrome,6);
        }
        double across=side*.73;
        wire(scene,base,{{-2.09,-.36,across},{-1.99,-.898,across},{-1.66,-1.034,across},{1.34,-1.034,across},{1.8,-.866,across},{1.89,-.66,across}},.066,steel,12);
        scene.beam(base,{-1.89,-.928,across},{1.56,-.928,across},.04,.04,black,12);
        for(double along:{-1.63,-.75,.42,1.18}){
            scene.beam(base,{along-.12,-.97,across},{along+.14,.07,across},.047,.047,steel,12);
            scene.beam(base,{along,-.67,across},{along,-.67,-across},.045,.045,black);
        }
        wire(scene,base,{{-1.85,.04,across},{-1.68,.75,across},{-1.34,.912,across},{.59,.912,across},{.84,.57,across}},.035,chrome,12);
        scene.beam(base,{-1.9,-.63,across},{.88,-.63,across},.143,.143,black,18);
        for(double along:{-1.76,-1.63,-.44,.32,.63})scene.beam(base,{along,-.63,across},{along+.062,-.63,across},.152,.152,chrome,18);
        auto duct=base.at({-.84,-.206,side*1.14},ry(pi*.5));
        rim(scene,duct,.352,.444,-.94,.77,black,48);
        rim(scene,duct,.373,.476,-.79,.53,yellow,48);
        rim(scene,duct,.355,.488,.55,.729,ivory,48);
        for(double rib:{-.95,-.88,-.42,.47,.754})rim(scene,duct,.361,.485,rib,rib+.045,steel,48);
        rim(scene,duct,.41,.45,-.974,-.95,plasma,48);
        for(double station:{-.724,-.695,-.37,.316,.362})rim(scene,duct,.466,.48,station,station+.013,black,48);
        for(int index=0;index<16;index++){
            Frame rail=duct.at(O,rz(tau*index/16));
            scene.box(rail,{.48,0,.08},{.008,.007,.61},steel);
            for(double along:{-.816,-.404,.484,.696})
                scene.beam(rail,{.476,0,along},{.496,0,along},.019,.016,black,6);
            if(index%4==0){
                scene.box(rail,{.485,0,-.154},{.022,.111,.282},steel);
                scene.box(rail,{.498,0,-.154},{.013,.089,.251},black);
                for(int bar=0;bar<6;bar++)scene.box(rail,{.507,0,-.245+.035*bar},{.01,.084,.013},chrome);
            }
        }
        for(double rise:{.006,.059,.112}){
            wire(scene,base,{{-1.27,rise+.31,side*.953},{-1.19,rise+.35,side*1.15},{-.53,rise+.35,side*1.165},{-.38,rise+.31,side*.964}},.013,rubber,9);
        }
        wire(scene,base,{{.41,-.32,1.12*side},{.31,-.47,1.13*side},{-.03,-.49,1.28*side},{-.18,-.34,1.28*side}},.031,black,12);
        for(double along:{-.87,-.79,-.71})scene.beam(base,{along,.305,side*1.146},{along,.49,side*1.146},.014,.014,steel,8);
        scene.beam(duct,-Z*.93,Z*.83,.116,.08,steel,24);
        for(int spoke=0;spoke<5;spoke++){
            V dir=rz(spoke*tau/5)*X;
            scene.beam(duct,dir*.068+Z*.72,dir*.38+Z*.75,.024,.019,black);
        }
        auto vertical=base.at({.61,.003,side*1.109},rx(-pi*.5));
        rim(scene,vertical,.262,.349,-.28,.31,steel,36);
        rim(scene,vertical,.265,.353,.21,.3,yellow,36);
        for(double rise:{-.27,-.211,.112,.18})rim(scene,vertical,.33,.361,rise,rise+.022,black,36);
        for(int index=0;index<24;index++){
            Frame vane=vertical.at(O,rz(tau*index/24));
            scene.box(vane,{.35,0,-.041},{.013,.031,.237},black);
            scene.beam(vane,{.351,0,.142},{.369,0,.142},.013,.013,chrome,6);
        }
        for(int bar=-2;bar<=2;bar++)scene.beam(vertical,{bar*.082,-.232,.314},{bar*.082,.232,.314},.009,.009,black);
        scene.beam(base,{1.4,-.242,.5*side},{1.7,.077,.697*side},.107,.112,black,22);
        scene.ball(base,{1.73,.075,.697*side},{.178,.187,.184},steel,{},24);
        scene.beam(base,{-1.48,.63,.52*side},{-1.48,.996,.52*side},.035,.035,steel);
        scene.ball(base,{-1.48,1.016,.52*side},{.062,.062,.062},nav,{},14);
    }
    scene.beam(base,{-.42,.87,0},{-.42,1.036,0},.399,.37,black,44);
    scene.beam(base,{-.42,1.03,0},{-.42,1.089,0},.346,.343,ivory,44);
    scene.box(base,{-1.7,0,0},{.7,.84,1.21},steel,{}, {.65,.8,.81});
    scene.beam(base,{-2.13,0,0},{-1.84,0,0},.347,.41,black,34);
    scene.beam(base,{-2.145,0,0},{-2.118,0,0},.227,.227,nav,34);
    scene.beam(base,{.47,.71,0},{.47,1.174,0},.091,.049,steel,16);
    scene.beam(base,{.47,1.173,0},{.47,1.261,0},.069,.069,nav,16);
    scene.beam(base,{-1.01,.87,.16},{-1.23,1.57,.16},.025,.011,black);
}
void rotors(Scene& scene,Frame vessel,double time){
    double angle=7*time+11*max(0.,time-6)+25*max(0.,time-33)-24*max(0.,time-43);
    for(double side:{-1.,1.}){
        auto horizontal=vessel.at({-1.64,-.206,side*1.14},ry(pi*.5)*rz(angle*side));
        auto vertical=vessel.at({.61,.003,side*1.109},rx(-pi*.5)*rz(-angle*side));
        for(int blade=0;blade<6;blade++){
            auto rotate=rz(blade*tau/6);
            scene.box(horizontal.at(O,rotate),{.214,0,0},{.262,.113,.033},steel,rx(.49));
            scene.box(vertical.at(O,rotate),{.136,0,0},{.241,.083,.028},black,rx(.53));
        }
        auto lamp=vessel.at({1.72,.075,.697*side},rz(atan2(lampDirection(time).y,lampDirection(time).x)));
        scene.beam(lamp,X*.05,X*.196,.147,.136,black,24);
        scene.beam(lamp,X*.175,X*.219,.143,.143,chrome,24);
        scene.beam(lamp,X*.214,X*.225,.124,.124,beamWhite,24);
    }
}
void arm(Scene& scene,Frame vessel,double time){
    V center=relic(time);
    Frame plateFrame{center,ry(-.135)};
    plate(scene,plateFrame.at(O,rx(pi*.5)),O,.596,.39,.103,.071,basalt,6);
    plate(scene,plateFrame.at(Y*.052,rx(pi*.5)),O,.568,.363,.018,.062,bronze,6);
    for(int level=0;level<3;level++){
        Frame stamp=plateFrame.at(Y*(.062+.002*level),rx(pi*.5));
        plate(scene,stamp,O,.416-level*.083,.287-level*.074,.004,.029,level==1?alloy:basalt);
    }
    for(double side:{-1.,1.}){
        scene.box(plateFrame,{side*.24,.065,0},{.014,.006,.247},steel);
        scene.box(plateFrame,{0,.008,side*.196},{.46,.017,.005},black);
        scene.box(plateFrame,{-.026,.008,side*.199},{.247,.009,.004},amber);
    }
    double fold=smooth(4.45,7.56,time),release=smooth(3.41,3.89,time)*(1-smooth(5.37,7,time));
    V joint=mix(relic(min(time,3.62))+Y*(.259+.111*smooth(3.72,4.46,time)),vessel({1.22,-.613,.324}),fold);
    Basis axes{mix(X,vessel.b.x,fold).unit(),mix(Y,vessel.b.y,fold).unit(),mix(Z,vessel.b.z,fold).unit()};
    Frame claw{joint,axes*ry(-.135)};
    V root=vessel({.62,-.511,.53}),delta=joint-root;
    double span=delta.len(),first=1.32-.85*fold,second=1.18-.79*fold;
    double along=(span*span+first*first-second*second)/(2*max(.01,span));
    V hinge=-(vessel.b.z*fold)+vessel.b.y*(1-fold);
    V bend=(hinge-delta.unit()*hinge.dot(delta.unit())).unit();
    V elbow=root+delta.unit()*along+bend*sqrt(max(0.,first*first-along*along));
    auto piston=[&](V from,V to){
        V axis=(to-from).unit();
        scene.tube(from,to,.069,.068,chrome,20);
        scene.tube(from+axis*.046,mix(from,to,.68),.11,.086,yellow,24);
        for(double dist:{.105,.158,.63,.68,.902}){
            V point=mix(from,to,dist);double width=dist>.8?.08:.11;
            scene.tube(point,point+axis*.026,width,width,black,20);
        }
        scene.tube(from+vessel.b.z*.096,mix(from,to,.77)+vessel.b.z*.096,.019,.018,black);
    };
    piston(root,elbow);piston(elbow,joint);
    for(auto pivot:{root,elbow,joint}){
        auto axis=vessel.b.z;
        scene.tube(pivot-axis*.104,pivot+axis*.104,.133,.133,black,32);
        scene.tube(pivot+axis*.102,pivot+axis*.118,.108,.108,yellow,32);
        scene.tube(pivot+axis*.117,pivot+axis*.13,.066,.063,steel,32);
        scene.tube(pivot+axis*.13,pivot+axis*.141,.037,.037,black,6);
        for(int index=0;index<8;index++){
            V screw=pivot+axis*.116+vessel.b*(rz(tau*index/8)*X*.086);
            scene.tube(screw,screw+axis*.01,.009,.009,chrome,6);
        }
    }
    for(double sign:{-1.,1.}){
        auto jaw=claw.at({sign*.082,-.068,0},rz(sign*release*.41));
        scene.beam(jaw,O,{sign*.226,-.064,0},.041,.032,steel,12);
        scene.beam(jaw,{0,.005,0},{sign*.201,-.026,0},.017,.016,chrome,12);
        scene.beam(jaw,{sign*.227,-.061,0},{sign*.247,-.201,0},.038,.027,black,16);
        scene.box(jaw,{sign*.236,-.227,0},{.04,.079,.102},steel);
        for(int tooth=0;tooth<4;tooth++)scene.box(jaw,{sign*.218,-.204-.016*tooth,0},{.01,.007,.105},black);
        for(double height:{-.201,-.25})scene.beam(jaw,{sign*.237,height,.05},{sign*.237,height,.056},.009,.009,black,6);
        wire(scene,jaw,{{0,.009,-.057},{sign*.14,.013,-.064},{sign*.234,-.023,-.062},{sign*.26,-.14,-.035}},.009,rubber,8);
        for(auto pivot:{O,V{sign*.226,-.064,0}}){
            scene.beam(jaw,pivot-Z*.052,pivot+Z*.052,.044,.044,yellow,22);
            scene.beam(jaw,pivot+Z*.052,pivot+Z*.064,.024,.024,steel,8);
        }
    }
}
