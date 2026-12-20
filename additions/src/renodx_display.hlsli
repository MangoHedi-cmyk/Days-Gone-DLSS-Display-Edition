// Adapted from RenoDX Days Gone common.hlsl (MIT). DLSS consumes and emits
// uncompressed scene-linear RGB. The game's packed YCoCg history and its
// temporary Reinhard compression are both skipped. Tone map once, then emit
// two PQ outputs so frame interpolation sees the same lighting without UI.
cbuffer DGDisplayProfile : register(b12)
{
    float PeakNits;
    float SceneNits;
    float InterfaceNits;
    float ToneMapper;
    float Hue;
    float CorrectGamma;
    float Exposure;
    float Highlights;
    float Shadows;
    float Contrast;
    float Saturation;
    float HighlightSaturation;
    float Bleach;
    float MapUnderUI;
    float2 ProfilePad;
};
float3 RenoPQ(float3 nits)
{
    float3 p = pow(max(nits, 0) * 0.0001, 0.1593017578125);
    return pow((0.8359375 + p * 18.8515625) / (1 + p * 18.6875), 78.84375);
}
float3 RenoGamma(float3 value)
{
    return sign(value) * pow(abs(EncodeSrgb(abs(value))), 2.2);
}
float3 RenoClamp(float3 rgb)
{
    return rgb * (PeakNits / max(PeakNits, max(rgb.x,max(rgb.y,rgb.z))));
}
void RenoComposite(float3 scene, float4 ui, out float4 outputColor, out float4 withoutUI)
{
    float3 result;
    float3 hudless;
    if (ToneMapper < 2)
    {
        hudless = RenoPQ(scene * SceneNits);
        result = RenoPQ((scene * (1-ui.a) + ui.rgb) * SceneNits);
    }
    else
    {
        float peak = PeakNits / SceneNits;
        if (CorrectGamma != 0)
        {
            scene = RenoGamma(scene);
            ui.rgb = psycho11_BT2020FromBT709(RenoGamma(psycho11_BT709FromBT2020(ui.rgb)));
            float g = pow(peak, 1.0/2.2);
            peak = g > 0.04045 ? pow((g+0.055)/1.055, 2.4) : g/12.92;
        }
        float3 mapped = psychotm_test11(psycho11_BT709FromBT2020(scene), peak, Exposure, Highlights, Shadows,
            Contrast, Saturation, 1-Bleach, 100, Hue, HighlightSaturation);
        float3 display = psycho11_BT2020FromBT709(mapped) * (SceneNits / InterfaceNits);
        hudless = RenoPQ(RenoClamp(display * InterfaceNits));
        float a = saturate(ui.a);
        if (MapUnderUI != 0) {
            float y = dot(display, PSYCHO11_BT2020_TO_XYZ_MAT[1]);
            display *= lerp(1, rsqrt(1 + y*y), a * saturate(y));
        }
        float3 blended = psycho11_SignPow(ui.rgb, (1.0/2.2).xxx) +
                         psycho11_SignPow(display, (1.0/2.2).xxx) * (1-a);
        result = RenoPQ(RenoClamp(psycho11_SignPow(blended, 2.2.xxx) * InterfaceNits));
    }
    withoutUI = float4(hudless, 0);
    outputColor = float4(result, result.r);
}
