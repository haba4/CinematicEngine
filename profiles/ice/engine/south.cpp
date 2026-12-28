#define BUILD_GUIDE
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <io.h>
#include <fcntl.h>
#include <intrin.h>
#include <filesystem>
#include <iomanip>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <stdexcept>
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <chrono>
#include "api.hpp"
using namespace std;
template<class T> using Ptr=Microsoft::WRL::ComPtr<T>;
#define CHECK(H) do{auto checkHr=(H);if(FAILED(checkHr)){fprintf(stderr,"Direct3D error 0x%08X, line %d\n",unsigned(checkHr),__LINE__);throw runtime_error("See Direct3D failure above.");}}while(0)
constexpr UINT W=1920,H=1080,Ring=4;
struct FramePacket {
    Constants constants{};
    vector<Triangle> data;
    void build(int n,Sample sample){
        const Triangle* triangles=nullptr;
        const int len=sample(n,&constants,&triangles);
        if(len<0||len>4000000||(len&&!triangles))throw runtime_error("Invalid geometry");
        if(len)data.assign(triangles,triangles+len);else data.clear();
    }
};
struct Renderer{
    Ptr<ID3D11Device> gpu;
    Ptr<ID3D11DeviceContext> dx;
    Ptr<ID3D11Texture2D> image,staging[Ring];
    Ptr<ID3D11RenderTargetView> target;
    Ptr<ID3D11DepthStencilView> depth;
    Ptr<ID3D11DepthStencilState> writeZ,ignoreZ;
    Ptr<ID3D11RasterizerState> raster;
    Ptr<ID3D11Buffer> camera,mesh;
    Ptr<ID3D11InputLayout> layout;
    Ptr<ID3D11VertexShader> project,screen;
    Ptr<ID3D11PixelShader> shade,sky;
    size_t capacity=0;
    Ptr<ID3DBlob> code(const char *fn,const char *type){
        Ptr<ID3DBlob> output,err;
        HRESULT hr=D3DCompileFromFile(L"ice.hlsl",nullptr,nullptr,fn,type,
                  D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_ENABLE_STRICTNESS,0,&output,&err);
        if(err)fprintf(stderr,"%s\n",(const char*)err->GetBufferPointer());
        CHECK(hr);return output;
    }
    Ptr<ID3D11Buffer> alloc(UINT len,UINT kind){
        D3D11_BUFFER_DESC d{};
        d.ByteWidth=len;d.Usage=D3D11_USAGE_DYNAMIC;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;d.BindFlags=kind;
        Ptr<ID3D11Buffer> b;CHECK(gpu->CreateBuffer(&d,nullptr,&b));return b;
    }
    void send(ID3D11Buffer* obj,const void* start,size_t bytes){
        D3D11_MAPPED_SUBRESOURCE dst{};CHECK(dx->Map(obj,0,D3D11_MAP_WRITE_DISCARD,0,&dst));
        memcpy(dst.pData,start,bytes);dx->Unmap(obj,0);
    }
    struct Plane{
        Ptr<ID3D11Texture2D> tex;
        Ptr<ID3D11RenderTargetView> out;
        Ptr<ID3D11ShaderResourceView> in;
    }world,air,exposure;
    int samples=clamp(atoi(getenv("ABYSS_SAMPLES")?getenv("ABYSS_SAMPLES"):"1"),1,256);
    static constexpr UINT mapSize=2048;
#ifdef CE_COAST
    Ptr<ID3D11DepthStencilView> roofDepth;
    Ptr<ID3D11ShaderResourceView> roofMap;
    Ptr<ID3D11VertexShader> roofCast;
#endif
    Ptr<ID3D11DepthStencilView> sundial;
    Ptr<ID3D11ShaderResourceView> silhouettes,grain;
    Ptr<ID3D11SamplerState> linear,compare;
    Ptr<ID3D11BlendState> alpha,add;
    Ptr<ID3D11VertexShader> shadow,plankton;
    Ptr<ID3D11PixelShader> atmosphere,particles,integrate,grade;
    Ptr<ID3D11Buffer> fixedMesh;
    UINT fixedCount=0;
    UINT thinCount=0;
    void viewport(UINT width,UINT height){
        D3D11_VIEWPORT bounds{0,0,float(width),float(height),0,1};dx->RSSetViewports(1,&bounds);
    }
    void plane(Plane& buffer){
        D3D11_TEXTURE2D_DESC shape{};shape.Width=W;shape.Height=H;
        shape.ArraySize=shape.MipLevels=shape.SampleDesc.Count=1;
        shape.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;
        shape.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        CHECK(gpu->CreateTexture2D(&shape,nullptr,&buffer.tex));
        CHECK(gpu->CreateShaderResourceView(buffer.tex.Get(),nullptr,&buffer.in));
        CHECK(gpu->CreateRenderTargetView(buffer.tex.Get(),nullptr,&buffer.out));
    }
    void screens(){
        plane(world);plane(air);plane(exposure);
        D3D11_TEXTURE2D_DESC shape{};shape.Width=shape.Height=mapSize;
        shape.ArraySize=shape.MipLevels=shape.SampleDesc.Count=1;
        shape.Format=DXGI_FORMAT_R32_TYPELESS;shape.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
        Ptr<ID3D11Texture2D> atlas;CHECK(gpu->CreateTexture2D(&shape,nullptr,&atlas));
        D3D11_DEPTH_STENCIL_VIEW_DESC targetDesc{};targetDesc.Format=DXGI_FORMAT_D32_FLOAT;
        targetDesc.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
        CHECK(gpu->CreateDepthStencilView(atlas.Get(),&targetDesc,&sundial));
        D3D11_SHADER_RESOURCE_VIEW_DESC view{};view.Format=DXGI_FORMAT_R32_FLOAT;view.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels=1;CHECK(gpu->CreateShaderResourceView(atlas.Get(),&view,&silhouettes));
#ifdef CE_COAST
        Ptr<ID3D11Texture2D> roof;
        CHECK(gpu->CreateTexture2D(&shape,nullptr,&roof));
        CHECK(gpu->CreateDepthStencilView(roof.Get(),&targetDesc,&roofDepth));
        CHECK(gpu->CreateShaderResourceView(roof.Get(),&view,&roofMap));
        vertex("RoofCast",roofCast);
#endif
        shape.Width=shape.Height=1024;shape.MipLevels=0;shape.Format=DXGI_FORMAT_R8_UNORM;
        shape.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;shape.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        Ptr<ID3D11Texture2D> noise;CHECK(gpu->CreateTexture2D(&shape,nullptr,&noise));
        CHECK(gpu->CreateShaderResourceView(noise.Get(),nullptr,&grain));
        vector<uint8_t> values(1024*1024);unsigned seed=1958;
        for(auto& value:values){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;value=seed>>24;}
        dx->UpdateSubresource(noise.Get(),0,nullptr,values.data(),1024,0);dx->GenerateMips(grain.Get());
        D3D11_SAMPLER_DESC desc{};desc.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        desc.AddressU=desc.AddressV=desc.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;desc.MaxLOD=12;
        CHECK(gpu->CreateSamplerState(&desc,&linear));
        desc.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;desc.ComparisonFunc=D3D11_COMPARISON_GREATER_EQUAL;
        desc.AddressU=desc.AddressV=desc.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        CHECK(gpu->CreateSamplerState(&desc,&compare));
        dx->VSSetShaderResources(0,1,grain.GetAddressOf());dx->PSSetShaderResources(0,1,grain.GetAddressOf());
        dx->VSSetSamplers(0,1,linear.GetAddressOf());dx->PSSetSamplers(0,1,linear.GetAddressOf());dx->PSSetSamplers(1,1,compare.GetAddressOf());
        D3D11_BLEND_DESC blending{};auto& blend=blending.RenderTarget[0];blend.BlendEnable=TRUE;
        blend.SrcBlend=D3D11_BLEND_SRC_ALPHA;blend.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;blend.BlendOp=D3D11_BLEND_OP_ADD;
        blend.SrcBlendAlpha=D3D11_BLEND_ZERO;blend.DestBlendAlpha=D3D11_BLEND_ONE;blend.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        blend.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        CHECK(gpu->CreateBlendState(&blending,&alpha));
        blend.SrcBlend=blend.DestBlend=D3D11_BLEND_ONE;blend.SrcBlendAlpha=D3D11_BLEND_ONE;
        CHECK(gpu->CreateBlendState(&blending,&add));
    }
    void prepare(Sample callback){
        FramePacket contents;contents.build(-1,callback);
        fixedCount=UINT(contents.data.size());
#ifdef CE_COAST
        auto split=std::stable_partition(contents.data.begin(),contents.data.end(),
            [](const Triangle& face){return face.color!=0x0684d3ef;});
        thinCount=UINT(contents.data.end()-split);
        fprintf(stderr,"CE_002 / coast | %u thin ice triangles\n",thinCount);
#endif
        if(!fixedCount)return;
        D3D11_BUFFER_DESC desc{};desc.ByteWidth=UINT(fixedCount*sizeof(Triangle));
        desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;desc.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA data{contents.data.data(),0,0};CHECK(gpu->CreateBuffer(&desc,&data,&fixedMesh));
        fprintf(stderr,"ICE 1 / ice.hlsl | %u resident triangles | %d samples\n",fixedCount,samples);
    }
    void drawMeshes(UINT moving,UINT exclude=0){
        UINT stride=sizeof(Triangle),offset=0;
        dx->IASetVertexBuffers(0,1,mesh.GetAddressOf(),&stride,&offset);
        dx->DrawInstanced(3,moving,0,0);
        dx->IASetVertexBuffers(0,1,fixedMesh.GetAddressOf(),&stride,&offset);
        dx->DrawInstanced(3,fixedCount-exclude,0,0);
    }
    void vertex(const char* name,Ptr<ID3D11VertexShader>& program){
        auto blob=code(name,"vs_5_0");CHECK(gpu->CreateVertexShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&program));
    }
    void pixel(const char* name,Ptr<ID3D11PixelShader>& program){
        auto blob=code(name,"ps_5_0");CHECK(gpu->CreatePixelShader(blob->GetBufferPointer(),blob->GetBufferSize(),nullptr,&program));
    }
    Renderer(){
        D3D_FEATURE_LEVEL level;
        CHECK(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_SINGLETHREADED,nullptr,0,
                                D3D11_SDK_VERSION,&gpu,&level,&dx));
        if(level<D3D_FEATURE_LEVEL_11_0)throw runtime_error("D3D 11 required.");
        Ptr<IDXGIDevice> query;Ptr<IDXGIAdapter> adapter;DXGI_ADAPTER_DESC info{};
        CHECK(gpu.As(&query));CHECK(query->GetAdapter(&adapter));CHECK(adapter->GetDesc(&info));
        fprintf(stderr,"Hardware adapter: %ls\n",info.Description);
        D3D11_TEXTURE2D_DESC td{};td.Width=W;td.Height=H;td.ArraySize=td.MipLevels=td.SampleDesc.Count=1;
        td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.BindFlags=D3D11_BIND_RENDER_TARGET;
        CHECK(gpu->CreateTexture2D(&td,nullptr,&image));CHECK(gpu->CreateRenderTargetView(image.Get(),nullptr,&target));
        td.Format=DXGI_FORMAT_D32_FLOAT;td.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        Ptr<ID3D11Texture2D> z;CHECK(gpu->CreateTexture2D(&td,nullptr,&z));
        CHECK(gpu->CreateDepthStencilView(z.Get(),nullptr,&depth));
        td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.BindFlags=0;td.Usage=D3D11_USAGE_STAGING;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        for(auto& t:staging)CHECK(gpu->CreateTexture2D(&td,nullptr,&t));
        D3D11_DEPTH_STENCIL_DESC state{};state.DepthEnable=TRUE;state.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;state.DepthFunc=D3D11_COMPARISON_GREATER;
        CHECK(gpu->CreateDepthStencilState(&state,&writeZ));state.DepthEnable=FALSE;state.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        CHECK(gpu->CreateDepthStencilState(&state,&ignoreZ));
        D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;rs.DepthClipEnable=TRUE;
        CHECK(gpu->CreateRasterizerState(&rs,&raster));dx->RSSetState(raster.Get());
        D3D11_VIEWPORT vp{0,0,W,H,0,1};dx->RSSetViewports(1,&vp);
        auto vs=code("Draw","vs_5_0");CHECK(gpu->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&project));
        const auto tri=D3D11_INPUT_PER_INSTANCE_DATA;
        D3D11_INPUT_ELEMENT_DESC attr[]={
          {"A",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,tri,1},{"PAINT",0,DXGI_FORMAT_R32_UINT,0,12,tri,1},
          {"B",0,DXGI_FORMAT_R32G32B32_FLOAT,0,16,tri,1},{"GROUP",0,DXGI_FORMAT_R32_UINT,0,28,tri,1},
          {"C",0,DXGI_FORMAT_R32G32B32_FLOAT,0,32,tri,1},{"NORMAL",0,DXGI_FORMAT_R32G32B32_UINT,0,44,tri,1}};
        CHECK(gpu->CreateInputLayout(attr,6,vs->GetBufferPointer(),vs->GetBufferSize(),&layout));
        vs=code("Screen","vs_5_0");CHECK(gpu->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&screen));
        auto ps=code("Surface","ps_5_0");CHECK(gpu->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&shade));
        ps=code("Sky","ps_5_0");CHECK(gpu->CreatePixelShader(ps->GetBufferPointer(),ps->GetBufferSize(),nullptr,&sky));
        camera=alloc(sizeof(Constants),D3D11_BIND_CONSTANT_BUFFER);
        screens();vertex("Cast",shadow);vertex("Drift",plankton);
        pixel("Water",atmosphere);pixel("Dust",particles);pixel("Expose",integrate);pixel("Grade",grade);
        dx->VSSetConstantBuffers(0,1,camera.GetAddressOf());dx->PSSetConstantBuffers(0,1,camera.GetAddressOf());
        dx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }
    void full(ID3D11RenderTargetView* destination,ID3D11PixelShader* program,ID3D11ShaderResourceView* input){
        dx->OMSetRenderTargets(1,&destination,nullptr);dx->OMSetDepthStencilState(ignoreZ.Get(),0);
        dx->PSSetShaderResources(2,1,&input);dx->VSSetShader(screen.Get(),nullptr,0);dx->PSSetShader(program,nullptr,0);
        dx->Draw(3,0);ID3D11ShaderResourceView* clear=nullptr;dx->PSSetShaderResources(2,1,&clear);
    }
    void draw(const FramePacket& packet,int slot){
        auto constants=packet.constants;
        send(camera.Get(),&constants,sizeof(constants));
        const UINT bytes=UINT(packet.data.size()*sizeof(Triangle));
        if(capacity<bytes){capacity=max<size_t>(bytes+256*1024,4*1024*1024);mesh=alloc(UINT(capacity),D3D11_BIND_VERTEX_BUFFER);}
        if(bytes)send(mesh.Get(),packet.data.data(),bytes);
        dx->IASetInputLayout(layout.Get());
        dx->OMSetDepthStencilState(writeZ.Get(),0);dx->OMSetBlendState(nullptr,nullptr,0xffffffff);
        viewport(mapSize,mapSize);dx->OMSetRenderTargets(0,nullptr,sundial.Get());
        dx->ClearDepthStencilView(sundial.Get(),D3D11_CLEAR_DEPTH,0,0);
        dx->VSSetShader(shadow.Get(),nullptr,0);dx->PSSetShader(nullptr,nullptr,0);
        drawMeshes(UINT(packet.data.size()));
#ifdef CE_COAST
        dx->OMSetRenderTargets(0,nullptr,roofDepth.Get());
        dx->ClearDepthStencilView(roofDepth.Get(),D3D11_CLEAR_DEPTH,0,0);
        dx->VSSetShader(roofCast.Get(),nullptr,0);
        drawMeshes(UINT(packet.data.size()));
#endif
        viewport(W,H);dx->OMSetRenderTargets(1,world.out.GetAddressOf(),depth.Get());
#ifdef CE_COAST
        dx->PSSetShaderResources(3,1,roofMap.GetAddressOf());
#endif
        dx->PSSetShaderResources(1,1,silhouettes.GetAddressOf());dx->ClearDepthStencilView(depth.Get(),D3D11_CLEAR_DEPTH,0,0);
        dx->VSSetShader(project.Get(),nullptr,0);dx->PSSetShader(shade.Get(),nullptr,0);
        drawMeshes(UINT(packet.data.size()),thinCount);
        dx->IASetInputLayout(nullptr);
        dx->VSSetShader(screen.Get(),nullptr,0);dx->PSSetShader(sky.Get(),nullptr,0);dx->Draw(3,0);
        ID3D11ShaderResourceView* clear=nullptr;
#ifdef CE_COAST
        if(thinCount){
            dx->OMSetRenderTargets(0,nullptr,nullptr);
            dx->CopyResource(air.tex.Get(),world.tex.Get());
            dx->OMSetRenderTargets(1,world.out.GetAddressOf(),depth.Get());
            dx->PSSetShaderResources(4,1,air.in.GetAddressOf());
            dx->IASetInputLayout(layout.Get());
            dx->VSSetShader(project.Get(),nullptr,0);dx->PSSetShader(shade.Get(),nullptr,0);
            dx->DrawInstanced(3,thinCount,0,fixedCount-thinCount);
            dx->IASetInputLayout(nullptr);
            dx->PSSetShaderResources(4,1,&clear);
        }
#endif
        full(air.out.Get(),atmosphere.Get(),world.in.Get());
#ifdef CE_COAST
        dx->PSSetShaderResources(3,1,&clear);
#endif
        dx->PSSetShaderResources(1,1,&clear);
        dx->OMSetBlendState(alpha.Get(),nullptr,0xffffffff);dx->PSSetShaderResources(2,1,world.in.GetAddressOf());
        dx->VSSetShader(plankton.Get(),nullptr,0);dx->PSSetShader(particles.Get(),nullptr,0);dx->DrawInstanced(6,52000,0,0);
        dx->PSSetShaderResources(2,1,&clear);
        if(!constants.pad[0]){const float black[4]{};dx->ClearRenderTargetView(exposure.out.Get(),black);}
        dx->OMSetBlendState(add.Get(),nullptr,0xffffffff);full(exposure.out.Get(),integrate.Get(),air.in.Get());
        if(constants.pad[0]+1==constants.pad[1]){
            dx->OMSetBlendState(nullptr,nullptr,0xffffffff);full(target.Get(),grade.Get(),exposure.in.Get());
            dx->CopyResource(staging[slot].Get(),image.Get());
        }
    }
    void read(int slot,vector<unsigned char>& out){
        D3D11_MAPPED_SUBRESOURCE m{};
        out.resize(W*H*3);CHECK(dx->Map(staging[slot].Get(),0,D3D11_MAP_READ,0,&m));
        const __m128i shuf=_mm_setr_epi8(0,1,2,4,5,6,8,9,10,12,13,14,-1,-1,-1,-1);
        for(UINT y=0;y<H;y++){
            const uint8_t* src=(const uint8_t*)m.pData+y*m.RowPitch;
            uint8_t* dst=out.data()+y*W*3;
            for(UINT x=0;x<W;x+=16){
                auto compact=[&](int i){return _mm_shuffle_epi8(_mm_loadu_si128((const __m128i*)(src+i)),shuf);};
                auto a=compact(0),b=compact(16),c=compact(32),d=compact(48);
                _mm_storeu_si128((__m128i*)dst,_mm_or_si128(a,_mm_slli_si128(b,12)));
                _mm_storeu_si128((__m128i*)(dst+16),_mm_or_si128(_mm_srli_si128(b,4),_mm_slli_si128(c,8)));
                _mm_storeu_si128((__m128i*)(dst+32),_mm_or_si128(_mm_srli_si128(c,8),_mm_slli_si128(d,4)));
                dst+=48;src+=64;
            }
        }
        dx->Unmap(staging[slot].Get(),0);
    }
};

