#pragma once
#include <unordered_map>

struct Weld {
    int east,up,south;
    unsigned paint,group;
    Weld(V point,C color,unsigned part):east(lround(point.x*100000)),up(lround(point.y*100000)),
        south(lround(point.z*100000)),paint(color),group(part){}
    bool operator==(const Weld& other)const{
        return east==other.east && up==other.up && south==other.south && paint==other.paint && group==other.group;
    }
};
struct WeldHash {
    size_t operator()(const Weld& key)const{
        return (unsigned(key.east)*73856093u)^(unsigned(key.up)*19349663u)^
               (unsigned(key.south)*83492791u)^key.paint^(key.group*0x9e3779b9u);
    }
};
unsigned encodeNormal(V direction){
    auto quantize=[](double value){return unsigned(lround(sat(.5+.5*value)*1023));};
    return quantize(direction.x)|(quantize(direction.y)<<10)|(quantize(direction.z)<<20);
}

void packMesh(const vector<Face>& faces,vector<Triangle>& output){
    struct Corner {size_t triangle;int vertex;V normal;double weight;int previous;};
    vector<Corner> corners;
    unordered_map<Weld,int,WeldHash> heads;
    corners.reserve(min(size_t(200000),3*faces.size()));
    for(const auto& face:faces){
        output.push_back({face.a,face.col,face.b,unsigned(face.group),face.c,{}});
#ifdef CE_COAST
        unsigned kind=face.col>>24;
        if(face.group!=1 && kind!=6 && kind!=7)continue;
#else
        if(face.group!=1)continue;
#endif
        V points[]={face.a,face.b,face.c};
        V normal=(face.b-face.a).cross(face.c-face.a).unit();
        if(normal.len()<.99)continue;
        for(int vertex=0;vertex<3;vertex++){
            V point=points[vertex],first=points[(vertex+1)%3]-point,second=points[(vertex+2)%3]-point;
            double weight=atan2(first.cross(second).len(),first.dot(second));
            auto& head=heads.try_emplace(Weld(point,face.col,face.group),-1).first->second;
            corners.push_back({output.size()-1,vertex,normal,weight,head});
            head=int(corners.size())-1;
        }
    }
    for(const auto& pair:heads){
#ifdef CE_COAST
        unsigned kind=pair.first.paint>>24;
        double threshold=kind==6?.58:kind==7?.735:.724;
#else
        constexpr double threshold=.68;
#endif
        for(int index=pair.second;index>=0;index=corners[index].previous){
            const auto& origin=corners[index];
            V sum{};
            for(int link=pair.second;link>=0;link=corners[link].previous){
                const auto& neighbor=corners[link];
                if(origin.normal.dot(neighbor.normal)>threshold)sum=sum+neighbor.normal*neighbor.weight;
            }
            output[origin.triangle].normals[origin.vertex]=encodeNormal(sum.unit());
        }
    }
}
