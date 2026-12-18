cbuffer cb0_buf : register(b0)
{
    uint2 cb0_m0 : packoffset(c0);
    uint2 cb0_m1 : packoffset(c0.z);
};

cbuffer cb1_buf : register(b1)
{
    uint4 cb1_m[55] : packoffset(c0);
};

cbuffer cb2_buf : register(b2)
{
    uint4 cb2_m[40] : packoffset(c0);
};

SamplerState s0 : register(s0);
SamplerState s2 : register(s2);
SamplerState s3 : register(s3);
SamplerState s7 : register(s7);
SamplerState s10 : register(s10);
SamplerState s12 : register(s12);
Texture2D<float4> t0 : register(t0);
Texture2D<float4> t2 : register(t2);
Texture2D<float4> t3 : register(t3);
TextureCube<float4> t10 : register(t10);
TextureCube<float4> t11 : register(t11);
TextureCube<float4> t12 : register(t12);
TextureCube<float4> t13 : register(t13);
Texture2D<float4> t16 : register(t16);
Texture2D<float4> t19 : register(t19);

static float4 gl_FragCoord;
static float3 NORMAL;
static float3 TANGENT;
static float3 BINORMAL;
static float4 TEXCOORD;
static float3 TEXCOORD1;
static float4 TEXCOORD2;
static float4 COLOR;
static float4 COLOR1;
static float4 SV_Target;

struct SPIRV_Cross_Input
{
    float4 gl_FragCoord : SV_Position0;
    float3 NORMAL : NORMAL0;
    float3 TANGENT : TANGENT0;
    float3 BINORMAL : BINORMAL0;
    float4 TEXCOORD : TEXCOORD0;
    float3 TEXCOORD1 : TEXCOORD1;
    float4 TEXCOORD2 : TEXCOORD2;
    float4 COLOR : COLOR0;
    float4 COLOR1 : COLOR1;
};

struct SPIRV_Cross_Output
{
    float4 SV_Target : SV_Target0;
};

#include "./Includes/Common.hlsl"

uint spvBitfieldUExtract(uint Base, uint Offset, uint Count)
{
    uint Mask = Count == 32 ? 0xffffffff : ((1 << Count) - 1);
    return (Base >> Offset) & Mask;
}

uint2 spvBitfieldUExtract(uint2 Base, uint Offset, uint Count)
{
    uint Mask = Count == 32 ? 0xffffffff : ((1 << Count) - 1);
    return (Base >> Offset) & Mask;
}

uint3 spvBitfieldUExtract(uint3 Base, uint Offset, uint Count)
{
    uint Mask = Count == 32 ? 0xffffffff : ((1 << Count) - 1);
    return (Base >> Offset) & Mask;
}

uint4 spvBitfieldUExtract(uint4 Base, uint Offset, uint Count)
{
    uint Mask = Count == 32 ? 0xffffffff : ((1 << Count) - 1);
    return (Base >> Offset) & Mask;
}

int spvBitfieldSExtract(int Base, int Offset, int Count)
{
    int Mask = Count == 32 ? -1 : ((1 << Count) - 1);
    int Masked = (Base >> Offset) & Mask;
    int ExtendShift = (32 - Count) & 31;
    return (Masked << ExtendShift) >> ExtendShift;
}

int2 spvBitfieldSExtract(int2 Base, int Offset, int Count)
{
    int Mask = Count == 32 ? -1 : ((1 << Count) - 1);
    int2 Masked = (Base >> Offset) & Mask;
    int ExtendShift = (32 - Count) & 31;
    return (Masked << ExtendShift) >> ExtendShift;
}

int3 spvBitfieldSExtract(int3 Base, int Offset, int Count)
{
    int Mask = Count == 32 ? -1 : ((1 << Count) - 1);
    int3 Masked = (Base >> Offset) & Mask;
    int ExtendShift = (32 - Count) & 31;
    return (Masked << ExtendShift) >> ExtendShift;
}

int4 spvBitfieldSExtract(int4 Base, int Offset, int Count)
{
    int Mask = Count == 32 ? -1 : ((1 << Count) - 1);
    int4 Masked = (Base >> Offset) & Mask;
    int ExtendShift = (32 - Count) & 31;
    return (Masked << ExtendShift) >> ExtendShift;
}

float dp3_f32(float3 a, float3 b)
{
    precise float _120 = a.x * b.x;
    return mad(a.z, b.z, mad(a.y, b.y, _120));
}

