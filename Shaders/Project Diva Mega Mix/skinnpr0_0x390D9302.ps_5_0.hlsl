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
    precise float _118 = a.x * b.x;
    return mad(a.z, b.z, mad(a.y, b.y, _118));
}

void frag_main()
{
    float2 _137 = float2(TEXCOORD.x, TEXCOORD.y);
    float4 _140 = t0.Sample(s0, _137);
    SV_Target.w = max(_140.w, asfloat(cb2_m[39u].w));
    bool _186 = spvBitfieldUExtract(cb0_m0.x, 10u, 1u) == 1u;
    float _253;
    float _254;
    float _255;
    if (spvBitfieldUExtract(cb0_m1.y, 8u, 1u) == 1u)
    {
        float4 _193 = t2.Sample(s2, _137);
        float _197 = mad(_193.y, 2.0f, -1.0f);
        float _202 = (_197 * (_197 * _197)) * 2.0f;
        float _203 = _202 + (mad(_193.x, 2.0f, -1.0f) * 1.5f);
        float _204 = _202 + (_197 * 1.5f);
        float _232 = ((_204 * BINORMAL.x) + (_203 * TANGENT.x)) + NORMAL.x;
        float _233 = NORMAL.y + ((_203 * TANGENT.y) + (_204 * BINORMAL.y));
        float _234 = NORMAL.z + ((_203 * TANGENT.z) + (_204 * BINORMAL.z));
        float3 _235 = float3(_232, _233, _234);
        float _237 = rsqrt(dp3_f32(_235, _235));
        _253 = _237 * _234;
        _254 = _237 * _233;
        _255 = _232 * _237;
    }
    else
    {
        float3 _247 = float3(NORMAL.x, NORMAL.y, NORMAL.z);
        float _249 = rsqrt(dp3_f32(_247, _247));
        _253 = NORMAL.z * _249;
        _254 = NORMAL.y * _249;
        _255 = NORMAL.x * _249;
    }
    float3 _262 = float3(TEXCOORD1.x, TEXCOORD1.y, TEXCOORD1.z);
    float _264 = rsqrt(dp3_f32(_262, _262));
    float _265 = TEXCOORD1.x * _264;
    float _266 = TEXCOORD1.y * _264;
    float _267 = TEXCOORD1.z * _264;
    float3 _277 = float3(asfloat(cb1_m[42u].x), asfloat(cb1_m[42u].y), asfloat(cb1_m[42u].z));
    float3 _278 = float3(_255, _254, _253);
    float3 _288 = float3(asfloat(cb1_m[43u].x), asfloat(cb1_m[43u].y), asfloat(cb1_m[43u].z));
    float3 _298 = float3(asfloat(cb1_m[44u].x), asfloat(cb1_m[44u].y), asfloat(cb1_m[44u].z));
    float3 _300 = float3(_265, _266, _267);
    float _301 = dp3_f32(_277, _300);
    float _302 = dp3_f32(_288, _300);
    float _303 = dp3_f32(_298, _300);
    float _304 = dp3_f32(_300, _278);
    float _305 = _304 + _304;
    float3 _312 = float3((_305 * _255) - _265, (_305 * _254) - _266, (_305 * _253) - _267);
    float _319 = mad(dp3_f32(_277, _278) - _301, 1.25f, _301);
    float _320 = mad(dp3_f32(_288, _278) - _302, 1.25f, _302);
    float _321 = mad(dp3_f32(_298, _278) - _303, 1.25f, _303);
    float3 _322 = float3(_319, _320, _321);
    float _324 = rsqrt(dp3_f32(_322, _322));
    float _332 = clamp(1.0f - dp3_f32(float3(_319 * _324, _324 * _320, _324 * _321), float3(_301, _302, _303)), 0.0f, 1.0f);
    float _333 = _332 * _332;
    float _338 = asfloat(cb2_m[34u].w);
    float _382;
    if (spvBitfieldUExtract(cb0_m1.x, 9u, 1u) != 0u)
    {
        float _378 = min(dp3_f32(float3(asfloat(cb1_m[26u].x), asfloat(cb1_m[26u].y), asfloat(cb1_m[26u].z)), _278) + 1.0f, 1.0f);
        float _379 = _378 * _378;
        _382 = min(min(exp2(((t19.Sample(s7, float2(TEXCOORD2.x, TEXCOORD2.y)).x - TEXCOORD2.z) * asfloat(cb1_m[45u].x)) * asfloat(cb2_m[30u].w)), 1.0f), _379 * _379);
    }
    else
    {
        _382 = 1.0f;
    }
    float _388 = t3.Sample(s3, _137).w * _382;
    float4 _405 = t16.Sample(s12, float2(gl_FragCoord.x * asfloat(cb1_m[54u].x), gl_FragCoord.y * asfloat(cb1_m[54u].y)));
    float _406 = _405.x;
    float _407 = _405.y;
    float _408 = _405.z;
    float _412 = mad(_382, 0.60000002384185791015625f, 0.4000000059604644775390625f);
    float _449 = mad(_338, 15.0f, 0.100000001490116119384765625f);
    float3 _452 = float3(dp3_f32(_277, _312), dp3_f32(_288, _312), dp3_f32(_298, _312));
    float4 _455 = t10.SampleLevel(s10, _452, 0.0f);
    float4 _461 = t11.SampleLevel(s10, _452, 1.0f);
    float _462 = _461.x;
    float _463 = _461.y;
    float _464 = _461.z;
    float4 _473 = t12.SampleLevel(s10, _452, 0.0f);
    float4 _479 = t13.SampleLevel(s10, _452, 1.0f);
    float _480 = _479.x;
    float _481 = _479.y;
    float _482 = _479.z;
    float _486 = mad(_449, _473.x - _480, _480);
    float _487 = mad(_449, _473.y - _481, _481);
    float _488 = mad(_449, _473.z - _482, _482);
    float _506 = mad(_388, 0.699999988079071044921875f, 0.300000011920928955078125f);
    float _510 = mad(_332 * (_333 * _333), 0.300000011920928955078125f, _338) + 0.032999999821186065673828125f;
    float _536 = ((mad(_140.x, asfloat(cb2_m[34u].x), asfloat(cb2_m[35u].x)) * mad((_412 * mad(_406, -0.89999997615814208984375f, 1.03999996185302734375f)) + (_406 * 0.89999997615814208984375f), COLOR.w + asfloat(cb1_m[14u].x), asfloat(cb1_m[15u].x))) * 0.980000019073486328125f) + (((mad(_388, mad(_449, _455.x - _462, _462) - _486, _486) * asfloat(cb1_m[16u].x)) * _506) * mad(_510, asfloat(cb2_m[36u].x) * GS.SkinSpecularNPRWithSSS, asfloat(cb2_m[37u].x)));
    float _537 = ((mad(_140.y, asfloat(cb2_m[34u].y), asfloat(cb2_m[35u].y)) * mad(COLOR.w + asfloat(cb1_m[14u].y), (_412 * mad(_407, -0.769999980926513671875f, 1.03999996185302734375f)) + (_407 * 0.769999980926513671875f), asfloat(cb1_m[15u].y))) * 0.980000019073486328125f) + (mad(_510, asfloat(cb2_m[36u].y) * GS.SkinSpecularNPRWithSSS, asfloat(cb2_m[37u].y)) * ((mad(_388, mad(_449, _455.y - _463, _463) - _487, _487) * asfloat(cb1_m[16u].y)) * _506));
    float _538 = ((mad(COLOR.w + asfloat(cb1_m[14u].z), (_412 * mad(_408, -0.87999999523162841796875f, 1.03999996185302734375f)) + (_408 * 0.87999999523162841796875f), asfloat(cb1_m[15u].z)) * mad(_140.z, asfloat(cb2_m[34u].z), asfloat(cb2_m[35u].z))) * 0.980000019073486328125f) + (mad(_510, asfloat(cb2_m[36u].z) * GS.SkinSpecularNPRWithSSS, asfloat(cb2_m[37u].z)) * ((mad(_388, mad(_449, _455.z - _464, _464) - _488, _488) * asfloat(cb1_m[16u].z)) * _506));
    float _540 = dp3_f32(float3(_536, _537, _538), float3(0.29890000820159912109375f, 0.586600005626678466796875f, 0.11450000107288360595703125f));
    float _546 = asfloat(cb1_m[31u].x);
    float _547 = asfloat(cb1_m[31u].y);
    float _548 = asfloat(cb1_m[31u].z);
    float _568 = asfloat(cb1_m[32u].w);
    SV_Target.x = _186 ? max(mad(mad(_540, asfloat(cb1_m[32u].x) - _546, _546) - _536, _568, _536), 0.0f) : mad(COLOR1.x - _536, TEXCOORD2.w, _536);
    SV_Target.y = _186 ? max(mad(mad(asfloat(cb1_m[32u].y) - _547, _540, _547) - _537, _568, _537), 0.0f) : mad(COLOR1.y - _537, TEXCOORD2.w, _537);
    SV_Target.z = _186 ? max(mad(mad(asfloat(cb1_m[32u].z) - _548, _540, _548) - _538, _568, _538), 0.0f) : mad(COLOR1.z - _538, TEXCOORD2.w, _538);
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



// // ---- Created with 3Dmigoto v1.3.16 on Tue Sep 02 15:46:06 2025
// 
// cbuffer Shader : register(b0)
// {
//   uint4 g_shader_flags : packoffset(c0);
// }
// 
// cbuffer Scene : register(b1)
// {
//   float4 g_irradiance_r_transforms[4] : packoffset(c0);
//   float4 g_irradiance_g_transforms[4] : packoffset(c4);
//   float4 g_irradiance_b_transforms[4] : packoffset(c8);
//   float4 g_light_env_stage_diffuse : packoffset(c12);
//   float4 g_light_env_stage_specular : packoffset(c13);
//   float4 g_light_env_chara_diffuse : packoffset(c14);
//   float4 g_light_env_chara_ambient : packoffset(c15);
//   float4 g_light_env_chara_specular : packoffset(c16);
//   float4 g_light_env_reflect_diffuse : packoffset(c17);
//   float4 g_light_env_reflect_ambient : packoffset(c18);
//   float4 g_light_env_reflect_specular : packoffset(c19);
//   float4 g_light_env_proj_diffuse : packoffset(c20);
//   float4 g_light_env_proj_specular : packoffset(c21);
//   float4 g_light_env_proj_position : packoffset(c22);
//   float4 g_light_stage_dir : packoffset(c23);
//   float4 g_light_stage_diff : packoffset(c24);
//   float4 g_light_stage_spec : packoffset(c25);
//   float4 g_light_chara_dir : packoffset(c26);
//   float4 g_light_chara_spec : packoffset(c27);
//   float4 g_light_chara_luce : packoffset(c28);
//   float4 g_light_chara_back : packoffset(c29);
//   float4 g_light_face_diff : packoffset(c30);
//   float4 g_chara_color0 : packoffset(c31);
//   float4 g_chara_color1 : packoffset(c32);
//   float4 g_chara_f_dir : packoffset(c33);
//   float4 g_chara_f_ambient : packoffset(c34);
//   float4 g_chara_f_diffuse : packoffset(c35);
//   float4 g_chara_tc_param : packoffset(c36);
//   float4 g_fog_depth_color : packoffset(c37);
//   float4 g_fog_height_params : packoffset(c38);
//   float4 g_fog_height_color : packoffset(c39);
//   float4 g_fog_bump_params : packoffset(c40);
//   float4 g_fog_state_params : packoffset(c41);
//   float4 g_normal_tangent_transforms[3] : packoffset(c42);
//   float4 g_esm_param : packoffset(c45);
//   float4 g_self_shadow_receivers[6] : packoffset(c46);
//   float4 g_shadow_ambient : packoffset(c52);
//   float4 g_shadow_ambient1 : packoffset(c53);
//   float4 g_framebuffer_size : packoffset(c54);
//   float4 g_light_reflect_dir : packoffset(c55);
//   float4 g_clip_plane : packoffset(c56);
//   float4 g_npr_cloth_spec_color : packoffset(c57);
//   float4 g_view[3] : packoffset(c58);
//   float4 g_view_inverse[3] : packoffset(c61);
//   float4 g_projection_view[4] : packoffset(c64);
//   float4 g_view_position : packoffset(c68);
//   float4 g_light_projection[4] : packoffset(c69);
//   float4 g_light_projection_depth[4] : packoffset(c73);
//   float4 g_foward_z_projection_row2 : packoffset(c77);
// }
// 
// cbuffer Batch : register(b2)
// {
//   float4 g_transforms[4] : packoffset(c0);
//   float4 g_worlds[3] : packoffset(c4);
//   float4 g_worlds_invtrans[3] : packoffset(c7);
//   float4 g_worldview[3] : packoffset(c10);
//   float4 g_worldview_inverse[3] : packoffset(c13);
//   float4 g_joint[3] : packoffset(c16);
//   float4 g_joint_inverse[3] : packoffset(c19);
//   float4 g_texcoord_transforms[4] : packoffset(c22);
//   float4 g_blend_color : packoffset(c26);
//   float4 g_offset_color : packoffset(c27);
//   float4 g_material_state_diffuse : packoffset(c28);
//   float4 g_material_state_ambient : packoffset(c29);
//   float4 g_material_state_emission : packoffset(c30);
//   float4 g_material_state_shininess : packoffset(c31);
//   float4 g_material_state_specular : packoffset(c32);
//   float4 g_fresnel_coefficients : packoffset(c33);
//   float4 g_texture_color_coefficients : packoffset(c34);
//   float4 g_texture_color_offset : packoffset(c35);
//   float4 g_texture_specular_coefficients : packoffset(c36);
//   float4 g_texture_specular_offset : packoffset(c37);
//   float4 g_shininess : packoffset(c38);
//   float4 g_max_alpha : packoffset(c39);
//   float4 g_morph_weight : packoffset(c40);
//   float4 g_sss_param : packoffset(c41);
//   float4 g_bump_depth : packoffset(c42);
//   float4 g_intensity : packoffset(c43);
//   float4 g_reflect_uv_scale : packoffset(c44);
//   float4 g_shadow_position[2] : packoffset(c45);
//   float4 g_shadow_direction[2] : packoffset(c47);
//   float4 g_shadow_param : packoffset(c49);
//   uint4 g_skip_flags : packoffset(c50);
// }
// 
// SamplerState g_samplers_0__s : register(s0);
// SamplerState g_samplers_2__s : register(s2);
// SamplerState g_samplers_3__s : register(s3);
// SamplerState g_shadow_depth_sampler_s : register(s7);
// SamplerState g_ibl_samplers_1__s : register(s10);
// SamplerState g_sss_sampler_s : register(s12);
// Texture2D<float4> g_textures_0_ : register(t0);
// Texture2D<float4> g_textures_2_ : register(t2);
// Texture2D<float4> g_textures_3_ : register(t3);
// TextureCube<float4> g_ibl_textures_1_ : register(t10);
// TextureCube<float4> g_ibl_textures_2_ : register(t11);
// TextureCube<float4> g_ibl_textures_3_ : register(t12);
// TextureCube<float4> g_ibl_textures_4_ : register(t13);
// Texture2D<float4> g_sss_texture : register(t16);
// Texture2D<float4> g_shadow_depth_textures_0_ : register(t19);
// 
// 
// // 3Dmigoto declarations
// #define cmp -
// 
// #include "./Includes/Common.hlsl"
// 
// void main(
//   float4 v0 : SV_POSITION0,
//   float3 v1 : NORMAL0,
//   float3 v2 : TANGENT0,
//   float3 v3 : BINORMAL0,
//   float4 v4 : TEXCOORD0,
//   float4 v5 : TEXCOORD1,
//   float4 v6 : TEXCOORD2,
//   float4 v7 : COLOR0,
//   float4 v8 : COLOR1,
//   out float4 o0 : SV_Target0)
// {
//   float4 r0,r1,r2,r3,r4,r5,r6;
//   uint4 bitmask, uiDest;
//   float4 fDest;
// 
//   r0.xyzw = g_textures_0_.Sample(g_samplers_0__s, v4.xy).xyzw;
//   r0.xyz = r0.xyz * g_texture_color_coefficients.xyz + g_texture_color_offset.xyz;
//   o0.w = max(g_max_alpha.w, r0.w);
//   if (1 == 0) r1.x = 0; else if (1+8 < 32) {   r1.x = (uint)g_shader_flags.w << (32-(1 + 8)); r1.x = (uint)r1.x >> (32-1);  } else r1.x = (uint)g_shader_flags.w >> 8;
//   if (1 == 0) r1.y = 0; else if (1+9 < 32) {   r1.y = (uint)g_shader_flags.z << (32-(1 + 9)); r1.y = (uint)r1.y >> (32-1);  } else r1.y = (uint)g_shader_flags.z >> 9;
//   if (1 == 0) r1.z = 0; else if (1+10 < 32) {   r1.z = (uint)g_shader_flags.x << (32-(1 + 10)); r1.z = (uint)r1.z >> (32-1);  } else r1.z = (uint)g_shader_flags.x >> 10;
//   r1.xz = cmp((int2)r1.xz == int2(1,1));
//   if (r1.x != 0) {
//     r1.xw = g_textures_2_.Sample(g_samplers_2__s, v4.xy).xy;
//     r2.xy = r1.xw * float2(2,2) + float2(-1,-1);
//     r0.w = r2.y * r2.y;
//     r2.z = r0.w * r2.y;
//     r2.xyz = float3(1.5,1.5,2) * r2.xyz;
//     r1.xw = r2.xy + r2.zz;
//     r2.xyz = v3.xyz * r1.www;
//     r2.xyz = v2.xyz * r1.xxx + r2.xyz;
//     r2.xyz = v1.xyz + r2.xyz;
//     r0.w = dot(r2.xyz, r2.xyz);
//     r0.w = rsqrt(r0.w);
//     r2.xyz = r2.xyz * r0.www;
//   } else {
//     r0.w = dot(v1.xyz, v1.xyz);
//     r0.w = rsqrt(r0.w);
//     r2.xyz = v1.xyz * r0.www;
//   }
//   r0.w = dot(v5.xyz, v5.xyz);
//   r0.w = rsqrt(r0.w);
//   r3.xyz = v5.xyz * r0.www;
//   r4.x = dot(g_normal_tangent_transforms[0].xyz, r2.xyz);
//   r4.y = dot(g_normal_tangent_transforms[1].xyz, r2.xyz);
//   r4.z = dot(g_normal_tangent_transforms[2].xyz, r2.xyz);
//   r5.x = dot(g_normal_tangent_transforms[0].xyz, r3.xyz);
//   r5.y = dot(g_normal_tangent_transforms[1].xyz, r3.xyz);
//   r5.z = dot(g_normal_tangent_transforms[2].xyz, r3.xyz);
//   r0.w = dot(r3.xyz, r2.xyz);
//   r0.w = r0.w + r0.w;
//   r3.xyz = r2.xyz * -r0.www + r3.xyz;
//   r6.x = dot(g_normal_tangent_transforms[0].xyz, -r3.xyz);
//   r6.y = dot(g_normal_tangent_transforms[1].xyz, -r3.xyz);
//   r6.z = dot(g_normal_tangent_transforms[2].xyz, -r3.xyz);
//   r3.xyz = -r5.xyz + r4.xyz;
//   r3.xyz = r3.xyz * float3(1.25,1.25,1.25) + r5.xyz;
//   r0.w = dot(r3.xyz, r3.xyz);
//   r0.w = rsqrt(r0.w);
//   r3.xyz = r3.xyz * r0.www;
//   r0.w = dot(r3.xyz, r5.xyz);
//   r0.w = saturate(1 + -r0.w);
//   r1.x = r0.w * r0.w;
//   r1.x = r1.x * r1.x;
//   r0.w = r1.x * r0.w;
//   r0.w = r0.w * 0.300000012 + g_texture_color_coefficients.w;
//   if (r1.y != 0) {
//     r1.x = g_shadow_depth_textures_0_.Sample(g_shadow_depth_sampler_s, v6.xy).x;
//     r1.x = -v6.z + r1.x;
//     r1.x = g_esm_param.x * r1.x;
//     r1.x = g_material_state_emission.w * r1.x; // shadow amount
//     r1.x = exp2(r1.x);
//     r1.x = min(1, r1.x);
//     r1.y = dot(g_light_chara_dir.xyz, r2.xyz);
//     r1.y = 1 + r1.y;
//     r1.y = min(1, r1.y);
//     r1.y = r1.y * r1.y;
//     r1.y = r1.y * r1.y;
//     r1.xy = min(r1.xx, r1.yy);
//   } else {
//     r1.xy = float2(1,1);
//   }
// 
//   r1.w = g_textures_3_.Sample(g_samplers_3__s, v4.xy).w;
//   r1.y = r1.y * r1.w;
//   r2.xy = g_framebuffer_size.xy * v0.xy;
//   r2.xyz = g_sss_texture.Sample(g_sss_sampler_s, r2.xy).xyz;
//   r3.xyz = float3(0.899999976,0.769999981,0.879999995) * r2.xyz;
//   r1.x = r1.x * 0.600000024 + 0.400000006;
//   r2.xyz = -r2.xyz * float3(0.899999976,0.769999981,0.879999995) + float3(1.03999996,1.03999996,1.03999996);
//   r2.xyz = r1.xxx * r2.xyz + r3.xyz;
//   r3.xyz = g_light_env_chara_diffuse.xyz + v7.www;
//   r2.xyz = r3.xyz * r2.xyz + g_light_env_chara_ambient.xyz;
//   r0.xyz = r2.xyz * r0.xyz;
//   r1.x = g_texture_color_coefficients.w * 15 + 0.100000001;
// 
//   r2.xyz = g_ibl_textures_1_.SampleLevel(g_ibl_samplers_1__s, r6.xyz, 0).xyz;
//   r3.xyz = g_ibl_textures_2_.SampleLevel(g_ibl_samplers_1__s, r6.xyz, 1).xyz;
//   r2.xyz = -r3.xyz + r2.xyz;
//   r2.xyz = r1.xxx * r2.xyz + r3.xyz;
//   r3.xyz = g_ibl_textures_3_.SampleLevel(g_ibl_samplers_1__s, r6.xyz, 0).xyz;
//   r4.xyz = g_ibl_textures_4_.SampleLevel(g_ibl_samplers_1__s, r6.xyz, 1).xyz;
//   r3.xyz = -r4.xyz + r3.xyz;
//   r3.xyz = r1.xxx * r3.xyz + r4.xyz;
//   r2.xyz = -r3.xyz + r2.xyz;
//   r2.xyz = r1.yyy * r2.xyz + r3.xyz;
//   r2.xyz = g_light_env_chara_specular.xyz * r2.xyz * GS.SkinSpecular;
//   r1.x = r1.y * 0.699999988 + 0.300000012;
//   r1.xyw = r2.xyz * r1.xxx;
//   r0.w = 0.0329999998 + r0.w;
//   r2.xyz = r0.www * g_texture_specular_coefficients.xyz + g_texture_specular_offset.xyz;
//   r1.xyw = r2.xyz * r1.xyw;
//   r0.xyz = r0.xyz * float3(0.980000019,0.980000019,0.980000019) + r1.xyw;
//   r0.w = dot(r0.xyz, float3(0.298900008,0.586600006,0.114500001));
//   r1.xyw = g_chara_color1.xyz + -g_chara_color0.xyz;
//   r1.xyw = r0.www * r1.xyw + g_chara_color0.xyz;
//   r1.xyw = r1.xyw + -r0.xyz;
//   r1.xyw = g_chara_color1.www * r1.xyw + r0.xyz;
//   r1.xyw = max(float3(0,0,0), r1.xyw);
//   r2.xyz = v8.xyz + -r0.xyz;
//   r0.xyz = v6.www * r2.xyz + r0.xyz;
//   o0.xyz = r1.zzz ? r1.xyw : r0.xyz;
//   return;
// }