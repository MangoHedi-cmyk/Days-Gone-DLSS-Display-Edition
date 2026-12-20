// Run manually from a directory containing the production runtime DLLs.
// Real D3D11 -> D3D12 -> Streamline swap chain with synthetic camera and inputs.
#include "presenter.hpp"
#include "upscaler_settings.hpp"
#include <Windows.h>
#include <d3d11_4.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <cstdio>
#include <filesystem>
#include <stdexcept>
using namespace days_gone_dlss;
using Microsoft::WRL::ComPtr;
static void check(HRESULT hr) { if (FAILED(hr)) { printf("HRESULT: %08lx\n",hr); throw std::runtime_error("D3D call failed"); } }
int main(int argc, char**) try
{
    const bool hdr=argc>1;
    SetProcessDPIAware();
    auto old=GetForegroundWindow();
    HWND hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"Days Gone DLSS test | closes automatically",
        WS_POPUP | WS_CAPTION, 20,20,480,300,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd,SW_SHOW);
    SetForegroundWindow(hwnd);
    upscaler::Settings settings{};
    settings.quality=upscaler::Quality::Dlaa;
    settings.reflex=upscaler::Reflex::On;
    frame_generation::select(settings);
    presenter::install(std::filesystem::current_path(),presenter::Route::Streamline);
    ComPtr<IDXGIFactory2> factory;
    check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,nullptr,&context));
    const UINT width=hdr?3840:1920,height=hdr?2160:1080;
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width=width; desc.Height=height; desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count=1;
    desc.BufferCount=2; desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD; desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    if(hdr) { desc.Format=DXGI_FORMAT_R10G10B10A2_UNORM; desc.BufferCount=3; desc.Flags=0x802; }
    ComPtr<IDXGISwapChain1> chain;
    check(factory->CreateSwapChainForHwnd(device.Get(),hwnd,&desc,nullptr,nullptr,&chain));
    if (!presenter::active() || !frame_generation::running()) return 2;
    if (hdr) {
        ComPtr<IDXGISwapChain3> sc;
        check(chain.As(&sc));
        check(sc->SetColorSpace1(DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020));
    }
    ComPtr<ID3D11Texture2D> output;
    check(chain->GetBuffer(0,IID_PPV_ARGS(&output)));
    auto make=[&](DXGI_FORMAT format,float color) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width=width; d.Height=height; d.Format=format; d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
        d.BindFlags=D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        d.MiscFlags=D3D11_RESOURCE_MISC_SHARED_NTHANDLE | D3D11_RESOURCE_MISC_SHARED;
        ComPtr<ID3D11Texture2D> tex;
        check(device->CreateTexture2D(&d,nullptr,&tex));
        ComPtr<ID3D11RenderTargetView> view;
        check(device->CreateRenderTargetView(tex.Get(),nullptr,&view));
        float pixel[]={color,color,color,1};
        context->ClearRenderTargetView(view.Get(),pixel);
        return tex;
    };
    auto depth=make(DXGI_FORMAT_R32_FLOAT,0.01f);
    auto motion=make(DXGI_FORMAT_R16G16_FLOAT,0.0f);
    auto color=make(desc.Format,0.05f);
    auto opacity=make(DXGI_FORMAT_R8_UNORM,0.0f);
    ComPtr<ID3D11RenderTargetView> rtv;
    check(device->CreateRenderTargetView(color.Get(),nullptr,&rtv));
    frame_generation::Inputs in{};
    in.depth=depth.Get(); in.motion=motion.Get(); in.hudless=color.Get(); in.renderWidth=width; in.renderHeight=height;
    in.uiAlpha=opacity.Get();
    auto& c=in.camera;
    c.projection[0]=1; c.projection[5]=16.0f/9; c.projection[11]=1; c.projection[14]=10;
    c.translatedView[0]=c.translatedView[5]=c.translatedView[10]=c.translatedView[15]=1;
    using FG=upscaler::FrameGeneration;
    SetForegroundWindow(hwnd);
    if(GetForegroundWindow()!=hwnd) puts("Test window is unfocused. Streamline will pause generation.");
    for (unsigned mode=0;mode<9;mode++) {
        settings.frameGeneration=mode<=6 ? static_cast<FG>(mode) : mode==7 ? FG::X6 : FG::Off;
        settings.reflex=mode==0?upscaler::Reflex::Boost:upscaler::Reflex::Off;
        settings.quality=mode==0 || mode==8 ? upscaler::Quality::Off:upscaler::Quality::Dlaa;
        in.valid=settings.quality!=upscaler::Quality::Off;
        frame_generation::select(settings);
        frame_generation::setMenuOpen(mode==7);
        for (int i=0;i<(mode==6?210:100);i++) {
            MSG msg;
            while (PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); }
            ++in.frame;
            in.reset=i==0;
            frame_generation::beginSimulation(in.frame);
            frame_generation::endSimulation(in.frame);
            frame_generation::beginRender(in.frame);
            float pixel[]={0.04f,0.06f+0.0007f*i,0.12f,1};
            context->ClearRenderTargetView(rtv.Get(),pixel);
            context->CopyResource(output.Get(),color.Get());
            presenter::submit(in);
            check(chain->Present(0,0));
            Sleep(mode==6?20:8);
        }
        const auto cap=frame_generation::capabilities();
        printf("TEST %u | max %ux dynamic %s | %s\n",mode,cap.maxMultiplier,cap.dynamic?"yes":"no",frame_generation::status().c_str());
        fflush(stdout);
    }
    output.Reset(); chain.Reset();
    if(GetForegroundWindow()==hwnd && IsWindow(old)) SetForegroundWindow(old);
    DestroyWindow(hwnd);
    return 0;
} catch(const std::exception& e){puts(e.what());return 3;}
