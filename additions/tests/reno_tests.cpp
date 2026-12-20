#include "upscaler_shaders.hpp"
#include "renodx_shader.hpp"
#include <Windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <string>
#include <array>
#include <cmath>
#include <cstring>

using namespace days_gone_dlss::upscaler;
using Microsoft::WRL::ComPtr;

// Exercise the real composite, including the independent UI-free FG texture.
// Each pair has identical scene data. Only the odd columns contain white UI.
static bool verifyOutput(ID3D11Device* device, ID3D11ComputeShader* shader, bool reno)
{
    using Pixel = std::array<float, 4>;
    using Grid = std::array<Pixel, 64>;
    Grid scene{}, ui{}, shown{}, clean{};
    const Pixel levels[]{ {0,0,0,1}, {.18f,.18f,.18f,1}, {1,1,1,1}, {30,7,.2f,1} };
    for (unsigned i = 0; i < 64; ++i) {
        scene[i] = levels[(i % 8) / 2];
        if (i & 1) ui[i] = {1,1,1,1};
    }
    ComPtr<ID3D11DeviceContext> ctx;
    device->GetImmediateContext(&ctx);
    D3D11_TEXTURE2D_DESC desc{8,8,1,1,DXGI_FORMAT_R32G32B32A32_FLOAT,{1,0},D3D11_USAGE_DEFAULT,
                              D3D11_BIND_SHADER_RESOURCE,0,0};
    ComPtr<ID3D11Texture2D> in[2], out[2], readback;
    ComPtr<ID3D11ShaderResourceView> srv[2];
    ComPtr<ID3D11UnorderedAccessView> uav[2];
    for (unsigned i = 0; i < 2; ++i) {
        D3D11_SUBRESOURCE_DATA data{ i ? scene.data() : ui.data(), 8 * sizeof(Pixel), 0 };
        if (FAILED(device->CreateTexture2D(&desc, &data, &in[i])) ||
            FAILED(device->CreateShaderResourceView(in[i].Get(), nullptr, &srv[i]))) return false;
        ctx->CSSetShaderResources(i, 1, srv[i].GetAddressOf());
    }
    desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
    for (unsigned i = 0; i < 2; ++i) {
        if (FAILED(device->CreateTexture2D(&desc, nullptr, &out[i])) ||
            FAILED(device->CreateUnorderedAccessView(out[i].Get(), nullptr, &uav[i]))) return false;
        ctx->CSSetUnorderedAccessViews(i, 1, uav[i].GetAddressOf(), nullptr);
    }
    desc.BindFlags = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &readback))) return false;
    ComPtr<ID3D11Texture2D> opacity, maskRead;
    ComPtr<ID3D11UnorderedAccessView> alphaUav;
    desc.Format = DXGI_FORMAT_R8_UNORM;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &maskRead))) return false;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.CPUAccessFlags = 0;
    desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &opacity)) ||
        FAILED(device->CreateUnorderedAccessView(opacity.Get(), nullptr, &alphaUav))) return false;
    ctx->CSSetUnorderedAccessViews(2, 1, alphaUav.GetAddressOf(), nullptr);

    auto bind = [&](unsigned slot, const auto& data) {
        D3D11_BUFFER_DESC b{sizeof(data), D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        D3D11_SUBRESOURCE_DATA initial{&data, 0, 0};
        ComPtr<ID3D11Buffer> buffer;
        if (FAILED(device->CreateBuffer(&b, &initial, &buffer))) return false;
        ctx->CSSetConstantBuffers(slot, 1, buffer.GetAddressOf());
        return true;
    };
    Pixel temporal[8]{};
    temporal[1][1] = temporal[2][3] = 1;
    temporal[5][0] = temporal[5][1] = 1;
    temporal[7] = {0,0,.125f,.125f};
    const unsigned params[8]{8,8,0,1,1,0,0,0};
    const float profile[16]{2400,203,203,2,.5f,1,1,1,1,1,1,1,.000001f,1,0,0};
    if (!bind(0, temporal) || !bind(1, params) || (reno && !bind(12, profile))) return false;
    ctx->CSSetShader(shader, nullptr, 0);
    ctx->Dispatch(1,1,1);
    auto checkOpacity = [&](bool fractional) {
        ctx->CopyResource(maskRead.Get(), opacity.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(ctx->Map(maskRead.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return false;
        bool ok = true;
        for (unsigned y = 0; y < 8; ++y) {
            auto row = static_cast<unsigned char*>(mapped.pData) + y * mapped.RowPitch;
            for (unsigned x = 0; x < 8; ++x)
                ok = ok && (row[x] == (fractional ? 96 : ((x & 1) ? 255 : 0)));
        }
        ctx->Unmap(maskRead.Get(), 0);
        return ok;
    };
    if (!checkOpacity(false)) return false;
    ComPtr<ID3D11Texture2D> original[2];
    D3D11_TEXTURE2D_DESC outDesc{};
    out[0]->GetDesc(&outDesc);
    for (unsigned i = 0; i < 2; ++i) {
        if (FAILED(device->CreateTexture2D(&outDesc, nullptr, &original[i]))) return false;
        ctx->CopyResource(original[i].Get(), out[i].Get());
    }
    ui.fill(Pixel{0.375f,0.375f,0.375f,0.375f});
    ctx->UpdateSubresource(in[0].Get(), 0, nullptr, ui.data(), 8 * sizeof(Pixel), 0);
    ctx->Dispatch(1,1,1);
    if (!checkOpacity(true)) return false;
    ctx->ClearState();
    for (unsigned i = 0; i < 2; ++i) {
        ctx->CopyResource(readback.Get(), original[i].Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(ctx->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &mapped))) return false;
        auto& dst = i ? clean : shown;
        for (unsigned row = 0; row < 8; ++row)
            std::memcpy(&dst[8*row], static_cast<const char*>(mapped.pData) + row * mapped.RowPitch, 8 * sizeof(Pixel));
        ctx->Unmap(readback.Get(), 0);
    }
    for (unsigned i = 0; i < 64; ++i) {
        for (unsigned c = 0; c < 3; ++c) {
            const float a = shown[i][c], b = clean[i][c];
            // Stock HDR does not apply the 2,400 nit RenoDX display cap.
            const float ceiling = reno ? .851f : 1.f;
            if (!std::isfinite(a) || !std::isfinite(b) || a < 0 || b < 0 || a > ceiling || b > ceiling) return false;
            if (!reno) {
                const double x = scene[i][c] * .02 + (std::exp2(-40.96 * scene[i][c]) - 1.) * .00045;
                const double p = std::pow(std::abs(x), .1593017578125);
                const auto pq = std::pow((18.8515625 * p + .8359375) / (18.6875 * p + 1.), 78.84375);
                if (std::abs(pq - b) > .0002) return false;
            }
            if (i & 1) {
                // 203 nits on the RenoDX profile and Bend's native soft toe for stock HDR.
                const float white = reno ? .581f : .577f;
                if (std::abs(a - white) > .003f || std::abs(b - clean[i-1][c]) > .0002f) return false;
            } else if (std::abs(a - b) > .0002f) return false;
        }
    }
    std::printf("HDR black %.4f, gray %.4f, white %.4f, opaque UI %.4f\n",
                clean[0][0], clean[2][0], clean[4][0], shown[1][0]);
    return clean[0][0] < .01f && clean[2][0] > .1f && clean[4][0] > clean[2][0];
}

int main()
{
    ComPtr<ID3D11Device> device;
    if (FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
                               &device,nullptr,nullptr))) return 10;
    for (bool reno : {false,true})
    for (bool cs : {true,false})
    {
        std::string source(shaders::Common);
        if(reno) { source += shaders::Psycho11; source += shaders::RenoDisplay; }
        source += cs ? shaders::CompositeCompute : shaders::CompositePixel;
        const D3D_SHADER_MACRO macros[]={{"GAME_VERSION","113"},{"DG_RENO",reno?"1":"0"},{}};
        ComPtr<ID3DBlob> code,errors;
        const auto hr=D3DCompile(source.data(),source.size(),"composite",macros,nullptr,"main",
            cs?"cs_5_0":"ps_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
        if(FAILED(hr) && errors) std::puts(static_cast<const char*>(errors->GetBufferPointer()));
        if(FAILED(hr)) return 11;
        ComPtr<ID3D11ComputeShader> compute;
        ComPtr<ID3D11PixelShader> pixel;
        HRESULT created=cs ? device->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&compute)
                           : device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&pixel);
        if (FAILED(created)) return 12;
        if (cs && !verifyOutput(device.Get(), compute.Get(), reno)) return 13;
        printf("Created %s %s composite, %zu bytes\n",reno?"RenoDX":"stock",cs?"DLAA":"SR",code->GetBufferSize());
    }
}
