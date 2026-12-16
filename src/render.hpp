#pragma once
#define NOMINMAX
#include <windows.h>
#include <wrl/client.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <cstring>
#include "room.hpp"
#include "visual.hpp"
#include "embedded_styles.hpp"
namespace pr {
using Microsoft::WRL::ComPtr;using namespace DirectX;
inline void check(HRESULT h){if(FAILED(h))throw std::runtime_error("Direct3D 12 HRESULT "+std::to_string(static_cast<unsigned long>(h)));}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec norm(Vec a){float l=std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z);return l>1e-8f?a*(1.f/l):Vec{0,1,0};}
struct Triangle{Vec a,b,c;};
using Mesh=std::vector<Triangle>;
inline Mesh mesh(std::string_view shape){
 Mesh m;auto tri=[&](Vec a,Vec b,Vec c){m.push_back({a,b,c});};auto quad=[&](Vec a,Vec b,Vec c,Vec d){tri(a,b,c);tri(a,c,d);};
 if(shape=="box"){Vec a{-.5f,-.5f,-.5f},b{.5f,-.5f,-.5f},c{.5f,.5f,-.5f},d{-.5f,.5f,-.5f},e{-.5f,-.5f,.5f},f{.5f,-.5f,.5f},g{.5f,.5f,.5f},h{-.5f,.5f,.5f};quad(a,d,c,b);quad(e,f,g,h);quad(a,e,h,d);quad(b,c,g,f);quad(d,h,g,c);quad(a,b,f,e);}
 else if(shape=="cylinder"||shape=="cone"){constexpr int n=16;for(int i=0;i<n;i++){float a=2*pi*i/n,b=2*pi*(i+1)/n;Vec p{.5f*std::cos(a),-.5f,.5f*std::sin(a)},q{.5f*std::cos(b),-.5f,.5f*std::sin(b)};Vec r=p,s=q;r.y=s.y=.5f;tri({0,-.5f,0},p,q);if(shape=="cone")tri(p,{0,.5f,0},q);else{quad(p,r,s,q);tri({0,.5f,0},s,r);}}}
 else if(shape=="torus"){auto pos=[](float a,float b){return Vec{(.36f+.14f*std::cos(b))*std::cos(a),(.36f+.14f*std::cos(b))*std::sin(a),.5f*std::sin(b)};};for(int i=0;i<20;i++)for(int j=0;j<8;j++){float a=2*pi*i/20,b=2*pi*(i+1)/20,c=2*pi*j/8,d=2*pi*(j+1)/8;quad(pos(a,c),pos(b,c),pos(b,d),pos(a,d));}}
 else if(shape=="icosahedron"){const float t=(1+std::sqrt(5.f))/2,scale=.5f/t;Vec v[]={{-1,t,0},{1,t,0},{-1,-t,0},{1,-t,0},{0,-1,t},{0,1,t},{0,-1,-t},{0,1,-t},{t,0,-1},{t,0,1},{-t,0,-1},{-t,0,1}};int f[][3]={{0,11,5},{0,5,1},{0,1,7},{0,7,10},{0,10,11},{1,5,9},{5,11,4},{11,10,2},{10,7,6},{7,1,8},{3,9,4},{3,4,2},{3,2,6},{3,6,8},{3,8,9},{4,9,5},{2,4,11},{6,2,10},{8,6,7},{9,8,1}};for(auto&x:f)tri(v[x[0]]*scale,v[x[1]]*scale,v[x[2]]*scale);}
 else {auto pos=[](float a,float b){return Vec{.5f*std::sin(b)*std::cos(a),.5f*std::cos(b),.5f*std::sin(b)*std::sin(a)};};for(int i=0;i<16;i++)for(int j=0;j<8;j++){float a=2*pi*i/16,b=2*pi*(i+1)/16,c=pi*j/8,d=pi*(j+1)/8;quad(pos(a,c),pos(b,c),pos(b,d),pos(a,d));}}
 return m;
}
inline const Mesh& cached(std::string_view s){static const std::map<std::string,Mesh> ms=[](){std::map<std::string,Mesh> r;for(auto k:{"box","sphere","cylinder","cone","torus","icosahedron"})r[k]=mesh(k);return r;}();return ms.at(std::string(s));}
struct Vertex{Vec p,n;float r,g,b,glow;};
inline void append(std::vector<Vertex>&v,const Part&p,const Item&i,uint32_t color,bool glow=false){auto tr=[&](Vec a){return rotate((rotate(mul(a,p.size),p.rot)+p.pos)*i.scale,{0,i.yaw,0})+Vec{i.x,0,i.z};};float r=((color>>16)&255)/255.f,g=((color>>8)&255)/255.f,b=(color&255)/255.f;for(auto&t:cached(p.shape)){Vec a=tr(t.a),q=tr(t.b),c=tr(t.c);Vec n=norm(cross(q-a,c-a));for(auto pt:{a,q,c})v.push_back({pt,n,r,g,b,glow?1.f:0.f});}}
inline void box(std::vector<Vertex>&v,Vec size,Vec pos,uint32_t c){Item i;append(v,part("box",size,pos,c),i,c);}
struct Camera{float yaw=.72f,elev=.67f,zoom=1,panX=0,panZ=0;};
class Renderer{
 HWND hwnd_{}; UINT w_=1,h_=1;ComPtr<ID3D12Device> dev;ComPtr<ID3D12CommandQueue> queue;ComPtr<IDXGISwapChain3> swap;ComPtr<ID3D12DescriptorHeap> rtv,dsv;ComPtr<ID3D12Resource> rt[2],depth,vb;ComPtr<ID3D12CommandAllocator> alloc;ComPtr<ID3D12GraphicsCommandList> cmd;ComPtr<ID3D12RootSignature> root;ComPtr<ID3D12PipelineState> pso;ComPtr<ID3D12Fence> fence;HANDLE event_=nullptr;UINT64 fenceValue=0;UINT stride=0;size_t vbBytes=0;bool ready=false;
 D3D12_CPU_DESCRIPTOR_HANDLE target(UINT i){auto h=rtv->GetCPUDescriptorHandleForHeapStart();h.ptr+=SIZE_T(i)*stride;return h;}
 void waitGpu(){if(!queue||!fence||!event_)return;auto v=++fenceValue;check(queue->Signal(fence.Get(),v));if(fence->GetCompletedValue()<v){check(fence->SetEventOnCompletion(v,event_));if(WaitForSingleObject(event_,15000)!=WAIT_OBJECT_0)throw std::runtime_error("GPU fence timeout");}}
 void targets(){for(UINT i=0;i<2;i++){check(swap->GetBuffer(i,IID_PPV_ARGS(&rt[i])));dev->CreateRenderTargetView(rt[i].Get(),nullptr,target(i));}D3D12_HEAP_PROPERTIES hp{};hp.Type=D3D12_HEAP_TYPE_DEFAULT;D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=w_;d.Height=h_;d.DepthOrArraySize=1;d.MipLevels=1;d.Format=DXGI_FORMAT_D32_FLOAT;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_UNKNOWN;d.Flags=D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;D3D12_CLEAR_VALUE cv{};cv.Format=d.Format;cv.DepthStencil.Depth=1;check(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_DEPTH_WRITE,&cv,IID_PPV_ARGS(&depth)));dev->CreateDepthStencilView(depth.Get(),nullptr,dsv->GetCPUDescriptorHandleForHeapStart());}
 ComPtr<ID3D12Resource> scene;
 ComPtr<ID3D12DescriptorHeap> srv;
 ComPtr<ID3D12PipelineState> post;
 std::string effectError;
 void effectTarget() {
    if(!post)return;
    try {
        if(!srv){
            D3D12_DESCRIPTOR_HEAP_DESC desc{};
            desc.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
            desc.NumDescriptors=1;
            desc.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
            check(dev->CreateDescriptorHeap(&desc,IID_PPV_ARGS(&srv)));
        }
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type=D3D12_HEAP_TYPE_DEFAULT;
        auto d=rt[0]->GetDesc();
        d.Flags=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        D3D12_CLEAR_VALUE clear{};
        clear.Format=d.Format;
        clear.Color[0]=.09f;clear.Color[1]=.13f;clear.Color[2]=.16f;
        check(dev->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&d,
              D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,&clear,IID_PPV_ARGS(&scene)));
        dev->CreateRenderTargetView(scene.Get(),nullptr,target(2));
        dev->CreateShaderResourceView(scene.Get(),nullptr,srv->GetCPUDescriptorHandleForHeapStart());
        effectError.clear();
    } catch(const std::exception& ex){
        scene.Reset();
        effectError=ex.what();
    }
 }
 ComPtr<ID3DBlob> compile(const char* code,const char* entry,const char* profile) {
    ComPtr<ID3DBlob> bytes,messages;
    auto result=D3DCompile(code,strlen(code),nullptr,nullptr,nullptr,entry,profile,
                           D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&bytes,&messages);
    if(FAILED(result)&&messages)throw std::runtime_error(
        std::string(entry)+": "+static_cast<const char*>(messages->GetBufferPointer()));
    check(result);
    return bytes;
 }
 void pipe() {
    D3D12_DESCRIPTOR_RANGE range{};
    range.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors=1;
    D3D12_ROOT_PARAMETER param[3]{};
    param[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    param[0].Constants.Num32BitValues=20;
    param[0].ShaderVisibility=D3D12_SHADER_VISIBILITY_ALL;
    param[1].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    param[1].DescriptorTable={1,&range};
    param[1].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rd{};
    param[2].ParameterType=D3D12_ROOT_PARAMETER_TYPE_SRV;
    param[2].Descriptor.ShaderRegister=1;
    param[2].ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
    rd.NumParameters=3;rd.pParameters=param;
    rd.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ComPtr<ID3DBlob> sig,err;
    check(D3D12SerializeRootSignature(&rd,D3D_ROOT_SIGNATURE_VERSION_1,&sig,&err));
    check(dev->CreateRootSignature(0,sig->GetBufferPointer(),sig->GetBufferSize(),IID_PPV_ARGS(&root)));
    const char* shader=R"(
    cbuffer Frame : register(b0) {
        row_major float4x4 vp;
        uint passType, roomVertices, extentY, strength;
    };
    StructuredBuffer<float4> footprints : register(t1);
    struct V {float3 p:POSITION;float3 n:NORMAL;float4 c:COLOR;};
    struct O {float4 p:SV_POSITION;float3 n:NORMAL;float4 c:COLOR;float3 bary:TEXCOORD0;nointerpolation float material:TEXCOORD1;float3 world:TEXCOORD2;};
    O vs(V v,uint id:SV_VertexID) {
        O o;o.p=mul(float4(v.p,1),vp);o.n=v.n;o.c=v.c;o.world=v.p;
        if(passType==3)o.p=float4(id==1?3:-1,id==2?-3:1,.99999,1);
        o.material=id<roomVertices?(abs(v.n.y)>.5?1:2):(v.c.a>.5?4:3);
        o.bary=(id%3)==0?float3(1,0,0):(id%3)==1?float3(0,1,0):float3(0,0,1);
        return o;
    }
    float seed(float2 q){return frac(52.982*frac(dot(q,float2(.06711,.0058388))));}
    float3 stars(float2 p,float k){
        float2 cell=floor(p);
        float2 q=abs(frac(p)-.15-.7*float2(seed(cell),seed(cell+54)));
        float z=seed(cell-31);
        float d=length(q)*k;
        float rays=exp2(-min(q.x,q.y)*k*2-d*.35);
        float core=saturate(1.6-d)*.8;
        return (core+step(.88,z)*(rays+.25*exp2(-d*.22)))*
               lerp(float3(.69,.78,1),float3(1,.76,.40),z);
    }
    float3 sky(float2 xy){
        float2 extent=float2(roomVertices,extentY);
        float2 uv=xy/extent;
        float2 q=(xy-.5*extent)/extent.y;
        float3 ink=float3(25,24,49)/255.;
        float2 border=smoothstep(0,.165,min(uv,1-uv));
        float edge=border.x*border.y;
        float haze=exp2(-3.1*dot(q,q));
        float3 c=lerp(float3(.06,.065,.20),float3(.32,.22,.41),uv.y);
        c+=haze*float3(.20,.15,.22);
        float band=q.y-.11*sin(4*q.x)-.02*cos(14*q.x);
        c+=.12*float3(.68,.56,1)*exp2(-30*band*band);
        float a=length(float2(q.x,(q.y+.14*q.x-.06)*2.8));
        float orbit=abs(a-.675)*extent.y;
        c+=float3(.27,.18,.12)*saturate(1.6-orbit);
        c+=.38*stars(q*19+4,44)+stars(q*7.5-11,78);
        c+=.026*(seed(floor(xy*.51))-.5)*haze;
        return lerp(ink,c,edge);
    }
    float3 oak(float2 p,float3 base){
        float2 t=p*float2(.56,2.9);
        t.x+=.5*floor(t.y);
        float2 dist=abs(frac(t)-.5);
        float2 seam=smoothstep(float2(.495,.466),.5,dist);
        float grain=.014*sin(p.y*88+1.5*sin(p.x*4+p.y*7));
        float shade=1+.085*(seed(floor(t))-.5)+grain-.14*max(seam.x,seam.y);
        // One footprint per item, room capacity <= 64. Only floor pixels run this loop.
        float shadow=0;
        [loop]for(uint j=0;j<strength;++j){
            float4 f=footprints[j];
            float2 delta=(p-f.xy-float2(.03,.06))/(f.zw+.08);
            shadow=max(shadow,saturate(1.15-.63*dot(delta,delta)));
        }
        return base*shade*(1-shadow*float3(.39,.45,.36));
    }
    float4 ps(O i):SV_TARGET {
        if(passType==3)return float4(sky(i.p.xy),0);
        if(passType==2)return float4(i.c.rgb,1);
        float light=.64+.39*abs(dot(normalize(i.n),normalize(float3(-.48,1,-.34))));
        float3 c=i.c.rgb*lerp(float3(.76,.75,.93),float3(1.08,1,.96),saturate((light-.64)*2.7))*light;
        if(i.c.a<-.5&&i.c.a>-2.5&&i.n.y>.9){
            c=oak(i.world.xz,c);
            if(i.c.a<-1.5){
                float2 uv=i.world.xz*2;
                float2 delta=abs(frac(uv+.5)-.5)/max(.0001,fwidth(uv));
                c*=.73+.27*smoothstep(.0,.94,min(delta.x,delta.y));
            }
        }
        if(i.c.a<-2.5){
            // Quiet geometric wallpaper. The pattern stays fixed in world space.
            float2 paper=float2(i.world.x+i.world.z,i.world.y);
            float2 tile=paper*float2(1.55,1.7);
            tile.x+=.5*floor(tile.y);
            float2 uv=abs(frac(tile)-.5);
            float star=1-smoothstep(.115,.152,sqrt(uv.x)+sqrt(uv.y*.68)-.21);
            float stripe=1-smoothstep(.003,.025,abs(frac(paper.x*3.1)-.5));
            c*=1+.042*stripe;
            c=lerp(c,float3(1,.88,.68),.38*star);
            c*=.90+.10*smoothstep(.66,.70,paper.y);
        }
        if(i.material==2)c*=.87+.18*saturate(i.world.y*.52);
        if(i.material==3)c*=.88+.14*saturate(i.world.y*1.6);
        if(i.c.a>.5)c+=i.c.rgb*.36+float3(.13,.1,.048);
        c=saturate(c);
        if(passType==0)return float4(c,1);
        float3 width=max(fwidth(i.bary),.00001);
        float3 distanceInPixels=i.bary/width;
        float nearest=min(distanceInPixels.x,min(distanceInPixels.y,distanceInPixels.z));
        float edge=1-smoothstep(.24,1.05,nearest);
        return float4(c,(i.material+.05+.90*edge)*.20);
    }
    )";
    auto vs=compile(shader,"vs","vs_5_0");
    auto ps=compile(shader,"ps","ps_5_0");
    D3D12_INPUT_ELEMENT_DESC elems[]={
        {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},
        {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0},
        {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,0}};
    D3D12_GRAPHICS_PIPELINE_STATE_DESC pd{};
    pd.pRootSignature=root.Get();
    pd.VS={vs->GetBufferPointer(),vs->GetBufferSize()};
    pd.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
    pd.InputLayout={elems,3};
    pd.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;
    pd.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;
    pd.RasterizerState.DepthClipEnable=TRUE;
    auto& b=pd.BlendState.RenderTarget[0];
    b.SrcBlend=b.SrcBlendAlpha=D3D12_BLEND_ONE;
    b.DestBlend=b.DestBlendAlpha=D3D12_BLEND_ZERO;
    b.BlendOp=b.BlendOpAlpha=D3D12_BLEND_OP_ADD;
    b.LogicOp=D3D12_LOGIC_OP_NOOP;
    b.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.SampleMask=UINT_MAX;
    auto& depthState=pd.DepthStencilState;
    depthState.DepthEnable=TRUE;
    depthState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ALL;
    depthState.DepthFunc=D3D12_COMPARISON_FUNC_LESS;
    depthState.StencilReadMask=D3D12_DEFAULT_STENCIL_READ_MASK;
    depthState.StencilWriteMask=D3D12_DEFAULT_STENCIL_WRITE_MASK;
    depthState.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,
                          D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};
    depthState.BackFace=depthState.FrontFace;
    pd.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pd.NumRenderTargets=1;
    pd.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;
    pd.DSVFormat=DXGI_FORMAT_D32_FLOAT;
    pd.SampleDesc.Count=1;
    check(dev->CreateGraphicsPipelineState(&pd,IID_PPV_ARGS(&pso)));
    try {
        auto screen=compile(stylesHlsl,"fullscreen","vs_5_0");
        auto effect=compile(stylesHlsl,"finish","ps_5_0");
        pd.VS={screen->GetBufferPointer(),screen->GetBufferSize()};
        pd.PS={effect->GetBufferPointer(),effect->GetBufferSize()};
        pd.InputLayout={nullptr,0};
        pd.DSVFormat=DXGI_FORMAT_UNKNOWN;
        depthState.DepthEnable=FALSE;
        depthState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;
        check(dev->CreateGraphicsPipelineState(&pd,IID_PPV_ARGS(&post)));
    } catch(const std::exception& ex){effectError=ex.what();}
    effectTarget();
 }
 void transition(ID3D12Resource* resource,D3D12_RESOURCE_STATES before,D3D12_RESOURCE_STATES after) {
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition={resource,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,before,after};
    cmd->ResourceBarrier(1,&barrier);
 }
 // The vertex heap also contains a tightly packed SRV prefix for floor shadows.
 using Footprints=std::array<XMFLOAT4,64>;
 void upload(const std::vector<Vertex>&v,const Footprints& feet){
    size_t bytes=sizeof(feet)+v.size()*sizeof(Vertex);if(!bytes)return;if(bytes>128*1024*1024)throw std::runtime_error("vertex budget exceeded");if(bytes>vbBytes){vb.Reset();D3D12_HEAP_PROPERTIES h{};h.Type=D3D12_HEAP_TYPE_UPLOAD;D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=bytes;d.Height=1;d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;check(dev->CreateCommittedResource(&h,D3D12_HEAP_FLAG_NONE,&d,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&vb)));vbBytes=bytes;}void* data;D3D12_RANGE range{0,0};check(vb->Map(0,&range,&data));memcpy(data,feet.data(),sizeof(feet));
    memcpy(static_cast<char*>(data)+sizeof(feet),v.data(),bytes-sizeof(feet));vb->Unmap(0,nullptr);}
