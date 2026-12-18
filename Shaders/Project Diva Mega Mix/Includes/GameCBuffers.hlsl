#ifndef LUMA_GAME_CB_STRUCTS
#define LUMA_GAME_CB_STRUCTS

#ifdef __cplusplus
#include "../../../Source/Core/includes/shader_types.h"
#else
namespace TonemapInfo
{
   static int FlagDrawnTonemap =     0x40000000; //1<<30
   // static int FlagSprites =          0x20000000; //1<<29
   // static int FlagComplex =          0x10000000; //1<<28
   static int FlagDrawnFinal =       0x08000000; //1<<27
   static int FlagIsFMV =            0x04000000; //1<<26
   static int FlagDrawnHPBarDelta =  0x02000000; //1<<25
   static int IndexBitMask =         0x0000000F;
         
   int GetDefaultReset() { return 0; }
         
   int SetDrawnTonemapTrue(int v) { return v | FlagDrawnTonemap; }
   bool GetDrawnTonemap(int v) { return (v & FlagDrawnTonemap) > 0; }
         
   // int SetSpritesTrue(int v) { return v | FlagSprites; }
   // bool GetSprites(int v) { return (v & FlagSprites) > 0; }
         
   // int SetComplexTrue(int v) { return v | FlagComplex; }
   // bool GetComplex(int v) { return (v & FlagComplex) > 0; }

   int SetDrawnFinalTrue(int v) { return v | FlagDrawnFinal; }
   bool GetDrawnFinal(int v) { return (v & FlagDrawnFinal) > 0; }

   int SetIsFMVTrue(int v) { return v | FlagIsFMV; }
   bool GetIsFMV(int v) { return (v & FlagIsFMV) > 0; }

   int SetDrawnHPBarDeltaTrue(int v) { return v | FlagDrawnHPBarDelta; }
   bool GetDrawnHPBarDelta(int v) { return (v & FlagDrawnHPBarDelta) > 0; }
         
   int SetIndexAndDrawnTonemapTrue(int v, int i) { return v | FlagDrawnTonemap | (IndexBitMask & i); }
   int GetIndex(int v) { return v & IndexBitMask; }
   int GetIndexOnlyIfDrawn(int v) { return GetDrawnTonemap(v) ? v & IndexBitMask : -1; }
}

#endif


namespace CB
{
   struct LumaGameSettings
   {
      float4 BloomStrengths;

      float BloomStrength;
      int   TonemapInfo;
      float TonemapperPeakCached;
      float TonemapperMaxExpectedCached;
      
      float IntermediateScalingCached;
      float PerChannelLuminanceReductionEmulateStrength;
      float GammaCorrection22PaperWhite;
      float GammaPerceptualChrominanceCorrect;
      
      float FrameBlendRatio;
      float FakeBT2020Chroma;
      float FakeBT2020Luma;
      float p000;

      float XeGTAOFinalPower;
      float CGContrast;
      float CGContrastMidGray;
      float CGSaturation;
      
      float CGHighlightsStrength;
      float CGHighlightsMidGray;
      float CGShadowsStrength;
      float CGShadowsMidGray;
      
      float SSSEyeDodge;
      float SSSRadius;
      float ProgressBarRatio;
      int   ProgressBarColorPacked;
      
      float NPRContourStrength;
      float NPRContourRadius;
      float UITransparency;
      float RCAS;
      
      float SkinSpecular;
      float SkinSpecularNPRWithSSS; // TODO: SkinSpecular can be updated to swap in this value when NPR SSS
      float p0003;
      float p3;
   };
   
   struct LumaGameData
   {
      float Dummy;
   };
}

