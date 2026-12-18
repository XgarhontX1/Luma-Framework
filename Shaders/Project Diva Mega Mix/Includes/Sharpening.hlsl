#ifndef SRC_RCAS_HLSL
#define SRC_RCAS_HLSL

// TODO: THIS IS DUMB BUT I HAVE TO COPY AND PASTE TO SAMPLE WHEN RESOLUTION SRV > RTV

// RCAS (Robust Contrast-Adaptive Sharpening) 
// https://github.com/GPUOpen-Effects/FidelityFX-FSR2?tab=readme-ov-file#robust-contrast-adaptive-sharpening-rcas
// 
// Our implementation is based on: "https://github.com/cdozdil/OptiScaler/blob/master/OptiScaler/shaders/rcas/precompile/rcas.hlsl",
// which is in turn based on: "https://github.com/RdenBlaauwen/RCAS-for-ReShade",
// which is in turn based on AMD FSR 1 RCAS: https://github.com/GPUOpen-Effects/FidelityFX-FSR/blob/master/ffx-fsr/ffx_fsr1.h

#ifndef RCAS_LIMIT
#define RCAS_LIMIT (0.25-(1.0/16.0))
#endif

float4 RCAS(float2 uv, float2 pixSize, float sharpness, SamplerState samp, Texture2D<float4> linearColorTexture)
{
    // float4 e4 = linearColorTexture.Load(int3(pixelCoord.x, pixelCoord.y, 0)).rgba;
    float4 e4 = linearColorTexture.Sample(samp, uv);
    float3 e = e4.rgb;
    // float3 b = linearColorTexture.Load(int3(pixelCoord.x, max(pixelCoord.y - 1, minPixelCoord.y), 0)).rgb / paperWhite;
    // float3 d = linearColorTexture.Load(int3(max(pixelCoord.x - 1, minPixelCoord.x), pixelCoord.y, 0)).rgb / paperWhite;
    // float3 f = linearColorTexture.Load(int3(min(pixelCoord.x + 1, maxPixelCoord.x), pixelCoord.y, 0)).rgb / paperWhite;
    // float3 h = linearColorTexture.Load(int3(pixelCoord.x, min(pixelCoord.y + 1, maxPixelCoord.y), 0)).rgb / paperWhite;
    float3 b = linearColorTexture.Sample(samp, uv + float2(0.0, -pixSize.y)).rgb;
    float3 d = linearColorTexture.Sample(samp, uv + float2(-pixSize.x, 0.0)).rgb;
    float3 f = linearColorTexture.Sample(samp, uv + float2(pixSize.x, 0.0)).rgb;
    float3 h = linearColorTexture.Sample(samp, uv + float2(0.0, pixSize.y)).rgb;

    static const float samplesNum = 4.0; // There's 4 (5) colors to be mixed
    static const float2 peakC = float2(1.0, -samplesNum);
    float3 minRGB = min(min(b, d), min(f, h));
    float3 maxRGB = max(max(b, d), max(f, h));
    float3 hitMin = minRGB * rcp(samplesNum * maxRGB);
    float3 hitMax = (peakC.xxx - maxRGB) * rcp(samplesNum * minRGB + peakC.yyy);
    float3 lobeRGB = max(-hitMin, hitMax);
    float localLobe = max(lobeRGB.r, max(lobeRGB.g, lobeRGB.b));
    float lobe = max(-RCAS_LIMIT, min(localLobe, 0.0)) * sharpness;
    float rcpL = rcp(samplesNum * lobe + 1.0);
    float3 output = ((b + d + f + h) * lobe + e) * rcpL;

    return float4(output, e4.a);
}

#endif // SRC_RCAS_HLSL