void frag_main()
{
    float2 _139 = float2(TEXCOORD.x, TEXCOORD.y);
    float4 _142 = t0.Sample(s0, _139);
    float _146 = _142.w;
    float _151 = asfloat(cb2_m[39u].z);
    if (_146 < min(_151, 0.5f))
    {
        discard;
    }
    float _162 = (_151 < 0.5f) ? max(_146, asfloat(cb2_m[39u].w)) : 1.0f;
    float _238;
    float _239;
    float _240;
    if (spvBitfieldUExtract(cb0_m1.y, 8u, 1u) == 1u)
    {
        float4 _178 = t2.Sample(s2, _139);
        float _182 = mad(_178.y, 2.0f, -1.0f);
        float _187 = ((_182 * _182) * _182) * 2.0f;
        float _188 = (mad(_178.x, 2.0f, -1.0f) * 1.5f) + _187;
        float _189 = _187 + (_182 * 1.5f);
        float _217 = ((BINORMAL.x * _189) + (_188 * TANGENT.x)) + NORMAL.x;
        float _218 = NORMAL.y + ((_188 * TANGENT.y) + (BINORMAL.y * _189));
        float _219 = NORMAL.z + ((BINORMAL.z * _189) + (_188 * TANGENT.z));
        float3 _220 = float3(_217, _218, _219);
        float _222 = rsqrt(dp3_f32(_220, _220));
        _238 = _222 * _219;
        _239 = _222 * _218;
        _240 = _217 * _222;
    }
    else
    {
        float3 _232 = float3(NORMAL.x, NORMAL.y, NORMAL.z);
        float _234 = rsqrt(dp3_f32(_232, _232));
        _238 = NORMAL.z * _234;
        _239 = NORMAL.y * _234;
        _240 = NORMAL.x * _234;
    }
    float _286;
    if (spvBitfieldUExtract(cb0_m1.x, 9u, 1u) != 0u)
    {
        float _282 = min(dp3_f32(float3(asfloat(cb1_m[26u].x), asfloat(cb1_m[26u].y), asfloat(cb1_m[26u].z)), float3(_240, _239, _238)) + 1.0f, 1.0f);
        float _283 = _282 * _282;
        _286 = min(min(exp2(((t19.Sample(s7, float2(TEXCOORD2.x, TEXCOORD2.y)).x - TEXCOORD2.z) * asfloat(cb1_m[45u].x)) * asfloat(cb2_m[30u].w)), 1.0f), _283 * _283);
    }
    else
    {
        _286 = 1.0f;
    }
    if ((_151 >= _162) && (_162 != 1.0f))
    {
        discard;
    }
    float3 _317 = float3(TEXCOORD1.x, TEXCOORD1.y, TEXCOORD1.z);
    float _319 = rsqrt(dp3_f32(_317, _317));
    float _320 = TEXCOORD1.x * _319;
    float _321 = TEXCOORD1.y * _319;
    float _322 = TEXCOORD1.z * _319;
    float3 _332 = float3(asfloat(cb1_m[42u].x), asfloat(cb1_m[42u].y), asfloat(cb1_m[42u].z));
    float3 _333 = float3(_240, _239, _238);
    float3 _343 = float3(asfloat(cb1_m[43u].x), asfloat(cb1_m[43u].y), asfloat(cb1_m[43u].z));
    float3 _353 = float3(asfloat(cb1_m[44u].x), asfloat(cb1_m[44u].y), asfloat(cb1_m[44u].z));
    float3 _355 = float3(_320, _321, _322);
    float _356 = dp3_f32(_332, _355);
    float _357 = dp3_f32(_343, _355);
    float _358 = dp3_f32(_353, _355);
    float _359 = dp3_f32(_355, _333);
    float _360 = _359 + _359;
    float3 _367 = float3((_360 * _240) - _320, (_360 * _239) - _321, (_360 * _238) - _322);
    float _374 = mad(dp3_f32(_332, _333) - _356, 1.25f, _356);
    float _375 = mad(dp3_f32(_343, _333) - _357, 1.25f, _357);
    float _376 = mad(dp3_f32(_353, _333) - _358, 1.25f, _358);
    float3 _377 = float3(_374, _375, _376);
    float _379 = rsqrt(dp3_f32(_377, _377));
    float _387 = clamp(1.0f - dp3_f32(float3(_374 * _379, _379 * _375, _379 * _376), float3(_356, _357, _358)), 0.0f, 1.0f);
    float _388 = _387 * _387;
    float _393 = asfloat(cb2_m[34u].w);
    float _400 = t3.Sample(s3, _139).w * _286;
    float4 _417 = t16.Sample(s12, float2(gl_FragCoord.x * asfloat(cb1_m[54u].x), gl_FragCoord.y * asfloat(cb1_m[54u].y)));
    float _418 = _417.x;
    float _419 = _417.y;
    float _420 = _417.z;
    float _424 = mad(_286, 0.60000002384185791015625f, 0.4000000059604644775390625f);
    float _461 = mad(_393, 15.0f, 0.100000001490116119384765625f);
    float3 _464 = float3(dp3_f32(_332, _367), dp3_f32(_343, _367), dp3_f32(_353, _367));
    float4 _467 = t10.SampleLevel(s10, _464, 0.0f);
    float4 _473 = t11.SampleLevel(s10, _464, 1.0f);
    float _474 = _473.x;
    float _475 = _473.y;
    float _476 = _473.z;
    float4 _485 = t12.SampleLevel(s10, _464, 0.0f);
    float4 _491 = t13.SampleLevel(s10, _464, 1.0f);
    float _492 = _491.x;
    float _493 = _491.y;
    float _494 = _491.z;
    float _498 = mad(_461, _485.x - _492, _492);
    float _499 = mad(_461, _485.y - _493, _493);
    float _500 = mad(_461, _485.z - _494, _494);
    float _518 = mad(_400, 0.699999988079071044921875f, 0.300000011920928955078125f);
    float _522 = mad(_387 * (_388 * _388), 0.300000011920928955078125f, _393) + 0.032999999821186065673828125f;
    float _548 = ((mad(_142.x, asfloat(cb2_m[34u].x), asfloat(cb2_m[35u].x)) * mad((_424 * mad(_418, -0.89999997615814208984375f, 1.03999996185302734375f)) + (_418 * 0.89999997615814208984375f), COLOR.w + asfloat(cb1_m[14u].x), asfloat(cb1_m[15u].x))) * 0.980000019073486328125f) + (((mad(_400, mad(_461, _467.x - _474, _474) - _498, _498) * asfloat(cb1_m[16u].x)) * _518) * mad(_522, asfloat(cb2_m[36u].x) * GS.SkinSpecularNPRWithSSS, asfloat(cb2_m[37u].x)));
    float _549 = ((mad(_142.y, asfloat(cb2_m[34u].y), asfloat(cb2_m[35u].y)) * mad(COLOR.w + asfloat(cb1_m[14u].y), (_424 * mad(_419, -0.769999980926513671875f, 1.03999996185302734375f)) + (_419 * 0.769999980926513671875f), asfloat(cb1_m[15u].y))) * 0.980000019073486328125f) + (mad(_522, asfloat(cb2_m[36u].y) * GS.SkinSpecularNPRWithSSS, asfloat(cb2_m[37u].y)) * ((mad(_400, mad(_461, _467.y - _475, _475) - _499, _499) * asfloat(cb1_m[16u].y)) * _518));
    float _550 = ((mad(_142.z, asfloat(cb2_m[34u].z), asfloat(cb2_m[35u].z)) * mad(COLOR.w + asfloat(cb1_m[14u].z), (_424 * mad(_420, -0.87999999523162841796875f, 1.03999996185302734375f)) + (_420 * 0.87999999523162841796875f), asfloat(cb1_m[15u].z))) * 0.980000019073486328125f) + (mad(_522, asfloat(cb2_m[36u].z) * GS.SkinSpecularNPRWithSSS, asfloat(cb2_m[37u].z)) * ((mad(_400, mad(_461, _467.z - _476, _476) - _500, _500) * asfloat(cb1_m[16u].z)) * _518));
    bool _554 = spvBitfieldUExtract(cb0_m0.x, 10u, 1u) == 1u;
    float _556 = dp3_f32(float3(_548, _549, _550), float3(0.29890000820159912109375f, 0.586600005626678466796875f, 0.11450000107288360595703125f));
    float _562 = asfloat(cb1_m[31u].x);
    float _563 = asfloat(cb1_m[31u].y);
    float _564 = asfloat(cb1_m[31u].z);
    float _584 = asfloat(cb1_m[32u].w);
    SV_Target.x = _554 ? max(mad(mad(_556, asfloat(cb1_m[32u].x) - _562, _562) - _548, _584, _548), 0.0f) : mad(COLOR1.x - _548, TEXCOORD2.w, _548);
    SV_Target.y = _554 ? max(mad(mad(asfloat(cb1_m[32u].y) - _563, _556, _563) - _549, _584, _549), 0.0f) : mad(COLOR1.y - _549, TEXCOORD2.w, _549);
    SV_Target.z = _554 ? max(mad(mad(asfloat(cb1_m[32u].z) - _564, _556, _564) - _550, _584, _550), 0.0f) : mad(COLOR1.z - _550, TEXCOORD2.w, _550);
    SV_Target.w = _162;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    gl_FragCoord = stage_input.gl_FragCoord;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    NORMAL = stage_input.NORMAL;
    TANGENT = stage_input.TANGENT;
    BINORMAL = stage_input.BINORMAL;
    TEXCOORD = stage_input.TEXCOORD;
    TEXCOORD1 = stage_input.TEXCOORD1;
    TEXCOORD2 = stage_input.TEXCOORD2;
    COLOR = stage_input.COLOR;
    COLOR1 = stage_input.COLOR1;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.SV_Target = SV_Target;
    return stage_output;
}