struct SceneCB
{
  float4 g_irradiance_r_transforms[4];// Offset:    0 Size:    64 [unused]
  float4 g_irradiance_g_transforms[4];// Offset:   64 Size:    64 [unused]
  float4 g_irradiance_b_transforms[4];// Offset:  128 Size:    64 [unused]
  float4 g_light_env_stage_diffuse;  // Offset:  192 Size:    16 [unused]
  float4 g_light_env_stage_specular; // Offset:  208 Size:    16 [unused]
  float4 g_light_env_chara_diffuse;  // Offset:  224 Size:    16 [unused]
  float4 g_light_env_chara_ambient;  // Offset:  240 Size:    16 [unused]
  float4 g_light_env_chara_specular; // Offset:  256 Size:    16 [unused]
  float4 g_light_env_reflect_diffuse;// Offset:  272 Size:    16 [unused]
  float4 g_light_env_reflect_ambient;// Offset:  288 Size:    16 [unused]
  float4 g_light_env_reflect_specular;// Offset:  304 Size:    16 [unused]
  float4 g_light_env_proj_diffuse;   // Offset:  320 Size:    16 [unused]
  float4 g_light_env_proj_specular;  // Offset:  336 Size:    16 [unused]
  float4 g_light_env_proj_position;  // Offset:  352 Size:    16 [unused]
  float4 g_light_stage_dir;          // Offset:  368 Size:    16 [unused]
  float4 g_light_stage_diff;         // Offset:  384 Size:    16 [unused]
  float4 g_light_stage_spec;         // Offset:  400 Size:    16 [unused]
  float4 g_light_chara_dir;          // Offset:  416 Size:    16
  float4 g_light_chara_spec;         // Offset:  432 Size:    16 [unused]
  float4 g_light_chara_luce;         // Offset:  448 Size:    16 [unused]
  float4 g_light_chara_back;         // Offset:  464 Size:    16 [unused]
  float4 g_light_face_diff;          // Offset:  480 Size:    16
  float4 g_chara_color0;             // Offset:  496 Size:    16 [unused]
  float4 g_chara_color1;             // Offset:  512 Size:    16 [unused]
  float4 g_chara_f_dir;              // Offset:  528 Size:    16 [unused]
  float4 g_chara_f_ambient;          // Offset:  544 Size:    16 [unused]
  float4 g_chara_f_diffuse;          // Offset:  560 Size:    16 [unused]
  float4 g_chara_tc_param;           // Offset:  576 Size:    16 [unused]
  float4 g_fog_depth_color;          // Offset:  592 Size:    16
  float4 g_fog_height_params;        // Offset:  608 Size:    16
  float4 g_fog_height_color;         // Offset:  624 Size:    16
  float4 g_fog_bump_params;          // Offset:  640 Size:    16 [unused]
  float4 g_fog_state_params;         // Offset:  656 Size:    16
  float4 g_normal_tangent_transforms[3];// Offset:  672 Size:    48 [unused]
  float4 g_esm_param;                // Offset:  720 Size:    16 [unused]
  float4 g_self_shadow_receivers[6]; // Offset:  736 Size:    96
  float4 g_shadow_ambient;           // Offset:  832 Size:    16 [unused]
  float4 g_shadow_ambient1;          // Offset:  848 Size:    16 [unused]
  float4 g_framebuffer_size;         // Offset:  864 Size:    16 [unused]
  float4 g_light_reflect_dir;        // Offset:  880 Size:    16 [unused]
  float4 g_clip_plane;               // Offset:  896 Size:    16 [unused]
  float4 g_npr_cloth_spec_color;     // Offset:  912 Size:    16 [unused]
  float4 g_view[3];                  // Offset:  928 Size:    48
  float4 g_view_inverse[3];          // Offset:  976 Size:    48 [unused]
  float4 g_projection_view[4];       // Offset: 1024 Size:    64 [unused]
  float4 g_view_position;            // Offset: 1088 Size:    16
  float4 g_light_projection[4];      // Offset: 1104 Size:    64 [unused]
  float4 g_light_projection_depth[4];// Offset: 1168 Size:    64 [unused]
  float4 g_foward_z_projection_row2; // Offset: 1232 Size:    16
};

struct BatchCB
{
  float4 g_transforms[4];            // Offset:    0 Size:    64
  float4 g_worlds[3];                // Offset:   64 Size:    48
  float4 g_worlds_invtrans[3];       // Offset:  112 Size:    48 [unused]
  float4 g_worldview[3];             // Offset:  160 Size:    48
  float4 g_worldview_inverse[3];     // Offset:  208 Size:    48 [unused]
  float4 g_joint[3];                 // Offset:  256 Size:    48 [unused]
  float4 g_joint_inverse[3];         // Offset:  304 Size:    48 [unused]
  float4 g_texcoord_transforms[4];   // Offset:  352 Size:    64
  float4 g_blend_color;              // Offset:  416 Size:    16 [unused]
  float4 g_offset_color;             // Offset:  432 Size:    16 [unused]
  float4 g_material_state_diffuse;   // Offset:  448 Size:    16 [unused]
  float4 g_material_state_ambient;   // Offset:  464 Size:    16 [unused]
  float4 g_material_state_emission;  // Offset:  480 Size:    16 [unused]
  float4 g_material_state_shininess; // Offset:  496 Size:    16 [unused]
  float4 g_material_state_specular;  // Offset:  512 Size:    16 [unused]
  float4 g_fresnel_coefficients;     // Offset:  528 Size:    16
  float4 g_texture_color_coefficients;// Offset:  544 Size:    16 [unused]
  float4 g_texture_color_offset;     // Offset:  560 Size:    16 [unused]
  float4 g_texture_specular_coefficients;// Offset:  576 Size:    16 [unused]
  float4 g_texture_specular_offset;  // Offset:  592 Size:    16 [unused]
  float4 g_shininess;                // Offset:  608 Size:    16 [unused]
  float4 g_max_alpha;                // Offset:  624 Size:    16 [unused]
  float4 g_morph_weight;             // Offset:  640 Size:    16 [unused]
  float4 g_sss_param;                // Offset:  656 Size:    16 [unused]
  float4 g_bump_depth;               // Offset:  672 Size:    16 [unused]
  float4 g_intensity;                // Offset:  688 Size:    16 [unused]
  float4 g_reflect_uv_scale;         // Offset:  704 Size:    16 [unused]
  float4 g_shadow_position[2];       // Offset:  720 Size:    32 [unused]
  float4 g_shadow_direction[2];      // Offset:  752 Size:    32 [unused]
  float4 g_shadow_param;             // Offset:  784 Size:    16
  uint4 g_skip_flags;                // Offset:  800 Size:    16 [unused]
};

struct SkinningCB
{
    float4 g_joint_transforms[768]; // Offset: 0 Size: 12288
};

#endif // LUMA_GAME_CB_STRUCTS