struct FrameTimer{
    ID3D11DeviceContext* context;
    Ptr<ID3D11Query> frequency[Ring],opening[Ring],closing[Ring];
    double total=0;
    bool active=true;
    FrameTimer(Renderer& engine):context(engine.dx.Get()){
        D3D11_QUERY_DESC disjoint{D3D11_QUERY_TIMESTAMP_DISJOINT,0},timestamp{D3D11_QUERY_TIMESTAMP,0};
        for(int slot=0;slot<Ring&&active;slot++){
            active=SUCCEEDED(engine.gpu->CreateQuery(&disjoint,&frequency[slot])) &&
                   SUCCEEDED(engine.gpu->CreateQuery(&timestamp,&opening[slot])) &&
                   SUCCEEDED(engine.gpu->CreateQuery(&timestamp,&closing[slot]));
        }
    }
    void begin(int slot){
        if(!active)return;
        context->Begin(frequency[slot].Get());context->End(opening[slot].Get());
    }
    void end(int slot){
        if(!active)return;
        context->End(closing[slot].Get());context->End(frequency[slot].Get());
    }
    void collect(int slot){
        if(!active)return;
        UINT64 first=0,last=0;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT result{};
        for(int retry=0;retry<100;retry++){
            if(context->GetData(frequency[slot].Get(),&result,sizeof(result),0)==S_OK &&
               context->GetData(opening[slot].Get(),&first,sizeof(first),0)==S_OK &&
               context->GetData(closing[slot].Get(),&last,sizeof(last),0)==S_OK){
                if(result.Disjoint||!result.Frequency||last<first)break;
                total+=double(last-first)/result.Frequency;
                return;
            }
            Sleep(1);
        }
        active=false;
    }
    void report(){
        if(active)fprintf(stderr,"GPU frame intervals: %.6f s\n",total);
        else fprintf(stderr,"GPU timestamps unavailable or disjoint\n");
    }
};
struct Pipeline{
    static constexpr int producers=4;
    FramePacket slots[producers];
    vector<unsigned char> frames[Ring];
    mutex mu;
    condition_variable cv;
    bool exitNow=false,filled[producers]{},encoded[Ring]{};
    void stop(){lock_guard<mutex> lk(mu);exitNow=true;cv.notify_all();}
    bool wait(bool& state,bool value){
        unique_lock<mutex> lk(mu);cv.wait(lk,[&](){return exitNow||state==value;});return !exitNow;
    }
    void publish(bool& state,bool value){lock_guard<mutex> lk(mu);state=value;cv.notify_all();}
    int run(int count,Sample sample){
        Renderer engine;
        engine.prepare(sample);
        FrameTimer timer(engine);
        vector<thread> team;
        team.reserve(producers+1);
        try{
            for(int j=0;j<producers;j++)team.emplace_back([&,j](){
                try{
                    for(int i=j;i<count*engine.samples;i+=producers){
                        if(!wait(filled[j],false))return;
                        slots[j].build(i,sample);
                        publish(filled[j],true);
                    }
                }catch(const exception& e){fprintf(stderr,"Geometry failed: %s\n",e.what());stop();}catch(...){stop();}
            });
            team.emplace_back([&](){
                for(int i=0;i<count;++i){
                    int j=i%Ring;
                    if(!wait(encoded[j],true))return;
                    auto& v=frames[j];
                    if(fwrite(v.data(),1,v.size(),stdout)!=v.size()){stop();return;}
                    publish(encoded[j],false);
                }
                if(fflush(stdout)!=0)stop();
            });
            for(int i=0;i<count+int(Ring)-1;i++){
                if(i<count){
                    timer.begin(i%Ring);
                    for(int sub=0;sub<engine.samples;sub++){
                    int k=(i*engine.samples+sub)%producers;
                    if(!wait(filled[k],true))break;
                    engine.draw(slots[k],i%Ring);publish(filled[k],false);}
                    timer.end(i%Ring);
                }
                int old=i-int(Ring)+1;
                if(old<0)continue;
                int j=old%Ring;
                if(!wait(encoded[j],false))break;
                engine.read(j,frames[j]);publish(encoded[j],true);
                timer.collect(j);
            }
        }catch(...){stop();}
        for(auto& t:team)t.join();
        timer.report();
        return exitNow?1:0;
    }
};
extern "C" GUIDE_LINK int renderIce001(int count,Sample makeFrame){
    try{
        if(count<1||!makeFrame||_isatty(_fileno(stdout)))throw runtime_error("Run via render.py");
        if(_setmode(_fileno(stdout),_O_BINARY)==-1)throw runtime_error("Cannot open frame output");
        Pipeline stream;
        return stream.run(count,makeFrame);
    }catch(const exception& e){fprintf(stderr,"%s\n",e.what());return 3;}
}

