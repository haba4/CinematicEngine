#pragma once
// Binary interface between each short film and the single shared renderer.
// No heap allocations cross the boundary. Four workers may sample concurrently.
struct Float3 {
    float x,y,z;
    Float3()=default;
    template<class T> Float3(const T& p):x(float(p.x)),y(float(p.y)),z(float(p.z)){}
};
struct Float4 {
    Float3 v; float w;
    Float4()=default;
    template<class T> Float4(const T& p,double d):v(p),w(float(d)){}
};
struct Triangle { Float3 a; unsigned color; Float3 b; unsigned group; Float3 c; unsigned normals[3]; };
struct Constants {
    Float4 origin,forward,horizontal,vertical,body,axisX,axisY,axisZ,lamp,aim,portal,grip,rings[6];
    unsigned frame,shot,pad[2];
};
static_assert(sizeof(Triangle)==56 && sizeof(Constants)==304, "ICE 1 GPU buffer layout");
static_assert(__builtin_offsetof(Triangle,normals)==44, "NORMAL input offset");
using Sample = int (*)(int,Constants*,const Triangle**);
#ifdef BUILD_GUIDE
#define GUIDE_LINK __declspec(dllexport)
#else
#define GUIDE_LINK __declspec(dllimport)
#endif
extern "C" GUIDE_LINK int renderIce001(int count,Sample makeFrame);