public:
 Visual visual;
 bool hasEffects()const {return post&&scene;}
 const std::string& effectFailure()const {return effectError;}
 Camera camera;bool grid=false;Renderer()=default;~Renderer(){try{waitGpu();}catch(...){}if(event_)CloseHandle(event_);}Renderer(const Renderer&)=delete;Renderer&operator=(const Renderer&)=delete;
 void init(HWND hwnd,bool forceWarp=false){hwnd_=hwnd;RECT r;GetClientRect(hwnd,&r);w_=std::max(1L,r.right);h_=std::max(1L,r.bottom);ComPtr<IDXGIFactory4> fac;check(CreateDXGIFactory2(0,IID_PPV_ARGS(&fac)));if(forceWarp||FAILED(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev)))){ComPtr<IDXGIAdapter> warp;check(fac->EnumWarpAdapter(IID_PPV_ARGS(&warp)));check(D3D12CreateDevice(warp.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev)));}D3D12_COMMAND_QUEUE_DESC q{};check(dev->CreateCommandQueue(&q,IID_PPV_ARGS(&queue)));DXGI_SWAP_CHAIN_DESC1 sd{};sd.Width=w_;sd.Height=h_;sd.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=2;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;ComPtr<IDXGISwapChain1> s;check(fac->CreateSwapChainForHwnd(queue.Get(),hwnd,&sd,nullptr,nullptr,&s));check(s.As(&swap));fac->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);D3D12_DESCRIPTOR_HEAP_DESC hd{};hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;hd.NumDescriptors=3;check(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&rtv)));stride=dev->GetDescriptorHandleIncrementSize(hd.Type);hd.Type=D3D12_DESCRIPTOR_HEAP_TYPE_DSV;hd.NumDescriptors=1;check(dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&dsv)));targets();pipe();check(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&alloc)));check(dev->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,alloc.Get(),pso.Get(),IID_PPV_ARGS(&cmd)));check(cmd->Close());check(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence)));event_=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!event_)throw std::runtime_error("CreateEvent");ready=true;}
 void resize(UINT w,UINT h){if(!ready||!w||!h||(w==w_&&h==h_))return;waitGpu();for(auto&r:rt)r.Reset();depth.Reset();scene.Reset();check(swap->ResizeBuffers(2,w,h,DXGI_FORMAT_R8G8B8A8_UNORM,0));w_=w;h_=h;targets();effectTarget();}
 XMMATRIX viewProjection(const Room&r)const{float d=types[r.type].width*2.1f;XMVECTOR center=XMVectorSet(camera.panX,types[r.type].height*.5f,camera.panZ,1);XMVECTOR eye=XMVectorAdd(center,XMVectorSet(d*std::cos(camera.elev)*std::sin(camera.yaw),d*std::sin(camera.elev),d*std::cos(camera.elev)*std::cos(camera.yaw),0));
    // Fit a room at arbitrary viewport aspect ratios, including the short
    // viewport below a wrapped style bar. Picking uses this same matrix.
    auto t=types[r.type];
    float ar=float(w_)/std::max(1u,h_);
    float fullHeight=std::hypot(t.width*1.415f+.32f,t.height+.5f)*1.05f;
    float width=std::max(t.width*1.62f,ar*fullHeight)/camera.zoom;
    float height=width/ar;
    return XMMatrixLookAtLH(eye,center,XMVectorSet(0,1,0,0))*XMMatrixOrthographicLH(width,height,.05f,100.f);}
 bool ray(int x,int y,const Room&r,Vec&origin,Vec&dir)const{auto inv=XMMatrixInverse(nullptr,viewProjection(r));auto p=[&](float z){XMFLOAT3 out;XMStoreFloat3(&out,XMVector3TransformCoord(XMVectorSet(2.f*x/w_-1,1-2.f*y/h_,z,1),inv));return Vec{out.x,out.y,out.z};};origin=p(0);dir=norm(p(1)-origin);return std::abs(dir.y)>1e-5f;}
 bool floorPoint(int x,int y,const Room&r,Vec&out)const{Vec a,b;if(!ray(x,y,r,a,b))return false;float t=-a.y/b.y;if(t<0)return false;out=a+b*t;return true;}
 // Reuse the very same ray for picking placed items and grabbing a preview.
 static float hitDistance(Vec origin, Vec dir, const Item& i) {
    auto v=bounds(i);
    float lo=0,hi=1e9f;
    float o[]={origin.x,origin.y,origin.z},d[]={dir.x,dir.y,dir.z};
    float mn[]={v.lo.x,v.lo.y,v.lo.z},mx[]={v.hi.x,v.hi.y,v.hi.z};
    for(int k=0;k<3;k++) {
        if(std::abs(d[k])<1e-6f) {
            if(o[k]<mn[k]||o[k]>mx[k]) return -1;
            continue;
        }
        float t=(mn[k]-o[k])/d[k],u=(mx[k]-o[k])/d[k];
        if(t>u)std::swap(t,u);
        lo=std::max(lo,t);
        hi=std::min(hi,u);
        if(hi<lo)return -1;
    }
    return lo;
 }
 bool hits(int x,int y,const Room& r,const Item& i) const {
    Vec a,b;
    return ray(x,y,r,a,b)&&hitDistance(a,b,i)>=0;
 }
 int pick(int x,int y,const Room& r) const {
    Vec a,b;
    if(!ray(x,y,r,a,b))return 0;
    float best=1e9f;
    int id=0;
    for(auto& i:r.items) {
        float t=hitDistance(a,b,i);
        if(t>=0&&t<best){best=t;id=i.id;}
    }
    return id;
 }
 struct Pixels {
    UINT width=0,height=0;
    std::vector<uint32_t> rgba;
 };
 void draw(const Room& r,int selected,const std::optional<Item>& preview,int excluded,
           Pixels* capture=nullptr) {
    if(!ready)return;
    std::vector<Vertex> v,markers;
    v.reserve(150000);
    auto t=types[r.type];
    float w=t.width,h=w/2;
    box(v,{w,.15f,w},{0,-.075f,0},0xE2B084);
    for(auto& pt:v)pt.glow=grid?-2.f:-1.f; // procedural oak, no user furniture shares this tag
    box(v,{w+.08f,.055f,w+.08f},{0,-.15f,0},0xFFCE86);
    box(v,{w+.06f,.17f,w+.06f},{0,-.26f,0},0x604461);
    box(v,{w-.12f,.05f,w-.12f},{0,-.37f,0},0xEFB575);
    float sx=std::sin(camera.yaw)>0?-1.f:1.f,sz=std::cos(camera.yaw)>0?-1.f:1.f;
    const auto wallsBegin=v.size();
    box(v,{.10f,t.height,w+.10f},{sx*(h+.049f),t.height/2,sz*.05f},0xB1BED0);
    box(v,{w,t.height,.10f},{0,t.height/2,sz*(h+.049f)},0xF2DDC4);
    for(auto n=wallsBegin;n<v.size();++n)v[n].glow=-3;
    auto moulding=[&](float y,float thick,float side,uint32_t tint){
        box(v,{side,thick,w+.12f},{sx*(h+.046f),y,sz*.04f},tint);
        box(v,{w,thick,side},{0,y,sz*(h+.046f)},tint);
    };
    moulding(t.height,.09f,.16f,0xCE8E62);
    moulding(t.height-.075f,.042f,.135f,0xFFCD84);
    moulding(.69f,.042f,.125f,0xD8A474);
    moulding(.73f,.05f,.144f,0xF3C999);
    moulding(.08f,.16f,.148f,0xB77657);
    moulding(.175f,.036f,.16f,0xF7CAA1);
    const UINT roomEnd=UINT(v.size());
    Footprints feet{};UINT numFeet=0;
    auto drawItem=[&](const Item&i,bool candidate) {
        for(auto&p:i.parts)append(v,p,i,p.color,p.glow);
        auto b=bounds(i);
        if(b.lo.y<.15f&&b.hi.y>.12f&&numFeet<feet.size())
            feet[numFeet++]={(b.lo.x+b.hi.x)*.5f,(b.lo.z+b.hi.z)*.5f,
                             (b.hi.x-b.lo.x)*.5f,(b.hi.z-b.lo.z)*.5f};
        if(i.id!=selected&&!candidate)return;
        float xl=b.hi.x-b.lo.x,zl=b.hi.z-b.lo.z;
        uint32_t c=candidate?(validate(r,i,excluded).empty()?0x30DFB0:0xFF574F):0xF3CE73;
        for(float z:{b.lo.z-.02f,b.hi.z+.02f})
            box(markers,{xl+.10f,.035f,.075f},{(b.lo.x+b.hi.x)/2,.02f,z},c);
        for(float x:{b.lo.x-.02f,b.hi.x+.02f})
            box(markers,{.075f,.035f,zl+.10f},{x,.02f,(b.lo.z+b.hi.z)/2},c);
    };
    for(auto&i:r.items)if(!preview||i.id!=excluded)drawItem(i,false);
    if(preview)drawItem(*preview,true);
    const UINT geometry=UINT(v.size());
    v.insert(v.end(),markers.begin(),markers.end());
    upload(v,feet);

    UINT ix=swap->GetCurrentBackBufferIndex();
    auto* back=rt[ix].Get();
    ComPtr<ID3D12Resource> readback;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layout{};
    UINT64 size=0;
    if(capture) {
        auto source=back->GetDesc();
        dev->GetCopyableFootprints(&source,0,1,0,&layout,nullptr,nullptr,&size);
        D3D12_RESOURCE_DESC buffer{};
        buffer.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;
        buffer.Width=size;
        buffer.Height=buffer.DepthOrArraySize=buffer.MipLevels=1;
        buffer.SampleDesc.Count=1;
        buffer.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type=D3D12_HEAP_TYPE_READBACK;
        check(dev->CreateCommittedResource(&heap,D3D12_HEAP_FLAG_NONE,&buffer,
              D3D12_RESOURCE_STATE_COPY_DEST,nullptr,IID_PPV_ARGS(&readback)));
        capture->width=w_;
        capture->height=h_;
        capture->rgba.resize(size_t(w_)*h_);
    }
    check(alloc->Reset());
    check(cmd->Reset(alloc.Get(),pso.Get()));
    const UINT style=hasEffects()?UINT(visual.active()):0;
    transition(back,D3D12_RESOURCE_STATE_PRESENT,D3D12_RESOURCE_STATE_RENDER_TARGET);
    if(style)transition(scene.Get(),D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_RENDER_TARGET);
    auto first=target(style?2:ix),output=target(ix),ds=dsv->GetCPUDescriptorHandleForHeapStart();
    cmd->OMSetRenderTargets(1,&first,FALSE,&ds);
    float bg[]={.09f,.13f,.16f,style?0.f:1.f};
    cmd->ClearRenderTargetView(first,bg,0,nullptr);
    cmd->ClearDepthStencilView(ds,D3D12_CLEAR_FLAG_DEPTH,1,0,0,nullptr);
    D3D12_VIEWPORT vp{0,0,float(w_),float(h_),0,1};
    D3D12_RECT sc{0,0,LONG(w_),LONG(h_)};
    cmd->RSSetViewports(1,&vp);
    cmd->RSSetScissorRects(1,&sc);
    cmd->SetGraphicsRootSignature(root.Get());
    XMFLOAT4X4 matrix;
    XMStoreFloat4x4(&matrix,viewProjection(r));
    cmd->SetGraphicsRoot32BitConstants(0,16,&matrix,0);
    cmd->SetGraphicsRootShaderResourceView(2,vb->GetGPUVirtualAddress());
    UINT options[]={3u,w_,h_,numFeet};
    cmd->SetGraphicsRoot32BitConstants(0,4,options,16);
    cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    D3D12_VERTEX_BUFFER_VIEW bv{vb->GetGPUVirtualAddress()+sizeof(Footprints),UINT(v.size()*sizeof(Vertex)),sizeof(Vertex)};
    cmd->IASetVertexBuffers(0,1,&bv);
    cmd->DrawInstanced(3,1,0,0);
    options[0]=style?1u:0u;options[1]=roomEnd;
    cmd->SetGraphicsRoot32BitConstants(0,4,options,16);
    cmd->DrawInstanced(geometry,1,0,0);

    if(style) {
        cmd->OMSetRenderTargets(1,&output,FALSE,nullptr);
        transition(scene.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        ID3D12DescriptorHeap* heaps[]={srv.Get()};
        cmd->SetDescriptorHeaps(1,heaps);
        cmd->SetGraphicsRootDescriptorTable(1,srv->GetGPUDescriptorHandleForHeapStart());
        options[0]=style;options[1]=w_;options[3]=UINT(visual.strength);
        cmd->SetGraphicsRoot32BitConstants(0,4,options,16);
        cmd->SetPipelineState(post.Get());
        cmd->DrawInstanced(3,1,0,0);
    }
    // The depth-tested editing aids always retain their original colors.
    if(!markers.empty()){
        cmd->OMSetRenderTargets(1,&output,FALSE,&ds);
        cmd->SetPipelineState(pso.Get());
        cmd->SetGraphicsRoot32BitConstant(0,2,16);
        cmd->DrawInstanced(UINT(markers.size()),1,geometry,0);
    }
    if(capture){
        transition(back,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION from{},to{};
        from.pResource=back;
        from.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        to.pResource=readback.Get();
        to.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        to.PlacedFootprint=layout;
        cmd->CopyTextureRegion(&to,0,0,0,&from,nullptr);
        transition(back,D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_PRESENT);
    }else transition(back,D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PRESENT);

    check(cmd->Close());
    ID3D12CommandList* lists[]={cmd.Get()};
    queue->ExecuteCommandLists(1,lists);
    check(swap->Present(1,0));
    waitGpu();
    if(capture){
        D3D12_RANGE written{0,0},read{0,SIZE_T(size)};
        void* data=nullptr;
        check(readback->Map(0,&read,&data));
        auto* bytes=static_cast<const unsigned char*>(data)+layout.Offset;
        for(UINT y=0;y<h_;++y)
            std::memcpy(capture->rgba.data()+size_t(y)*w_,bytes+size_t(y)*layout.Footprint.RowPitch,w_*4);
        readback->Unmap(0,&written);
    }
 }
};
}
