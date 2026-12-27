#pragma once

constexpr C brash=0x0696cddb, floe=0x0666a3b7, moraine=0x0742575c, scree=0x07273944;

double floorAt(double east,double south){
    return -4.47+.39*sin(east*.52+south*.21)+.51*cos(south*.75)+.22*sin(east*.7-south*.56)
        +1.27*smooth(1.9,5.2,south)+.75*smooth(3,10,-south);
}

void keel(Scene& scene,V foot,V extent,double lean,unsigned seed,C color){
    constexpr int sides=13;
    array<V,sides> previous{},current{};
    for(int tier=0;tier<=6;tier++){
        bool rock=extent.y>0;
        double height=tier/6.,width=rock?1.06-.19*height-.24*pow(height,4):1.04-.36*height-.43*pow(height,6);
        for(int sector=0;sector<sides;sector++){
            unsigned key=seed+sector*13;
            double angle=turn*(sector+.31*noise(key)+height*.29)/sides;
            double reach=width*(.68+.5*noise(key+1)+.16*noise(key+tier+2));
            double level=height+(.04+(rock?.18:.085)*height)*(noise(key+9)-.5)+.077*height*cos(angle);
            current[sector]=foot+extent.times({reach*cos(angle)+lean*level,level,reach*sin(angle)});
        }
        if(tier)for(int sector=0;sector<sides;sector++){
            int next=(sector+1)%sides;
            scene.quad(previous[sector],previous[next],current[next],current[sector],color);
        }
        previous=current;
    }
    V tip=foot+extent.times({lean,1.036,0});
    for(int sector=0;sector<sides;sector++)scene.tri(current[sector],current[(sector+1)%sides],tip,color);
}

void channel(Scene& scene){
    auto point=[](int column,int row,bool roof){
        unsigned seed=1117*column+row;
        double east=column*.36-31+.18*noise(seed),south=row*.34-26+.18*noise(seed+271);
        double height=floorAt(east,south)+.104*noise(seed+500);
        if(roof){
            double crack=south+5.1+1.63*sin(east*.47);
            height=4.82+.79*cos(east*.58)+.62*sin(.9*south+east*.32)+.27*noise(seed+973)
                    +1.8*exp(-crack*crack*.8)+.21*sin(east+2.7*south);
        }
        return V{east,height,south};
    };
    for(bool roof:{false,true})for(int column=0;column<188;column++)for(int row=0;row<122;row++){
        scene.quad(point(column,row,roof),point(column+1,row,roof),point(column+1,row+1,roof),
                   point(column,row+1,roof),roof?brash:moraine);
    }
    for(unsigned index=0;index<226;index++){
        unsigned key=721+index*35;
        double east=-28+58*noise(key),south=-6.4-14*noise(key+1);
        double size=.74+2.93*noise(key+2);
        keel(scene,{east,7,south},{size,-4.2-7.5*noise(key+3),size*.83},-.84+.67*noise(key+4),key,index%3?floe:brash);
    }
    for(unsigned index=0;index<104;index++){
        unsigned key=index*113+11;
        double east=-19+44*noise(key),south=-5+10*noise(key+1),size=.21+1.57*noise(key+2);
        keel(scene,{east,6.3,south},{size,-2-1.94*noise(key+3),size*.61},-.82,key,brash);
    }
    for(unsigned index=0;index<1450;index++){
        unsigned key=921+index*41;
        double east=-18+43*noise(key),south=-13+22*noise(key+1),size=.03+pow(noise(key+2),4)*.71;
        keel(scene,{east,floorAt(east,south)-size*.23,south},{size,size*(.47+.56*noise(key+3)),size*.71},.34,key,index%3?moraine:scree);
    }
    for(unsigned index=0;index<36;index++){
        unsigned key=index*417+23;
        double east=12.2+3.84*noise(key),south=-6.4+10.3*noise(key+1);
        keel(scene,{east,7.6,south},{1.05+2*noise(key+4),-7.18-4.68*noise(key+2),1.28},-1.13,key,index%3?brash:floe);
    }
    for(int cluster=0;cluster<4;cluster++)for(unsigned index=0;index<23;index++){
        unsigned key=index*37+cluster*53;
        double east=-5.2+6.04*cluster+2.1*noise(key),south=4.23+1.66*noise(key+1);
        double size=.23+1.1*noise(key+2);
        keel(scene,{east,-4.9,south},{size,1.36+size*1.5+noise(key+3),size*.92},-.67,key,scree);
    }
    for(unsigned index=0;index<33;index++){
        unsigned key=871+index*87;
        keel(scene,{-15+noise(key)*38,6.2,4.72+1.12*noise(key+1)},
             {.37+noise(key+3),-2.8-noise(key+2)*1.83,.67},-.81,key,floe);
    }
}
