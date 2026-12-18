// ---- Created with 3Dmigoto v1.3.16 on Tue Sep 02 15:46:10 2025

cbuffer Batch : register(b2)
{
  float4 g_transforms[4] : packoffset(c0);
  float4 g_worlds[3] : packoffset(c4);
  float4 g_worlds_invtrans[3] : packoffset(c7);
  float4 g_worldview[3] : packoffset(c10);
  float4 g_worldview_inverse[3] : packoffset(c13);
  float4 g_joint[3] : packoffset(c16);
  float4 g_joint_inverse[3] : packoffset(c19);
  float4 g_texcoord_transforms[4] : packoffset(c22);
  float4 g_blend_color : packoffset(c26);
  float4 g_offset_color : packoffset(c27);
  float4 g_material_state_diffuse : packoffset(c28);
  float4 g_material_state_ambient : packoffset(c29);
  float4 g_material_state_emission : packoffset(c30);
  float4 g_material_state_shininess : packoffset(c31);
  float4 g_material_state_specular : packoffset(c32);
  float4 g_fresnel_coefficients : packoffset(c33);
  float4 g_texture_color_coefficients : packoffset(c34);
  float4 g_texture_color_offset : packoffset(c35);
  float4 g_texture_specular_coefficients : packoffset(c36);
  float4 g_texture_specular_offset : packoffset(c37);
  float4 g_shininess : packoffset(c38);
  float4 g_max_alpha : packoffset(c39);
  float4 g_morph_weight : packoffset(c40);
  float4 g_sss_param : packoffset(c41);
  float4 g_bump_depth : packoffset(c42);
  float4 g_intensity : packoffset(c43);
  float4 g_reflect_uv_scale : packoffset(c44);
  float4 g_shadow_position[2] : packoffset(c45);
  float4 g_shadow_direction[2] : packoffset(c47);
  float4 g_shadow_param : packoffset(c49);
  uint4 g_skip_flags : packoffset(c50);
}



// 3Dmigoto declarations
#define cmp -
#include "./Includes/Common.hlsl"

void main(
  float4 v0 : POSITION0,
  float4 v1 : TEXCOORD0,
  float2 v2 : TEXCOORD1,
  out float4 o0 : SV_POSITION0,
  out float4 o1 : TEXCOORD0,
  out float2 o2 : TEXCOORD1)
{
  float4 r0;
  uint4 bitmask, uiDest;
  float4 fDest;

  o0.x = dot(g_transforms[0].xyzw, v0.xyzw);
  o0.y = dot(g_transforms[1].xyzw, v0.xyzw);
  r0.z = dot(g_transforms[2].xyzw, v0.xyzw);
  r0.w = dot(g_transforms[3].xyzw, v0.xyzw);
  o0.zw = r0.zw;

  // // TAA (YOU DONT WANT THIS lol, else shadow map is jittered)
  // float2 jitter;
  // if (LumaSettings.FrameIndex & 1) jitter = float2(-0.25, -0.25);
  // else jitter = float2(0.25, 0.25);
  // jitter.x /= LumaSettings.RenderSize.x;
  // jitter.y /= LumaSettings.RenderSize.y;
  // o0.xy += jitter * o0.w;

  o2.xy = r0.zw * float2(0.5,1) + float2(0.5,0);
  r0.xy = v1.xy;
  r0.z = 1;
  o1.x = dot(g_texcoord_transforms[0].xyw, r0.xyz);
  o1.y = dot(g_texcoord_transforms[1].xyw, r0.xyz);
  r0.xy = v2.xy;
  r0.z = 1;
  o1.z = dot(g_texcoord_transforms[2].xyw, r0.xyz);
  o1.w = dot(g_texcoord_transforms[3].xyw, r0.xyz);
  return;
}