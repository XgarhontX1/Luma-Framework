#define GAME_PROJECT_DIVA_MEGA_MIX 1

#define ALLOW_SHADERS_DUMPING 0
#define DISABLE_AUTO_DEBUGGER 1
#define ENABLE_SMAA 1
// #define ENABLE_POST_DRAW_DISPATCH_CALLBACK 0
// #define DISABLE_SWAPCHAIN_FLIP_MODEL 1
#define MAX_SHADER_DEFINES_OVERRIDE 64
#define SHADER_ROOT_PATH_AT_LUMA_HMODULE 1 // TODO: though unused rn, PR core to save hmodule on DLLMain, then branch GetShadersRootPath() (line 852) to use hmodule instead of exe.
#define ENABLE_NGX 1
#define ENABLE_FIDELITY_SK 1
#include "..\..\Core\core.hpp"

#include <detours/detours.h>
#include ".\notosans.hpp"
// #include <stack>
#pragma comment(lib, "urlmon.lib") // TODO: safe for PR?

#if DEVELOPMENT
   //#define INCLUDE_MMPLUSMODSSHARED 1
#endif

#if INCLUDE_MMPLUSMODSSHARED
   #ifdef min
      #undef min
   #endif
   #ifdef max
      #undef max
   #endif

   // https://github.com/korenkonder/MMPlusMods/tree/master
   #include ".\MMPlusModsShared\render_manager.hpp"
   
   #define min(a,b) (((a) < (b)) ? (a) : (b))
   #define max(a,b) (((a) > (b)) ? (a) : (b))
#endif

namespace
{
namespace Nits 
{
   #define PAPER_WHITE 200
   
   __forceinline float GetStops(float p, float pw) { return log2(p/pw); }
   float GetStopsCurrent() { return GetStops(cb_luma_global_settings.ScenePeakWhite, cb_luma_global_settings.ScenePaperWhite); }

   __forceinline float GetPeak(float stops, float pw) { return exp2(stops) * pw; }
}

ImVec4 Color_Internal(ImVec4 c, float m){
   if (m != 1.f)
   {
      c.x *= m;
      c.y *= m;
      c.z *= m;
   }
   return c;
}
ImVec4 Color_Internal(ImGuiCol_ col, float m)
{
   ImGuiStyle& style = ImGui::GetStyle();
   auto c = style.Colors[col];
   c = Color_Internal(c, m);
   return c;
}
float GetPulseMultiplier(float speed = 0.1f, float amount = 0.25f)
{
   return (1.f - amount / 2) + amount / 2 * sinf(cb_luma_global_settings.FrameIndex * speed);
}

ImVec4 Color_TextGray(float m = 1.f)
{
   return Color_Internal({0.6, 0.6, 0.6, 1.000}, m);
}
ImVec4 Color_TextRed(float m = 1.f)
{
   return Color_Internal({1.000, 0.288, 0.288, 1.000}, m);
}
ImVec4 Color_TextYellow(float m = 1.f)
{
   return Color_Internal({0.960, 1.00, 0.449, 1.000}, m);
}
ImVec4 Color_TextGreen(float m = 1.f)
{
   return Color_Internal({0.491, 1.000, 0.541, 1.000}, m);
}
ImVec4 Color_TextPink(float m = 1.f)
{
   return Color_Internal({0.891, 0.509, 1.000, 1.000}, m);
}

ImVec4 Color_TextHeader(float m = 1.f)
{
   return Color_Internal({0.602, 0.937, 1.000, 1.000}, m);
}
ImVec4 Color_TabEnabled(float m = 1.f)
{
   return Color_Internal({0.286, 0.292, 0.633, 1.000}, m);
}

ImVec4 Color_ButtonAltPurple(float m = 1.f)
{
   return Color_TabEnabled(m);
}
ImVec4 Color_ButtonAltTeal(float m = 1.f)
{
   return Color_Internal({0.083, 0.440, 0.510, 1.000}, m);
}

void DrawColoredSubHeader(const char* label)
{
   //constexpr ImVec4 color = {0.5f, 1.f, 1.f, 1.f};

   auto c = Color_TextHeader();
   ImGui::PushStyleColor(ImGuiCol_Text, c);
   ImGui::Text("[%s]", label);
   ImGui::PopStyleColor();
}

bool DrawCollapsingHeaderEnabledColored(const char* label, bool enabled, bool is_default_open = false)
{
   //constexpr ImVec4 color_enabled = {0.4f, 0.4f, 0.8f, 1.f};
   
   if (enabled)
   {
      auto c = Color_TabEnabled();
      ImGui::PushStyleColor(ImGuiCol_Header, c);
   }
   bool is_open = ImGui::CollapsingHeader(label, is_default_open ? ImGuiTreeNodeFlags_DefaultOpen : ImGuiTreeNodeFlags_None);
   if (enabled) ImGui::PopStyleColor();
   return is_open;
}

void DrawBulletTextWrapped(const char* fmt, ...)
{
   ImGui::Bullet();
   ImGui::SameLine();

   va_list args;
   va_start(args, fmt);
   ImGui::TextWrappedV(fmt, args);
   va_end(args);
}
 
void OpenURL(const char* url) { // TODO: use System
#if defined(_WIN32) || defined(_WIN64)
   std::string command = "start " + std::string(url);
   std::system(command.c_str());
#elif defined(__linux__)
   std::string command = "xdg-open " + std::string(url);
   std::system(command.c_str());
#elif defined(__APPLE__)
   std::string command = "open " + std::string(url);
   std::system(command.c_str());
#endif
}
void OpenFilePath(const char* path) // TODO: use System
{
   // sanitize by putting quotes if spaces exist
   if (strchr(path, ' ') != nullptr) {
      std::string path_str = std::string(path);
      if (path_str.front() != '"') path_str.insert(0, "\"");
      if (path_str.back() != '"') path_str.append("\"");
      path = path_str.c_str();
   }
   
#if defined(_WIN32)
   std::string command = "explorer /select,\"" + std::string(path) + "\""; // start doesn't work if diff drive?
   std::system(command.c_str());
#elif defined(__linux__)
   std::string command = "xdg-open \"" + std::string(path) + "\"";
   std::system(command.c_str());
#elif defined(__APPLE__)
   std::string command = "open -R \"" + std::string(path) + "\"";
   std::system(command.c_str());
#endif
   // System::OpenExplorerToFile(path);
}

template <typename T>
   requires(std::is_arithmetic_v<T> || std::is_enum_v<T>)
bool UserConfigGet(const char* key, T& out_val)
{
   if constexpr (std::is_enum_v<T>)
      return Config::Get(NAME, key, reinterpret_cast<std::underlying_type_t<T>&>(out_val));
   else
      return Config::Get(NAME, key, out_val);
}

template <typename T>
   requires(std::is_arithmetic_v<T> || std::is_enum_v<T>)
void UserConfigSet(const char* key, const T& val)
{
   if constexpr (std::is_enum_v<T>)
      Config::Set(NAME, key, static_cast<std::underlying_type_t<T>>(val));
   else
      Config::Set(NAME, key, val);
}

constexpr const char* LumaLogFileName = "Luma.log";
void LogMessage(const int level, const char* msg) // TODO: correct log level
{
   Luma::Utils::Log::Write(Luma::Utils::Log::Level::Info, msg);
}
void ResetAllGraphicsStates(bool is_resolution_changed);

bool IsModEnabled() {return custom_shaders_enabled || !ignore_indirect_upgraded_textures || !ignore_upgraded_samplers;}
   
// namespace TimerTimestamp
// {
//    uint64_t ms_curr = 0;
//    
//    struct TimerTimestamp
//    {
//       uint64_t timestamp_start; // saved at create, time when timer was created
//       uint64_t timestamp_finish; // calc at create, time when timer should finish
//       bool is_completed = true;
//
//       bool IsCompleted() const { return is_completed; }
//
//       void StartMS(float ms)
//       {
//          uint64_t now = ms_curr;
//          timestamp_start = now;
//          timestamp_finish = now + ms;
//          is_completed = false;
//       }
//
//       struct UpdateResults
//       {
//          [[maybe_unused]] bool is_completed_this_call;
//          [[maybe_unused]] float ratio_until_finish;
//       };
//       UpdateResults Update() // Update loop
//       {
//          // already
//          if (IsCompleted()) return {false, 1.f};
//
//          // done this call
//          uint64_t now = ms_curr;
//          if (now >= timestamp_finish) 
//          {
//             is_completed = true;
//             return {true, 1.f};
//          }
//
//          // in progress
//          float ratio_unclamped = static_cast<float>(now - timestamp_start) / static_cast<float>(timestamp_finish - timestamp_start);
//          return {false, std::clamp(ratio_unclamped, 0.f, 1.f)};
//       }
//    };
//
//    TimerTimestamp Default() { return TimerTimestamp{0, 0, true}; }
//    
//    void OnPresent()
//    {
//       ms_curr = GetTickCount64();
//    }
// }

#if DEVELOPMENT
// returns if previewing
bool PreviewShaderOutput(DeviceData& device_data, uint32_t hash) // TODO: actually pass in shader resource
{
   //// purge
   //device_data.debug_draw_texture = nullptr;
   //device_data.debug_draw_texture_format = DXGI_FORMAT_UNKNOWN;
   //device_data.debug_draw_texture_size = {};

   //// set
   //if (debug_draw_shader_hash != hash)
   //{
   //   debug_draw_shader_hash = hash;
   //   return true;
   //}
   //else
   //{
   //   debug_draw_shader_hash = 0;
   //   return false;
   //}

    return false;
}
#endif

namespace Installation // support for mod manager's config.toml 
{
   std::filesystem::path GetModulePath(HMODULE hModule)
   {
      wchar_t path[MAX_PATH] = {};
      GetModuleFileNameW(hModule, path, MAX_PATH);
      return std::filesystem::path(path).parent_path();
   }
   
   namespace Paths
   {
      std::filesystem::path exe;
      std::filesystem::path addon;
      std::filesystem::path shaders;
      std::filesystem::path log;
      const char* exe_name = nullptr;

      std::filesystem::path GetFullExePath()
      {
         auto exe_path = exe;
         return exe_path.append(exe_name);
      }

      void OnDLLMainAttachEarly(HMODULE hModule)
      {
         exe = GetModulePath(nullptr); // doesn't return .exe!?!?!
         exe_name = "DivaMegaMix.exe"; // TODO: dynamic worst case
         
         addon = GetModulePath(hModule);
         
         auto path_shaders_core = GetShadersRootPath();
         auto path_shaders_module = addon; path_shaders_module.append("Luma");
         
         shaders = path_shaders_module;
         
         log = addon; log.append(LumaLogFileName);
         
         // log all paths
         LogMessage(3, std::format("Installation: exe {}", exe.string()).c_str());
         LogMessage(3, std::format("Installation: addon {}", addon.string()).c_str());
         LogMessage(3, std::format("Installation: shaders {}", shaders.string()).c_str());
         LogMessage(3, std::format("Installation: log {}", log.string()).c_str());
      }
   }

   namespace DLLs
   {
      HMODULE SSAAEnable;
      HMODULE RenderWhilePaused;
      HMODULE XSongPack;
      HMODULE HighFrameRate;
      HMODULE ps4; // PS4 FT UI
      HMODULE zzz_display_commander_megamix;
      HMODULE zzz_display_commander;
      HMODULE MegaMixPlusFix; // ultrawide
      HMODULE Misaki;
      
      void Detect()
      {
         // detect
         if (!SSAAEnable) SSAAEnable = GetModuleHandleA("SSAAEnable.dll");
         if (!RenderWhilePaused) RenderWhilePaused = GetModuleHandleA("RenderWhilePaused.dll");
         if (!XSongPack) XSongPack = GetModuleHandleA("XSongPack.dll");
         if (!HighFrameRate) HighFrameRate = GetModuleHandleA("HighFrameRate.dll");
         if (!ps4) ps4 = GetModuleHandleA("ps4.dll");
         if (!zzz_display_commander_megamix) zzz_display_commander_megamix = GetModuleHandleA("zzz_display_commander_megamix.addon64");
         if (!zzz_display_commander) zzz_display_commander = GetModuleHandleA("zzz_display_commander.addon64");
         if (!MegaMixPlusFix) MegaMixPlusFix = GetModuleHandleA("MegaMixPlusFix.asi");
         if (!Misaki) Misaki = GetModuleHandleA("SekaiPostEffects.dll");
      }
      
      void Log()
      {
         auto HMODULEToString = [](HMODULE hModule) -> std::string { return hModule ? "true" : "false"; };

         LogMessage(3, std::format("Installation: SSAAEnable.dll {}", HMODULEToString(SSAAEnable)).c_str());
         LogMessage(3, std::format("Installation: RenderWhilePaused.dll {}", HMODULEToString(RenderWhilePaused)).c_str());
         LogMessage(3, std::format("Installation: XSongPack.dll {}", HMODULEToString(XSongPack)).c_str());
         LogMessage(3, std::format("Installation: HighFrameRate.dll {}", HMODULEToString(HighFrameRate)).c_str());
         LogMessage(3, std::format("Installation: ps4.dll {}", HMODULEToString(ps4)).c_str());
         LogMessage(3, std::format("Installation: zzz_display_commander_megamix.addon64 {}", HMODULEToString(zzz_display_commander_megamix)).c_str());
         LogMessage(3, std::format("Installation: zzz_display_commander.addon64 {}", HMODULEToString(zzz_display_commander)).c_str());
         LogMessage(3, std::format("Installation: MegaMixPlusFix.asi {}", HMODULEToString(MegaMixPlusFix)).c_str());
         LogMessage(3, std::format("Installation: SekaiPostEffects.dll {}", HMODULEToString(Misaki)).c_str());
      }

      void MisakiWarning() 
      {
         if (Misaki) 
         {
            bool seen_warning = false;
            UserConfigGet("MisakiSeenWarning", seen_warning);
            if (!seen_warning) 
            {
               MessageBoxA(0, "Misaki & Max Song Pack detected!\nLuma is known to conflict, perhaps crashing immediately.\n(One Time Warning)", "Luma", MB_ICONWARNING | MB_OK);
               seen_warning = true;
               UserConfigSet("MisakiSeenWarning", seen_warning);
            }
         }
      }

      void OnDLLMainAttachLate(HMODULE hModule)
      {
         Detect();
         Log();
      }

      void OnInitSwapchain(int change_count)
      {
         [[unlikely]] if (change_count == 0)
         {
            Detect();
            Log();
            MisakiWarning();
         }
      }
   }

   void OnDLLMainAttachEarly(HMODULE hModule) 
   {
      Paths::OnDLLMainAttachEarly(hModule);
   }

   void OnDLLMainLate(HMODULE hModule, DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      DLLs::OnDLLMainAttachLate(hModule);
   }

   void OnInitSwapchain(int change_count)
   {
      DLLs::OnInitSwapchain(change_count);
   }

   // config.toml reader (AI slop wow)
   std::unordered_map<std::string, std::string> ReadConfigToml(const std::filesystem::path& path)
   {
      std::unordered_map<std::string, std::string> config;
      std::ifstream file(path);
      if (!file.is_open()) return config;

      while (!file.eof())
      {
         std::string line;
         std::getline(file, line);
         // trim whitespace
         line.erase(line.begin(), std::find_if(line.begin(), line.end(), [](unsigned char ch) { return !std::isspace(ch); }));
         line.erase(std::find_if(line.rbegin(), line.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), line.end());
         // skip comments and empty lines
         if (line.empty() || line[0] == '#') continue;
         // parse key = value
         auto pos = line.find('=');
         if (pos == std::string::npos) continue;
         std::string key = line.substr(0, pos);
         std::string value = line.substr(pos + 1);
         // trim whitespace from key and value
         key.erase(key.begin(), std::find_if(key.begin(), key.end(), [](unsigned char ch) { return !std::isspace(ch); }));
         key.erase(std::find_if(key.rbegin(), key.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), key.end());
         value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](unsigned char ch) { return !std::isspace(ch); }));
         value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), value.end());
         // to lowercase
         std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });
         std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return std::tolower(c); });
         // remove quotes from value if present
         if (!value.empty() && value.front() == '"' && value.back() == '"')
            value = value.substr(1, value.size() - 2);
         
         config[key] = value;
      }

      return config;
   }

   void RestartProcess()
   {
      // last hurrah saving
      Config::Save();

      // exit current process and start a new one
      std::filesystem::path exe_path = Paths::GetFullExePath();
      std::string command = "\"" + exe_path.string() + "\"";
      STARTUPINFOA si = {};
      PROCESS_INFORMATION pi = {};
      si.cb = sizeof(si);
      auto exit_code = EXIT_SUCCESS;
      if (!CreateProcessA(exe_path.string().c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi))
      {
         MessageBoxA(nullptr, "Failed to restart the game. Please do it manually.", "Luma", MB_ICONERROR);
         exit_code = EXIT_FAILURE;
      }
      std::exit(exit_code);
   }
}

namespace MemoryHack
{
   // TODO: bruh naming convention
   constexpr uintptr_t base_game = 0x140000000;
   __forceinline uint32_t*  ptr_puiGameLimit        () {return std::bit_cast<uint32_t*>(base_game + 0x14ABBB8);} // FPS Limit
   __forceinline uint32_t*  ptr_puiGameLimitMode    () {return std::bit_cast<uint32_t*>(base_game + 0x14abcb0);} // 1 skips FPS Limit apply, but also smooths FPS calculations? like 144 -> 5 takes is way longer
   __forceinline char*      ptr_pvNameString        () {return std::bit_cast<char*>    (base_game + 0x12EF228);} // can fail and be dumb
   __forceinline uint32_t*  ptr_pvID                () {return std::bit_cast<uint32_t*>(base_game + 0x12B6350);}
   __forceinline float_t*   ptr_pvTimeSec           () {return std::bit_cast<float_t*> (base_game + 0x12EF66C);}
   __forceinline float_t*   ptr_pvTimeTotalSec      () {return std::bit_cast<float_t*> (base_game + 0x12EF668);}
   __forceinline uint32_t*  ptr_pvShotNumber        () {return std::bit_cast<uint32_t*>(base_game + 0x12EFF30);} // 0 if menu, > 0 when playing
   __forceinline float_t*   ptr_timescaleEffective  () {return std::bit_cast<float_t*> (base_game + 0x14ABB9C);} 
   __forceinline float_t*   ptr_timescaleDesired    () {return std::bit_cast<float_t*> (base_game + 0x14ABCC0);} // this also gets set somewhere, but overriding this applies to effective
   __forceinline uint32_t*  ptr_frameIndex          () {return std::bit_cast<uint32_t*>(base_game + 0x14ABB94);} // incremented after present, right after limiter
   __forceinline uint32_t*  ptr_isPlaying           () {return std::bit_cast<uint32_t*>(base_game + 0x14ABBA4);} // bool... i think, 1 in menu too
   __forceinline float_t*   ptr_FPS                 () {return std::bit_cast<float_t*> (base_game + 0x14ABBB0);} // float of FPS
   __forceinline float_t*   ptr_60OverFPS           () {return std::bit_cast<float_t*> (base_game + 0x14ABCC8);} // 60/FPS ratio
   __forceinline bool*      ptr_IsVsync             () {return std::bit_cast<bool*>    (base_game + 0x14abbb4);} // Present() SyncInterval (dxgi_hooks will set allow tearing when disable this)

   // camera update function address from https://github.com/korenkonder/MMPlusMods/blob/194f5495a17f316b300acf0f97875033b18afd56/src/XSongPack/camera.cpp
   __forceinline uint8_t* ptr_CameraLookAtMode      () {return std::bit_cast<uint8_t*> (base_game + 0xCC2B5D8);} // +cc2b5d8
   __forceinline float_t* ptr_CameraPosX            () {return std::bit_cast<float_t*> (base_game + 0xCC2B590);} // +cc2b590
   __forceinline float_t* ptr_CameraPosY            () {return std::bit_cast<float_t*> (base_game + 0xCC2B594);} // +cc2b594
   __forceinline float_t* ptr_CameraPosZ            () {return std::bit_cast<float_t*> (base_game + 0xCC2B598);} // +cc2b598
   __forceinline float_t* ptr_CameraTargetX         () {return std::bit_cast<float_t*> (base_game + 0xCC2B59C);} // +cc2b59c
   __forceinline float_t* ptr_CameraTargetY         () {return std::bit_cast<float_t*> (base_game + 0xCC2B5A0);} // +cc2b5a0
   __forceinline float_t* ptr_CameraTargetZ         () {return std::bit_cast<float_t*> (base_game + 0xCC2B5A4);} // +cc2b5a4
   __forceinline float_t* ptr_CameraLookAtCustomUpX () {return std::bit_cast<float_t*> (base_game + 0xCC2B5DC);} // +cc2b5dc
   __forceinline float_t* ptr_CameraLookAtCustomUpY () {return std::bit_cast<float_t*> (base_game + 0xCC2B5E0);} // +cc2b5e0
   __forceinline float_t* ptr_CameraLookAtCustomUpZ () {return std::bit_cast<float_t*> (base_game + 0xCC2B5E4);} // +cc2b5e4
   __forceinline float_t* ptr_CameraFovVertDegrees  () {return std::bit_cast<float_t*> (base_game + 0xCC2B5AC);} // +cc2b5ac
   __forceinline float_t* ptr_CameraRollDegrees     () {return std::bit_cast<float_t*> (base_game + 0xCC2B5A8);} // +cc2b5a8
   __forceinline float_t* ptr_CameraNear            () {return std::bit_cast<float_t*> (base_game + 0xCC2B5C0);} // +cc2b5c0
   __forceinline float_t* ptr_CameraFar             () {return std::bit_cast<float_t*> (base_game + 0xCC2B770);} // +cc2b770
   __forceinline float_t* ptr_AspectOffsetRight     () {return std::bit_cast<float_t*> (base_game + 0xCC2B5C8);} // +cc2b5c8 // TODO: its called frustrum
   __forceinline float_t* ptr_AspectOffsetLeft      () {return std::bit_cast<float_t*> (base_game + 0xCC2B5CC);} // +cc2b5cc // TODO: its called frustrum
   __forceinline float_t* ptr_AspectOffsetDown      () {return std::bit_cast<float_t*> (base_game + 0xCC2B5D0);} // +cc2b5d0 // TODO: its called frustrum
   __forceinline float_t* ptr_AspectOffsetUp        () {return std::bit_cast<float_t*> (base_game + 0xCC2B5D4);} // +cc2b5d4 // TODO: its called frustrum
   
   // TODO: DAT_1417594ed is npr (ehh, i cant tell if 100% sure)
   
   // struct CameraData
   // {
   //    // +164 / +0xA4 g_transform[4][4]
   //    // +100 / +0x64 view_project[4][4]
   //    // +52 / +0x34 world[3][4]
   // };
   // const CameraData* ptr_CameraState = std::bit_cast<CameraData*>(base_game + 0x1575300); //+0x1575300 // TODO: where did i even get this from? korenkonder?

   // union kinda nutty
   #define CONCAT_IMPL(x, y) x##y
   #define CONCAT(x, y) CONCAT_IMPL(x, y)
   #define FIELD(type, name, offset)           \
      struct                                   \
      {                                        \
         char CONCAT(_pad_, __LINE__)[offset]; \
         type name;                            \
      }

   // From https://github.com/korenkonder/MMPlusMods/blob/master/src/MMPlusModsShared/render_manager.hpp
   union DXTextureLite
   {
      FIELD(ID3D11Texture2D*,              tex,             16);
      FIELD(ID3D11ShaderResourceView*,     srv,             24);
      FIELD(uint32_t,                      width,           44);
      FIELD(uint32_t,                      height,          48);
   };
   struct PDXTextureLite
   {
      DXTextureLite* ptr;
   };
   union TextureLite
   {
      FIELD(PDXTextureLite,               p_dx_texture,    40);

      ID3D11Texture2D* GetTex2D()
      {
         ASSERT(p_dx_texture.ptr);
         return p_dx_texture.ptr->tex;
      }

      uint2 GetSize()
      {
         ASSERT(p_dx_texture.ptr);
         return {p_dx_texture.ptr->width, p_dx_texture.ptr->height};
      }
   };
   union RenderTextureLite
   {
      FIELD(TextureLite*, m_txhd_color0, 8 );
      //FIELD(TextureLite*, m_txhd_color1, 16); // TODO: flipflop?
      //FIELD(TextureLite*, m_txhd_color2, 24); // TODO: unused?
      //FIELD(TextureLite*, m_txhd_color3, 32);
      FIELD(TextureLite*, m_txhd_depth,  40);
   };

   union RenderDataLite
   {
      FIELD(int,             draw_mode,         0x04E4); // see DrawModeHandler::Mode
      FIELD(float,           lut_scale,         0x09FC); // supposed to be float_t field_9F8[2]; 0x09F8 but [0] never used!
   };
   union RenderLite
   {
      FIELD(int,             mlaa,              0x0010);
      FIELD(RenderTextureLite, rend_texture[5], 0x0028);
      FIELD(int2,            swapchain_size,    0x0FC0);
      FIELD(int2,            inner_size,        0x0FC8);
      FIELD(int,             stage_index,       0x116C);
      FIELD(int,             update_lut,        0x1188); // effectively bool
      FIELD(int,             saturate_select,   0x16E8);
      FIELD(float,           saturate_coeff[2], 0x16F4);
      FIELD(int,             tone_map,          0x18C4);
      FIELD(float,           gamma,             0x18D4);
      FIELD(float,           gamma_rate,        0x18D8);
      FIELD(int,             saturate_power,    0x18DC);
      FIELD(RenderDataLite*, data,              0x1940);
   };
   union RenderManagerLite {
      FIELD(RenderLite*, render, 0x30); // TODO: also base + 0x1758300
   };
   __forceinline RenderManagerLite* ptr_RenderManagerLite() {return std::bit_cast<RenderManagerLite*>(base_game + 0x17582D0);}
   
   // from SpecialK https://github.com/SpecialKO/SpecialK/blob/6fe51ee1eca4aee26a59e227ee5402ad3b55fcc0/src/plugins/unclassified.cpp#L1264
   union SomeStructThatHasMenuFlag
   {
      FIELD(uint8_t, menuFlag, 0x780);
   };
   SomeStructThatHasMenuFlag** ptr_menuFlagStruct = reinterpret_cast<SomeStructThatHasMenuFlag**>(base_game + 0x11481E8);

   union SomeStructThatHasRecreateBuffersFlag
   {
      FIELD(bool, is_recreate_buffers, 0x10); // (uintptr_t)0x0397A830 + 0x10) wth struct is this?!?!?! used at 0x1402c1531
   };
   SomeStructThatHasRecreateBuffersFlag** ptr_RecreateBuffersStruct = reinterpret_cast<SomeStructThatHasRecreateBuffersFlag**>(base_game + 0x1148218);

#if INCLUDE_MMPLUSMODSSHARED
   namespace KorenKonderRenderManager
   {
      // https://github.com/korenkonder/MMPlusMods/blob/master/src/MMPlusModsShared/render_manager.hpp
      const rndr::RenderManager* ptr_RenderManager = std::bit_cast<rndr::RenderManager*>(base_game + 0x17582D0);

      void ImGuiDraw()
      {
         if (ImGui::Button("MMPlusMods render_manager.hpp by korenkonder")) OpenURL("https://github.com/korenkonder/MMPlusMods/blob/master/src/MMPlusModsShared/render_manager.hpp");
         
         DrawColoredSubHeader("RenderManager");
         
         if (!ptr_RenderManager) return;
         rndr::RenderManager& rm = *const_cast<rndr::RenderManager*>(ptr_RenderManager);

         // draw bool array
         auto DrawBoolArray = [](const char* label, bool* arr, size_t size)
         {
            ImGui::Text("%s[%zu]", label, size);
            ImGui::NewLine();
            for (size_t i = 0; i < size; i++)
            {
               ImGui::SameLine();
               ImGui::PushID(static_cast<int>(i));
               ImGui::Checkbox("", &arr[i]);
               ImGui::PopID();
            }
         };

         auto DrawFloatArray = [](const char* label, float* arr, size_t size)
         {
            ImGui::PushID(label);
            ImGui::Text("%s[%zu]", label, size);
            // ImGui::NewLine();
            for (size_t i = 0; i < size; i++)
            {
               // ImGui::SameLine();
               ImGui::PushID(static_cast<int>(i));
               ImGui::InputFloat("", &arr[i]);
               ImGui::PopID();
            }
            ImGui::PopID();
         };

         auto DrawIntArray = [](const char* label, int32_t* arr, size_t size)
         {
            ImGui::PushID(label);
            ImGui::Text("%s[%zu]", label, size);
            // ImGui::NewLine();
            for (size_t i = 0; i < size; i++)
            {
               // ImGui::SameLine();
               ImGui::PushID(static_cast<int>(i));
               ImGui::InputInt("", &arr[i]);
               ImGui::PopID();
            }
            ImGui::PopID();
         };
         
         // bool pass_sw[17];
         DrawBoolArray("pass_sw", rm.pass_sw, 17);
         
         // Shadow* shadow_ptr;
         // ImGui::InputText("shadow_ptr", std::format("{:016X}", rm.shadow_ptr ? reinterpret_cast<uint64_t>(rm.shadow_ptr) : 0).c_str(), ImGuiInputTextFlags_ReadOnly);
         
         // bool reflect;
         ImGui::Checkbox("reflect", &rm.reflect);
         
         // bool refract;
         ImGui::Checkbox("refract", &rm.refract);

         // int32_t reflect_blur_num;
         ImGui::InputInt("reflect_blur_num", &rm.reflect_blur_num);
         
         // ImgfBoxSampl (int) reflect_blur_filter;
         int reflect_blur_filter = static_cast<int>(rm.reflect_blur_filter);
         if (ImGui::InputInt("reflect_blur_filter", &reflect_blur_filter)) rm.reflect_blur_filter = static_cast<ImgfBoxSampl>(reflect_blur_filter);

         // Render* render;
         // ImGui::InputText("render", std::format("{:016X}", rm.render ? reinterpret_cast<uint64_t>(rm.render) : 0).c_str(), ImGuiInputTextFlags_ReadOnly);

         // bool sync_gpu;
         ImGui::Checkbox("sync_gpu", &rm.sync_gpu);

         // int64_t cpu_time[17];
         // int64_t gpu_time[17];
         // int64_t field_150[4][3];
         // int64_t field_1B0;
         // int64_t field_1B8[8][52];
         // int32_t field_EB8;
         ImGui::InputInt("field_EB8", &rm.field_EB8);
         // int32_t field_EBC;
         ImGui::InputInt("field_EBC", &rm.field_EBC);
         // int64_t field_EC0[17];
         // void* field_F48;
         
         // bool shadow;
         ImGui::Checkbox("shadow", &rm.shadow);
         
         // bool opaque_z_sort;
         ImGui::Checkbox("opaque_z_sort", &rm.opaque_z_sort);
         // bool alpha_z_sort;
         ImGui::Checkbox("alpha_z_sort", &rm.alpha_z_sort);
         // bool glitter;
         ImGui::Checkbox("glitter", &rm.glitter);
         // bool draw_pass_3d[4];
         DrawBoolArray("draw_pass_3d", rm.draw_pass_3d, 4);
         // bool silhouette;
         ImGui::Checkbox("silhouette", &rm.silhouette);
         // bool silhouette_high;
         ImGui::Checkbox("silhouette_high", &rm.silhouette_high);
         // bool show_ref_map;
         ImGui::Checkbox("show_ref_map", &rm.show_ref_map);
         // stage_data_reflect_type reflect_type;
         int reflect_type = static_cast<int>(rm.reflect_type);
         if (ImGui::InputInt("reflect_type", &reflect_type)) rm.reflect_type = static_cast<stage_data_reflect_type>(reflect_type);
         // bool clear;
         ImGui::Checkbox("clear", &rm.clear);
         // int32_t tex_index[12];
         // RenderTexture render_textures[9];
         // int32_t width;
         ImGui::InputInt("width", &rm.width);
         // int32_t height;
         ImGui::InputInt("height", &rm.height);
         // bool multisample;
         ImGui::Checkbox("multisample", &rm.multisample);
         // int8_t field_2E9;
         int field_2E9 = static_cast<int>(rm.field_2E9);
         if (ImGui::InputInt("field_2E9", &field_2E9)) rm.field_2E9 = static_cast<int8_t>(field_2E9);
         // int32_t show_vector_flags;
         ImGui::CheckboxFlags("show_vector_flags", &rm.show_vector_flags, 1);
         // float_t show_vector_length;
         ImGui::InputFloat("show_vector_length", &rm.show_vector_length);
         // float_t show_vector_z_offset;
         ImGui::InputFloat("show_vector_z_offset", &rm.show_vector_z_offset);
         // int8_t stage_shadow;
         int stage_shadow = static_cast<int>(rm.stage_shadow);
         if (ImGui::InputInt("stage_shadow", &stage_shadow)) rm.stage_shadow = static_cast<int8_t>(stage_shadow);
         // prj::list<draw_pre_process> pre_process; // lists of functions addresses
         // texture* effect_texture;
         // int32_t field_1210;
         ImGui::InputInt("field_1210", &rm.field_1210);
         ImGui::CheckboxFlags("field_1210 flags", &rm.field_1210, 1);
         // int32_t npr_param;
         int npr_param = rm.npr_param;
         if (ImGui::InputInt("npr_param", &npr_param)) rm.npr_param = npr_param;
         if (ImGui::CheckboxFlags("npr_param flags", &npr_param, 1)) rm.npr_param = npr_param;
         // bool npr_mask;
         ImGui::Checkbox("npr_mask", &rm.npr_mask);
         // bool reflect_texture_mask;
         ImGui::Checkbox("reflect_texture_mask", &rm.reflect_texture_mask);
         // bool reflect_tone_curve;
         ImGui::Checkbox("reflect_tone_curve", &rm.reflect_tone_curve);
         // bool field_31F;
         ImGui::Checkbox("field_31F", &rm.field_31F);
         // bool stage_ambient;
         ImGui::Checkbox("stage_ambient", &rm.stage_ambient);
         // bool npr;
         ImGui::Checkbox("npr", &rm.npr);
         // cam_data cam[2];
         // int32_t field_1588;
         int field_1588 = rm.field_1588;
         if (ImGui::InputInt("field_1588", &field_1588)) rm.field_1588 = field_1588;
         if (ImGui::CheckboxFlags("field_1588 flags", &field_1588, 1)) rm.field_1588 = field_1588;
         // float_t resolution_scale;
         ImGui::InputFloat("resolution_scale", &rm.resolution_scale);
         // int32_t field_1590;
         int field_1590 = rm.field_1590;
         if (ImGui::InputInt("field_1590", &field_1590)) rm.field_1590 = field_1590;
         if (ImGui::CheckboxFlags("field_1590 flags", &field_1590, 1)) rm.field_1590 = field_1590;

         DrawColoredSubHeader("Render");
         rndr::Render& r = *rm.render; // base + 0x1758300
         
         // int32_t downsample_count; // 0x0000
         ImGui::InputInt("downsample_count", &r.downsample_count);
         // int32_t downsample_max_count; // 0x0004
         ImGui::InputInt("downsample_max_count", &r.downsample_max_count);
         // int32_t ssaa; // 0x0008
         ImGui::InputInt("ssaa", &r.ssaa);
         // int32_t taa; // 0x000C
         ImGui::InputInt("taa", &r.taa);
         // int32_t mlaa; // 0x0010
         ImGui::InputInt("mlaa", &r.mlaa);
         // int32_t fxaa; // 0x0014
         ImGui::InputInt("fxaa", &r.fxaa);
         // int32_t cam_blur; // 0x0018
         ImGui::InputInt("cam_blur", &r.cam_blur);
         // int32_t hd_res; // 0x001C
         ImGui::InputInt("hd_res", &r.hd_res);
         // int32_t base_downsample; // 0x0020
         ImGui::InputInt("base_downsample", &r.base_downsample);
         // int32_t ss_alpha_mask; // 0x0024
         ImGui::InputInt("ss_alpha_mask", &r.ss_alpha_mask);
         // RenderTexture rend_texture[5]; // 0x0028
         // RenderTexture rend_texture_mm[5]; // 0x0168
         // RenderTexture taa_buffer[4]; // 0x02A8
         // texture* taa_tex[4]; // 0x03A8
         // RenderTexture composite_back_texture; // 0x03C8
         // texture* composite_back_tex; // 0x0408
         // RenderTexture field_410; // 0x0410
         // RenderTexture reduce_texture[5]; // 0x0450
         // texture* reduce_tex[5]; // 0x0590
         // RenderTexture reduce_texture_dup0[5]; // 0x05B8
         // RenderTexture reduce_texture_dup1[5]; // 0x06F8
         // texture* reduce_tex_dup0[5]; // 0x0838
         // texture* reduce_tex_dup1[5]; // 0x0860
         // RenderTexture downsample_texture; // 0x0888
         // texture* downsample_tex; // 0x08C8
         // RenderTexture reduce_texture_mm[5]; // 0x08D0
         // RenderTexture reduce_texture_mm_dup0[5]; // 0x0A10
         // RenderTexture reduce_texture_mm_dup1[5]; // 0x0B50
         // texture* reduce_tex_mm[5]; // 0x0C90
         // texture* reduce_tex_mm_dup0[5]; // 0x0CB8
         // texture* reduce_tex_mm_dup1[5]; // 0x0CE0
         // RenderTexture downsample_texture_mm; // 0x0D08
         // texture* downsample_tex_mm; // 0x0D48
         // texture* history_tex[2]; // 0x0D50
         // RenderTexture dof_texture; // 0x0D60
         // p_dx_texture render_buffer; // 0x0DA0
         // RenderTexture contour_texture; // 0x0DA8
         // RenderTexture rend_nonsss_texture; // 0x0DE8
         // texture* rend_nonsss_tex; // 0x0E28
         // RenderTexture field_E30; // 0x0E30
         // RenderTexture field_E70; // 0x0E70
         // RenderTexture field_EB0; // 0x0EB0
         // RenderTexture mlaa_buffer; // 0x0EF0
         // RenderTexture temp_buffer; // 0x0F30
         // RenderTexture* sss_contour_texture; // 0x0F70
         // RenderTexture field_F78; // 0x0F78
         // int32_t texture_counter; // 0x0FB8
         ImGui::InputInt("texture_counter", &r.texture_counter);
         // int32_t lens_ghost_count; // 0x0FBC
         ImGui::InputInt("lens_ghost_count", &r.lens_ghost_count);
         // int32_t width; // 0x0FC0
         ImGui::InputInt("width", &r.width);
         // int32_t height; // 0x0FC4
         ImGui::InputInt("height", &r.height);
         // int32_t inner_width; // 0x0FC8
         ImGui::InputInt("inner_width", &r.inner_width);
         // int32_t inner_height; // 0x0FCC
         ImGui::InputInt("inner_height", &r.inner_height);
         // int32_t render_width[5]; // 0x0FD0
         ImGui::InputInt("render_width[0]", &r.render_width[0]);
         // int32_t render_height[5]; // 0x0FE4
         ImGui::InputInt("render_height[0]", &r.render_height[0]);
         // int32_t render_post_width[5]; // 0x0FF8
         ImGui::InputInt("render_post_width[0]", &r.render_post_width[0]);
         // int32_t render_post_height[5]; // 0x100C
         ImGui::InputInt("render_post_height[0]", &r.render_post_height[0]);
         // int32_t render_post_width_min[5]; // 0x1020
         ImGui::InputInt("render_post_width_min[0]", &r.render_post_width_min[0]);
         // int32_t render_post_height_min[5]; // 0x1034
         ImGui::InputInt("render_post_height_min[0]", &r.render_post_height_min[0]);
         // float_t render_post_width_scale; // 0x1048
         ImGui::InputFloat("render_post_width_scale", &r.render_post_width_scale);
         // float_t render_post_height_scale; // 0x104C
         ImGui::InputFloat("render_post_height_scale", &r.render_post_height_scale);
         // int32_t reduce_width[5]; // 0x1050
         ImGui::InputInt("reduce_width[0]", &r.reduce_width[0]);
         // int32_t reduce_height[5]; // 0x1064
         ImGui::InputInt("reduce_height[0]", &r.reduce_height[0]);
         // int32_t reduce_width_mm[5]; // 0x1078
         ImGui::InputInt("reduce_width_mm[0]", &r.reduce_width_mm[0]);
         // int32_t reduce_height_mm[5]; // 0x108C
         ImGui::InputInt("reduce_height_mm[0]", &r.reduce_height_mm[0]);
         // int32_t taa_texture_selector; // 0x10A0
         ImGui::InputInt("taa_texture_selector", &r.taa_texture_selector);
         // int32_t taa_texture; // 0x10A4
         ImGui::InputInt("taa_texture", &r.taa_texture);
         // float_t taa_blend; // 0x10A8
         ImGui::InputFloat("taa_blend", &r.taa_blend);
         // int32_t field_10AC; // 0x10AC
         ImGui::InputInt("field_10AC", &r.field_10AC);
         // int32_t field_10B0; // 0x10B0
         ImGui::InputInt("field_10B0", &r.field_10B0);
         // bool field_10B4; // 0x10B4
         ImGui::Checkbox("field_10B4", &r.field_10B4);
         // bool field_10B5; // 0x10B5
         ImGui::Checkbox("field_10B5", &r.field_10B5);
         // bool field_10B6; // 0x10B6
         ImGui::Checkbox("field_10B6", &r.field_10B6);
         // float_t field_10B8; // 0x10B8
         ImGui::InputFloat("field_10B8", &r.field_10B8);
         // vec3 view_point; // 0x10BC
         ImGui::InputFloat3("view_point", &r.view_point.x);
         // vec3 interest; // 0x10C8
         ImGui::InputFloat3("interest", &r.interest.x);
         // vec3 view_point_prev; // 0x10D4
         ImGui::InputFloat3("view_point_prev", &r.view_point_prev.x);
         // vec3 interest_prev; // 0x10E0
         ImGui::InputFloat3("interest_prev", &r.interest_prev.x);
         // mat4 cam_view_projection; // 0x10EC
         ImGui::InputFloat4("cam_view_projection row0", &r.cam_view_projection.row0.x);
         ImGui::InputFloat4("cam_view_projection row1", &r.cam_view_projection.row1.x);
         ImGui::InputFloat4("cam_view_projection row2", &r.cam_view_projection.row2.x);
         ImGui::InputFloat4("cam_view_projection row3", &r.cam_view_projection.row3.x);
         // mat4 cam_view_projection_prev; // 0x112C
         ImGui::InputFloat4("cam_view_projection_prev row0", &r.cam_view_projection_prev.row0.x);
         ImGui::InputFloat4("cam_view_projection_prev row1", &r.cam_view_projection_prev.row1.x);
         ImGui::InputFloat4("cam_view_projection_prev row2", &r.cam_view_projection_prev.row2.x);
         ImGui::InputFloat4("cam_view_projection_prev row3", &r.cam_view_projection_prev.row3.x);
         // int32_t stage_index; // 0x116C
         ImGui::InputInt("stage_index", &r.stage_index);
         // int32_t stage_index_prev; // 0x1170
         ImGui::InputInt("stage_index_prev", &r.stage_index_prev);
         // bool reset_exposure; // 0x1174
         ImGui::Checkbox("reset_exposure", &r.reset_exposure);
         // int32_t screen_x_offset; // 0x1178
         ImGui::InputInt("screen_x_offset", &r.screen_x_offset);
         // int32_t screen_y_offset; // 0x117C
         ImGui::InputInt("screen_y_offset", &r.screen_y_offset);
         // int32_t screen_width; // 0x1180
         ImGui::InputInt("screen_width", &r.screen_width);
         // int32_t screen_height; // 0x1184
         ImGui::InputInt("screen_height", &r.screen_height);
         // int32_t update_lut; // 0x1188
         ImGui::InputInt("update_lut", &r.update_lut);
         // int32_t saturate_lock; // 0x118C
         ImGui::InputInt("saturate_lock", &r.saturate_lock);
         // vec3 lens_flare_pos; // 0x1190
         ImGui::InputFloat3("lens_flare_pos", &r.lens_flare_pos.x);
         // float_t lens_shaft_scale; // 0x119C
         ImGui::InputFloat("lens_shaft_scale", &r.lens_shaft_scale);
         // float_t lens_shaft_inv_scale; // 0x11A0
         ImGui::InputFloat("lens_shaft_inv_scale", &r.lens_shaft_inv_scale);
         // float_t lens_flare_power; // 0x11A4
         ImGui::InputFloat("lens_flare_power", &r.lens_flare_power);
         // float_t field_11A8; // 0x11A8
         ImGui::InputFloat("field_11A8", &r.field_11A8);
         // float_t lens_flare_appear_power; // 0x11AC
         ImGui::InputFloat("lens_flare_appear_power", &r.lens_flare_appear_power);
         // texture* render_textures_data[16]; // 0x11B0
         // RenderTexture render_textures[16]; // 0x1230
         // texture* movie_textures_data[1]; // 0x1630
         // RenderTexture movie_textures[1]; // 0x1638
         // p_dx_texture* field_1678; // 0x1678
         // p_dx_texture* field_1680; // 0x1680
         // RenderTexture field_1688; // 0x1688
         // bool composite_back; // 0x16C8
         ImGui::Checkbox("composite_back", &r.composite_back);
         // renderer::DOF3* dof; // 0x16D0
         // texture* transparency_tex[1]; // 0x16D8
         // renderer::Transparency* transparency; // 0x16E0
         // int32_t saturate_select; // 0x16E8
         ImGui::InputInt("saturate_select", &r.saturate_select);
         // int32_t scene_fade_select; // 0x16EC
         ImGui::InputInt("scene_fade_select", &r.scene_fade_select);
         // int32_t tone_trans_select; // 0x16F0
         ImGui::InputInt("tone_trans_select", &r.tone_trans_select);
         // float_t saturate_coeff[2]; // 0x16F4
         DrawFloatArray("saturate_coeff", r.saturate_coeff, 2);
         // float_t scene_fade_color[6]; // 0x16FC
         DrawFloatArray("scene_fade_color", r.scene_fade_color, 6);
         // float_t scene_fade_alpha[2]; // 0x1714
         DrawFloatArray("scene_fade_alpha", r.scene_fade_alpha, 2);
         // int32_t scene_fade_blend_func[2]; // 0x171C
         DrawIntArray("scene_fade_blend_func", r.scene_fade_blend_func, 2);
         // float_t tone_trans_scale[6]; // 0x1724
         DrawFloatArray("tone_trans_scale", r.tone_trans_scale, 6);
         // float_t tone_trans_offset[6]; // 0x173C
         DrawFloatArray("tone_trans_offset", r.tone_trans_offset, 6);
         // float_t tone_trans_start[6]; // 0x1754
         DrawFloatArray("tone_trans_start", r.tone_trans_start, 6);
         // float_t tone_trans_end[6]; // 0x176C
         DrawFloatArray("tone_trans_end", r.tone_trans_end, 6);
         // int32_t field_1784; // 0x1784
         ImGui::InputInt("field_1784", &r.field_1784);
         // int64_t field_1788; // 0x1788
         // int64_t field_1790; // 0x1790
         // int64_t field_1798; // 0x1798
         // int64_t field_17A0; // 0x17A0
         // int64_t field_17A8; // 0x17A8
         // int64_t field_17B0; // 0x17B0
         // int64_t field_17B8; // 0x17B8
         // int64_t field_17C0; // 0x17C0
         // int64_t field_17C8; // 0x17C8
         // int64_t field_17D0; // 0x17D0
         // int64_t field_17D8; // 0x17D8
         // int64_t field_17E0; // 0x17E0
         // int64_t field_17E8; // 0x17E8
         // int64_t field_17F0; // 0x17F0
         // int64_t field_17F8; // 0x17F8
         // int64_t field_1800; // 0x1800
         // int64_t field_1808; // 0x1808
         // int64_t field_1810; // 0x1810
         // int64_t field_1818; // 0x1818
         // int64_t field_1820; // 0x1820
         // int64_t field_1828; // 0x1828
         // int64_t field_1830; // 0x1830
         // int64_t field_1838; // 0x1838
         // int64_t field_1840; // 0x1840
         // int64_t field_1848; // 0x1848
         // int64_t field_1850; // 0x1850
         // int64_t field_1858; // 0x1858
         // int64_t field_1860; // 0x1860
         // int64_t field_1868; // 0x1868
         // int64_t field_1870; // 0x1870
         // int64_t field_1878; // 0x1878
         // int64_t field_1880; // 0x1880
         // int64_t field_1888; // 0x1888
         // int64_t field_1890; // 0x1890
         // int64_t field_1898; // 0x1898
         // int64_t field_18A0; // 0x18A0
         // int64_t field_18A8; // 0x18A8
         // int64_t field_18B0; // 0x18B0
         // int64_t field_18B8; // 0x18B8
         // int32_t field_18C0; // 0x18C0
         ImGui::InputInt("field_18C0", &r.field_18C0);
         // int32_t tone_map; // 0x18C4
         ImGui::InputInt("tone_map", &r.tone_map);
         // float_t exposure; // 0x18C8
         ImGui::InputFloat("exposure", &r.exposure);
         // float_t exposure_rate; // 0x18CC
         ImGui::InputFloat("exposure_rate", &r.exposure_rate);
         // int32_t auto_exposure; // 0x18D0
         ImGui::InputInt("auto_exposure", &r.auto_exposure);
         // float_t gamma; // 0x18D4
         ImGui::InputFloat("gamma", &r.gamma);
         // float_t gamma_rate; // 0x18D8
         ImGui::InputFloat("gamma_rate", &r.gamma_rate);
         // int32_t saturate_power; // 0x18DC
         ImGui::InputInt("saturate_power", &r.saturate_power);
         float saturate_power_float = static_cast<float>(r.saturate_power);
         if (ImGui::InputFloat("saturate_power float", &saturate_power_float)) r.saturate_power = static_cast<int32_t>(saturate_power_float);
         ImGui::InputInt("update_lut (convenience)", &r.update_lut);
         // int32_t mag_filter; // 0x18E0
         ImGui::InputInt("mag_filter", &r.mag_filter);
         // float_t fade_alpha; // 0x18E4
         ImGui::InputFloat("fade_alpha", &r.fade_alpha);
         // int32_t fade; // 0x18E8
         ImGui::InputInt("fade", &r.fade);
         // float_t lens_flare; // 0x18EC
         ImGui::InputFloat("lens_flare", &r.lens_flare);
         // float_t lens_shaft; // 0x18F0
         ImGui::InputFloat("lens_shaft", &r.lens_shaft);
         // float_t lens_ghost; // 0x18F4
         ImGui::InputFloat("lens_ghost", &r.lens_ghost);
         // float_t field_18F8; // 0x18F8
         ImGui::InputFloat("field_18F8", &r.field_18F8);
         // vec3 radius; // 0x18FC
         ImGui::InputFloat3("radius", &r.radius.x);
         // vec3 intensity; // 0x1908
         ImGui::InputFloat3("intensity", &r.intensity.x);
         // float_t field_1914; // 0x1914
         ImGui::InputFloat("field_1914", &r.field_1914);
         // float_t field_1918; // 0x1918
         ImGui::InputFloat("field_1918", &r.field_1918);
         // float_t field_191C; // 0x191C
         ImGui::InputFloat("field_191C", &r.field_191C);
         // float_t field_1920; // 0x1920
         ImGui::InputFloat("field_1920", &r.field_1920);
         // float_t field_1924; // 0x1924
         ImGui::InputFloat("field_1924", &r.field_1924);
         // float_t field_1928; // 0x1928
         ImGui::InputFloat("field_1928", &r.field_1928);
         // float_t field_192C; // 0x192C
         ImGui::InputFloat("field_192C", &r.field_192C);
         // int32_t field_1930; // 0x1930
         ImGui::InputInt("field_1930", &r.field_1930);
         // float_t field_1934; // 0x1934
         ImGui::InputFloat("field_1934", &r.field_1934);
         // int32_t field_1938; // 0x1938
         ImGui::InputInt("field_1938", &r.field_1938);
         // int32_t update; // 0x193C
         ImGui::InputInt("update", &r.update);
         // rndr::Render::Data* render_ptr;
         // rndr::Render::FrameTexture frame_texture[6];

         DrawColoredSubHeader("Render Data");
         rndr::Render::Data& rd = *r.render_ptr;

         // p_dx_sampler_state sampler_states[6];
         // p_dx_rasterizer_state rasterizer_state;
         // p_dx_depth_stencil_state depth_stencil_states[3];
         // p_dx_blend_state blend_states[4];
         // p_dx_buffer buffers[8];
         // p_dx_buffer field_B0[4][4];
         // dx_vertex_pixel_shader shaders[54];
         // p_dx_texture exposure_history;
         // p_dx_texture exposure;
         // p_dx_texture field_4A0;
         // p_dx_texture field_4A8;
         // p_dx_texture tonemap_lut_texture[2];
         // int32_t field_4C0;
         ImGui::InputInt("tonemap_lut_texture index (field_4C0)", &rd.field_4C0);
         // p_dx_render_target render_targets[3];
         // float_t image_quality;
         ImGui::InputFloat("image_quality", &rd.image_quality);
         // int32_t field_4E4;
         ImGui::InputInt("draw mode, 0=draw, 1=draw to freeze frame, 2=no (field_4E4)", &rd.field_4E4);
         // int32_t flags;
         ImGui::CheckboxFlags("flags", &rd.flags, 1);
         // p_dx_query_occlusion lens_shaft_query[3];
         // p_dx_query_occlusion lens_flare_query[3];
         // int64_t lens_shaft_query_data[3];
         // int64_t lens_flare_query_data[3];
         // int32_t lens_flare_query_index;
         ImGui::InputInt("lens_flare_query_index", &rd.lens_flare_query_index);
         // vec3 sun_position;
         ImGui::InputFloat3("sun_position", &rd.sun_position.x);
         // vec3 field_560;
         ImGui::InputFloat3("field_560", &rd.field_560.x);
         // vec4 field_56C;
         ImGui::InputFloat4("field_56C", &rd.field_56C.x);
         // float_t field_57C;
         ImGui::InputFloat("field_57C", &rd.field_57C);
         // rndr::Render::ExposureCharaData exposure_chara_data[6];
         // int32_t exposure_history_counter;
         ImGui::InputInt("exposure_history_counter", &rd.exposure_history_counter);
         // int32_t exposure_query_index;
         ImGui::InputInt("exposure_query_index", &rd.exposure_query_index);
         // bool field_9D8;
         ImGui::Checkbox("field_9D8", &rd.field_9D8);
         // p_dx_texture lens_texture[3];
         // float_t field_9F8[2];
         ImGui::InputFloat2("lut builder params (field_9F8)", rd.field_9F8);
      }
   }

   namespace Tonemapper
   {
      void Tonemapper()
      {
         // was_lut_updated = false;
         //          /* If update_lut */
         // if (*(int *)&Render[1].update_lut != 0) {
         
         //                   /* get RenderData struct */
         //   RenderData = *(astruct_1 **)&Render[1].RenderData;
         
         //                   /* lut param (field_9F8) [1]
         //                      usually == 1 */
         //   lut_param = RenderData->lut_param_1;
         
         //                   /* safety/clamp/parse */
         //   something = 0.1;
         //   if ((0.1 <= lut_param) && (something = lut_param, 1.0 <= lut_param)) {
         //     something = 1.0;
         //   }
         
         //                   /* saturate_coeff[2] 0x16F4 select with saturate_select 0x16E8 */
         //   saturate_coeff = *(float *)(&Render[1].saturate_select + (longlong)*(int *)&Render[1].saturate_coeff * 4);
         
         //                   /* saturate_power */
         //   saturate_power = *(int *)&Render[1].saturate_power;
         
         //                   /* gamma_rate 0x18d8 */
         //                   /* gamma 0x18d4 */
         //   gamma = *(float *)&Render[1].gamma;
         
         //   lut_param = 0.0;
         
         //                   /* something to half */
         //   Math_32fTo16f(&uStack_8b8,0.0);
         
         //                   /* TODO: idk, prob passes lut_param to prev function */
         //   Math_32fTo16f(&unknown_bytes_2,lut_param);
         
         //   i = 1;
         
         //   saturate_power = saturate_power * 4;
         
         //                   /* for (int i=0; i<512; i++) */
         //   unknown_again = auStack_8b4;
         //   do {
         //     lut_param = (float)Math_expf(-((float)i * 0.03125));
         //     lut_param = (float)Math_powf(1.0 - lut_param, gamma * something * unknown * 1.5);
         //                   /* left vs right side of bell curve? */
         //     iVar7 = 0;
         //     if (7 < saturate_power) {
         //       uVar4 = (saturate_power - 8U >> 3) + 1;
         //       uVar5 = (ulonglong)uVar4;
         //       iVar7 = uVar4 * 8;
         //       do {
         //         uVar5 = uVar5 - 1;
         //       } while (uVar5 != 0);
         //     }
         //     if (iVar7 < saturate_power) {
         //       uVar5 = (ulonglong)(uint)(saturate_power - iVar7);
         //       do {
         //         uVar5 = uVar5 - 1;
         //       } while (uVar5 != 0);
         //     }
         //                   /* downsize for GPU.
         //                      also calculate... TODO */
         //     Math_32fTo16f(unknown_again,lut_param);
         //     Math_32fTo16f(unknown_again + 1, ((lut_param * saturate_coeff) / ((float)i * 0.03125)) * extraout_XMM0_Da);
         //                   /* i++ */
         //     i = i + 1;
         //     unknown_again = unknown_again + 2;
         //   } while (i < 0x200);
         //                   /* write to D3D11 resources prob */
         //   thunk_FUN_152163360(&RenderData->field_0x4b0 +
         //                       (ulonglong)(RenderData->field1216_0x4c0 - 1U & 1) * 8,0,0,&uStack_8b8);
         //   was_lut_updated = true;
         // }
         //                   /* consume update_lut token */
         // *(undefined8 *)&Render[1].update_lut = 0;
         
         rndr::RenderManager& rm = *const_cast<rndr::RenderManager*>(KorenKonderRenderManager::ptr_RenderManager);
         rndr::Render& r = *rm.render;
         rndr::Render::Data& rd = *r.render_ptr;
         
         // bool was_lut_updated = false;
         // if (r.update_lut > 0)
         // {
         //    float lut_param_1 = rd.field_9F8[1];
         //    
         //    float lut_param_1_parsed = 0.1f;
         //    if (lut_param_1 >= 0.1f)
         //    {
         //       lut_param_1_parsed = lut_param_1;
         //       if (lut_param_1 >= 1.0f) 
         //       {
         //          lut_param_1_parsed = 1.0f;
         //       }
         //    }
         //    
         //    float saturate_coeff = r.saturate_coeff[r.saturate_select]; // usually 1 neutral
         //    int saturate_power = r.saturate_power; // usually 1
         //    float gamma = r.gamma;
         //    
         //    const float uStack_8b8 = 0;
         //    float unknown = 0; // TODO: init value from stack?
         //    float unknown_again = 0; // TODO: init value from stack?
         //    
         //    saturate_power *= 4; // fudge
         //
         //    for (int i = 0; i < 512; i++)
         //    {
         //       lut_param_1_parsed = std::expf(-(i * 0.03125f));
         //       lut_param_1_parsed = std::powf(1.0f - lut_param_1_parsed, gamma * lut_param_1_parsed * unknown * 1.5f);
         //       
         //       uint iVar7 = 0;
         //       if (7 < saturate_power)
         //       {
         //          uint uVar4 = saturate_power / 8u;
         //          uint uVar5 = uVar4;
         //          iVar7 = uVar4 * 8;
         //          while (uVar5 != 0) uVar5--;
         //       }
         //       
         //       if (iVar7 < saturate_power)
         //       {
         //          uint uVar5 = saturate_power - iVar7;
         //          while (uVar5 != 0) uVar5--;
         //       }
         //
         //       unknown_again = lut_param_1_parsed; 
         //    }
         //    
         //    was_lut_updated = true;
         // }
         // r.update_lut = 0;
      }
   }
#endif
   
   // matches https://github.com/korenkonder/MMPlusMods/blob/194f5495a17f316b300acf0f97875033b18afd56/extern/src/Helpers.h#L37 so that antivirus dont go crazy (it does anyways)
   bool HookDetour(PVOID* orig, PVOID detour, const char* name) 
   {
      ASSERT(orig != nullptr && detour != nullptr && name != nullptr);
      
      // detour
      LogMessage(3, std::format("MemoryHack::HookDetour(): {} at {:p} to {:p}", name, *orig, detour).c_str());
      LONG error = DetourTransactionBegin();
      if (error != NO_ERROR) return false;
      error = DetourUpdateThread(GetCurrentThread()); // should be main
      if (error != NO_ERROR) return false;
      error = DetourAttach(orig, detour);
      if (error != NO_ERROR) return false;
      error = DetourTransactionCommit();
      if (error != NO_ERROR) return false;

      return true;
   }
   //bool HookDetour(PVOID* orig, PVOID detour, const char* name) 
   //{
   //   // TODO: use minhook like other Luma mods? Microsoft Detours is already lightweight though.
   //}

   bool IsExpectedBytesForLoop(void* addr, const byte* expected_bytes, const size_t size)
   {
      if (!addr) return false;
      
      for (size_t i = 0; i < size; i++)
         if (static_cast<byte*>(addr)[i] != expected_bytes[i])
            return false;
      
      return true;
   }

   bool PatchBytesMemcpy(void* addr, const byte* bytes, size_t size, const bool is_flush)
   {
      if (!addr) return false;
      
      DWORD oldProtect;
      VirtualProtect(addr, size, PAGE_EXECUTE_READWRITE, &oldProtect);
      memcpy(addr, bytes, size);
      VirtualProtect(addr, size, oldProtect, &oldProtect);
      
      if (is_flush) FlushInstructionCache(GetCurrentProcess(), addr, size);
      
      return true;
   }
   
   // void OnDLLMainAttachEarly(HMODULE hModule)
   // {
   //
   // }
   
   bool IsMenu()
   {
      SomeStructThatHasMenuFlag* obj = *ptr_menuFlagStruct;
      return obj ? obj->menuFlag : false;
   }

   bool IsPausedInPV()
   {
      return IsMenu() && *ptr_pvTimeSec() > 0.f;
   }

   bool IsMenuButNotPausedInPV()
   {
      return IsMenu() && *ptr_pvTimeSec() <= 0.f;
   }

   bool IsMenuAndNotUnpausedWhileInProgressPV()
   {
      bool is_menu = IsMenu();
      bool is_inprogress = *ptr_pvTimeSec() > 0.f;
      bool is_unfinished = *ptr_pvTimeTotalSec() > 0 && *ptr_pvTimeSec() < *ptr_pvTimeTotalSec();
      return is_menu && (!is_inprogress || !is_unfinished);
   }
}

namespace PVTracker
{
   uint32_t pv;
   
   void OnPresent()
   {
      if (pv != *MemoryHack::ptr_pvID())
      {
         pv = *MemoryHack::ptr_pvID();
         LogMessage(3, std::format("PVTracker: PV changed to {}", pv).c_str());
      }
   }
}

namespace TimerFromFPS
{
   #define TIMERFROMFPS_MODE 1 // 0 = FPS, 1 = 60/FPS

   struct TimerFromFPS
   {
      float remaining_sec = 0.f;
      float sec_at_init = 0.f;

      void StartSec(float sec)
      {
         remaining_sec = sec;
         sec_at_init = sec;
      }
      
      void StartMS(float ms)
      {
         StartSec(ms / 1000.f);
      }
      
      void Update()
      {
#if TIMERFROMFPS_MODE == 0
         float fps = *MemoryHack::ptr_FPS();
#else
         float sixty_over_fps = *MemoryHack::ptr_60OverFPS();
         float fps = 60.f / sixty_over_fps;
#endif
         remaining_sec -= 1.f / fps;
         if (remaining_sec < 0.f) remaining_sec = 0.f;
      }

      bool IsCompleted() const { return remaining_sec <= 0.f; }
      float GetRatioCompleted() const { return (sec_at_init - remaining_sec) / sec_at_init; }
   };
}

//namespace HighFPS // partial
//{
//   namespace Tracking
//   {
//      void OnCPUPassPreProc();
//      void OnCPUPassFinalizeFrame();
//      void OnCameraMatrixCalc();
//   }
//}

namespace RenderTracker // partial
{
   // Handles // // TODO: use const ID3D11Resource* instead of uint64_t for handles?
   ComPtr<ID3D11Resource> res_main_color; // rgba16f that forward lighting draws to // TODO: del and use tex 
   ComPtr<ID3D11Texture2D> res_main_color_tex;
   uint64_t res_main_color_handle = 0; // TODO: after changing resolution & if DoF, this false pos. be aware of DoF & take SRV3 of DoF Resolve for correct handle.
   uint2 res_main_color_size = {};
   bool IsResolutionRenderEqualsOutput() {return res_main_color_size.x == static_cast<uint>(cb_luma_global_settings.SwapchainSize.x) && res_main_color_size.y == static_cast<uint>(cb_luma_global_settings.SwapchainSize.y);}

   ComPtr<ID3D11Resource> res_main_depth; // depth buffer that forward lighting draws to // TODO: del and use tex 
   ComPtr<ID3D11Texture2D> res_main_depth_tex; // TODO: can be null after changing resolution, especially main menu where depth might not be used!
   ComPtr<ID3D11DepthStencilView> res_main_depth_dsv; // our newly created
   uint64_t res_main_depth_handle = 0;
   uint2 res_main_depth_size = {}; // should be same as color // TODO: del and use main color 

   // TODO: MLAA tex, as this is a free rgba16f!

   ComPtr<ID3D11Resource> res_main_ui; // rgba16f (orig rgba8) that ui draws to
   ComPtr<ID3D11Texture2D> res_main_ui_tex;
   uint64_t res_main_ui_handle = 0;
   uint2 res_main_ui_size = {}; // can be like 8px off from main

   void Reset_Handles()
   {
      res_main_color.reset(); res_main_color_tex.reset(); res_main_color_handle = 0;
      res_main_depth.reset(); res_main_depth_tex.reset(); res_main_depth_handle = 0;
      res_main_ui.reset(); res_main_ui_tex.reset(); res_main_ui_handle = 0;
      res_main_color_size = {0,0}; res_main_depth_size = {0,0}; res_main_ui_size = {0,0};
   }

   bool HasAllOriginalResources() { return res_main_color && res_main_depth && res_main_ui; }
   
   // State (reset on present) //
   uint32_t ps_prev;
   
   int draw_index = -1; // counts OnDrawOrDispatch() as index

   uint64_t last_cleared_rtv_res_handle = 0; // TODO: const ID3D11Resource*

   uint8_t count_main_color_clears = 0; // count of ClearRenderTargetView on main color
   uint8_t count_main_color_clears_draws_after = 0; // (exec first-most) count of OnDrawOrDispatch after last ClearRenderTargetView on main color

   // bool is_drawing_main_color_3d = false; // after SSS (resolved or skipped), then after bg sprites and whatnot.
   // bool is_drawing_main_color_3d_transparency = false;
   //
   // enum MainColorState : uint8_t
   // {
   //    MainColorState_Unknown,
   //    MainColorState_Cleared,
   //    MainColorState_DrawnTo,
   // };

   enum SSSState : uint8_t
   {
      SSSState_Unknown,
      SSSState_Setup,
      SSSState_Skipped,
      SSSState_Resolved,
   };
   SSSState sss_state = SSSState_Unknown; // if NPR, this is late at detecting. detects SSS of main color (ignores XSongPack prior)
   SSSState sss_state_imgui = sss_state;
   bool IsSSSResolvedOrSkipped() { return sss_state >= SSSState_Skipped; }
   bool IsSSSSetup() { return sss_state == SSSState_Setup; }
   bool IsSSSSkipped() { return sss_state == SSSState_Skipped; }
   bool IsSSSResolved() { return sss_state == SSSState_Resolved; }
   bool IsMainColorBeingOrHasBeenDrawnTo() { return IsSSSResolvedOrSkipped(); } // TODO: if needed, track exactly when it is used, since rn it's just after SSS. there could be DuplicateWorldReflections & BGSprites
   // bool IsMainColorBeingOrHasBeenDrawnToFor3D() { return is_drawing_main_color_3d; }
   // bool IsMainColorBeingOrHasBeenDrawnToFor3DTransparency() { return ; }
   
   bool is_drawn_to_swapchain = false; // when shader draws
   bool is_drawn_to_autoexposure0 = false; // when shader draws

   bool is_drawn_npr_contour = false; // because tonemap may not be NPR variant
   bool is_drawn_npr_contour_prev = false;
   bool IsDrawnNPRContourLastFrame() { return is_drawn_npr_contour_prev; }

   void Reset_State()
   {
      ps_prev = 0;
      draw_index = -1;
      count_main_color_clears = 0;
      count_main_color_clears_draws_after = 0;
      // is_drawing_main_color_3d = false;
      sss_state_imgui = sss_state;
      sss_state = SSSState_Unknown;
      is_drawn_to_swapchain = false;
      is_drawn_to_autoexposure0 = false;
      is_drawn_npr_contour_prev = is_drawn_npr_contour;
      is_drawn_npr_contour = false;
   }

   namespace Passes
   {
 //      /*
 //         Capture Start 0 0 ---
 //         rndpass_finalize_frame 2-4    ---
 //         rndpass_pre_proc 6-11    ---
 //         rndpass_render_all_pass::Caller::execute_pre3d 15-2890 1-195 ---
 //            pass_shadow 17-756 1-54 ---
 //               texproj 18    --- (no litproj rendered for this capture)
 //               `anonymous-namespace'::Impl::apply_esm_filter 651-677 47-48 ---
 //               `anonymous-namespace'::Impl::apply_esm_min_filter 679-708 49-51 ---
 //                  minimize 680-693    ---
 //                  erosion 695-707    ---
 //               `anonymous-namespace'::Impl::apply_no_filter_sub 710-723    ---
 //               `anonymous-namespace'::Impl::apply_blur_filter_sub 725-738    ---
 //               `anonymous-namespace'::Impl::apply_no_filter_sub 740-754    ---
 //            pass_ss_sss 760-1693 55-118 ---
 //               reflect 761-1228 55-86 --- (XSongPack HQ scene re-rendering)
 //            pass_reflect 1697-2884 119-195 --- (XSongPack hijacked, has DoF)
 //            pass_clear 2888    ---
 //         rndpass_render_all_pass::Caller::execute_3d 2893-4177 195-281 ---
 //            pass_pre_sprite 2895    --- (no BG Sprites rendered)
 //            (sun denotes start of transparency)
 //         rndpass_render_all_pass::Caller::execute_2d 4181-4606 281-331 ---
 //            pass_post_process 4183-4506 281-314 ---
 //               renderer::DOF3::apply_f2 4184-4252 281-286 ---
 //               PostProcess::tone_map 4439-4460    ---
 //                  (Misaki bloom/blur/LUT could go here)
 //               PostProcess::mlaa 4462-4494 311-313 ---
 //            pass_sprite 4510-4579 315-328 ---
 //            pass_adjust_screen 4583-4602 329-330 ---
 //         rndpass_post_proc 4608-4609    ---
 //         Present()
 //       */
 //      std::map<uint64_t, std::string> pass_to_name_map = // base to string
 //      {
 //         {0x0ca2128,"EffectRipple::Impl::draw_ripple_particles"},
 //         {0x0ca38e8,"`anonymous-namespace\'::Impl::apply_no_filter_sub"},
 //         {0x0ca38b0,"`anonymous-namespace\'::Impl::apply_blur_filter_sub"},
 //         {0x0ca3958,"`anonymous-namespace\'::Impl::apply_esm_filter"},
 //         {0x0ca3920,"`anonymous-namespace\'::Impl::apply_esm_min_filter"},
 //         {0x0ca3880,"minimize (ESM)"},
 //         {0x0ca3878,"erosion (ESM)"},
 //         {0x0ca8e70,"renderer::DOF3::apply_f2"},
 //         {0x0ca8e18,"renderer::DOF3::render_tiles"},
 //         {0x0ca8e38,"renderer::DOF3::downsample"},
 //         {0x0ca8dd0,"renderer::DOF3::apply_main_filter"},
 //         {0x0ca8df8,"renderer::DOF3::upsample"},
 //         {0x0ca9830,"PostProcess::tone_map"}, 
 //         {0x0ca9848,"PostProcess::mlaa"},
 //         {0x0ca8e58,"renderer::DOF3::apply"},
 //         {0x0ca9810,"upsample"}, // idk, prob for Final, when render res < output
 //         {0x0ca9820,"taa_or_blur"}, // photo mode TAA?
 //         {0x0cabcd0,"rndpass_pre_proc"},
 //         {0x0cabce8,"rndpass_post_proc"},
 //         {0x0cabc70,"rndpass_render_all_pass::Caller::execute_pre3d"},
 //         {0x0cabca0,"rndpass_render_all_pass::Caller::execute_3d"},
 //         {0x0cabe08,"rndpass_render_all_pass::Caller::execute_2d"},
 //         {0x0cabe38,"pass_shadow"},
 //         {0x0cabdf0,"texproj (pass_shadow subpass)"}, // litproj, SpotlightShadows
 //         {0x0cabdf8,"pass_ss_sss"},
 //         {0x0cabde0,"pass_reflect"}, 
 //         {0x0cabdc0,"pass_refract"}, // when is this used??
 //         {0x0cabd90,"pass_pre_process"},
 //         {0x0cabda8,"pass_clear"},
 //         {0x0cabd58,"pass_pre_sprite"},
 //         {0x0cabd68,"`anonymous-namespace\'::draw_npr_frame"},
 //         {0x0cabd28,"pass_show_vector"},
 //         {0x0cabd40,"pass_post_process"},
 //         {0x0cabd00,"pass_sprite"},
 //         {0x0cabd10,"pass_adjust_screen"},
 //         {0x0cabe48,"rndpass_finalize_frame"},

 //         // TODO: "reflect" XSongPack https://github.com/korenkonder/MMPlusMods/blob/master/src/XSongPack/render_manager.cpp#L56
 //         // TODO: Misaki new shadow pass or whatever??
 //      };
 //      const char* GetPassName(uint32_t pass)
 //      {
 //         auto it = pass_to_name_map.find(pass);
 //         if (it != pass_to_name_map.end()) return it->second.c_str();
 //         return "Unknown";
 //      }

 //      struct PassStack
 //      {
 //         #define PASS_STACK_SIZE 8
 //         uint32_t data[PASS_STACK_SIZE] = {};
 //         uint32_t i = 0;

 //         bool Push(uint32_t pass)
 //         {
 //            if (i >= PASS_STACK_SIZE) return false;
 //            data[i] = pass;
 //            i++;
 //            return true;
 //         }

 //         bool Pop()
 //         {
 //            if (i == 0) return false;
 //            i--;
 //            return true;
 //         }
 //         void Clear() { i = 0; }

 //         bool Empty() const { return i == 0; }
 //         uint8_t Count() const { return i; }
 //         
 //         uint32_t Top() const { return i > 0 ? data[i - 1] : 0; }
 //      };
 //      PassStack passes = {};

 //#if DEVELOPMENT
 //      bool is_stack_history_token = false;
 //      bool is_avoid_end = false;
 //      struct StackHistoryItem
 //      {
 //         uint32_t pass;
 //         uint32_t draw_index;
 //         bool IsPush() const { return pass > 0; }
 //      };
 //      struct PassHistory
 //      {
 //         #define PASS_HISTORY_SIZE 64
 //         StackHistoryItem data[PASS_HISTORY_SIZE] = {};
 //         
 //         uint8_t i = 0;
 //         uint8_t last_i = 0;
 //         
 //         void Add(uint32_t pass)
 //         {
 //            if (!is_stack_history_token) return;

 //            if (i >= PASS_HISTORY_SIZE) return;
 //            data[i] = {pass, static_cast<uint32_t>(GetCurrentThreadId())}; // TODO: AHHHHHHHHHHHHHHHHH need D3D11 hook
 //            i++;
 //         }

 //         void AddEnd()
 //         {
 //            if (is_avoid_end) return;
 //            Add(0);
 //         }
 //         
 //         void Clear()
 //         {
 //            if (!is_stack_history_token) return;
 //            // is_stack_history_token = false;
 //            
 //            last_i = i;
 //            i = 0;
 //         }

 //         const StackHistoryItem& Get(uint8_t index) const
 //         {
 //            return data[index];
 //         }
 //      };
 //      PassHistory passes_history = {};
 //#endif
 //      
 //      // +0x02c0480
 //      // void Renderer_BindPass(longlong *param_1, longlong pass_name)
 //      using BindPassFunction = void(__fastcall*)(uint64_t* idk, uint64_t pass_handle);
 //      BindPassFunction OriginalBindPass;
 //      void __fastcall BindPass(uint64_t* idk, uint64_t pass_name)
 //      {
 //         // offset is key
 //         uint32_t pass = static_cast<uint32_t>(pass_name - MemoryHack::base_game);
 //         
 //         // history
 //#if DEVELOPMENT
 //         passes_history.Add(pass);
 //#endif
 //         
 //         // // foreign?
 //         // [[unlikely]] if (!pass_to_name_map.contains(pass_name))
 //         // {
 //         //    auto pass_name_str = std::bit_cast<const char*>(pass_name);
 //         //    ASSERT(pass_name_str != nullptr);
 //         //    LogMessage(2, std::format("RenderTracker::PassTracker: BindPass() unknown pass {:x} \"{}\"", pass_name, pass_name_str).c_str());
 //         //    pass_to_name_map.insert({pass_name, pass_name_str});
 //         // }
 //         
 //         // push
 //         passes.Push(pass);
 //         
 //         OriginalBindPass(idk, pass_name);
 //      }

 //      // +0x02c0590
 //      // void Renderer_EndPass(undefined8 *param_1)
 //      using EndPassFunction = void(__fastcall*)(uint64_t* idk); // TODO: idk is prob device or main rendering struct with device
 //      EndPassFunction OriginalEndPass;
 //      void __fastcall EndPass(uint64_t* idk)
 //      {
 //         // history
 //#if DEVELOPMENT
 //         passes_history.AddEnd();
 //#endif
 //         
 //         // pop
 //         // ASSERT(!passes.Empty());
 //         passes.Pop();
 //         
 //         OriginalEndPass(idk);
 //      }

      void OnDLLMainAttachLate()
      {
          //// hook BindPass // TODO: hook/wrap D3D11
          //OriginalBindPass = reinterpret_cast<BindPassFunction>(MemoryHack::base_game + 0x02c0480);
          //if (!MemoryHack::HookDetour(reinterpret_cast<PVOID*>(&OriginalBindPass), reinterpret_cast<PVOID>(&BindPass), "BindPass")) // puts JMP at start of function
          //{
          //   MessageBoxA(nullptr, "FATAL! Failed to hook BindPass.", "Luma", MB_ICONERROR);
          //   std::exit(EXIT_FAILURE);
          //}
         
          //// hook EndPass
          //OriginalEndPass = reinterpret_cast<EndPassFunction>(MemoryHack::base_game + 0x02c0590);
          //if (!MemoryHack::HookDetour(reinterpret_cast<PVOID*>(&OriginalEndPass), reinterpret_cast<PVOID>(&EndPass), "EndPass"))
          //{
          //   MessageBoxA(nullptr, "FATAL! Failed to hook EndPass.", "Luma", MB_ICONERROR);
          //   std::exit(EXIT_FAILURE);
          //}
      }
      
      void OnPresent()
      {
 //#if DEVELOPMENT
 //         passes_history.Clear();
 //         // ASSERT_MSGF(passes.Count() <= 1, "RenderTracker::PassTracker: passes stack not empty on present! (size %d) (%X) (%s)", passes.i, passes.Top(), GetPassName(passes.Top()));
 //#endif
 //         passes.Clear();
      }

#if DEVELOPMENT
      void ImGuiHistory()
      {
          //ImGui::Checkbox("Capture", &is_stack_history_token);
          //ImGui::Checkbox("Avoid End", &is_avoid_end);
         
          //int depth = -1;
          //for (int i = 0; i < passes_history.last_i; i++)
          //{
          //   auto h = passes_history.Get(i);
          //   
          //   if (h.IsPush())
          //   {
          //      if (!is_avoid_end) depth++;
          //      for (int j = 0; j < depth; j++) {ImGui::Text("  "); ImGui::SameLine();}
          //      ImGui::BulletText("%s (%d)", GetPassName(h.pass), h.draw_index);
          //   }
          //   else
          //   {
          //      if (!is_avoid_end) depth--;
          //   }
          //}
      }
#endif
   }
}

namespace UserSettingsMisc
{
   bool is_draw_game_ui = true;
   uint8_t draw_game_ui_text = 1;
   bool is_skip_until_ui = false;
   
   bool imgui_readme_done = false;
   bool imgui_show_advanced = false;
   bool imgui_hide_cursor = false;
   
   bool is_gamma_correction_sync_paper_white = true;
}

namespace SwapchainInfo
{
   uint change_count = 0;
   float refresh_rate = 0;
   // uint2 size = {0, 0}; // just use device_data
}

namespace TonemapInfo
{
   int tonemapinfo_prev = 0;

   int FlagDrawnTonemap =     0x40000000; //1<<30
   // int FlagSprites =          0x20000000; //1<<29
   // int FlagComplex =          0x10000000; //1<<28
   int FlagDrawnFinal =       0x08000000; //1<<27
   // int FlagIsFMV =            0x04000000; //1<<26
   int FlagDrawnHPBarDelta =  0x02000000; //1<<25
   int IndexBitMask =         0x0000000F;
      
   int GetDefaultReset() { return 0; }
      
   int SetDrawnTonemapTrue(int v) { return v | FlagDrawnTonemap; }
   bool GetDrawnTonemap(int v) { return (v & FlagDrawnTonemap) > 0; }
      
   // int SetSpritesTrue(int v) { return v | FlagSprites; }
   // bool GetSprites(int v) { return (v & FlagSprites) > 0; }
   //       
   // int SetComplexTrue(int v) { return v | FlagComplex; }
   // bool GetComplex(int v) { return (v & FlagComplex) > 0; }

   int SetDrawnFinalTrue(int v) { return v | FlagDrawnFinal; }
   bool GetDrawnFinal(int v) { return (v & FlagDrawnFinal) > 0; }

   // int SetIsFMVTrue(int v) { return v | FlagIsFMV; }
   // bool GetIsFMV(int v) { return (v & FlagIsFMV) > 0; }

   int SetDrawnHPBarDeltaTrue(int v) { return v | FlagDrawnHPBarDelta; }
   bool GetDrawnHPBarDelta(int v) { return (v & FlagDrawnHPBarDelta) > 0; }
      
   int SetIndexAndDrawnTonemapTrue(int v, int i) { return v | FlagDrawnTonemap | (IndexBitMask & i); }
   int GetIndex(int v) { return v & IndexBitMask; }
   int GetIndexOnlyIfDrawn(int v) { return GetDrawnTonemap(v) ? v & IndexBitMask : -1; }

   bool GetIsDrawnTonemapOrFinal(int v) { return v & (FlagDrawnTonemap | FlagDrawnFinal); }
   bool GetIsDrawnTonemapButNotFinal(int v) { return v & FlagDrawnTonemap && !(v & FlagDrawnFinal); }

   bool GetIsPBRFromIndex(int i) { return i <= 4; } // TODO: don't use this! Use RenderTracker::IsDrawnNPRContourLastFrame() instead
   
   const char* const TonemapDebugInfo[] = {
      "Complex", //0
      "Complex, BGSprites", //1
      "Complex", //2
      "Complex, BGSprites", //3
      "Complex, BGSprites", //4
      "Toon", //5
      "Toon", //6
      "Toon, BGSprites", //7
      "Toon, BGSprites", //8
      "Toon", //9
      "Toon, BGSprites (Customization)", //10
   };
}

namespace OutputHandling
{
   constexpr const char* Luma_MegaMix_ToSwapchain = "Luma_MegaMix_ToSwapchain"; // file name & shader variant
   
   constexpr const char* flag_10 = "Luma_Output10";
   constexpr const char* flag_8 = "Luma_Output8";
   bool HasFlag10()
   {
      static int8_t cached = -1;
      [[unlikely]] if (cached == -1) cached = std::filesystem::exists(flag_10) ? 1 : 0;
      return cached == 1;
   }
   bool HasFlag8()
   {
      static int8_t cached = -1;
      [[unlikely]] if (cached == -1) cached = std::filesystem::exists(flag_8) ? 1 : 0;
      return cached == 1;
   }
   bool ChangeFlag8(bool write) // ret: is success
   {
      std::error_code ec;
      if (write)
      {
         if (!std::filesystem::exists(flag_8, ec))
         {
            auto of = std::ofstream{flag_8};
            of.close();
         }
      }
      else
      {
         std::filesystem::remove(flag_8, ec);
      }
      return ec.value() == 0;
   }

   bool IsSCRGB() { return swapchain_upgrade_type == SwapchainUpgradeType::scRGB; }
   bool IsHDR10() { return swapchain_upgrade_type == SwapchainUpgradeType::HDR10; }
   bool IsSDR8bit() { return swapchain_upgrade_type == SwapchainUpgradeType::None; }

   void OnDLLMainAttachEarly()
   {
      // scRGB rgba16f
      swapchain_upgrade_type         = SwapchainUpgradeType::scRGB;
      swapchain_format_upgrade_type  = TextureFormatUpgradesType::AllowedEnabled;

      // SDR rgba8
      if (HasFlag8())
      {
         swapchain_upgrade_type         = SwapchainUpgradeType::None;
         swapchain_format_upgrade_type  = TextureFormatUpgradesType::None;
      }
      // HDR10 rgb10a2
      else if (HasFlag10() || !DEVELOPMENT)
      {
         swapchain_upgrade_type         = SwapchainUpgradeType::HDR10;
         swapchain_format_upgrade_type  = TextureFormatUpgradesType::AllowedEnabled;
      }
   }
   
   void OnInit()
   {
      // Luma_ToSwapchain
      auto def_val = "0";
      if (IsHDR10()) def_val = "1";
      else if (IsSDR8bit()) def_val = "2";
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ToSwapchain), ShaderDefinition{Luma_MegaMix_ToSwapchain, D3D11_SHVER_PIXEL_SHADER, nullptr, "main", {{"CUSTOM_TOSWAPCHAIN", def_val}}});

      // Native Shaders: Display Composition replacement (for PUBLISHING, breaks DEVELOPMENT debug draw)
      if (!IsSCRGB())
      {
         ASSERT_ONCE_MSG(!DEVELOPMENT && !TEST, "Display Composition replaced in DEVELOPMENT. Debug will not work.");
         native_shaders_definitions.erase(CompileTimeStringHash("Display Composition"));
         native_shaders_definitions.emplace(CompileTimeStringHash("Display Composition"), ShaderDefinition{"Luma_MegaMix_DisplayComposition", D3D11_SHVER_PIXEL_SHADER});
      }
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      // gatekeep: not ps
      if (ps != 0xA200B172) return DrawOrDispatchOverrideType::None;

      // gatekeep: RTV not backbuffer/swapchain
      if (!TonemapInfo::GetIsDrawnTonemapOrFinal(cb_luma_global_settings.GameSettings.TonemapInfo))
      {
         // get RTV RES Handle
         ComPtr<ID3D11RenderTargetView> rtv;
         native_device_context->OMGetRenderTargets(1, rtv.put(), nullptr);
         ComPtr<ID3D11Resource> res;
         rtv->GetResource(res.put());

         // set contains
         if (!device_data.back_buffers.contains(res.get())) return DrawOrDispatchOverrideType::None;
      }
      // (otherwise, it's guaranteed after final)

      // set PS to Luma_Swapchain
      native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_ToSwapchain)).get(), nullptr, 0);

      return DrawOrDispatchOverrideType::None;
   }
}

namespace ShaderHashesLists
{
   constexpr uint32_t DepthOfField0 = 0x83AE9A79; //uses depth to create mask
   constexpr uint32_t DepthOfField1 = 0x8814AF0D; //edits blur mask to expand edges?
   constexpr uint32_t DepthOfField2 = 0x043F4B65; //downsamples color using mask to determine blur (sample offset) amount + obvious mask for camera near/far blur
   constexpr uint32_t DepthOfField3 = 0x7D2DE42C; //more downsampling + blur using mask
   constexpr uint32_t DepthOfField4 = 0xD7064E88; //final combine back to native using all prior
   const std::unordered_set<uint32_t> DepthOfFieldShaders = { DepthOfField0, DepthOfField1, DepthOfField2, DepthOfField3, DepthOfField4 };
   constexpr uint32_t Downsample0 = 0x68722F15; //Generic downsample for bloom and autoexposure
   constexpr uint32_t Downsample1 = 0x7B4E4533; //downsample all the way down to near 1x1 for autoexposure
   constexpr uint32_t AutoExposure0 = 0xA58C1868; //auto exposure ring buffer write 
   constexpr uint32_t AutoExposure1 = 0xDF1AC023; //sample each ring buffer to compute avg (output is used by CPU to set cb value for tonemap v3.y)
   constexpr uint32_t SSSSetup0 = 0x93881580; // (aka sss_skina_ps)
   constexpr uint32_t SSSSetup1 = 0xCF8047E0; // (aka sss_skinas_ps)
   bool IsSSSSetupShader(uint32_t ps) { return ps == SSSSetup0 || ps == SSSSetup1; }
   constexpr uint32_t WaterWavesNormals0 = 0xE83D0A67;
   constexpr uint32_t GlassEyes = 0xDFD687E0; // (aka glass_eye_ps & glass_eyes_ps, 2 because paired VS can be diff)
   constexpr uint32_t NPRContourEdgesNonSSS = 0xD3B7A039; // after 3D is rendered
   constexpr uint32_t NPRContourEdgesSSS = 0x8E7027B5; // paired with SSS
   constexpr uint32_t NPRContourResolve = 0x86E4A609; // after 3D is rendered
   constexpr uint32_t Blur4Tap = 0x4E2A88FE;
   constexpr uint32_t CopyWithMultiplier = 0x58A712B5;
   
   const std::unordered_map<uint32_t, uint8_t> Tonemaps = {
      { 0x7CFCDF1A, 0  }, //complex
      { 0x6047C5DE, 1  }, //complex sprite
      { 0x8CAB805E, 2  }, //complex (un-witnessed)
      { 0x87371E76, 3  }, //complex sprites (un-witnessed)
      { 0xB3273DF8, 4  }, //complex sprites (un-witnessed)
      { 0x55660220, 5  }, //fast
      { 0x29307B56, 6  }, //fast (un-witnessed)
      { 0x5A8C281C, 7  }, //fast sprites (un-witnessed)
      { 0xCBB08175, 8  }, //fast sprites 
      { 0xD4CB36EE, 9  }, //fast (un-witnessed)
      { 0xF6BEC634, 10 }, //fast sprites (in customization)
   };
   
   constexpr uint32_t Final = 0x56443BE9;
   constexpr uint32_t FinalMagnify = 0xFF4E2010; // magnify_diff2 
   constexpr uint32_t Mov = 0x62D69253;
   constexpr uint32_t UISpritesHPBarDelta = 0xD0162389;
   constexpr uint32_t UISpritesText = 0x7F6C8EC7;
   constexpr uint32_t ToSwapchain = 0xA200B172;

#if DEVELOPMENT
   void ForcedShaderNamesReadCSV()
   {
      constexpr const char* csv_name = "MegaMix_ForcedShaderNames.csv";
      auto path_csv = GetShadersRootPath().append(Globals::GAME_NAME).append(csv_name);
      if (!std::filesystem::exists(path_csv)) return;
         
      // open reader
      auto file = std::ifstream(path_csv);
      if (!file.is_open()) return;

      // while next line
      std::string line;
      std::getline(file, line); // skip header
      while (std::getline(file, line))
      {
         // hash, name count, names
         // e.g. "0xC43756B7,3,stage_blinnas_vs stage_blinnpas_vs stage_blinns_vs"
         std::istringstream line_stream(line);

         // read hash
         std::string hash_str;
         if (!std::getline(line_stream, hash_str, ',')) continue;
         uint32_t hash = std::stoul(hash_str, nullptr, 16);

         // read name count
         std::string name_count_str;
         if (!std::getline(line_stream, name_count_str, ',')) continue;
         int name_count = std::stoi(name_count_str);

         // read names
         std::string names_str;
         if (!std::getline(line_stream, names_str)) continue;
         std::string names_cstr = names_str.c_str();

         // if count > 0, append count as prefix
         // if (name_count > 0)
         {
            names_cstr = "[" + std::to_string(name_count) + "] " + names_str;
         }

         // emplace
         forced_shader_names.emplace(hash, names_cstr.c_str());
      }

      // clean
      file.close();
   }
#endif

   void OnInit()
   {
#if DEVELOPMENT
      ForcedShaderNamesReadCSV();
#endif
   }

   void OnDrawOrDispatch(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t vs, uint32_t ps, uint32_t cs)
   {
#if DEVELOPMENT
      [[unlikely]] if (vs != 0 && !forced_shader_names.contains(vs))
      {
         ASSERT_MSG(false, "ShaderValidation: Foreign VS detected!");
         LogMessage(1, std::format("ShaderValidation: Foreign VS detected! Hash: 0x{:08X}", vs).c_str());
         forced_shader_names.emplace(vs, "Unknown VS");
      }

      [[unlikely]] if (ps != 0 && !forced_shader_names.contains(ps))
      {
         ASSERT_MSG(false, "ShaderValidation: Foreign PS detected!");
         LogMessage(1, std::format("ShaderValidation: Foreign PS detected! Hash: 0x{:08X}", ps).c_str());
         forced_shader_names.emplace(ps, "Unknown PS");
      }

      [[unlikely]] if (cs != 0)
      {
         ASSERT_MSG(false, "ShaderValidation: Foreign CS detected!");
         LogMessage(1, std::format("ShaderValidation: Foreign CS detected! Hash: 0x{:08X}", cs).c_str());
         forced_shader_names.emplace(cs, "Unknown CS");
      }
#endif
   }
}

namespace ShaderDefineInfo
{
   constexpr uint32_t SWAPCHAIN_TEST_USER_PEAK          = char_ptr_crc32("SWAPCHAIN_TEST_USER_PEAK");
   constexpr uint32_t CUSTOM_TONEMAP_SCALING            = char_ptr_crc32("CUSTOM_TONEMAP_SCALING");
   constexpr uint32_t CUSTOM_TONEMAP_CLAMP              = char_ptr_crc32("CUSTOM_TONEMAP_CLAMP");
   constexpr uint32_t CUSTOM_CLAMP_PEAK                 = char_ptr_crc32("CUSTOM_CLAMP_PEAK");
   constexpr uint32_t CUSTOM_HDTVREC709                 = char_ptr_crc32("CUSTOM_HDTVREC709");
   constexpr uint32_t CUSTOM_FAKEBT2020                 = char_ptr_crc32("CUSTOM_FAKEBT2020");
   constexpr uint32_t CUSTOM_PCC_QUALITY                = char_ptr_crc32("CUSTOM_PCC_QUALITY");
   constexpr uint32_t CUSTOM_COLORGRADE                 = char_ptr_crc32("CUSTOM_COLORGRADE");
   constexpr uint32_t CUSTOM_COLORGRADE_SATORDER        = char_ptr_crc32("CUSTOM_COLORGRADE_SATORDER");
   constexpr uint32_t CUSTOM_UPSCALE_TOON               = char_ptr_crc32("CUSTOM_UPSCALE_TOON");
   constexpr uint32_t CUSTOM_GAMMA_CORRECTION_MODE      = char_ptr_crc32("CUSTOM_GAMMA_CORRECTION_MODE");
   constexpr uint32_t CUSTOM_GAMMACORRECT22             = char_ptr_crc32("CUSTOM_GAMMACORRECT22");
   constexpr uint32_t CUSTOM_TESTBGSPRITES              = char_ptr_crc32("CUSTOM_TESTBGSPRITES");
   constexpr uint32_t CUSTOM_UPGRADE_DEBUG              = char_ptr_crc32("CUSTOM_UPGRADE_DEBUG");
   constexpr uint32_t CUSTOM_PROGRESSBAR                = char_ptr_crc32("CUSTOM_PROGRESSBAR");
   constexpr uint32_t CUSTOM_TONEMAP_IDENTIFY           = char_ptr_crc32("CUSTOM_TONEMAP_IDENTIFY");
   constexpr uint32_t CUSTOM_SDR                        = char_ptr_crc32("CUSTOM_SDR");
   constexpr uint32_t CUSTOM_PERCHANNELLUMAEMULATE      = char_ptr_crc32("CUSTOM_PERCHANNELLUMAEMULATE");
   constexpr uint32_t CUSTOM_BLOOM_THRESHOLD            = char_ptr_crc32("CUSTOM_BLOOM_THRESHOLD");
   constexpr uint32_t XEGTAO_SLICECOUNT                 = char_ptr_crc32("XEGTAO_SLICECOUNT");
   constexpr uint32_t XEGTAO_STEPSPERSLICE              = char_ptr_crc32("XEGTAO_STEPSPERSLICE");
   constexpr uint32_t XEGTAO_HALFRES                    = char_ptr_crc32("XEGTAO_HALFRES");
   constexpr uint32_t XEGTAO_NOISE                      = char_ptr_crc32("XEGTAO_NOISE");
   constexpr uint32_t XEGTAO_NORMALSMOOTH_QUALITY       = char_ptr_crc32("XEGTAO_NORMALSMOOTH_QUALITY");
   constexpr uint32_t XEGTAO_CHECKBOARD                 = char_ptr_crc32("XEGTAO_CHECKBOARD");
   constexpr uint32_t XEGTAO_UPSAMPLE                   = char_ptr_crc32("XEGTAO_UPSAMPLE");
   constexpr uint32_t XEGTAO_THREADS_AO                 = char_ptr_crc32("XEGTAO_THREADS_AO");
   constexpr uint32_t XEGTAO_VB                         = char_ptr_crc32("XEGTAO_VB");
   constexpr uint32_t XEGTAO_VCS                        = char_ptr_crc32("XEGTAO_VCS");
   constexpr uint32_t XEGTAO_EDGEHQNORMALS              = char_ptr_crc32("XEGTAO_EDGEHQNORMALS");
   constexpr uint32_t CUSTOM_PS4BLUR                    = char_ptr_crc32("CUSTOM_PS4BLUR");
   constexpr uint32_t CUSTOM_HDRTONEMAPONSDR            = char_ptr_crc32("CUSTOM_HDRTONEMAPONSDR");
   constexpr uint32_t CUSTOM_SSAA_FILTER                = char_ptr_crc32("CUSTOM_SSAA_FILTER");
   constexpr uint32_t CUSTOM_ESM_DEPTH_NEW_SIZE         = char_ptr_crc32("CUSTOM_ESM_DEPTH_NEW_SIZE");
   constexpr uint32_t CUSTOM_ESM_DEPTH_FILTERREDUCE     = char_ptr_crc32("CUSTOM_ESM_DEPTH_FILTERREDUCE");
   constexpr uint32_t CUSTOM_ESM_DEPTH_SIGMAINCREASE    = char_ptr_crc32("CUSTOM_ESM_DEPTH_SIGMAINCREASE");
   constexpr uint32_t CUSTOM_ESM_COLOR_SIGMA            = char_ptr_crc32("CUSTOM_ESM_COLOR_SIGMA");
   constexpr uint32_t CUSTOM_DWR_SIGMA                  = char_ptr_crc32("CUSTOM_DWR_SIGMA");
   constexpr uint32_t CUSTOM_SSS_HQBLUR                 = char_ptr_crc32("CUSTOM_SSS_HQBLUR");
   constexpr uint32_t CUSTOM_SSS_EYEDODGE               = char_ptr_crc32("CUSTOM_SSS_EYEDODGE");
   constexpr uint32_t CUSTOM_SEPARABLEUI                = char_ptr_crc32("CUSTOM_SEPARABLEUI");
   constexpr uint32_t CUSTOM_MSAA                       = char_ptr_crc32("CUSTOM_MSAA");
   constexpr uint32_t CUSTOM_DOF_LUMAWEIGHTS            = char_ptr_crc32("CUSTOM_DOF_LUMAWEIGHTS");
   constexpr uint32_t CUSTOM_DOF_CURVEPROFILE           = char_ptr_crc32("CUSTOM_DOF_CURVEPROFILE");
   constexpr uint32_t CUSTOM_RCAS                       = char_ptr_crc32("CUSTOM_RCAS");
   constexpr uint32_t CUSTOM_TONEMAP_BLOWOUTCURVE       = char_ptr_crc32("CUSTOM_TONEMAP_BLOWOUTCURVE"); 

   void OnInit()
   {
      std::vector<ShaderDefineData> game_shader_defines_data = {
         {"SWAPCHAIN_TEST_USER_PEAK", '0', true, false, "Show a simple white rectangle peak test.", 1},
         {"CUSTOM_SDR", '0', true, false, "SDR path.", 1},
         {"CUSTOM_TONEMAP_SCALING", '0', true, false, "HDR tonemap scaling.\n0 - Luminance (natural)\n1 - Max-Channel (saturation preserve)", 1},
         {"CUSTOM_TONEMAP_CLAMP", '1', true, false, "(Only if CUSTOM_TONEMAP_SCALING is luminance scaled.)\nClamp overshoot from luma scaled HDR tonemap.\n0 - Unclamped (up to display).\n1 - Per channel clamp (blows out).\n2 - Scale down by max channel (sat preserving).", 2},
         {"CUSTOM_TONEMAP_BLOWOUTCURVE", '1', true, false, "Hue shift & white path profile.", 1},
         {"CUSTOM_HDRTONEMAPONSDR", '0', true, false, "Use new HDR tonemapping in SDR path.", 1},
         {"CUSTOM_CLAMP_PEAK", '1', true, false, "Clamp the absolute final color.\n0 - Unclamped (up to display).\n1 - Per channel clamp (blows out).\n2 - Scale down by max channel (sat preserving).\n3 - Per channel rolloff slightly above peak (blows out).", 3},
         {"CUSTOM_GAMMA_CORRECTION_MODE", '0', true, false, "0 - Per-Channel.\n1 - Perceptual.", 1},
         {"CUSTOM_FAKEBT2020", '0', true, false, "Encode BT2020 before gamma decode to push colors out to wcg.", 1},
         {"CUSTOM_PCC_QUALITY", '0', true, false, "Quality of Per-CHannel Blowout blending.", 1},
         {"CUSTOM_COLORGRADE", '0', true, false, "Enable HDR luminance color grading.", 2},
         {"CUSTOM_COLORGRADE_SATORDER", '0', true, false, "Enable HDR global saturation slider.\n0 - Off\n1 - BT709 Before UI\n2 - BT2020 After UI", 2},
         {"CUSTOM_HDTVREC709", '0', true, false, "Decode color and swapchain to HDTV rec.709, like PS4's display output.", 1},
         {"CUSTOM_GAMMACORRECT22", '1', true, false, "Enable Gamma Correction 2.2 for OS and displays missing it.", 1},
         {"CUSTOM_PROGRESSBAR", '0', true, false, "Play head progress bar.", 2},
         {"CUSTOM_PS4BLUR", '0', true, false, "PS4 frame blur / ghosting.", 4},
         {"CUSTOM_BLOOM_THRESHOLD", '0', true, false, "Bloom threshold mode.", 4},
         {"CUSTOM_SSAA_FILTER", '0', true, false, "SSAA downsample filter", 4},
         {"CUSTOM_ESM_DEPTH_NEW_SIZE", '0', true, false, "Reduce shadow map gaussian blur steps.", 9},
         {"CUSTOM_ESM_DEPTH_FILTERREDUCE", '0', true, false, "Reduce shadow map gaussian blur steps.", 9},
         {"CUSTOM_ESM_DEPTH_SIGMAINCREASE", '0', true, false, "Reduce shadow map gaussian blur steps.", 9},
         {"CUSTOM_ESM_COLOR_SIGMA", '4', true, false, "Reduce shadow map gaussian blur steps.", 9},
         {"CUSTOM_DWR_SIGMA", '4', true, false, "Duplicate World Reflections sigma.", 9},
         {"CUSTOM_SSS_HQBLUR", '0', true, false, "Increase SSS blur taps.", 2},
         {"CUSTOM_SSS_EYEDODGE", '0', true, false, "Eyes won't use SSS resolve results.", 1},
         {"CUSTOM_PERCHANNELLUMAEMULATE", '1', true, false, "Emulate luminance loss from LDR per-channel tonemapping on single channel bright colors.", 1},
         {"XEGTAO_SLICECOUNT", '1', true, false, "XeGTAO samples.", 6},
         {"XEGTAO_STEPSPERSLICE", '0', true, false, "XeGTAO samples.", 2},
         {"XEGTAO_HALFRES", '1', true, false, "XeGTAO half resolution.", 1},
         {"XEGTAO_NOISE", '4', true, false, "XeGTAO moving noise.", 9},
         {"XEGTAO_NORMALSMOOTH_QUALITY", '1', true, false, "XeGTAO smooth normals quality.", 2},
         {"XEGTAO_CHECKBOARD", '0', true, false, "XeGTAO checkerboard rendering.", 2},
         {"XEGTAO_UPSAMPLE", '1', true, false, "XeGTAO Joint Bilateral Upsample.", 1},
         {"XEGTAO_THREADS_AO", '1', true, false, "XeGTAO compute shader thread groups.", 1},
         {"XEGTAO_VB", '1', true, false, "XeGTAO Visibility Bitmask", 1},
         {"XEGTAO_VCS", '1', true, false, "XeGTAO View Centered Slices", 1},
         {"XEGTAO_EDGEHQNORMALS", '1', true, false, "XeGTAO Edge HQ Normals", 1},
         {"CUSTOM_SEPARABLEUI", '0', true, false, "UI draws to a separate tex.", 1},
         {"CUSTOM_TESTBGSPRITES", '0', true, false, "Test BG Sprites layering.", 2},
         {"CUSTOM_TONEMAP_IDENTIFY", '0', true, false, "Draw binary representation of tonemap uber variant number.", 1},
         {"CUSTOM_UPGRADE_DEBUG", '0', true, false, "Show inputs into UpgradeToneMap().", 5},
         {"CUSTOM_MSAA", '0', true, false, "MSAA render target for main color.", 5},
         {"CUSTOM_DOF_LUMAWEIGHTS", '1', true, false, "Depth of Field use pixel's luminance for anti-flicker.", 5},
         {"CUSTOM_DOF_CURVEPROFILE", '0', true, false, "Depth of Field Circle of Confusion curve.", 5},
         {"CUSTOM_RCAS", '0', true, false, "Sharpening.", 1},
      };
      shader_defines_data.append_range(game_shader_defines_data);
      auto_recompile_defines = true; //force
      ASSERT_MSG(shader_defines_data.size() < MAX_SHADER_DEFINES, "Too many shader defines!");
      
      // Default built-in
      GetShaderDefineData(POST_PROCESS_SPACE_TYPE_HASH).SetDefaultValue('1'); GetShaderDefineData(POST_PROCESS_SPACE_TYPE_HASH).SetValue('1'); GetShaderDefineData(GAMMA_CORRECTION_TYPE_HASH).SetValueFixed(true);
      GetShaderDefineData(EARLY_DISPLAY_ENCODING_HASH).SetDefaultValue('0'); GetShaderDefineData(EARLY_DISPLAY_ENCODING_HASH).SetValue('0'); GetShaderDefineData(EARLY_DISPLAY_ENCODING_HASH).SetValueFixed(true);
      GetShaderDefineData(VANILLA_ENCODING_TYPE_HASH).SetDefaultValue('0'); GetShaderDefineData(VANILLA_ENCODING_TYPE_HASH).SetValue('0'); GetShaderDefineData(VANILLA_ENCODING_TYPE_HASH).SetValueFixed(true);
      GetShaderDefineData(GAMMA_CORRECTION_TYPE_HASH).SetDefaultValue('0'); GetShaderDefineData(GAMMA_CORRECTION_TYPE_HASH).SetValue('0'); GetShaderDefineData(GAMMA_CORRECTION_TYPE_HASH).SetValueFixed(true);
      GetShaderDefineData(UI_DRAW_TYPE_HASH).SetDefaultValue('2'); GetShaderDefineData(UI_DRAW_TYPE_HASH).SetValue('2'); GetShaderDefineData(UI_DRAW_TYPE_HASH).SetValueFixed(true);
   }

   char InvertCharBool(char b)
   {
      return b == '0' ? '1' : '0'; 
   }
   
   int Get(uint32_t p)
   {
      auto* d = &GetShaderDefineData(p);
      return d->editable_data.value[0] - '0';
   }

   bool GetB(uint32_t p)
   {
      return Get(p) > 0;
   }

   void Set(uint32_t p, char c)
   {
      auto* d = &GetShaderDefineData(p);
      if (d->editable_data.value[0] == c) return;
      d->SetValue(c);
      defines_need_recompilation = true;
   }
   
   void Set(uint32_t p, int i)
   {
      auto* d = &GetShaderDefineData(p);
      char c = static_cast<char>(i + '0');
      if (d->editable_data.value[0] == c) return;
      d->SetValue(c);
      defines_need_recompilation = true;
   }

   void Set(uint32_t p, bool b)
   {
      Set(p, b ? '1' : '0');
   }

   void ToggleBool(uint32_t p)
   {
      auto* d = &GetShaderDefineData(p);
      d->SetValue(InvertCharBool(d->editable_data.value[0]));
      defines_need_recompilation = true;
   }

   void UIResetButton(uint32_t p)
   {
      auto* d = &GetShaderDefineData(p);
      if (d->editable_data.value[0] != d->default_data.value[0]) {
         int id = static_cast<int>(reinterpret_cast<uintptr_t>(d));
         ImGui::PushID(id);
         ImGui::SameLine();
         if (ImGui::SmallButton(ICON_FK_UNDO))
         {
            d->Reset();
            defines_need_recompilation = true;
         }
         ImGui::PopID();
      }
   }

   bool UIToggleCheckmark(uint32_t d, const char* label, const char* tooltip, bool is_show_reset = true)
   {
      bool def = GetB(d);
      
      ImGui::PushID(std::string(label).append("_").append(std::to_string(d)).c_str());
      bool c = ImGui::Checkbox(label, &def);
      ImGui::PopID();

      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip(tooltip);
      
      if (c) ToggleBool(d);
      
      if (is_show_reset) UIResetButton(d);
      return def;
   }
      
   int UIDropDown(uint32_t d, const char* label, const char* const items[], const char* tooltip, bool is_show_reset = true)
   {
      int def = Get(d);
      bool c = ImGui::Combo(label, &def, items, IM_ARRAYSIZE(items));
      if (c) Set(d, def);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip(tooltip);
      if (is_show_reset) UIResetButton(d);
      return def;
   }

   // Overload: pass items inline as braced args, e.g. {"A", "B", "C"}
   int UIDropDown(uint32_t d, const char* label, std::initializer_list<const char*> items_list, const char* tooltip, bool is_show_reset = true)
   {
      std::vector<const char*> items(items_list);
      int def = Get(d);
      bool c = ImGui::Combo(label, &def, items.data(), static_cast<int>(items.size()));
      if (c) Set(d, def);
      if (tooltip && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip(tooltip);
      if (is_show_reset) UIResetButton(d);
      return def;
   }
}

namespace CachedCB
{
   constexpr const char* reshadesave_expected_max = "CachedCBExpectedMax";
   constexpr float expected_max_def = 1;
   float expected_max = expected_max_def;

   float Encode_sRGB(float x)
   {
      return x <= 0.0031308f ? x * 12.92f : 1.055f * powf(x, 1.f / 2.4f) - 0.055f;
   }

   float Decode_sRGB(float x)
   {
      return x <= 0.04045f ? x / 12.92f : powf((x + 0.055f) / 1.055f, 2.4f);
   }

   float Encode_Rec709(float x)
   {
      return 0.0179999992f >= x ? 4.5f * x : 1.09899998f * powf(x, 0.449999988f) - 0.0989999995f;
   }

   float Decode_Rec709(float x)
   {
      return 0.0810000002f >= x ? 0.222222224f * x : powf(0.909918129f * (0.0989999995f + x), 2.22222233f);
   }

   float Rec709Correction(float x)
   {
      x = Encode_sRGB(x);
      x = Decode_Rec709(x);
      return x;
   }
   
   float CalcWhiteClip(float p, float pw, float em)
   {
      // complete fudge to counteract gamma decoded https://www.desmos.com/calculator/arqzmss1j2
      //y = 30.18209\cdot21.11213 ^ { x }
      float x = Nits::GetStops(p, pw);
      float y = 30.18209f * powf(21.11213f, x);
      y = max(37.8238196518f, y);
      return y * em;
   }

   float CalcPeak(float p, float pw, bool rec709)
   {
      p /= pw;
      if (rec709) p = Rec709Correction(p);
      return p;
   }

   float CalcIntScaling(float spw, float uipw, bool rec709)
   {
      float is = spw / uipw;
      if (rec709) is = Rec709Correction(is);
      return is;
   }

   void OnPresent(const bool force_dirty = false) // Update loop
   {
      // changed?
      bool is_rec709 = ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_HDTVREC709);
      
      static float peak_prev = 0;
      static float paper_prev = 0;
      static float ui_paper_prev = 0;
      static float expected_max_prev = 0;
      static bool is_rec709_prev = false;

      [[unlikely]]
      if (force_dirty || 
         cb_luma_global_settings.ScenePeakWhite != peak_prev ||
         cb_luma_global_settings.ScenePaperWhite != paper_prev ||
         cb_luma_global_settings.UIPaperWhite != ui_paper_prev ||
          expected_max != expected_max_prev ||
         is_rec709 != is_rec709_prev)
      {
         peak_prev = cb_luma_global_settings.ScenePeakWhite;
         paper_prev = cb_luma_global_settings.ScenePaperWhite;
         expected_max_prev = expected_max;
         ui_paper_prev = cb_luma_global_settings.UIPaperWhite;
         is_rec709_prev = is_rec709;

         // update
         cb_luma_global_settings.GameSettings.TonemapperPeakCached = CalcPeak(cb_luma_global_settings.ScenePeakWhite, cb_luma_global_settings.ScenePaperWhite, is_rec709);
         cb_luma_global_settings.GameSettings.TonemapperMaxExpectedCached = CalcWhiteClip(cb_luma_global_settings.ScenePeakWhite, cb_luma_global_settings.ScenePaperWhite, expected_max);
         cb_luma_global_settings.GameSettings.IntermediateScalingCached = CalcIntScaling(cb_luma_global_settings.ScenePaperWhite, cb_luma_global_settings.UIPaperWhite, is_rec709);

         // log
         // if (DEVELOPMENT) LogMessage(3, std::format("CachedCB: Peak: {}, Paper: {}, UI Paper: {}, WhiteClip: {}, Rec709: {}",
         //    cb_luma_global_settings.GameSettings.TonemapperPeakCached,
         //    cb_luma_global_settings.GameSettings.TonemapperMaxExpectedCached,
         //    cb_luma_global_settings.GameSettings.IntermediateScalingCached,
         //    expected_max,
         //    is_rec709).c_str());
      }
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_expected_max, expected_max);
      if (cb_luma_global_settings.DisplayMode == DisplayModeType::SDR) // Luma doesnt exec until later, so do it ourselves
      {
         cb_luma_global_settings.ScenePeakWhite = 80.f;
         cb_luma_global_settings.ScenePaperWhite = 80.f;
      }
      OnPresent(true); // force update
   }
}

namespace Camera
{   
   namespace Jitter
   {
      enum Mode
      {
         Off,
         SMAAT2X,
         Halton8,
         Halton64,
      };
      Mode mode = Off;
      constexpr const char* reshadesave_mode = "CameraJitterMode";

      bool only_while_paused = false;
      constexpr const char* reshadesave_only_while_paused = "CameraJitterOnlyWhilePaused";
      
      float2 curr_ndc = {};
      float2 curr_raw = {};
      bool curr_valid = false;

      void CalculateSet()
      {
         constexpr float2 smaat2x_offsets[2] = { {0.25f, 0.25f}, {-0.25f, -0.25f} };
         constexpr float2 halton64_offsets[64] = {
            {SR::HaltonSequence( 0, 2), SR::HaltonSequence( 0, 3)},
            {SR::HaltonSequence( 1, 2), SR::HaltonSequence( 1, 3)},
            {SR::HaltonSequence( 2, 2), SR::HaltonSequence( 2, 3)},
            {SR::HaltonSequence( 3, 2), SR::HaltonSequence( 3, 3)},
            {SR::HaltonSequence( 4, 2), SR::HaltonSequence( 4, 3)},
            {SR::HaltonSequence( 5, 2), SR::HaltonSequence( 5, 3)},
            {SR::HaltonSequence( 6, 2), SR::HaltonSequence( 6, 3)},
            {SR::HaltonSequence( 7, 2), SR::HaltonSequence( 7, 3)},
            {SR::HaltonSequence( 8, 2), SR::HaltonSequence( 8, 3)},
            {SR::HaltonSequence( 9, 2), SR::HaltonSequence( 9, 3)},
            {SR::HaltonSequence(10, 2), SR::HaltonSequence(10, 3)},
            {SR::HaltonSequence(11, 2), SR::HaltonSequence(11, 3)},
            {SR::HaltonSequence(12, 2), SR::HaltonSequence(12, 3)},
            {SR::HaltonSequence(13, 2), SR::HaltonSequence(13, 3)},
            {SR::HaltonSequence(14, 2), SR::HaltonSequence(14, 3)},
            {SR::HaltonSequence(15, 2), SR::HaltonSequence(15, 3)},
            {SR::HaltonSequence(16, 2), SR::HaltonSequence(16, 3)},
            {SR::HaltonSequence(17, 2), SR::HaltonSequence(17, 3)},
            {SR::HaltonSequence(18, 2), SR::HaltonSequence(18, 3)},
            {SR::HaltonSequence(19, 2), SR::HaltonSequence(19, 3)},
            {SR::HaltonSequence(20, 2), SR::HaltonSequence(20, 3)},
            {SR::HaltonSequence(21, 2), SR::HaltonSequence(21, 3)},
            {SR::HaltonSequence(22, 2), SR::HaltonSequence(22, 3)},
            {SR::HaltonSequence(23, 2), SR::HaltonSequence(23, 3)},
            {SR::HaltonSequence(24, 2), SR::HaltonSequence(24, 3)},
            {SR::HaltonSequence(25, 2), SR::HaltonSequence(25, 3)},
            {SR::HaltonSequence(26, 2), SR::HaltonSequence(26, 3)},
            {SR::HaltonSequence(27, 2), SR::HaltonSequence(27, 3)},
            {SR::HaltonSequence(28, 2), SR::HaltonSequence(28, 3)},
            {SR::HaltonSequence(29, 2), SR::HaltonSequence(29, 3)},
            {SR::HaltonSequence(30, 2), SR::HaltonSequence(30, 3)},
            {SR::HaltonSequence(31, 2), SR::HaltonSequence(31, 3)},
            {SR::HaltonSequence(32, 2), SR::HaltonSequence(32, 3)},
            {SR::HaltonSequence(33, 2), SR::HaltonSequence(33, 3)},
            {SR::HaltonSequence(34, 2), SR::HaltonSequence(34, 3)},
            {SR::HaltonSequence(35, 2), SR::HaltonSequence(35, 3)},
            {SR::HaltonSequence(36, 2), SR::HaltonSequence(36, 3)},
            {SR::HaltonSequence(37, 2), SR::HaltonSequence(37, 3)},
            {SR::HaltonSequence(38, 2), SR::HaltonSequence(38, 3)},
            {SR::HaltonSequence(39, 2), SR::HaltonSequence(39, 3)},
            {SR::HaltonSequence(40, 2), SR::HaltonSequence(40, 3)},
            {SR::HaltonSequence(41, 2), SR::HaltonSequence(41, 3)},
            {SR::HaltonSequence(42, 2), SR::HaltonSequence(42, 3)},
            {SR::HaltonSequence(43, 2), SR::HaltonSequence(43, 3)},
            {SR::HaltonSequence(44, 2), SR::HaltonSequence(44, 3)},
            {SR::HaltonSequence(45, 2), SR::HaltonSequence(45, 3)},
            {SR::HaltonSequence(46, 2), SR::HaltonSequence(46, 3)},
            {SR::HaltonSequence(47, 2), SR::HaltonSequence(47, 3)},
            {SR::HaltonSequence(48, 2), SR::HaltonSequence(48, 3)},
            {SR::HaltonSequence(49, 2), SR::HaltonSequence(49, 3)},
            {SR::HaltonSequence(50, 2), SR::HaltonSequence(50, 3)},
            {SR::HaltonSequence(51, 2), SR::HaltonSequence(51, 3)},
            {SR::HaltonSequence(52, 2), SR::HaltonSequence(52, 3)},
            {SR::HaltonSequence(53, 2), SR::HaltonSequence(53, 3)},
            {SR::HaltonSequence(54, 2), SR::HaltonSequence(54, 3)},
            {SR::HaltonSequence(55, 2), SR::HaltonSequence(55, 3)},
            {SR::HaltonSequence(56, 2), SR::HaltonSequence(56, 3)},
            {SR::HaltonSequence(57, 2), SR::HaltonSequence(57, 3)},
            {SR::HaltonSequence(58, 2), SR::HaltonSequence(58, 3)},
            {SR::HaltonSequence(59, 2), SR::HaltonSequence(59, 3)},
            {SR::HaltonSequence(60, 2), SR::HaltonSequence(60, 3)},
            {SR::HaltonSequence(61, 2), SR::HaltonSequence(61, 3)},
            {SR::HaltonSequence(62, 2), SR::HaltonSequence(62, 3)},
            {SR::HaltonSequence(63, 2), SR::HaltonSequence(63, 3)},
         };
         int temporal_frame = cb_luma_global_settings.FrameIndex;

         // raw
         switch (mode)
         {
            case SMAAT2X:
               curr_raw = smaat2x_offsets[temporal_frame & 1];
               break;
            case Halton8:
            case Halton64:
               temporal_frame = temporal_frame % (mode == Halton8 ? 8 : 64);
               curr_raw = halton64_offsets[temporal_frame];
               break;
            case Off:
            default: 
               break;
         }

         // ndc
         curr_ndc.x = curr_raw.x * (2.f/ RenderTracker::res_main_color_size.x);
         curr_ndc.y = curr_raw.y * (2.f/ RenderTracker::res_main_color_size.y);
      }

      __forceinline bool ShouldSkip()
      {
         return mode == Off || (only_while_paused && !MemoryHack::IsPausedInPV()) || (DEVELOPMENT && !IsModEnabled());
      }

      // void CalculateSetApply(float* mat)
      // {
      //    // case: reset
      //    if (ShouldSkip())
      //    {
      //       curr_ndc = {};
      //       curr_raw = {};
      //       curr_valid = false;
      //       return;
      //    }
      //
      //    // case: apply
      //    CalculateSet();
      //    for (int i = 0; i < 4; i++)
      //    {
      //       mat[i]     += curr_ndc.x * mat[12 + i];
      //       mat[4 + i] += curr_ndc.y * mat[12 + i];
      //    }
      //    curr_valid = true;
      // }

      void CalculateSetJitterForParse()
      {
         // case: reset
         if (ShouldSkip())
         {
            curr_ndc = {};
            curr_raw = {};
            curr_valid = false;
         }
         else
         {
            CalculateSet();
            curr_valid = true;
         }
      }
   }

   namespace Matrix
   {
      // aka Math::Matrix44F
      float4x4 mat_transform; // g_transform
      // float4x4 mat_view;
      // float4x4 mat_proj;
      float4x4 mat_viewproj; // TODO: named correctly?
      float4x4 mat_world; // TODO: named correctly? // TODO: 3x4

      void Copy4x4(float* mat_out, float* mat_in)
      {
         memcpy(mat_out, mat_in, sizeof(float) * 16);
      }
      void Copy4x3(float* mat_out, float* mat_in)
      {
         memcpy(mat_out, mat_in, sizeof(float) * 12);
      }
   }

   namespace Shot
   {
      uint curr = 0;
      bool is_new_shot = false; // used to reset temporal effects, i.e. TAA

      // TODO: track rndr::Render->reset_exposure (THIS IS MOST CONSISTENT! SO USE THIS!!!!)
      // TODO: worst case, track camera accel to detect new shot, rndr::Render tracks view point & interest with prev
   }

   using ParseTAAJitterFunction = void (__fastcall *)(uintptr_t, float*, float);
   ParseTAAJitterFunction OriginalParseTAAJitter = nullptr;
   void ParseTAAJitter(uintptr_t camera_state_ptr, float* out_jitter_ndc, float scale)
   {
      //    float fVar1;
      //
      //    if (*(int *)(param_1 + 0xc) != 0) {
      //       fVar1 = 0.25;
      //       if (*(int *)(param_1 + 0x10a0) == 1) {
      //          fVar1 = -0.25;
      //       }
      //       fVar1 = fVar1 * param_3 * -2.0;
      //       *param_2 = fVar1 / (float)*(int *)(param_1 + 0xfd0);
      //       param_2[1] = fVar1 / (float)*(int *)(param_1 + 0xfe4);
      //       return;
      //    }
      //    *param_2 = 0.0;
      //    param_2[1] = 0.0;
      //    return;
      
      // bool is_taa_enabled = *(int*)(camera_state_ptr + 0xc) != 0;
      //
      // if (is_taa_enabled)
      // {
      //    int taa_texture_selector = *(int*)(camera_state_ptr + 0x10a0);
      //    float jitter_scale = taa_texture_selector == 0 ? 0.25f : -0.25f;
      //
      //    jitter_scale *= scale * -2.f;
      //    int render_width = *(int*)(camera_state_ptr + 0xfd0);
      //    int render_height = *(int*)(camera_state_ptr + 0xfe4);
      //    out_jitter_ndc[0] = jitter_scale / render_width;
      //    out_jitter_ndc[1] = jitter_scale / render_height;
      // }
      // else
      // {
      //    out_jitter_ndc[0] = 0.f;
      //    out_jitter_ndc[1] = 0.f;
      // }

      // Jitter::CalculateSetJitterForParse(); // TODO: del! cant because stack state is too volatile
      out_jitter_ndc[0] = Jitter::curr_ndc.x;
      out_jitter_ndc[1] = Jitter::curr_ndc.y;
   }
   
   // 1402fac21, e8 8a 23 1d 00
   // orig: takes in ptr to "camera state" (idk real name) struct, calls generic Matrix 4x3 * 3x4 to calculate g_transform
   using CameraFunction = void (__fastcall *)(uintptr_t);
   CameraFunction OriginalConstructGTransform = nullptr;
   
   void __fastcall ConstructGTransform(uintptr_t camera_state_ptr) // TODO: minor, but hooking this function doesnt jitter reflections and skybox (stars).
   {
      //HighFPS::Tracking::OnCameraMatrixCalc();

      // orig function
      OriginalConstructGTransform(camera_state_ptr);

      // TODO: del old
      // float* g_transform = std::bit_cast<float*>(camera_state_ptr + 0xa4);
      // float* view_proj = std::bit_cast<float*>(camera_state_ptr + 0x64);
      // float* world = std::bit_cast<float*>(camera_state_ptr + 0x34);
      // // Matrix::Mul4x4To3x4(g_transform, view_proj, world); // this matrix gets used by moving objects later too
      //
      // // apply jitter
      // Jitter::CalculateSetApply(g_transform);
      //
      // // copy // TODO: make DEVELOPMENT only?
      // // Matrix::Copy4x4(&Matrix::mat_transform.m00, g_transform);
      // // Matrix::Copy4x4(&Matrix::mat_viewproj.m00, view_proj);
      // // Matrix::Copy4x3(&Matrix::mat_world.m00, world);
      //
      // // TODO: del, this is too late (as they were temp variables?)
      // // float* mat_proj1 = std::bit_cast<float*>(MemoryHack::base_game + 0xcc2b66c);
      // // MatrixCopy4x4(&mat_proj.m00, mat_proj1);
      // //
      // // float* mat_view1 = std::bit_cast<float*>(MemoryHack::base_game + 0xcc2b5e9);
      // // MatrixCopy4x4(&mat_view.m00, mat_view1);

      // TODO: save copy if g_transform for prev
   }

   void OnDLLMainLate(HMODULE hModule, DWORD ul_reason_for_call)
   {
      // gatekeep: attach only
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;

       //// ConstructGTransform
       //OriginalConstructGTransform = reinterpret_cast<CameraFunction>(MemoryHack::base_game + 0x04CCFB0);
       //if (!MemoryHack::HookDetour(reinterpret_cast<PVOID*>(&OriginalConstructGTransform), reinterpret_cast<PVOID>(&ConstructGTransform), "Camera::ConstructGTransform")) 
       //{
       //   MessageBoxA(nullptr, "FATAL! Camera hook:\nConstructGTransform failed.", "Luma", MB_ICONERROR);
       //   std::exit(EXIT_FAILURE);
       //}

      // ParseTAAJitter
      OriginalParseTAAJitter = reinterpret_cast<ParseTAAJitterFunction>(MemoryHack::base_game + 0x04A7320);
      if (!MemoryHack::HookDetour(reinterpret_cast<PVOID*>(&OriginalParseTAAJitter), reinterpret_cast<PVOID>(&ParseTAAJitter), "Camera::ParseTAAJitter")) 
      {
         MessageBoxA(nullptr, "FATAL! Camera hook:\nParseTAAJitter failed.", "Luma", MB_ICONERROR);
         std::exit(EXIT_FAILURE);
      }
   }

   void OnLoad()
   {
      UserConfigGet(Jitter::reshadesave_mode, Jitter::mode);
      UserConfigGet(Jitter::reshadesave_only_while_paused, Jitter::only_while_paused);
   }

   void OnDrawOrDispatchEarly(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      // Shot update
      [[unlikely]] if (RenderTracker::draw_index == 0) // only 0th Draw()
      {         
         uint32_t new_shot = *MemoryHack::ptr_pvShotNumber();
         Shot::is_new_shot = new_shot != Shot::curr;
         Shot::curr = new_shot;
      }
   }

   void OnPresent()
   {
      Jitter::CalculateSetJitterForParse();
   }

   bool DrawModeHandler_IsRequireDraw()
   {
      return Jitter::curr_valid;
   }
}

namespace HighFPS
{
   constexpr const char* reshadesave_limit = "HighFPSLimit";
   float fps_limit = 60.0f;

   constexpr const char* reshadesave_limit_menu = "HighFPSLimitMenu";
   float fps_limit_menu = 60.0f;

   float GetEffectiveFPSLimit() { return MemoryHack::IsMenu() ? fps_limit_menu : fps_limit; }

   constexpr const char* reshadesave_timer_threshold_ms = "HighFPSTimerThresholdMs";
   constexpr float timer_threshold_ms_def = 2.0f;
   float timer_threshold_ms = timer_threshold_ms_def;

   constexpr const char* reshadesave_timer_spin_ms = "HighFPSTimerSpinMs";
   constexpr float timer_spin_ms_def = 1.5f;
   float timer_spin_ms = timer_spin_ms_def;

   constexpr const char* reshadesave_vsync = "HighFPSVSync";
   constexpr bool vsync_def = true;
   bool vsync = vsync_def;

   constexpr const char* reshadesave_maximum_frame_latency = "HighFPSMaximumFrameLatency";
   constexpr uint8_t maximum_frame_latency_def = 0;
   uint8_t maximum_frame_latency = maximum_frame_latency_def;

   constexpr const char* reshadesave_anim_fixed_step = "HighFPSAnimFixedStep";
   constexpr bool anim_fixed_step_def = false;
   bool anim_fixed_step = anim_fixed_step_def;

   //LONGLONG perf_freq = 0; // QueryPerformanceFrequency
   //LONGLONG QpcNow()
   //{
   //   LARGE_INTEGER value;
   //   QueryPerformanceCounter(&value);
   //   return value.QuadPart;
   //}

   //namespace Tracking
   //{
   //   struct TickAndIndex
   //   {
   //      LONGLONG tick;
   //      uint32_t index;
   //   };

   //   struct Frame
   //   {
   //      // TODO: find dinput8 update?
   //      TickAndIndex tick_StartRendering; // 1402b7870
   //      TickAndIndex tick_DeltaTimeCalc; // 1402b78dc
   //      TickAndIndex tick_CPUPassPreProc; // ~1402b6c4c, this is before cam matrix calc, though code shows otherwise
   //      TickAndIndex tick_CameraMatrixCalc; // ~1402b6b79
   //      TickAndIndex tick_PresentHelper; // 1402b74d0
   //      TickAndIndex tick_FirstDrawImmediateContext; // DXGI Luma OnDrawOrDispatch
   //      TickAndIndex tick_PrePresent; // DXGI
   //      TickAndIndex tick_OnPresent; // DXGI
   //      TickAndIndex tick_PostPresent; // DXGI
   //      TickAndIndex tick_OriginalFrameLimit; // 1402b751f
   //      TickAndIndex tick_CPUPassFinalizeFrame; // 1402b6cc0
   //      TickAndIndex tick_FPSLimitStart;
   //      TickAndIndex tick_FPSLimitEnd;

   //      void Capture(TickAndIndex& tick_to_set)
   //      {
   //         tick_to_set.tick = QpcNow();
   //         tick_to_set.index = *MemoryHack::ptr_frameIndex();
   //      }
   //   };

   //   std::vector<Frame> frames;
   //   uint8_t capture_tokens = 0;
   //   Frame* frame_curr = nullptr;

   //   void OnStartRendering()
   //   {
   //      // start new frame
   //      if (capture_tokens > 0)
   //      {
   //         capture_tokens--;
   //         frames.emplace_back();
   //         frame_curr = &frames.back();
   //         frame_curr->Capture(frame_curr->tick_StartRendering);
   //      }
   //   }

   //   void OnDeltaTimeCalc()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_DeltaTimeCalc);
   //   }

   //   void OnCameraMatrixCalc()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_CameraMatrixCalc);
   //   }

   //   void OnCPUPassPreProc()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_CPUPassPreProc);
   //   }

   //   void OnPresentHelper()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_PresentHelper);
   //   }

   //   void OnFirstDrawImmediateContext()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_FirstDrawImmediateContext);
   //   }

   //   void OnPrePresent()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_PrePresent);
   //   }

   //   void OnPresent() 
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_OnPresent);
   //   }

   //   void OnPostPresent()
   //   {
   //      if (frame_curr) frame_curr->Capture(frame_curr->tick_PostPresent);
   //   }

   //   void OnOriginalFrameLimit() 
   //   {
   //       if (frame_curr) frame_curr->Capture(frame_curr->tick_OriginalFrameLimit);
   //   }

   //   void OnCPUPassFinalizeFrame()
   //   {
   //      // capture & consume
   //      if (frame_curr)
   //      {
   //         frame_curr->Capture(frame_curr->tick_CPUPassFinalizeFrame);
   //         frame_curr = nullptr;
   //      }

   //      // clear on reset
   //      uint8_t capture_tokens_prev = capture_tokens;
   //      [[unlikely]] if (capture_tokens_prev < capture_tokens)
   //         frames.clear();
   //      capture_tokens_prev = capture_tokens;
   //   }

   //   void ImGuiDrawInfo() 
   //   {
   //      ImGui::NewLine();
   //      DrawColoredSubHeader("HighFPS Frame Timing");

   //      ImGui::InputScalar("Capture Tokens", ImGuiDataType_U8, &capture_tokens, nullptr, nullptr, "%u");

   //      if (frames.size() > 0 && ImGui::Button("Clear Frames"))
   //         frames.clear();

   //      LONGLONG curr_tick;
   //      for (int i = 0; i < frames.size(); i++)
   //      {
   //         Frame& f = frames[i];
   //         if (i == 0) curr_tick = f.tick_StartRendering.tick;

   //         //LONGLONG tick_StartRendering;
   //         //LONGLONG tick_DeltaTimeCalc;
   //         //LONGLONG tick_CameraMatrixCalc;
   //         //LONGLONG tick_CPUPassPreProc;
   //         //LONGLONG tick_FirstDrawImmediateContext;
   //         //LONGLONG tick_PrePresent;
   //         //LONGLONG tick_OnPresent;
   //         //LONGLONG tick_PostPresent;
   //         //LONGLONG tick_OriginalFrameLimit;
   //         //LONGLONG tick_CPUPassFinalizeFrame;
   //         
   //         ImGui::BulletText("Frame: %d (%d, %d) (%lld)", i, f.tick_StartRendering.index, f.tick_CPUPassFinalizeFrame.index, f.tick_CPUPassFinalizeFrame.tick - f.tick_StartRendering.tick);

   //         ImGui::Text("StartRendering: %lld (%lld)", f.tick_StartRendering.tick, f.tick_StartRendering.tick - curr_tick);
   //         curr_tick = f.tick_StartRendering.tick;

   //         ImGui::Text("DeltaTimeCalc: %lld (%lld)", f.tick_DeltaTimeCalc.tick, f.tick_DeltaTimeCalc.tick - curr_tick);
   //         curr_tick = f.tick_DeltaTimeCalc.tick;

   //         ImGui::Text("CPUPassPreProc: %lld (%lld)", f.tick_CPUPassPreProc.tick, f.tick_CPUPassPreProc.tick - curr_tick);
   //         curr_tick = f.tick_CPUPassPreProc.tick;

   //         ImGui::Text("CameraMatrixCalc: %lld (%lld)", f.tick_CameraMatrixCalc.tick, f.tick_CameraMatrixCalc.tick - curr_tick);
   //         curr_tick = f.tick_CameraMatrixCalc.tick;

   //         ImGui::Text("PresentHelper: %lld (%lld)", f.tick_PresentHelper.tick, f.tick_PresentHelper.tick - curr_tick);
   //         curr_tick = f.tick_PresentHelper.tick;

   //         ImGui::Text("FirstDrawImmediateContext: %lld (%lld)", f.tick_FirstDrawImmediateContext.tick, f.tick_FirstDrawImmediateContext.tick - curr_tick);
   //         curr_tick = f.tick_FirstDrawImmediateContext.tick;

   //         ImGui::Text("PrePresent: %lld (%lld)", f.tick_PrePresent.tick, f.tick_PrePresent.tick - curr_tick);
   //         curr_tick = f.tick_PrePresent.tick;

   //         ImGui::Text("OnPresent: %lld (%lld)", f.tick_OnPresent.tick, f.tick_OnPresent.tick - curr_tick);
   //         curr_tick = f.tick_OnPresent.tick;

   //         ImGui::Text("PostPresent: %lld (%lld)", f.tick_PostPresent.tick, f.tick_PostPresent.tick - curr_tick);
   //         curr_tick = f.tick_PostPresent.tick;

   //         ImGui::Text("OriginalFrameLimit: %lld (%lld)", f.tick_OriginalFrameLimit.tick, f.tick_OriginalFrameLimit.tick - curr_tick);
   //         curr_tick = f.tick_OriginalFrameLimit.tick;

   //         ImGui::Text("FPSLimitStart: %lld (%lld)", f.tick_FPSLimitStart.tick, f.tick_FPSLimitStart.tick - curr_tick);
   //         curr_tick = f.tick_FPSLimitStart.tick;

   //         ImGui::Text("FPSLimitEnd: %lld (%lld)", f.tick_FPSLimitEnd.tick, f.tick_FPSLimitEnd.tick - curr_tick);
   //         curr_tick = f.tick_FPSLimitEnd.tick;

   //         ImGui::Text("CPUPassFinalizeFrame: %lld (%lld)", f.tick_CPUPassFinalizeFrame.tick, f.tick_CPUPassFinalizeFrame.tick - curr_tick);
   //         curr_tick = f.tick_CPUPassFinalizeFrame.tick;
   //      }
   //   }
   //}

   namespace PatchFixedAnimTimeStep
   {
      // 1402b6f81   f3 0f 11 05 3f 4d 1f 01   MOVSS dword ptr[60OverFPS], XMM0 = 0.0 
      constexpr byte orig[] = {0xf3, 0x0f, 0x11, 0x05, 0x3f, 0x4d, 0x1f, 0x01};
      constexpr byte noop[] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
      constexpr uintptr_t addr = MemoryHack::base_game + 0x02b6f81;
      bool patched = false;

      void Patch()
      {
         [[likely]] if (anim_fixed_step == patched) return;
         patched = anim_fixed_step;
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(addr), anim_fixed_step ? noop : orig, sizeof(orig), true);
      }

      void OnDLLMainAttachLate()
      {
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(addr), orig, sizeof(orig)))
         {
            MessageBoxA(nullptr, "FATAL! FixedAnimTimeStep hook:\nRenderer_FixedAnimTimeStep 0x1402B6F81 unexpected bytes.", "Luma", MB_ICONERROR);
            std::exit(EXIT_FAILURE);
         }
         Patch();
      }

      void PrePresent(float fps)
      {
         if (patched) *MemoryHack::ptr_60OverFPS() = 60.f / fps;
      }

      void OnLoad()
      {
         UserConfigGet(reshadesave_anim_fixed_step, anim_fixed_step);
         if (Installation::DLLs::zzz_display_commander || Installation::DLLs::zzz_display_commander_megamix) anim_fixed_step = false; 
         Patch();
      }
   }

   namespace PatchSetters
   {
      void OnDLLMainAttachLate()
      {
         //1402b71cd c6 05 e0 49 1f 01 01    MOV byte ptr[Time_IsVsync], 0x1 
         constexpr byte vsync0[] = {0xc6, 0x05, 0xe0, 0x49, 0x1f, 0x01, 0x01};
         constexpr byte vsync0_noop[] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
         constexpr uintptr_t vsync0_addr = MemoryHack::base_game + 0x02b71cd;
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(vsync0_addr), vsync0, sizeof(vsync0)))
         {
            MessageBoxA(nullptr, "FATAL! HighFPS PatchSetters hook:\nVsync Set 0 0x1402B6F81 unexpected bytes.", "Luma", MB_ICONERROR);
            std::exit(EXIT_FAILURE);
         }
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(vsync0_addr), vsync0_noop, sizeof(vsync0_noop), true);

         // 1402b7340 88 0d 6e 48 1f 01   MOV byte ptr[Time_IsVsync], CL
         constexpr byte vsync1[] = {0x88, 0x0d, 0x6e, 0x48, 0x1f, 0x01};
         constexpr byte vsync1_noop[] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
         constexpr uintptr_t vsync1_addr = MemoryHack::base_game + 0x02b7340;
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(vsync1_addr), vsync1, sizeof(vsync1)))
         {
            MessageBoxA(nullptr, "FATAL! HighFPS PatchSetters hook:\nVsync Set 1 0x1402B7340 unexpected bytes.", "Luma", MB_ICONERROR);
            std::exit(EXIT_FAILURE);
         }
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(vsync1_addr), vsync1_noop, sizeof(vsync1_noop), true);
      }
   }

   namespace PatchLimiter
   {
      // TODO: needs Luma callback right before original Present(), else timing is completely trash.
      // this req Core & unity_build
      
//#include "utils/fps_limit.hpp"
//namespace Luma::Utils::Limiter {
//   float fps = 0.0f;
//}

//namespace Luma {
//namespace Utils {
//namespace Limiter {
//       
//extern float fps = 0.0f; // 0 disables the limiter
//
//namespace {
//
//HANDLE timer = nullptr; // CreateWaitableTimerEx
//
//LONGLONG tick_deadline = 0;
//
//LONGLONG ticks_2_ms = 0;
//LONGLONG ticks_2_5_ms = 0;
//
//float fps_prev = 0.0f;
//LONGLONG ticks_period = 0;
//
//LONGLONG perf_freq = 0; // QueryPerformanceFrequency
//LONGLONG QpcNow()
//{
//   LARGE_INTEGER value;
//   QueryPerformanceCounter(&value);
//   return value.QuadPart;
//}
//
//void PrePresent()
//{
//   // setup
//   [[unlikely]] if (perf_freq == 0)
//   {
//      LARGE_INTEGER value;
//      if (!QueryPerformanceFrequency(&value))
//      {
//         MessageBoxA(nullptr, "FATAL! QueryPerformanceFrequency failed", "Luma", MB_ICONERROR);
//         std::exit(EXIT_FAILURE);
//      }
//
//      perf_freq = value.QuadPart;
//      ticks_2_ms = static_cast<LONGLONG>(static_cast<double>(perf_freq) * 0.002);
//      ticks_2_5_ms = static_cast<LONGLONG>(static_cast<double>(perf_freq) * 0.0025);
//
//      timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
//      if (!timer)
//      {
//         MessageBoxA(nullptr, "FATAL! CreateWaitableTimerEx failed", "Luma", MB_ICONERROR);
//         std::exit(EXIT_FAILURE);
//      }
//   }
//
//   // update FPS if dirty
//   if (fps <= 0.0f) return; // none
//   [[unlikely]] if (fps != fps_prev)
//   {
//      fps_prev = fps;
//      ticks_period = static_cast<LONGLONG>(static_cast<double>(perf_freq) / static_cast<double>(fps));
//      tick_deadline = 0;
//   }
//
//   // https://github.com/pmnoxx/display-commander/blob/9a2897fc33fd4ae690e8afc3b5d59eb8bd2cd932/src/addons/display_commander/swapchain_events.cpp#L1202
//   LONGLONG now = QpcNow();
//   tick_deadline = tick_deadline + ticks_period;
//   if (tick_deadline > now) // pre-wait
//   {
//      LONGLONG remaining = tick_deadline - now;
//
//      // timer
//      if (remaining > Limiter::ticks_2_5_ms)
//      {
//         LONGLONG wait_ticks = remaining - Limiter::ticks_2_ms;
//         LONGLONG wait_ticks_100ns = wait_ticks * 10'000'000 / perf_freq;
//
//         LARGE_INTEGER due;
//         due.QuadPart = -wait_ticks_100ns;
//         SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
//         WaitForSingleObject(timer, INFINITE);
//      }
//
//      // spin
//      while (true)
//      {
//         now = QpcNow();
//         if (now >= tick_deadline) break;
//
//         // _mm_pause();
//         YieldProcessor();
//      }
//   }
//}
//
//}
//}

      void OnDLLMainAttachLate()
      {
         // noop original limiter (nullifies HighRefreshRate hook)
         //1402b751f   e8 9c f8 ff ff   CALL Renderer_FPSLimiter void Renderer_FPSLimiter()
         constexpr byte expected_bytes[] = {0xe8, 0x9c, 0xf8, 0xff, 0xff};
         constexpr byte noop[] = {0x90, 0x90, 0x90, 0x90, 0x90};
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(MemoryHack::base_game + 0x02B751F), expected_bytes, sizeof(expected_bytes)))
         {
            MessageBoxA(nullptr, "FATAL! HighFPS hook:\nRenderer_FPSLimiter 0x1402B751F unexpected bytes.", "Luma", MB_ICONERROR);
            std::exit(EXIT_FAILURE);
         }
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(MemoryHack::base_game + 0x02B751F), noop, sizeof(noop), true);
      }
   }

   void OnDLLMainLate(HMODULE hModule, DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      PatchSetters::OnDLLMainAttachLate();
      PatchLimiter::OnDLLMainAttachLate();
      PatchFixedAnimTimeStep::OnDLLMainAttachLate();
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_limit, fps_limit);
      UserConfigGet(reshadesave_limit_menu, fps_limit_menu);

      UserConfigGet(reshadesave_timer_threshold_ms, timer_threshold_ms);
      Luma::Utils::Limiter::SetTimerThreshold(timer_threshold_ms);
      UserConfigGet(reshadesave_timer_spin_ms, timer_spin_ms);
      Luma::Utils::Limiter::SetTimerSpin(timer_spin_ms);

      UserConfigGet(reshadesave_vsync, vsync);
      *MemoryHack::ptr_IsVsync() = vsync;

      UserConfigGet(reshadesave_maximum_frame_latency, maximum_frame_latency);

      PatchFixedAnimTimeStep::OnLoad();
   }

   void OnInitSwapchain(uint change_count)
   {
      // gatekeep: exec only once
      [[likely]] if (change_count != 0) return;

      // disable if zzz_display_commander
      if (Installation::DLLs::zzz_display_commander_megamix || Installation::DLLs::zzz_display_commander) 
      {
         fps_limit = 0;
         fps_limit_menu = 0;
      }
   }

   void PrePresent()
   {
      //Tracking::OnPrePresent();

      static float fps_prev = 0.f;
      float fps = GetEffectiveFPSLimit();

      [[unlikely]] if (fps != fps_prev)
      {
         fps_prev = fps;
         Luma::Utils::Limiter::SetFPS(fps);
      }

      PatchFixedAnimTimeStep::PrePresent(fps);
   }

   void OnPresent(ID3D11Device* native_device, DeviceData& device_data)
   {
      //Tracking::OnPresent();

      // max frame latency
      static uint8_t last_maximum_frame_latency = 128;
      [[unlikely]] if (maximum_frame_latency != last_maximum_frame_latency)
      {
         ComPtr<IDXGIDevice1> dxgi_device;

         auto hr = native_device->QueryInterface(dxgi_device.put());
         ASSERT_MSG(SUCCEEDED(hr) && dxgi_device, "Failed to get IDXGIDevice1 from ID3D11Device.");
         dxgi_device->SetMaximumFrameLatency(maximum_frame_latency);
         last_maximum_frame_latency = maximum_frame_latency;
      }
   }

   void PostPresent()
   {
      //Tracking::OnPostPresent();
   }

   void OnUI(DeviceData& device_data)
   {
      ImGui::PushID("###FPSLimiter");
      if (DrawCollapsingHeaderEnabledColored("FPS Limiter", GetEffectiveFPSLimit() >= 0.f))
      {
         DrawColoredSubHeader("Limits");

         auto SetFPSLimit = [](float fps, const char* config_key, float& config_val) -> void
         {
            if (fps > 0 && fps < 5)  fps = 5; // max()
            else if (fps < 0) fps = 0; // pos only
            
            config_val = fps;
            UserConfigSet(config_key, config_val);
         };

         if (ImGui::InputFloat("Game", &fps_limit))
            SetFPSLimit(fps_limit, reshadesave_limit, fps_limit);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Set 0 for none.");

         if (ImGui::InputFloat("Menu", &fps_limit_menu))
            SetFPSLimit(fps_limit_menu, reshadesave_limit_menu, fps_limit_menu);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Higher FPS allows for faster navigation.");

         // list of SwapchainInfo::refresh_rate factors
         {
            // factors dirty?
            static float refresh_rate_prev = 0;
            static std::vector<float> refresh_rate_factors = {};
            if (SwapchainInfo::refresh_rate != refresh_rate_prev)
            {
               refresh_rate_prev = SwapchainInfo::refresh_rate;
               refresh_rate_factors.clear();

               refresh_rate_factors.push_back(SwapchainInfo::refresh_rate); // full
               refresh_rate_factors.push_back(SwapchainInfo::refresh_rate * 0.97f); // vrr max
               int i = 2;
               bool is_break = false;
               do // factors
               {
                  float rr = SwapchainInfo::refresh_rate / i;
                  is_break = rr < 60.f;
                  refresh_rate_factors.push_back(rr);
                  i++;
               } while (!is_break);
            }
            
            // factors
            //if (ImGui::Button("Off"))
            //{
            //   SetFPSLimit(0.0f, reshadesave_limit, fps_limit);
            //   SetFPSLimit(0.0f, reshadesave_limit_menu, fps_limit_menu);
            //}
            //ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, Color_ButtonAltTeal());
            if (ImGui::Button("60.000")) 
            {
               SetFPSLimit(60.0f, reshadesave_limit, fps_limit); 
               SetFPSLimit(60.0f, reshadesave_limit_menu, fps_limit_menu);
            }
            ImGui::PopStyleColor();
            ImGui::SameLine(); ImGui::Text("|");
            for (size_t i = 0; i < refresh_rate_factors.size(); i++)
            {
               float factor = refresh_rate_factors[i];
               ImGui::SameLine();
               if (ImGui::Button(std::format("{:.3f}{}", factor, i == 1 ? " (VRR Max)" : "").c_str()))
               {
                  SetFPSLimit(factor, reshadesave_limit, fps_limit);
                  SetFPSLimit(factor, reshadesave_limit_menu, fps_limit_menu);
               }
            }
         }

         ImGui::BulletText("Inspired By (Ideal Target/Deadline):"); ImGui::SameLine(); if (ImGui::Button("Display Commander by pmnoxx (GitHub)")) OpenURL("https://github.com/pmnoxx/display-commander");
         ImGui::BulletText("Inspired By:"); ImGui::SameLine(); if (ImGui::Button("High Frame Rate by RagdollClash (GameBanana)")) OpenURL("https://gamebanana.com/mods/380955");

         if (Installation::DLLs::zzz_display_commander_megamix)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
            DrawBulletTextWrapped("Display Commander detected, so this has been deactivated.\nBtw, this is the same algorithm guaranteed at the optimal call site.");
            ImGui::PopStyleColor();
         }

         ImGui::NewLine();
         DrawColoredSubHeader("Timings");

         bool timings_dirty = false;

         timings_dirty |= ImGui::InputFloat("Sleep Threshold (ms)", &timer_threshold_ms);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Threshold before using Kernel Waitable Timer Sleep.\nToo low makes timer entry and exit be a waste.");
         timings_dirty |= DrawResetButton(timer_threshold_ms, timer_threshold_ms_def, reshadesave_timer_threshold_ms);

         timings_dirty |= ImGui::InputFloat("Spin Time (ms)", &timer_spin_ms);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("PAUSE Spin after Kernel Waitable Timer Sleep for higher accuracy before presenting.\nToo low will present frames too late.\nToo high wastes CPU cycles.");
         timings_dirty |= DrawResetButton(timer_spin_ms, timer_spin_ms_def, reshadesave_timer_spin_ms);

         ImGui::PushStyleColor(ImGuiCol_Button, Color_ButtonAltTeal());
         if (ImGui::Button("Prioritized"))
         {
            timer_threshold_ms = timer_threshold_ms_def + 0.5f;
            timer_spin_ms = timer_spin_ms_def + 0.5f;
            timings_dirty = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Wake up earlier, minimize late frames by more CPU spinning.");


         ImGui::SameLine();
         if (ImGui::Button("Efficient"))
         {
            timer_threshold_ms = timer_threshold_ms_def;
            timer_spin_ms = timer_spin_ms_def;
            timings_dirty = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Sleep longer, minimize CPU spinning.");
         ImGui::PopStyleColor();

         ImGui::SameLine();
         ImGui::Text("|");
         ImGui::SameLine();
         if (ImGui::Button("No Guaranteed Spin"))
         {
            timer_threshold_ms = timer_threshold_ms_def;
            timer_spin_ms = 0;
            timings_dirty = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Sleep will overshoot.");

         if (timings_dirty)
         {
            timer_threshold_ms = std::clamp(timer_threshold_ms, 0.f, 100.f);
            timer_spin_ms = std::clamp(timer_spin_ms, 0.f, 100.f);
            if (timer_spin_ms > timer_threshold_ms) timer_spin_ms = timer_threshold_ms;

            UserConfigSet(reshadesave_timer_threshold_ms, timer_threshold_ms);
            UserConfigSet(reshadesave_timer_spin_ms, timer_spin_ms);

            Luma::Utils::Limiter::SetTimerThreshold(timer_threshold_ms);
            Luma::Utils::Limiter::SetTimerSpin(timer_spin_ms);
         }

         float late = Luma::Utils::Limiter::GetLateMs();
         ImGui::PushStyleColor(ImGuiCol_Text, late > 0.f ? Color_TextRed() : Color_TextGreen());
         ImGui::BulletText("Late (ms): %.4f", late);
         ImGui::PopStyleColor();

         ImGui::NewLine();
         DrawColoredSubHeader("Present");

         int maximum_frame_latency_int = maximum_frame_latency;
         if (ImGui::SliderInt("Max Frame Latency", &maximum_frame_latency_int, 0, 8))
         {
            maximum_frame_latency_int = std::clamp(maximum_frame_latency_int, 0, 8);
            maximum_frame_latency = maximum_frame_latency_int;
            UserConfigSet(reshadesave_maximum_frame_latency, maximum_frame_latency);
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Maximum number of frames that can be queued before present.\n\n(Low value for lower latency, but more prone to stutter if FPS target is not reached. Inert otherwise.)\n(0 for automatic... whatever it may be.)");

         if (ImGui::Checkbox("VSync", &vsync)) 
         {
            UserConfigSet(reshadesave_vsync, vsync);
            *MemoryHack::ptr_IsVsync() = vsync;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Sync GPU present to display, eliminating tearing at the cost of latency.\n\n(If disabled, then SyncInterval=0 and AllowTearing=true.)\n(Vsync is the cause of delayed input when FPS target is not reached.)");

         ImGui::NewLine();
         DrawColoredSubHeader("Fixed Animation Timestep");
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
         if (ImGui::Checkbox("Enabled (Read Tooltip)", &anim_fixed_step))
         {
            UserConfigSet(reshadesave_anim_fixed_step, anim_fixed_step);
            PatchFixedAnimTimeStep::Patch();
         }
         ImGui::PopStyleColor();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Forces delta-time / time-step for PV playback to be fixed, as if the limit is perfect.\n\n(NOTICE: If you don't reach target/limit, you'll desync until a new shot.)\n(This doesn't fix physics spring rate.)");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Stats");

            float fps = *MemoryHack::ptr_FPS();
            ImGui::InputFloat("FPS", &fps, 0.f, 0.f, "%.4f", ImGuiSliderFlags_NoInput);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("FPS, calculated by the vanilla limiter (or dummy reported by new).");

            // TODO: red screen warning (or something) for benchmarking reasons

            float sixty_over_fps = *MemoryHack::ptr_60OverFPS();
            ImGui::InputFloat("60 Over FPS", &sixty_over_fps, 0.f, 0.f, "%.4f", ImGuiSliderFlags_NoInput);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Ratio, calculated by the game, used for animation time scaling / delta time.");

            int game_frame_index = *MemoryHack::ptr_frameIndex();
            ImGui::DragInt("Frame Index (Game)", &game_frame_index, 0, 0, 0, "%d", ImGuiSliderFlags_NoInput);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Counted by the game.");

            int luma_frame_index = cb_luma_global_settings.FrameIndex;
            ImGui::DragInt("Frame Index (Luma)", &luma_frame_index, 0, 0, 0, "%d", ImGuiSliderFlags_NoInput);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Counted by Luma.");

            //Tracking::ImGuiDrawInfo();
         }
      }
      ImGui::PopID();
   }
}

namespace ProgressBar
{
   float progress_ratio = -1.f;
   float progress_ratio_prev = -1.f;

   int ColorGetPacked(float3 color_unorm)
   {
      uint8_t r = static_cast<uint8_t>(std::clamp(color_unorm.x * 255.f, 0.f, 255.f));
      uint8_t g = static_cast<uint8_t>(std::clamp(color_unorm.y * 255.f, 0.f, 255.f));
      uint8_t b = static_cast<uint8_t>(std::clamp(color_unorm.z * 255.f, 0.f, 255.f));
      uint8_t a = 255;
      return (a << 24) | (b << 16) | (g << 8) | r;
   }

   float3 ColorGetUnorm(int color_packed)
   {
      uint32_t c = static_cast<uint32_t>(color_packed);
      float r = static_cast<float>(c & 0xFF) / 255.f;
      float g = static_cast<float>((c >> 8) & 0xFF) / 255.f;
      float b = static_cast<float>((c >> 16) & 0xFF) / 255.f;
      return float3(r, g, b);
   }

   void OnUI()
   {
      DrawColoredSubHeader("OSU looking ahh progress bar for PVs.");

      //cb
      bool enabled = ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_PROGRESSBAR, "Enabled", {"Off", "Top", "Bottom"}, "Draw a simple progress bar for PVs.") > 0;
      if (!enabled) progress_ratio = -1.f;

      // float3 color picker
      float3 color_unorm = ColorGetUnorm(cb_luma_global_settings.GameSettings.ProgressBarColorPacked);
      if (ImGui::ColorEdit3("Color", &color_unorm.x))
      {
         cb_luma_global_settings.GameSettings.ProgressBarColorPacked = ColorGetPacked(color_unorm);
         UserConfigSet("ProgressBarColorPacked", cb_luma_global_settings.GameSettings.ProgressBarColorPacked);
      }

      ImGui::NewLine();
      DrawColoredSubHeader("Progress");

      float progress_ratio_ui = *MemoryHack::ptr_pvTimeTotalSec() > 0 ? *MemoryHack::ptr_pvTimeSec() / *MemoryHack::ptr_pvTimeTotalSec() : 0.f;
      ImGui::PushItemWidth(-FLT_MIN);
      ImGui::ProgressBar(progress_ratio_ui, ImVec2(-FLT_MIN, 0.0f));
      ImGui::PopItemWidth();

      ImGui::BulletText("Time: %.2f / %.2f s", *MemoryHack::ptr_pvTimeSec(), *MemoryHack::ptr_pvTimeTotalSec());
      ImGui::BulletText("Remaining: %.2f s", *MemoryHack::ptr_pvTimeTotalSec() - *MemoryHack::ptr_pvTimeSec());

      if (UserSettingsMisc::imgui_show_advanced)
      {
         ImGui::NewLine();
         DrawColoredSubHeader("PV");

         // ImGui::BulletText("ID: %d", *MemoryHack::ptr_pvID);
         int pv_id = *MemoryHack::ptr_pvID();
         ImGui::DragInt("ID", &pv_id, 0, 0, 0, "%d", ImGuiSliderFlags_NoInput);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Underlying ID.");
         
         int pv_shot = *MemoryHack::ptr_pvShotNumber();
         ImGui::DragInt("Shot", &pv_shot, 0, 0, 0, "%d", ImGuiSliderFlags_NoInput);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("When the camera cuts and teleports, this number should increment.");

         auto rm = MemoryHack::ptr_RenderManagerLite(); ASSERT(rm);
         auto r = rm->render; ASSERT(r);
         int stage_index = r->stage_index;
         ImGui::DragInt("Stage", &stage_index, 0, 0, 0, "%d", ImGuiSliderFlags_NoInput);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("The stage/level being used.");
      
         static int pv_id_prev = 0;
         static std::string pv_name = "";
         if (pv_id != pv_id_prev)
         {
            pv_id_prev = pv_id;
            for (int i = 0; i < 256; i++)
            {
               char c = *(MemoryHack::ptr_pvNameString() + i);
               if (c == '\0') break;
               pv_name += c;
            }
         }
         ImGui::InputText("Name (maybe)", &pv_name[0], pv_name.size() + 1, ImGuiInputTextFlags_ReadOnly);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("The song's name... if the string isn't wack idk.");
      }
   }

   void OnPresent()
   {
      if (ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_PROGRESSBAR) == 0) return;
      progress_ratio_prev = progress_ratio;
      progress_ratio = *MemoryHack::ptr_pvTimeSec() / *MemoryHack::ptr_pvTimeTotalSec();
      cb_luma_global_settings.GameSettings.ProgressBarRatio = progress_ratio > progress_ratio_prev ? progress_ratio : -1;
   }

   void OnLoad()
   {
      // ProgressBarRatio init
      cb_luma_global_settings.GameSettings.ProgressBarRatio = -1.f;

      // ProgressBarColorPacked init & load
      cb_luma_global_settings.GameSettings.ProgressBarColorPacked = 0xFFFFFFFF; // white
      UserConfigGet("ProgressBarColorPacked", cb_luma_global_settings.GameSettings.ProgressBarColorPacked);
   }
}

namespace SeparateUIBrightness
{
   bool enabled = false;
   
   constexpr float brightness_menu_def = 80.f;
   constexpr float brightness_game_def = PAPER_WHITE;
   constexpr float transition_sec_up_def = 0.5f;
   constexpr float transition_sec_down_def = 0.1f;
   float brightness_menu = brightness_menu_def;
   float brightness_game = brightness_game_def;
   float transition_sec_up = transition_sec_up_def;
   float transition_sec_down = transition_sec_down_def;

   constexpr auto reshadesave_enabled = "SeparateUIBrightnessEnabled";
   constexpr auto reshadesave_menu = "SeparateUIBrightnessMenu";
   constexpr auto reshadesave_game = "SeparateUIBrightnessGame";
   constexpr auto reshadesave_transition_sec_up = "SeparateUIBrightnessTransitionUp";
   constexpr auto reshadesave_transition_sec_down = "SeparateUIBrightnessTransitionDown";

   TimerFromFPS::TimerFromFPS transition_timer = {};

   float GetTargetBrightness(bool is_menu) { return is_menu ? brightness_menu : brightness_game; }
   float GetTargetBrightness() { return GetTargetBrightness(MemoryHack::IsMenu()); }

   void OnUIAlways()
   {
      // detect change
      static bool use_os_reference_white_level_prev = false; // start false, since we don't need to do anything if so
      if (use_os_reference_white_level_prev != use_os_reference_white_level)
      {
         if (use_os_reference_white_level) enabled = false; // force off
         else UserConfigGet(reshadesave_enabled, enabled); // reapply user setting
      }
      use_os_reference_white_level_prev = use_os_reference_white_level;
   }

   void OnUI()
   {
      if (use_os_reference_white_level)
      {
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextRed());
         DrawBulletTextWrapped("Please disable \"Link to OS Reference White Level\" first.");
         ImGui::PopStyleColor();
         return;
      }
      
      //enabled checkmark
      if (ImGui::Checkbox("Enabled", &enabled)) 
          UserConfigSet(reshadesave_enabled, enabled);
      
      ImGui::BeginDisabled(!enabled);

      if (ImGui::SliderFloat("Menu", &brightness_menu, 1.f, 1000.f, "%.0f nits"))
         UserConfigSet(reshadesave_menu, brightness_menu);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("UI Paper White when browsing menus.");
      DrawResetButton(brightness_menu, brightness_menu_def, reshadesave_menu);

      if (ImGui::SliderFloat("Game", &brightness_game, 1.f, 1000.f, "%.0f nits"))
         UserConfigSet(reshadesave_game, brightness_game);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("UI Paper White when playing.");
      DrawResetButton(brightness_game, brightness_game_def, reshadesave_game);
      
      if (ImGui::SliderFloat("Fade: Up", &transition_sec_up, 0.f, 2.f, "%.2f s"))
         UserConfigSet(reshadesave_transition_sec_up, transition_sec_up);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Smooths out the transition when brightness increases.");
      DrawResetButton(transition_sec_up, transition_sec_up_def, reshadesave_transition_sec_up);

      if (ImGui::SliderFloat("Fade: Down", &transition_sec_down, 0.f, 2.f, "%.2f s"))
         UserConfigSet(reshadesave_transition_sec_down, transition_sec_down);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Smooths out the transition when brightness decreases.");
      DrawResetButton(transition_sec_down, transition_sec_down_def, reshadesave_transition_sec_down);

      ImGui::EndDisabled();

      ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
      DrawBulletTextWrapped("This hijacks and locks UI Paper White slider above.");
      ImGui::PopStyleColor();

      ImGui::BulletText("Consider:"); ImGui::SameLine(); if (ImGui::Button("Clean Interface by Pikota (GameBanana)")) OpenURL("https://gamebanana.com/mods/524644");
   }

   void OnPresent()
   {
      if (!enabled) return;

      // SDR
      if (cb_luma_global_settings.DisplayMode == DisplayModeType::SDR)
      {
         cb_luma_global_settings.UIPaperWhite = 80;
         return;
      }

      // menu change to start timer
      static bool is_menu_prev = false;
      bool is_menu_curr = (!DEVELOPMENT || IsModEnabled()) && MemoryHack::IsMenuAndNotUnpausedWhileInProgressPV();
      static float brightness_on_start = 0;
      [[unlikely]] if (is_menu_prev != is_menu_curr)
      {
         is_menu_prev = is_menu_curr;
         brightness_on_start = cb_luma_global_settings.UIPaperWhite;
         
         float brightness_target = GetTargetBrightness(is_menu_curr);
         float transition_sec = brightness_target > brightness_on_start ? transition_sec_up : transition_sec_down;
         if (transition_sec <= 0 || (!DEVELOPMENT || !IsModEnabled())) { cb_luma_global_settings.UIPaperWhite = brightness_target; return; }
         if (brightness_on_start == brightness_target) return;
         
         float full_diff = std::abs(brightness_game - brightness_menu);
         float curr_diff = std::abs(brightness_on_start - brightness_target);
         
         float diff_ratio = curr_diff / full_diff;
         float scaled_transition_sec = transition_sec * diff_ratio;
         
         transition_timer.StartSec(scaled_transition_sec);
      }

      // update
      if (transition_timer.IsCompleted())
      {
         cb_luma_global_settings.UIPaperWhite = GetTargetBrightness(is_menu_curr);
      }
      else [[unlikely]]
      {
         transition_timer.Update();
         cb_luma_global_settings.UIPaperWhite = std::lerp(brightness_on_start, GetTargetBrightness(is_menu_curr), transition_timer.GetRatioCompleted());
      }
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
      if (use_os_reference_white_level) enabled = false; // conflicts if not.
      
      UserConfigGet(reshadesave_menu, brightness_menu);
      UserConfigGet(reshadesave_game, brightness_game);
      UserConfigGet(reshadesave_transition_sec_up, transition_sec_up);
      UserConfigGet(reshadesave_transition_sec_down, transition_sec_down);
   }
}

namespace AutoExposureFix
{
   int fps_limit = 60;
   constexpr auto reshadesave = "AutoExposureFix";
   bool IsEnabled() { return fps_limit > 0; }
   float LimitToSeconds() { return 1.f / static_cast<float>(fps_limit); }

   int viewport_curr_index = 0;
   TimerFromFPS::TimerFromFPS timer = {};

   bool UpdateAndGetIsLimitAllowed()
   {
      // update loop
      timer.Update();

      // allow
      if (timer.IsCompleted())
      {
         timer.StartSec(LimitToSeconds());
         return true;
      }

      // disallow
      return false;
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      ASSERT_MSG(!(ps == ShaderHashesLists::AutoExposure0 && RenderTracker::is_drawn_to_autoexposure0), "AutoExposureFix: Already drawn!");
      
      // gatekeep: N/A
      if (!IsEnabled() || ps != ShaderHashesLists::AutoExposure0 || RenderTracker::is_drawn_to_autoexposure0 || TonemapInfo::GetIsDrawnTonemapOrFinal(cb_luma_global_settings.GameSettings.TonemapInfo))
         return DrawOrDispatchOverrideType::None;

      // gatekeep: Render While Paused
      if (MemoryHack::IsPausedInPV()) return DrawOrDispatchOverrideType::Skip;

      // progress
      RenderTracker::is_drawn_to_autoexposure0 = true;

      // detect if writing to all 32x1 (clears history) or just 1x1 (preserves history)
      D3D11_VIEWPORT vp{};
      UINT num_vp = 1;
      native_device_context->RSGetViewports(&num_vp, &vp);
      ASSERT_MSG(num_vp == 1, "AutoExposureFix: Unexpected number of viewports!");
      ASSERT_MSG(vp.Width == 1 || vp.Width == 32, "AutoExposureFix: Unexpected viewport width!");
      bool is_clear_mode = vp.Width > 1.f;

      // allow: clear mode
      if (is_clear_mode)
      {
         timer.StartSec(LimitToSeconds());
         return DrawOrDispatchOverrideType::None;
      }
      
      // allow: redirect index to ours
      if (UpdateAndGetIsLimitAllowed())
      {
         vp.TopLeftX = static_cast<float>(viewport_curr_index);
         native_device_context->RSSetViewports(1, &vp);
         viewport_curr_index = (viewport_curr_index + 1) % 32;
         return DrawOrDispatchOverrideType::None;
      }

      // disallow: not clear or allowed
      return DrawOrDispatchOverrideType::Skip;
   }

   void OnUserSettingsChange()
   {
      timer = {};
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave, fps_limit);
   }
}

namespace AntiAliasing
{
   enum Enabled : uint8_t
   {
      Vanilla,
      Disable,
      DLAA,
      SMAA,
      SR, // special, user can't select, on by Camera::Jitter::mode
   };
   Enabled enabled = Vanilla;
   constexpr const char* reshadesave_enabled = "AntiAliasingEnabled";

   Enabled GetEffectiveEnabled(DeviceData& device_data)
   {
      auto effective = enabled;
      
      if (device_data.sr_type != SR::Type::None &&
         Camera::Jitter::mode != Camera::Jitter::Mode::Off &&
         (!Camera::Jitter::only_while_paused || MemoryHack::IsPausedInPV()))
      {
         effective = SR;
      }
      else
      {
         device_data.force_reset_sr = true;
      }
      
      return effective;
   }
   bool DoesAARequireDepthBuffer() { return enabled >= SMAA; }

   enum State : uint8_t
   {
      MLAAEdges0, // 0x3ACC6F7A
      MLAAEdges1, // 0x5DA2FE05
      MLAAResolve, // 0x5C5FD160
      Done,
   };
   State state; // denotes next shader to be drawn

   constexpr const char* Luma_MegaMix_DLAA = "Luma_MegaMix_DLAA";
   constexpr const char* Luma_MegaMix_DLAA_VS = "Luma_MegaMix_DLAA_VS";
   constexpr const char* Luma_MegaMix_DLAA_PreFilter = "Luma_MegaMix_DLAA_PreFilter";
   constexpr const char* Luma_MegaMix_DLAA_Resolve = "Luma_MegaMix_DLAA_Resolve";

   namespace Resources
   {
      // auxiliary
      ComPtr<ID3D11Texture2D> tex = nullptr;
      ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      ComPtr<ID3D11RenderTargetView> rtv = nullptr;

      // 3D depth
      ComPtr<ID3D11ShaderResourceView> depth_srv = nullptr;

      void Reset()
      {
         tex.reset(); srv.reset(); rtv.reset();
         depth_srv.reset();
      }
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      auto enabled_effective = GetEffectiveEnabled(device_data);

      if (enabled_effective == Vanilla) return DrawOrDispatchOverrideType::None;
      if (DEVELOPMENT && !IsModEnabled()) return DrawOrDispatchOverrideType::None;
      
      switch (state)
      {
         case MLAAEdges0:
         {
            if (ps == 0x3ACC6F7A)
            {
               state = MLAAEdges1;
               return DrawOrDispatchOverrideType::Skip;
            }
            break;
         }
         case MLAAEdges1:
         {
            if (ps == 0x5DA2FE05)
            {
               state = MLAAResolve;
               return DrawOrDispatchOverrideType::Skip;
            }
            break;
         }
         case MLAAResolve:
         {
            if (ps != 0x5C5FD160) return DrawOrDispatchOverrideType::None;
            state = Done;

            // SRV0 & RTV0
            ComPtr<ID3D11ShaderResourceView> srv0;
            ComPtr<ID3D11Resource> srv0_res;
            ComPtr<ID3D11RenderTargetView> rtv0;
            ComPtr<ID3D11Resource> rtv0_res;
            if (enabled_effective != Vanilla)
            {
               native_device_context->PSGetShaderResources(0, 1, srv0.put());
               srv0->GetResource(srv0_res.put());

               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
               rtv0->GetResource(rtv0_res.put());

               // create Resources if not exist
               [[unlikely]] if (!Resources::tex && (enabled_effective == DLAA || enabled_effective == SR)) // TODO: later for SR, move this to RenderTracker, just a free 16f full res buffer for anyone to use.
               {
                  // query resolution
                  ComPtr<ID3D11Resource> rtv0_resource;
                  rtv0->GetResource(rtv0_resource.put());
               
                  ComPtr<ID3D11Texture2D> rtv0_texture;
                  auto hr = rtv0_resource->QueryInterface(rtv0_texture.put());
                  ASSERT_MSG(SUCCEEDED(hr), "AntiAliasing: hr");
               
                  D3D11_TEXTURE2D_DESC tex_desc;
                  rtv0_texture->GetDesc(&tex_desc);
                  ASSERT_MSG(tex_desc.Width == RenderTracker::res_main_color_size.x, "AntiAliasing: tex_desc.Width != RenderTracker::res_main_color_size.x");
                  ASSERT_MSG(tex_desc.Height == RenderTracker::res_main_color_size.y, "AntiAliasing: tex_desc.Height != RenderTracker::res_main_color_size.y");
                  
                  // create
                  D3D11_TEXTURE2D_DESC new_tex_desc;
                  new_tex_desc.Width = RenderTracker::res_main_color_size.x;
                  new_tex_desc.Height = RenderTracker::res_main_color_size.y;
                  new_tex_desc.MipLevels = 1;
                  new_tex_desc.ArraySize = 1;
                  new_tex_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
                  new_tex_desc.SampleDesc.Count = 1;
                  new_tex_desc.SampleDesc.Quality = 0;
                  new_tex_desc.Usage = D3D11_USAGE_DEFAULT;
                  new_tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
                  new_tex_desc.CPUAccessFlags = 0;
                  new_tex_desc.MiscFlags = 0;
               
                  auto hr0 = native_device->CreateTexture2D(&new_tex_desc, nullptr, Resources::tex.put());
                  ASSERT_MSG(SUCCEEDED(hr0), "AntiAliasing: hr0");
               
                  auto hr1 = native_device->CreateShaderResourceView(Resources::tex.get(), nullptr, Resources::srv.put());
                  ASSERT_MSG(SUCCEEDED(hr1), "AntiAliasing: hr1");
               
                  auto hr2 = native_device->CreateRenderTargetView(Resources::tex.get(), nullptr, Resources::rtv.put());
                  ASSERT_MSG(SUCCEEDED(hr2), "AntiAliasing: hr2");
               
                  LogMessage(3, "AntiAliasing: created Resources DLAA");
               }
            }
            
            switch (enabled_effective)
            {
               case Disable:
               {
                  // CopyResource SRV0 to RTV0
                  native_device_context->CopyResource(rtv0_res.get(), srv0_res.get());
                  break;
               }
               case DLAA:
               {
                  // VS
                  native_device_context->VSSetShader(device_data.native_vertex_shaders.at(CompileTimeStringHash(Luma_MegaMix_DLAA_VS)).get(), nullptr, 0);
               
                  // prefilter
                  native_device_context->OMSetRenderTargets(1, &Resources::rtv, nullptr);
                  native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_DLAA_PreFilter)).get(), nullptr, 0);
                  native_device_context->Draw(4,0);
               
                  // resolve
                  native_device_context->OMSetRenderTargets(1, &rtv0, nullptr);
                  native_device_context->PSSetShaderResources(0, 1, &Resources::srv);
                  native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_DLAA_Resolve)).get(), nullptr, 0);
                  native_device_context->Draw(4,0);
                  break;
               }
               case SMAA:
               {
                  // Depth SRV
                  [[unlikely]] if (!Resources::depth_srv && RenderTracker::res_main_depth_tex) 
                  {
                     D3D11_SHADER_RESOURCE_VIEW_DESC srv_depth_desc = {};
                     srv_depth_desc.Format = DXGI_FORMAT_R32_FLOAT;
                     srv_depth_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                     srv_depth_desc.Texture2D.MipLevels = 1;
                     srv_depth_desc.Texture2D.MostDetailedMip = 0;
                     auto hr = native_device->CreateShaderResourceView(RenderTracker::res_main_depth_tex.get(), &srv_depth_desc, Resources::depth_srv.put()); ASSERT_MSG(SUCCEEDED(hr), "AntiAliasing: SMAA depth failed.");
                  }

                  // TODO: currently wasteful backing up draw state
                  // TODO: currently wasteful querying tex for size to detect change
                  // TODO: currently wasteful since no ready linear color tex
                  DrawSMAA(native_device, native_device_context, device_data, rtv0.get(), srv0.get(), srv0.get(), Resources::depth_srv.get());
                  break;
               }
               case SR:
               {
                  // reset state
                  device_data.has_drawn_sr = false;

                  // instance?
                  auto sr_inst_data = device_data.GetSRInstanceData();
                  if (!sr_inst_data) break;

                  // immediate context (should never error)
                  ASSERT_MSG(native_device_context->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE, "AntiAliasing: SR only supports immediate context.");

                  // dummy motion vectors
                  static ComPtr<ID3D11Texture2D> dummy_mvs_tex;
                  [[unlikely]] if (!dummy_mvs_tex)
                  {
                     D3D11_TEXTURE2D_DESC dummy_mvs_desc = {};
                     dummy_mvs_desc.Width = RenderTracker::res_main_color_size.x;
                     dummy_mvs_desc.Height = RenderTracker::res_main_color_size.y;
                     dummy_mvs_desc.MipLevels = 1;
                     dummy_mvs_desc.ArraySize = 1;
                     dummy_mvs_desc.Format = DXGI_FORMAT_R16G16_FLOAT;
                     dummy_mvs_desc.SampleDesc.Count = 1;
                     dummy_mvs_desc.Usage = D3D11_USAGE_DEFAULT;
                     dummy_mvs_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
                     auto hr = native_device->CreateTexture2D(&dummy_mvs_desc, nullptr, dummy_mvs_tex.put());
                  }

                  // force reset?
                  static bool is_paused_prev = false;
                  bool is_paused_curr = MemoryHack::IsPausedInPV();
                  if (is_paused_prev != is_paused_curr) device_data.force_reset_sr = true;
                  is_paused_prev = is_paused_curr;

                  // settings data
                  SR::SettingsData sr_sett_data = {};
                  sr_sett_data.output_width = RenderTracker::res_main_color_size.x;
                  sr_sett_data.output_height = RenderTracker::res_main_color_size.y;
                  sr_sett_data.render_width = RenderTracker::res_main_color_size.x;
                  sr_sett_data.render_height = RenderTracker::res_main_color_size.y;
                  sr_sett_data.dynamic_resolution = false;
                  sr_sett_data.hdr = cb_luma_global_settings.DisplayMode == DisplayModeType::HDR;
                  sr_sett_data.inverted_depth = true;
                  sr_sett_data.mvs_jittered = false;
                  sr_sett_data.mvs_x_scale = 1;
                  sr_sett_data.mvs_y_scale = 1;
                  sr_sett_data.auto_exposure = true;
                  sr_sett_data.render_preset = dlss_render_preset;
                  sr_implementations[device_data.sr_type]->UpdateSettings(sr_inst_data, native_device_context, sr_sett_data);

                  // draw data
                  SR::SuperResolutionImpl::DrawData sr_draw_data = {};
                  sr_draw_data.reset = device_data.force_reset_sr || Camera::Shot::is_new_shot; device_data.force_reset_sr = false; // set & consume
                  sr_draw_data.output_color = Resources::tex.get();
                  sr_draw_data.source_color = srv0_res.get(); // input is tonemapped gamma, but who cares rn
                  sr_draw_data.depth_buffer = RenderTracker::res_main_depth.get();
                  sr_draw_data.motion_vectors = dummy_mvs_tex.get(); // bruh
                  sr_draw_data.exposure = nullptr;
                  sr_draw_data.bias_mask = nullptr;
                  sr_draw_data.transparency_alpha = nullptr;
                  sr_draw_data.render_width = RenderTracker::res_main_color_size.x;
                  sr_draw_data.render_height = RenderTracker::res_main_color_size.y;
                  sr_draw_data.pre_exposure = 0.f;
                  sr_draw_data.jitter_x = Camera::Jitter::curr_raw.x * 1;
                  sr_draw_data.jitter_y = Camera::Jitter::curr_raw.y * -1;
                  sr_draw_data.vert_fov = *MemoryHack::ptr_CameraFovVertDegrees() * (3.14159265358979323846f / 180.f);
                  sr_draw_data.near_plane = *MemoryHack::ptr_CameraNear();
                  sr_draw_data.far_plane = *MemoryHack::ptr_CameraFar();
                  sr_draw_data.time_delta = -1.f;
                  sr_draw_data.frame_index = cb_luma_global_settings.FrameIndex;
                  sr_draw_data.user_sharpness = -1.f;
                  
                  // DRAW
                  device_data.has_drawn_sr = device_data.has_drawn_sr_imgui = sr_implementations[device_data.sr_type]->Draw(sr_inst_data, native_device_context, sr_draw_data);
                  break;
               }
               default:
                  break;
            }
                        
            return DrawOrDispatchOverrideType::Replaced;
         }
         case Done:
         default:
            break;
      }
      
      return DrawOrDispatchOverrideType::None;
   }

   void OnDrawFinal(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      auto enabled_effective = GetEffectiveEnabled(device_data);
      
      if (enabled_effective == Vanilla) return;
      if (DEVELOPMENT && !IsModEnabled()) return;

      if (enabled_effective == SR && device_data.has_drawn_sr)
      {
         native_device_context->PSSetShaderResources(0, 1, &Resources::srv);
      }
   }
   
   void OnInit()
   {
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DLAA_VS), ShaderDefinition(Luma_MegaMix_DLAA, D3D11_SHVER_VERTEX_SHADER, nullptr, "fullscreen_vs"));
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DLAA_PreFilter), ShaderDefinition(Luma_MegaMix_DLAA, D3D11_SHVER_PIXEL_SHADER, nullptr, "prefilter_ps"));
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DLAA_Resolve), ShaderDefinition(Luma_MegaMix_DLAA, D3D11_SHVER_PIXEL_SHADER, nullptr, "resolve_ps"));
   }
   
   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
   }

   void OnPresent()
   {
      state = MLAAEdges0;
   }

   void HardReset()
   {
      Resources::Reset();
   }

   namespace Patch 
   {

   }

   void OnDLLMainLate(HMODULE hModule, DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;

      // 1404a653c 74 07   JZ  LAB_1404a6545 (if rm->r->mlaa == 0, then skip MLAA)
      constexpr uintptr_t addr = MemoryHack::base_game + 0x04a653c;
      constexpr uint8_t orig[] = {0x74, 0x07};
      constexpr uint8_t noop[] = {0x90, 0x90};
      if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(addr), orig, sizeof(orig)))
      {
         MessageBoxA(nullptr, std::format("Fatal! Anti-Aliasing:\nUnexpected bytes at {:X}!", addr).c_str(), "Luma", MB_ICONERROR);
         std::exit(EXIT_FAILURE);
      }
      MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(addr), noop, sizeof(noop), true);
   }
}

namespace SSAA
{
   bool enabled = false; // SSAA detection, true based on render vs output res
    
   constexpr const char* Luma_MegaMix_Final = "Luma_MegaMix_Final"; // file & shader name

   //// https://github.com/korenkonder/MMPlusMods/blob/master/src/SSAAEnable/dllmain.cpp // TODO: del as mod already does this
   //namespace Hack
   //{
   //   // CALL: 1402b64f9, e8 f2 12 22 00
   //   // Target: 1404d77f0
   //   // Renderer_SomeInitFromParams (undefined4 ssaa, undefined4 hd_res, undefined4 ss_alpha_mask, undefined1 npr, char a5)
   //   // Renderer_SomeInitFromParams (DAT_1414ab974._4_4_,DAT_1414ab97c,DAT_1414ab980._1_1_,DAT_1414ab984 - 1U < 2);

   //   using RenderInitFunction = void(__fastcall*)(uint32_t, uint32_t, uint32_t, uint8_t, uint8_t);
   //   RenderInitFunction OriginalRenderInit = nullptr;

   //   // bruuhh. this only exec ONCE the for the whole process!
   //   // hd_res is dumb. 0 = 100%, while anything else = lowest resolution possible!?!?
   //   // execs after LoadConfigs()
   //   void __fastcall RenderInit(uint32_t ssaa, uint32_t hd_res, uint32_t ss_alpha_mask, uint8_t npr, uint8_t a5)
   //   {
   //      uint32_t ssaa_new = override_ssaa;
   //      uint32_t hd_res_new = ssaa_new > 0 ? 0 : hd_res;
   //      LogMessage(3, std::format("SSAA::RenderInit(): Called with ssaa={}, hd_res={}, ss_alpha_mask={}, npr={}, a5={}. Override to ssaa={}, hd_res={}.", ssaa, hd_res, ss_alpha_mask, npr, a5, ssaa_new, hd_res_new).c_str());
   //      
   //      OriginalRenderInit(ssaa_new, hd_res, ss_alpha_mask, npr, a5);
   //   }

   //   void Hook()
   //   {
   //      if (Installation::DLLs::SSAAEnable) return;

   //      // hook
   //      OriginalRenderInit = reinterpret_cast<RenderInitFunction>(MemoryHack::base_game + 0x04d77f0);
   //      MemoryHack::HookDetour(reinterpret_cast<PVOID*>(&OriginalRenderInit), reinterpret_cast<PVOID>(&RenderInit), "SSAA::RenderInit");
   //   }
   //}

   void OnDLLMainLate(HMODULE hModule, DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      //Hack::Hook();
   }
   
   void OnInit()
   {
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_Final), ShaderDefinition{ Luma_MegaMix_Final, D3D11_SHVER_PIXEL_SHADER, nullptr, "main", {{"CUSTOM_SSAA", "1"}} });
   }

   void OnLoad()
   {

   }

   void OnRenderResolutionFound(uint2 render_resolution, DeviceData& device_data)
   {
      // check resolution
      uint rtv_pix = render_resolution.x * render_resolution.y;
      uint native_pix = device_data.output_resolution.x * device_data.output_resolution.y;
      uint thres = native_pix * 1.1f;
      enabled = rtv_pix > thres;

      LogMessage(3, std::format("SSAA::OnRenderResolutionFound(): SSAA {} (Render: {}x{}, Output: {}x{}, DLL: {})", enabled ? "enabled" : "disabled", render_resolution.x, render_resolution.y, device_data.output_resolution.x, device_data.output_resolution.y, Installation::DLLs::SSAAEnable != nullptr).c_str());
   }
   
   // DEPRECATED: we suppress downsample final shader used by SSAA // TODO: del
   //// normal Final isn't drawn when SSAA. we must find other ways to check
   //bool IsFinalDrawing(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   //{
   //   // gatekeep: enabled
   //   if (!enabled) return false;

   //   // gatekeep: ps 
   //   if (ps != 0x26AF16B8) return false;

   //   // gatekeep: when not drawn tonemap (pause or whatever)
   //   if (!TonemapInfo::GetDrawnTonemap(cb_luma_global_settings.GameSettings.TonemapInfo))
   //   {
   //      // check if RTV0 matches is main UI
   //      ComPtr<ID3D11RenderTargetView> rtv0;
   //      native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
   //      ComPtr<ID3D11Resource> rtv0_resource;
   //      rtv0->GetResource(rtv0_resource.put());
   //      uint64_t rtv0_handle = reinterpret_cast<uint64_t>(rtv0_resource.get());
   //      if (rtv0_handle != RenderTracker::res_main_ui_handle) return false;
   //   }
   //   
   //   // success!
   //   return true;
   //}

   void OnDrawFinal(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      if (!enabled) return;

      // set PS to ours
      native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_Final)).get(), nullptr, 0);

      // set linear sampler s1
      const std::array<ID3D11SamplerState*, 1> samplers = { device_data.sampler_state_linear.get() };
      native_device_context->PSSetSamplers(1, samplers.size(), samplers.data());
   }

   void OnPresent()
   {

   }
}

namespace XeGTAO // partial
{
   bool DoesXeGTAORequireDepthBuffer();
}

namespace MSAA
{
   constexpr std::array<uint8_t, 5> samplecount_array = { 1, 2, 4, 8, 16 };;
   uint GetSampleCountFromUser(int user)
   {
      user = std::clamp(user, 0, static_cast<int>(samplecount_array.size()) - 1);
      return static_cast<uint>(samplecount_array[user]);
   }
   
   std::array<int8_t, 5> quality_array = {-1, -1, -1, -1, -1};
   void ResetQualityArray() { quality_array.fill(-1); }
   void BuildQualityArray(ID3D11Device* native_device)
   {
      [[likely]] if (quality_array[0] == 0) return; // already built
      quality_array[0] = 0;

      uint output;
      native_device->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_FLOAT, 2, &output);
      quality_array[1] = output - 1;
      native_device->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_FLOAT, 4, &output);
      quality_array[2] = output - 1;
      native_device->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_FLOAT, 8, &output);
      quality_array[3] = output - 1;
      native_device->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_FLOAT, 16, &output);
      quality_array[4] = output - 1;
   }
   int TryGetQualityFromUser(ID3D11Device* native_device, int user) // -1 = fail
   {
      BuildQualityArray(native_device);
      user = std::clamp(user, 1, static_cast<int>(quality_array.size()) - 1);
      return static_cast<uint>(quality_array[user]);
   }

   //////////////////////////////////////////////////////////////////////////////////////////////////////////
   
   bool IsEnabled() { return ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_MSAA); }

   enum State : uint8_t
   {
      Waiting,
      ReplacedAndDrawing,
      ResolvedAndRestored,
   };
   State state = Waiting; // denotes current state, where the switch will do stuff for next state before changing to that state
   bool IsDrawing() { return state == ReplacedAndDrawing; } // replaced and allowing ps to

   enum StateTransparentOverlay : uint8_t
   {
      Overlay_NotDrawn,
      Overlay_DrawingNextRequiresCopy,
      Overlay_CompositeNextRequiresCopyBack,
      Overlay_CopyResourceBack,
      Overlay_Resolved,
   };
   StateTransparentOverlay state_transparent_overlay = Overlay_NotDrawn;
   uint64_t transparent_overlay_rtv_handle = 0; // main color is copied to this before more is drawn on top

   int8_t state_draws_since_last_depth_resolve = -1; // while in ReplacedAndDrawing, redundant otherwise
   bool state_has_replaced_at_least_once = false;
   bool state_guarantee_need_rebind_token = false;
   bool state_was_contour_no_sss_generate_last_draw = false;

   // std::unordered_map<uint32_t, int8_t> relevant_shaders_to_main_color_srv = { 
   //    {0xF94D4A4A, -1}, // random write before transparency (sun_no_textured_ps)
   //    {0x043F4B65, 1}, // DoF uses scene color + prefiltered depth to blur
   //    {0x68722F15, 0}, // Downsample for bloom & autoexposure
   //    // TODO: 0xEAEE5F62 transparency ps (see MSAA::OnCopyResource). currently, XeGTAO doesn't break because there's usually sun_no_textured_ps before it. 
   // };

   namespace Shaders
   {
      // file name
      constexpr const char* Luma_MegaMix_MSAAResolve = "Luma_MegaMix_MSAAResolve";

      // shader name
      constexpr const char* Luma_MegaMix_MSAAResolve_FullDepthMaxToOriginal = "Luma_MegaMix_MSAAResolve_FullDepthMaxToOriginal";
      constexpr const char* Luma_MegaMix_MSAAResolve_FullDepthMinToOriginal = "Luma_MegaMix_MSAAResolve_FullDepthMinToOriginal";
      constexpr const char* Luma_MegaMix_MSAAResolve_FastDepthToOriginal = "Luma_MegaMix_MSAAResolve_FastDepthToOriginal";
      constexpr const char* Luma_MegaMix_MSAAResolve_FastColorAndDepthToOriginal = "Luma_MegaMix_MSAAResolve_FastColorAndDepthToOriginal";

      void OnInit()
      {
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_MSAAResolve_FullDepthMaxToOriginal), ShaderDefinition{ Luma_MegaMix_MSAAResolve, D3D11_SHVER_PIXEL_SHADER, nullptr, "FullDepthMaxToOriginal", {{}} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_MSAAResolve_FullDepthMinToOriginal), ShaderDefinition{ Luma_MegaMix_MSAAResolve, D3D11_SHVER_PIXEL_SHADER, nullptr, "FullDepthMinToOriginal", {{}} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_MSAAResolve_FastDepthToOriginal), ShaderDefinition{ Luma_MegaMix_MSAAResolve, D3D11_SHVER_PIXEL_SHADER, nullptr, "FastDepthToOriginal", {{}} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_MSAAResolve_FastColorAndDepthToOriginal), ShaderDefinition{ Luma_MegaMix_MSAAResolve, D3D11_SHVER_PIXEL_SHADER, nullptr, "FastColorAndDepthToOriginal", {{}} });
      }
   }

   namespace Resources
   {
      uint8_t sample_count = 0;
      
      // color
      ComPtr<ID3D11Texture2D> color_tex;
      ComPtr<ID3D11ShaderResourceView> color_srv;
      ComPtr<ID3D11RenderTargetView> color_rtv;

      // nonsss contour mask (kms moment)
      ComPtr<ID3D11Texture2D> nonsss_contour_mask_tex;
      ComPtr<ID3D11ShaderResourceView> nonsss_contour_mask_srv;
      ComPtr<ID3D11RenderTargetView> nonsss_contour_mask_rtv;
      
      // depth
      ComPtr<ID3D11Texture2D> depth_tex;
      ComPtr<ID3D11ShaderResourceView> depth_srv;
      ComPtr<ID3D11DepthStencilView> depth_dsv;
      
      // originals
      ComPtr<ID3D11RenderTargetView> orig_rtv0;
      ComPtr<ID3D11RenderTargetView> orig_rtv1;
      ComPtr<ID3D11DepthStencilView> orig_dsv;

      // DSS that always write for ResolveMSAA()
      ComPtr<ID3D11DepthStencilState> resolve_dss;

      void Reset()
      {
         sample_count = 0;
         color_tex.reset(); color_srv.reset(); color_rtv.reset();
         nonsss_contour_mask_tex.reset(); nonsss_contour_mask_srv.reset(); nonsss_contour_mask_rtv.reset();
         depth_tex.reset(); depth_srv.reset(); depth_dsv.reset();
         orig_rtv0.reset(); orig_rtv1.reset(); orig_dsv.reset();
         resolve_dss.reset();
      }
      
      // returns: if ready
      bool Create(ID3D11Device* native_device)
      {
         // gatekeep
         [[likely]] if (sample_count > 0) return true;
         if (RenderTracker::res_main_color_size.x == 0 || RenderTracker::res_main_color_size.y == 0) return false;
         if (RenderTracker::res_main_depth_size.x == 0 || RenderTracker::res_main_depth_size.y == 0) return false;

         // CUSTOM_MSAA -> 2x, 4x, 8x, 16x
         int user = ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_MSAA);
         ASSERT_MSG(!user == 0, "MSAA::TryCreate(): user == 0");
         sample_count = GetSampleCountFromUser(user);

         auto quality = TryGetQualityFromUser(native_device, user); 
         [[unlikely]] if (quality < 0)
         {
            MessageBoxA(nullptr, std::format("Main Color:\nYour GPU denied MSAA {}x.\nDisabling feature.", sample_count).c_str(), "Luma", MB_ICONWARNING | MB_OK);
            LogMessage(2, std::format("MSAA::TryCreate(): MSAA {}x not supported.", sample_count).c_str());
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_MSAA, 0);
            sample_count = 0;
            return false;
         }

         // desc
         D3D11_TEXTURE2D_DESC desc = {};
         desc.Width = RenderTracker::res_main_color_size.x;
         desc.Height = RenderTracker::res_main_color_size.y;
         desc.MipLevels = 1;
         desc.ArraySize = 1;
         desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
         desc.SampleDesc.Count = sample_count;
         desc.SampleDesc.Quality = quality;
         desc.Usage = D3D11_USAGE_DEFAULT;
         desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         desc.CPUAccessFlags = 0;
         desc.MiscFlags = 0;

         // color
         auto hr0 = native_device->CreateTexture2D(&desc, nullptr, color_tex.put()); ASSERT_MSG(SUCCEEDED(hr0), "MSAA::TryCreate() hr0");
         auto hr1 = native_device->CreateShaderResourceView(color_tex.get(), nullptr, color_srv.put()); ASSERT_MSG(SUCCEEDED(hr1), "MSAA::TryCreate() hr1");
         auto hr2 = native_device->CreateRenderTargetView(color_tex.get(), nullptr, color_rtv.put()); ASSERT_MSG(SUCCEEDED(hr2), "MSAA::TryCreate() hr2");
         
         // depth
         desc.Width = RenderTracker::res_main_depth_size.x;
         desc.Height = RenderTracker::res_main_depth_size.y;
         desc.Format = DXGI_FORMAT_R32_TYPELESS;
         desc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
         auto hr6 = native_device->CreateTexture2D(&desc, nullptr, depth_tex.put()); ASSERT_MSG(SUCCEEDED(hr6), "MSAA::TryCreate() hr6");
         D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
         srv_desc.Format = DXGI_FORMAT_R32_FLOAT;
         srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
         auto hr7 = native_device->CreateShaderResourceView(depth_tex.get(), &srv_desc, depth_srv.put()); ASSERT_MSG(SUCCEEDED(hr7), "MSAA::TryCreate() hr7");
         D3D11_DEPTH_STENCIL_VIEW_DESC dsv_desc = {};
         dsv_desc.Format = DXGI_FORMAT_D32_FLOAT;
         dsv_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;
         auto hr8 = native_device->CreateDepthStencilView(depth_tex.get(), &dsv_desc, depth_dsv.put()); ASSERT_MSG(SUCCEEDED(hr8), "MSAA::TryCreate() hr8");

         // dss always write
         D3D11_DEPTH_STENCIL_DESC dss_desc = {};
         dss_desc.DepthEnable = TRUE;
         dss_desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
         dss_desc.DepthFunc = D3D11_COMPARISON_ALWAYS;
         dss_desc.StencilEnable = FALSE;
         auto hr9 = native_device->CreateDepthStencilState(&dss_desc, resolve_dss.put()); ASSERT_MSG(SUCCEEDED(hr9), "MSAA::TryCreate() hr9");

         return true;
      }

      bool CreateNonSSSContourMask(ID3D11Device* native_device)
      {
         // gatekeep
         [[likely]] if (nonsss_contour_mask_tex) return true;
         if (RenderTracker::res_main_color_size.x == 0 || RenderTracker::res_main_color_size.y == 0) return false;
         ASSERT_MSG(sample_count > 0, "MSAA::CreateNonSSSContourMask() sample_count == 0");
         
         // CUSTOM_MSAA -> 2x, 4x, 8x, 16x // TODO: reduce copy paste
         int user = ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_MSAA);
         ASSERT_MSG(!user == 0, "MSAA::TryCreate(): user == 0");

         auto quality = TryGetQualityFromUser(native_device, user); 
         [[unlikely]] if (quality < 0)
         {
            MessageBoxA(nullptr, std::format("Main Color:\nYour GPU denied MSAA {}x.\nDisabling feature.", sample_count).c_str(), "Luma", MB_ICONWARNING | MB_OK);
            LogMessage(2, std::format("MSAA::TryCreate(): MSAA {}x not supported.", sample_count).c_str());
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_MSAA, 0);
            sample_count = 0;
            return false;
         }
         
         // desc
         D3D11_TEXTURE2D_DESC desc = {};
         desc.Width = RenderTracker::res_main_color_size.x;
         desc.Height = RenderTracker::res_main_color_size.y;
         desc.MipLevels = 1;
         desc.ArraySize = 1;
         desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
         desc.SampleDesc.Count = sample_count;
         desc.SampleDesc.Quality = 0;
         desc.Usage = D3D11_USAGE_DEFAULT;
         desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         desc.CPUAccessFlags = 0;
         desc.MiscFlags = 0;

         // create
         auto hr0 = native_device->CreateTexture2D(&desc, nullptr, nonsss_contour_mask_tex.put()); ASSERT_MSG(SUCCEEDED(hr0), "MSAA::CreateNonSSSContourMask() hr0");
         auto hr1 = native_device->CreateShaderResourceView(nonsss_contour_mask_tex.get(), nullptr, nonsss_contour_mask_srv.put()); ASSERT_MSG(SUCCEEDED(hr1), "MSAA::CreateNonSSSContourMask() hr1");
         auto hr2 = native_device->CreateRenderTargetView(nonsss_contour_mask_tex.get(), nullptr, nonsss_contour_mask_rtv.put()); ASSERT_MSG(SUCCEEDED(hr2), "MSAA::CreateNonSSSContourMask() hr2");

         return true;
      }
   }

   enum ResolveMode : uint8_t
   {
      FullDepthMax,
      FullDepthMin,
      FastDepth,
      FastColorAndDepth,
      NonSSSContourMaskAndDepth, // FastColorAndDepth but with nonsss contour mask instead of main color
   };
   constexpr std::array<uint32_t, 5> resolve_mode_ps_hashes = {
      CompileTimeStringHash(Shaders::Luma_MegaMix_MSAAResolve_FullDepthMaxToOriginal),
      CompileTimeStringHash(Shaders::Luma_MegaMix_MSAAResolve_FullDepthMinToOriginal),
      CompileTimeStringHash(Shaders::Luma_MegaMix_MSAAResolve_FastDepthToOriginal),
      CompileTimeStringHash(Shaders::Luma_MegaMix_MSAAResolve_FastColorAndDepthToOriginal),
      CompileTimeStringHash(Shaders::Luma_MegaMix_MSAAResolve_FastColorAndDepthToOriginal),
   };
   void ResolveMSAA_Internal(ID3D11DeviceContext* native_device_context, DeviceData& device_data, ResolveMode mode, bool is_cache_and_restore_state)
   {
      ASSERT_MSG(Resources::sample_count > 0, "MSAA::ResolveDepthMSAA() Resources::sample_count == 0");
      ASSERT_MSG(Resources::depth_srv, "MSAA::ResolveDepthMSAA() Resources::depth_srv == nullptr");
      ASSERT_MSG(Resources::orig_dsv, "MSAA::ResolveDepthMSAA() Resources::orig_dsv == nullptr");
      ASSERT_MSG(state == ReplacedAndDrawing, "MSAA::ResolveDepthMSAA() state != Replaced");
      ASSERT_MSG(mode < resolve_mode_ps_hashes.size(), "MSAA::ResolveDepthMSAA() mode >= resolve_mode_ps_hashes.size()");

      // gatekeep: already fresh
      if (state_draws_since_last_depth_resolve == 1) return;
      state_draws_since_last_depth_resolve = 0;

      // cache
      DrawStateStack<DrawStateStackType::SimpleGraphics> dss; // TODO: do manually?
      ASSERT_ONCE_MSG(dss.srv_num == 3, "WTH! Is DrawStateStackType::SimpleGraphics srv_num != 3?!?!");
      if (is_cache_and_restore_state) dss.Cache(native_device_context, 0);

      // ps
      native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
      native_device_context->IASetInputLayout(nullptr);

      D3D11_VIEWPORT vp;
      vp.TopLeftX = 0.0f;
      vp.TopLeftY = 0.0f;
      vp.Width    = RenderTracker::res_main_depth_size.x;
      vp.Height   = RenderTracker::res_main_depth_size.y;
      vp.MinDepth = 0.0f;
      vp.MaxDepth = 1.0f;
      native_device_context->RSSetViewports(1, &vp);

      D3D11_RECT rect;
      rect.left   = 0;
      rect.top    = 0;
      rect.right  = RenderTracker::res_main_depth_size.x;
      rect.bottom = RenderTracker::res_main_depth_size.y;
      native_device_context->RSSetScissorRects(1, &rect);
      native_device_context->RSSetState(nullptr);
      
      constexpr ID3D11RenderTargetView* null_rtv = nullptr;
      ID3D11RenderTargetView* rtv_effective = null_rtv;
         if (mode == FastColorAndDepth) rtv_effective = Resources::orig_rtv0.get(); // main color
         else if (mode == NonSSSContourMaskAndDepth) rtv_effective = Resources::orig_rtv1.get(); // nonsss contour mask
      native_device_context->OMSetRenderTargets(1, &rtv_effective, Resources::orig_dsv.get()); // original is not an RTV res
      native_device_context->OMSetDepthStencilState(Resources::resolve_dss.get(), 0);
      
      constexpr ID3D11BlendState* blend_state_null = nullptr; // because 
      constexpr FLOAT blend_factor[4] = { 1.f, 1.f, 1.f, 1.f };
      native_device_context->OMSetBlendState(blend_state_null, blend_factor, 0xFFFFFFFF);

      const std::array<ID3D11ShaderResourceView*, 2> srvs = { mode != NonSSSContourMaskAndDepth ? Resources::color_srv.get() : Resources::nonsss_contour_mask_srv.get(), Resources::depth_srv.get() };
      native_device_context->PSSetShaderResources(0, srvs.size(), srvs.data());

      native_device_context->VSSetShader(device_data.native_vertex_shaders[CompileTimeStringHash("Copy VS")].get(), nullptr, 0);

      const auto ps_hash = resolve_mode_ps_hashes[mode];
      native_device_context->PSSetShader(device_data.native_pixel_shaders[ps_hash].get(), nullptr, 0);

      native_device_context->Draw(4, 0);
      
      // restore
      dss.Restore(native_device_context, true, true);
   }

   // called by XeGTAO, requests resolve
   void ResolveMSAA_XeGTAO(ID3D11DeviceContext* native_device_context, DeviceData& device_data, uint32_t ps)
   {
      // ASSERT_MSG(ps == 0xF94D4A4A || ps == 0xF268BF9B, "MSAA::XeGTAO_ResolveMSAA() requested when not sun_no_textured_ps / sun"); // extremely rare case: Wintry Winds without sun
      // ASSERT_MSG(*MemoryHack::ptr_pvTimeSec() <= 0.1f || state_draws_since_last_depth_resolve == -1, "MSAA::XeGTAO_ResolveMSAA() requested when not in ReplacedAndDrawing"); 
      if (state_draws_since_last_depth_resolve == 0) // already fresh
      {
         if constexpr (DEVELOPMENT) LogMessage(3, std::format("MSAA::ResolveMSAA_XeGTAO(): Already fresh, skipping resolve for ps={:#010x}.", ps).c_str());
         return; 
      }
      ResolveMSAA_Internal(native_device_context, device_data, FastDepth, false);
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;
      
      if (!IsEnabled()) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;

      // keep count of last depth resolve
      if (state_draws_since_last_depth_resolve >= 1) state_draws_since_last_depth_resolve++;

      // Must Resolve!
      constexpr std::array<uint32_t, 3> must_resolve_shader = {
         0x83AE9A79,                     // DoF start
         0x757CC85C,                     // ghost
         ShaderHashesLists::Downsample0, // Downsample for bloom & autoexposure
      };
      bool is_must_resolve_shader = state_has_replaced_at_least_once && state < ResolvedAndRestored && std::ranges::contains(must_resolve_shader, ps);
      if (is_must_resolve_shader) state = ReplacedAndDrawing; // skip for possibility of resolving

      // machine
      switch (state)
      {
         case Waiting:
         {
            if (!state_guarantee_need_rebind_token)
            {
               // gatekeep: N/A (very required, since SSS uses main color buffer too)
               if (!RenderTracker::IsMainColorBeingOrHasBeenDrawnTo()) break;

               // RTVs & DSV
               std::array<ID3D11RenderTargetView*, 2> rtvs_array = { nullptr };
               native_device_context->OMGetRenderTargets(rtvs_array.size(), rtvs_array.data(), Resources::orig_dsv.put());
               Resources::orig_rtv0.attach(rtvs_array[0]);
               Resources::orig_rtv1.attach(rtvs_array[1]); // can be null

               // gatekeep: null
               if (Resources::orig_rtv0 == nullptr || Resources::orig_dsv == nullptr) break;

               // gatekeep: RTV0 matches
               ComPtr<ID3D11Resource> rtv_res;
               Resources::orig_rtv0->GetResource(rtv_res.put());
               uint64_t rtv0_handle = reinterpret_cast<uint64_t>(rtv_res.get());
               if (rtv0_handle != RenderTracker::res_main_color_handle) break;

               // ASSERT: DSV matches
               if (DEVELOPMENT)
               {
                  ComPtr<ID3D11Resource> dsv_res;
                  Resources::orig_dsv->GetResource(dsv_res.put());
                  uint64_t dsv_handle = reinterpret_cast<uint64_t>(dsv_res.get());
                  ASSERT_MSG(dsv_handle == RenderTracker::res_main_depth_handle, "MSAA::OnDrawOrDispatch() DSV doesn't match main depth res");
               }

               // create resources
               [[unlikely]] if (!Resources::Create(native_device)) return result;
               ASSERT_MSG(Resources::sample_count > 0, "MSAA::OnDrawOrDispatch() Resources::sample_count == 0");

               // create nonsss contour mask
               [[unlikely]] if (Resources::orig_rtv1 && !Resources::CreateNonSSSContourMask(native_device)) return result; // TODO: this is sooo trash, as the sub samples are not fully utilized.
               ASSERT_MSG(!(Resources::orig_rtv1 && !Resources::nonsss_contour_mask_rtv), "MSAA::OnDrawOrDispatch() Resources::orig_rtv1 && !Resources::nonsss_contour_mask_rtv");

               // clear black
               constexpr float clear_color[4] = { 0.f, 0.f, 0.f, 0.f };
               native_device_context->ClearRenderTargetView(Resources::color_rtv.get(), clear_color);
               if (Resources::orig_rtv1) native_device_context->ClearRenderTargetView(Resources::nonsss_contour_mask_rtv.get(), clear_color);
               native_device_context->ClearDepthStencilView(Resources::depth_dsv.get(), D3D11_CLEAR_DEPTH, 0.f, 0);
            }
            
            // replace RTV0 & DSV
            const std::array<ID3D11RenderTargetView*, 2> rtvs_array = { Resources::color_rtv.get(), Resources::nonsss_contour_mask_rtv.get() }; // inconsequential if RTV1 null
            native_device_context->OMSetRenderTargets(rtvs_array.size(), rtvs_array.data(), Resources::depth_dsv.get());

            // vp
            D3D11_VIEWPORT vp;
            vp.TopLeftX = 0.0f;
            vp.TopLeftY = 0.0f;
            vp.Width    = RenderTracker::res_main_color_size.x;
            vp.Height   = RenderTracker::res_main_color_size.y;
            vp.MinDepth = 0.0f;
            vp.MaxDepth = 1.0f;
            native_device_context->RSSetViewports(1, &vp);

            state = ReplacedAndDrawing;
            state_has_replaced_at_least_once = true;
            break;
         }
         case ReplacedAndDrawing:
         {
            // TODO: unknown specific reason, but overlay transparency (i.e. lens flare) in tonemap glitches to max strength if MSAA.
            
            // Must Resolve:
            if (is_must_resolve_shader)
            {
               // Full Resolve: color
               native_device_context->ResolveSubresource(RenderTracker::res_main_color.get(), 0, Resources::color_tex.get(), 0, DXGI_FORMAT_R16G16B16A16_FLOAT); // hardware

               // Full Resolve: depth
               ResolveMode mode = FastDepth;
               bool is_downsample = ps == ShaderHashesLists::Downsample0; // too late to need depth resolve
               bool is_depth_resolve_required = !is_downsample || AntiAliasing::DoesAARequireDepthBuffer() || XeGTAO::DoesXeGTAORequireDepthBuffer();
               if (is_depth_resolve_required)
               {
                  if (ps == 0x83AE9A79) mode = FullDepthMax; // required to not let DoF bleed
                  ResolveMSAA_Internal(native_device_context, device_data, mode, true);
               }
               
               state = ResolvedAndRestored;
               break;
            }
            
            // SPECIAL backtrack: depth_copy requires rebind
            if (ps == 0x68F1F24A)
            {
               ASSERT_ONCE_MSG(RenderTracker::ps_prev == 0xF94D4A4A || RenderTracker::ps_prev == 0xF268BF9B, "MSAA::OnDrawOrDispatch() depth_copy ps without sun_no_textured_ps prior"); // TODO: how is this erroring???
               ResolveMSAA_Internal(native_device_context, device_data, FastDepth, true); // resolve for this draw
               state = Waiting; // backtrack
               state_guarantee_need_rebind_token = true; // force rebind next draw
               break;
            }
            
            // SPECIAL: NonSSS Contour Create Edges needs mask & depth
            if (ps == ShaderHashesLists::NPRContourEdgesNonSSS)
            {
               // resolve both mask & depth (best to do prepass because ps samples multiple times)
               ASSERT_MSG(Resources::orig_rtv1 != nullptr, "MSAA::OnDrawOrDispatch() NonSSS Contour Create Edges ps without RTV1 prior");
               ASSERT_MSG(Resources::nonsss_contour_mask_rtv != nullptr, "MSAA::OnDrawOrDispatch() NonSSS Contour Create Edges ps without nonsss_contour_mask_rtv prior");
               ResolveMSAA_Internal(native_device_context, device_data, NonSSSContourMaskAndDepth, true);
               state_was_contour_no_sss_generate_last_draw = true;
               break; // should end up in below case next draw (nvm, it can be dumb and never resolve!)
            }

            // SPECIAL backtrack: Contour Resolve needs depth & rebind
            if (ps == ShaderHashesLists::NPRContourResolve)
            {
               // resolve
               if (!state_was_contour_no_sss_generate_last_draw) // redundant if previous already resolved depth
               {
                  // ASSERT_MSG(RenderTracker::ps_prev == 0xF94D4A4A || RenderTracker::ps_prev == ShaderHashesLists::NPRContourEdgesNonSSS, "MSAA::OnDrawOrDispatch() NPR Contour ps without sun_no_textured_ps prior"); // TODO: how is this erroring???
                  
                  // unbind SRV10 (main depth)
                  ComPtr<ID3D11ShaderResourceView> srv10;
                  native_device_context->PSGetShaderResources(10, 1, srv10.put()); // TODO: let RenderTracker make SRV and use that
                  ID3D11ShaderResourceView* null_srv = nullptr;
                  native_device_context->PSSetShaderResources(10, 1, &null_srv);
                  
                  // resolve depth (best to do prepass because ps samples multiple times)
                  ResolveMSAA_Internal(native_device_context, device_data, FullDepthMin, true);

                  // rebind
                  native_device_context->PSSetShaderResources(10, 1, &srv10); // SRV10
               }
               
               // bind color RTV0
               native_device_context->OMSetRenderTargets(1, &Resources::color_rtv, nullptr); // msaa color RTV0
               
               state = Waiting; // backtrack
               state_guarantee_need_rebind_token = true; // force rebind next draw
               break;
            }
            
            // SPECIAL force success: transparent overlay drawing
            if (state_transparent_overlay == Overlay_DrawingNextRequiresCopy)
            {
               // RTV0 & DVS
               ASSERT_MSG(transparent_overlay_rtv_handle != 0, "MSAA::OnDrawOrDispatch() transparent_overlay_rtv_handle == 0");
               ComPtr<ID3D11RenderTargetView> rtv;
               ComPtr<ID3D11DepthStencilView> dsv;
               native_device_context->OMGetRenderTargets(1, rtv.put(), dsv.put());
               ASSERT_MSG(rtv != nullptr, "MSAA::OnDrawOrDispatch() Overlay_Drawing RTV0 == nullptr");
               ASSERT_MSG(dsv != nullptr, "MSAA::OnDrawOrDispatch() Overlay_Drawing DSV == nullptr");
               [[unlikely]] if (rtv == nullptr || dsv == nullptr) break; // gatekeep

               // RTV
               ComPtr<ID3D11Resource> rtv_res;
               rtv->GetResource(rtv_res.put());
               uint64_t rtv_handle = reinterpret_cast<uint64_t>(rtv_res.get());
               ASSERT_MSG(rtv_handle == transparent_overlay_rtv_handle, "MSAA::OnDrawOrDispatch() RTV0 doesn't match transparent_overlay_rtv_handle");
               [[unlikely]] if (rtv_handle != transparent_overlay_rtv_handle) break; // gatekeep

               // DSV
               ComPtr<ID3D11Resource> dsv_res;
               dsv->GetResource(dsv_res.put());
               uint64_t dsv_handle = reinterpret_cast<uint64_t>(dsv_res.get());
               ASSERT_MSG(dsv_handle == RenderTracker::res_main_depth_handle, "MSAA::OnDrawOrDispatch() DSV doesn't match main depth res");
               [[unlikely]] if (dsv_handle != RenderTracker::res_main_depth_handle) break; // gatekeep

               // Full Resolve: Color & Depth
               native_device_context->ResolveSubresource(RenderTracker::res_main_color.get(), 0, Resources::color_tex.get(), 0, DXGI_FORMAT_R16G16B16A16_FLOAT); // hardware
               ResolveMSAA_Internal(native_device_context, device_data, FastDepth, true); // resolve for this draw
               native_device_context->CopyResource(rtv_res.get(), RenderTracker::res_main_color.get()); // do the copy we prevented earlier
               state_transparent_overlay = Overlay_CompositeNextRequiresCopyBack;
               state = ResolvedAndRestored;
               break;
            }
            
            // Not relevant or FAILED
            if (DEVELOPMENT)
            {
               static std::unordered_set<uint32_t> seen_shaders;
                  
               // Check RTV0 & DSV is as expected. Else, this mean an unaccounted path!
               ComPtr<ID3D11RenderTargetView> rtv0;
               ComPtr<ID3D11DepthStencilView> dsv;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), dsv.put());

               // try add to unaccounted_shaders
               if (!seen_shaders.contains(ps))
               {
                  seen_shaders.insert(ps);

                  if (rtv0 == nullptr)
                  {
                     ASSERT_MSG(rtv0 == nullptr, "MSAA Debug Shader Track: dsv_res != nullptr");
                     LogMessage(1, std::format("MSAA Debug Shader Track: ps 0x{:08X} RTV0 == nullptr", ps).c_str());
                  }
                  else if (dsv == nullptr)
                  {
                     ASSERT_MSG(dsv == nullptr, "MSAA Debug Shader Track: rtv0_res != nullptr");
                     LogMessage(1, std::format("MSAA Debug Shader Track: ps 0x{:08X} DSV == nullptr", ps).c_str());
                  }
                  else
                  {
                     ComPtr<ID3D11Resource> rtv0_res;
                     ComPtr<ID3D11Resource> dsv_res;
                     rtv0->GetResource(rtv0_res.put());
                     dsv->GetResource(dsv_res.put());
                        
                     ComPtr<ID3D11Resource> orig_rtv_res;
                     Resources::orig_rtv0->GetResource(orig_rtv_res.put());
                     ComPtr<ID3D11Resource> orig_dsv_res;
                     Resources::orig_dsv->GetResource(orig_dsv_res.put());

                     if (dsv_res != orig_dsv_res && dsv_res != Resources::depth_tex)
                     {
                        ASSERT_MSG(dsv_res == orig_dsv_res, "MSAA Debug Shader Track: DSV unbound");
                        LogMessage(1, std::format("MSAA Debug Shader Track: ps 0x{:08X} DSV doesn't match original", ps).c_str());
                     } 
                     else if (rtv0_res != orig_rtv_res && rtv0_res != Resources::color_tex)
                     {
                        ASSERT_MSG(rtv0_res == orig_rtv_res, "MSAA Debug Shader Track: RTV unbound");
                        LogMessage(1, std::format("MSAA Debug Shader Track: ps 0x{:08X} RTV0 doesn't match original", ps).c_str());
                     }
                  }
               }
            }
            
            break;
         }
         case ResolvedAndRestored:
         {
            // resolve transparency ps (SRV0: transparent overlay, SRV1: copied main color, RTV0: main color)
            if (state_transparent_overlay == Overlay_CopyResourceBack && ps == 0xEAEE5F62)
               state_transparent_overlay = Overlay_Resolved;
            
            break;
         }
         default:
            break;
      }

      return result;
   }

   void OnInit()
   {
      Shaders::OnInit();
   }

   // true to prevent
   bool OnCopyResource(uint64_t src_handle, uint64_t dst_handle)
   {
      bool is_prevent = false;
      
      // handles transparency overlay drawing with 0xEAEE5F62 ps composite
      if (src_handle == RenderTracker::res_main_color_handle)
      {
         if (IsDrawing())
         {
            ASSERT_MSG(state_transparent_overlay == Overlay_NotDrawn, "MSAA::OnCopyResource(): another overlay is drawing!?!?");
            state_transparent_overlay = Overlay_DrawingNextRequiresCopy;
            transparent_overlay_rtv_handle = dst_handle;
            is_prevent = true; 
         }
         else if (state_transparent_overlay == Overlay_CompositeNextRequiresCopyBack)
         {
            // (these pair of CopyResource() surrounds around drawing, followed by 0xEAEE5F62 composite)
            ASSERT_MSG(state == ResolvedAndRestored, "MSAA::OnCopyResource(): state != ResolvedAndRestored");
            state_transparent_overlay = Overlay_CopyResourceBack;
         }
      }
      
      return is_prevent;
   }

   void OnTonemapAndFinalDraw()
   {
      // should have ended
      ASSERT_MSG(!IsDrawing(), "MSAA::OnTonemapOrFinalDraw(): never resolved");
      ASSERT_MSG(state_transparent_overlay == Overlay_NotDrawn || state_transparent_overlay == Overlay_Resolved, "MSAA::OnTonemapOrFinalDraw(): overlay never resolved");

      // force end
      state = ResolvedAndRestored;
      state_transparent_overlay = Overlay_Resolved;
   }

   void OnPresent()
   {
      // restart
      state = Waiting;
      state_transparent_overlay = Overlay_NotDrawn;
      state_draws_since_last_depth_resolve = -1;
      state_has_replaced_at_least_once = false;
      state_guarantee_need_rebind_token = false;
      state_was_contour_no_sss_generate_last_draw = false;
   }

   void HardReset()
   {
      Resources::Reset();
   }

   void OnInitSwapchain()
   {
      HardReset();
      ResetQualityArray();
   }
}

namespace MotionVectors
{
   bool enabled;
   constexpr const char* reshadesave_enabled = "MotionVectorsEnabled";
   bool IsEnabled() { return enabled; }
   
   enum State : uint8_t
   {
      SetupFindCBs,
      Active,
   };
   State state = SetupFindCBs;
   
   struct Item
   {
      // array of rgb32f SV_POSITION
      // int vertex index count
      // array of skinning weights

      // equality: same vertex index count, then if collide, compare 
   };

   namespace Shaders
   {
      constexpr const char* Luma_MegaMix_MotionVectors = "Luma_MegaMix_MotionVectors"; // file

      void OnInit()
      {
         
      }
   }

   namespace Resources
   {
      ComPtr<ID3D11Buffer> cb_scene;
      ComPtr<ID3D11Buffer> cb_batch;
      ComPtr<ID3D11Buffer> cb_skinning;

      // mvs
      ComPtr<ID3D11Texture2D> mvs_tex;
      ComPtr<ID3D11ShaderResourceView> mvs_srv;
      ComPtr<ID3D11RenderTargetView> mvs_rtv;

      // depth dsv
      ComPtr<ID3D11Texture2D> depth_tex;
      ComPtr<ID3D11DepthStencilView> depth_dsv;
      ComPtr<ID3D11ShaderResourceView> depth_srv;

      void Reset() { cb_skinning.reset(); }
      
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps, uint32_t vs)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;

      // gatekeep
      if (!IsEnabled()) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;
      if (!RenderTracker::IsMainColorBeingOrHasBeenDrawnTo()) return result; // too early
      
      // machine
      switch (state)
      {
         [[unlikely]] case SetupFindCBs:
         {
            // wait for useful vs
            constexpr std::array<uint32_t, 4> vs_setup_useful = {
               0x163FFFFE, // cloth
               0x8A058E28, // eye
               0x392DBD67, // skin
               0xB826AF2E, // hair
            };
            if (!std::ranges::contains(vs_setup_useful, vs)) break;

            // check RTV
            ComPtr<ID3D11RenderTargetView> rtv;
            native_device_context->OMGetRenderTargets(1, rtv.put(), nullptr);
            ASSERT_MSG(rtv != nullptr, "MotionVectors: failed to find RTV");
            
            ComPtr<ID3D11Resource> rtv_res;
            rtv->GetResource(rtv_res.put());
            uint64_t rtv_handle = reinterpret_cast<uint64_t>(rtv_res.get());

            if (rtv_handle != RenderTracker::res_main_color_handle && rtv_handle != reinterpret_cast<uint64_t>(MSAA::Resources::color_tex.get())) break;

            // get cbs
            //   Shader    cb0
            //   Scene     cb1
            //   Batch     cb2
            //   Skinning  cb3
            std::array<ID3D11Buffer*, 3> cb_array;
            native_device_context->VSGetConstantBuffers(1, cb_array.size(), cb_array.data());
            Resources::cb_scene.attach(cb_array[1-1]);
            Resources::cb_batch.attach(cb_array[2-1]);
            Resources::cb_skinning.attach(cb_array[3-1]);
            ASSERT_MSG(Resources::cb_scene != nullptr, "MotionVectors: failed to find cb_scene");
            ASSERT_MSG(Resources::cb_batch != nullptr, "MotionVectors: failed to find cb_batch");
            ASSERT_MSG(Resources::cb_skinning != nullptr, "MotionVectors: failed to find cb_skinning");

            state = Active;
            break;
         }
         case Active:
         {
            
            break;
         }
         default:
            break;
      }

      return result;
   }
}

namespace SeparableUI
{
   enum State : uint8_t
   {
      Final,
      FirstUIDraw,
      Swapchain,
      Done,
   };
   State state = Final; // denotes what comes next

   bool IsEnabled() { return ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_SEPARABLEUI); }
   
   namespace Resources
   {
      ComPtr<ID3D11ShaderResourceView> srv;
      ComPtr<ID3D11RenderTargetView> rtv;

      void Reset() { srv.reset(); rtv.reset(); }
      
      void Create(ID3D11Device* native_device)
      {
         // gatekeeps
         [[likely]] if (srv != nullptr) return;
         if (RenderTracker::res_main_ui_size.x == 0 || RenderTracker::res_main_ui_size.y == 0) return; // not ready yet
         
         // tex
         ComPtr<ID3D11Texture2D> tex;
         D3D11_TEXTURE2D_DESC tex_desc = {};
         tex_desc.Width = RenderTracker::res_main_ui_size.x;
         tex_desc.Height = RenderTracker::res_main_ui_size.y;
         tex_desc.MipLevels = 1;
         tex_desc.ArraySize = 1;
         tex_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; // TODO: 11/10f?
         tex_desc.SampleDesc.Count = 1;
         tex_desc.Usage = D3D11_USAGE_DEFAULT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.CPUAccessFlags = 0;
         tex_desc.MiscFlags = 0;
         
         auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr0), "SeparableUI::Create() hr0");

         auto hr1 = native_device->CreateShaderResourceView(tex.get(), nullptr, srv.put());
         ASSERT_MSG(SUCCEEDED(hr1), "SeparableUI::Create() hr1");

         auto hr2 = native_device->CreateRenderTargetView(tex.get(), nullptr, rtv.put());
         ASSERT_MSG(SUCCEEDED(hr2), "SeparableUI::Create() hr2");

         LogMessage(3, std::format("SeparableUI::Create() Created resources: {}x{}", tex_desc.Width, tex_desc.Height).c_str());
      }
   }

   // returns if requires RTV bind
   ID3D11RenderTargetView* OnDrawFinal(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      ID3D11RenderTargetView* result = nullptr;
      if (!IsEnabled()) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;

      // state
      ASSERT_MSG(state == Final, "SeparableUI::OnDrawFinal() state != Final");
      state = FirstUIDraw;

      // create resources
      Resources::Create(native_device);

      // clear
      constexpr float clear_color[4] = { 0.f, 0.f, 0.f, 1.f };
      native_device_context->ClearRenderTargetView(Resources::rtv.get(), clear_color);

      result = Resources::rtv.get();
      return result;
   }
   
   void OnDrawOrDispatch(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      if (!IsEnabled()) return;
      if (DEVELOPMENT && !IsModEnabled()) return;

      // state
      if (state != FirstUIDraw) return;
      state = Swapchain;

      // ignore if swapchain (case when there's no UI)
      if (ps == ShaderHashesLists::ToSwapchain) return;

      // replace RTV0-2 (else conflict, as currently bound to RTV2)
      ComPtr<ID3D11DepthStencilView> dsv; // TODO: remember from prev
      native_device_context->OMGetRenderTargets(0, nullptr, dsv.put());
      
      std::array<ID3D11RenderTargetView*, 3> rtv_array = { Resources::rtv.get(), nullptr, nullptr };
      native_device_context->OMSetRenderTargets(3, rtv_array.data(), dsv.get());
   }

   // returns if requires bindings
   bool OnDrawToSwapchain(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      // gatekeep
      if (!IsEnabled()) return false;
      if (DEVELOPMENT && !IsModEnabled()) return false;

      // state
      // ASSERT_MSG(!(RenderTracker::HasAllOriginalResources() && state == Swapchain), "SeparableUI::OnDrawSwapchain() state != Swapchain");
      state = Done;

      // bind SRV1
      native_device_context->PSSetShaderResources(1, 1, &Resources::srv);
      
      return true;
   }
   
   void OnPresent()
   {
      ASSERT_MSG(state != Swapchain && state != FirstUIDraw, "SeparableUI::OnPresent() state not resolved");
      state = Final; // reset
   }
   
   void OnLoad()
   {
      
   }
   
   void HardReset()
   {
      Resources::Reset();
   }

   void OnInitSwapchain(bool is_resolution_changed)
   {
      HardReset();
   }
}

namespace XeGTAO // partial
{
   bool enabled = false;
   constexpr const char* reshadesave_enabled = "XeGTAOEnabled";

   bool disallow_for_npr = true;
   constexpr const char* reshadesave_disallow_for_npr = "XeGTAODisallowForNPR";

   PUBLISHING_CONSTEXPR bool is_fog_dodge = true; // use fog dodging variant // TODO: still false pos, not enough dodge (Doubleganger) or too much (Secret Garden)

   int denoise_count = 3; // denoise the AO result
   constexpr const char* reshadesave_denoise = "XeGTAODenoise";

   PUBLISHING_CONSTEXPR bool debug_late = false;
   PUBLISHING_CONSTEXPR bool debug_skipsmooth = false;

   enum DebugOut : uint8_t
   {
      None,
      AO,
      Normals,
      Depth,
   };
   DebugOut debug_out = None;

   enum State : uint8_t
   {
      Unknown, // on boot
      Ready,  // ready to draw
      Done, // drawn, wait for next frame
   };
   State state = Unknown;
   
   bool DoesXeGTAORequireDepthBuffer() { return state == Ready; }

   // key: relevant shader that XeGTAO must insert to.
   // value: index to find main color RES. -1 means RTV.
   std::unordered_map<uint32_t, int8_t> relevant_shaders_to_main_color_srv = { 
      {0xF94D4A4A, -1}, // random write before transparency (sun_no_textured_ps)
      {0xF268BF9B, -1}, // random write before transparency (sun)
      {0x757CC85C, -1}, // lens flare (ghost)
      {0x043F4B65,  1}, // DoF uses scene color + prefiltered depth to blur
      {0x68722F15,  0}, // Downsample for bloom & autoexposure
      // TODO: 0xEAEE5F62 transparency ps (see MSAA::OnCopyResource). currently, XeGTAO doesn't break because there's usually sun_no_textured_ps before it. 
   };
   
   constexpr size_t DEPTH_MIP_LEVELS = 5;
   
   constexpr const char* Luma_MegaMix_XeGTAO = "Luma_MegaMix_XeGTAO"; //file name
   constexpr const char* Luma_XeGTAO_Prefilter = "XeGTAO Prefilter Depths CS";
   constexpr const char* Luma_XeGTAO_NormalGenerate = "XeGTAO Normals Generate CS";
   constexpr const char* Luma_XeGTAO_NormalSmooth1 = "XeGTAO Normals Smooth 1 CS";
   constexpr const char* Luma_XeGTAO_NormalSmooth2 = "XeGTAO Normals Smooth 2 CS";
   constexpr const char* Luma_XeGTAO_MainPass = "XeGTAO Main Pass CS";
   constexpr const char* Luma_XeGTAO_MainPassFog = "XeGTAO Main Pass Fog CS";
   constexpr const char* Luma_XeGTAO_DenoisePass1 = "XeGTAO Denoise Pass 1 CS";
   constexpr const char* Luma_XeGTAO_DenoisePass2 = "XeGTAO Denoise Pass 2 CS";
   constexpr const char* Luma_XeGTAO_Apply = "XeGTAO Apply PS";
   constexpr const char* Luma_XeGTAO_ApplyDbgNormals = "XeGTAO Apply Debug Normals PS";
   constexpr const char* Luma_XeGTAO_ApplyDbgDepth = "XeGTAO Apply Debug Depth PS";
   constexpr const char* Luma_XeGTAO_ApplyDbgAO = "XeGTAO Apply Debug AO PS";

   void OnInit()
   {
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_Prefilter),                ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "prefilter_depths16x16_cs" });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_NormalGenerate),           ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "normal_generate_cs" });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_NormalSmooth1),            ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "normal_smooth_cs" });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_NormalSmooth2),            ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "normal_smooth_cs", {{ "XEGTAO_NORMALSMOOTH_2ND", "1" }} });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_MainPass),                 ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "main_pass_cs" });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_MainPassFog),              ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "main_pass_cs" , { { "XEGTAO_FOG", "1" }} });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_DenoisePass1),             ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "denoise_pass_cs" });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_DenoisePass2),             ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_COMPUTE_SHADER, nullptr, "denoise_pass_cs", {{ "XEGTAO_FINAL_APPLY", "1" }} });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_Apply),                    ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_PIXEL_SHADER,   nullptr, "apply_ps" });
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_ApplyDbgNormals),          ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_PIXEL_SHADER,   nullptr, "apply_ps", {{ "XEGTAO_DEBUG_NORMALS", "1" }}});
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_ApplyDbgDepth),            ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_PIXEL_SHADER,   nullptr, "apply_ps", {{ "XEGTAO_DEBUG_DEPTH", "1" }}});
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_XeGTAO_ApplyDbgAO),               ShaderDefinition{ Luma_MegaMix_XeGTAO, D3D11_SHVER_PIXEL_SHADER,   nullptr, "apply_ps", {{ "XEGTAO_DEBUG_AO", "1" }}});
   }
   
   namespace CreatedResource
   {
      bool initialized = false;
      uint2 size_base = {}; // the base resolution, desired could be full like main color render target, or half
      uint2 size_half = {}; // 1/2 of base resolution, for smooth normals
      
      namespace PreFilteredDepth
      {
         D3D11_TEXTURE2D_DESC tex_desc;
         ComPtr<ID3D11Texture2D> tex = nullptr;

         std::array<ID3D11UnorderedAccessView*, DEPTH_MIP_LEVELS> uavs;
         
         ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      }

      namespace Depth32
      {
         D3D11_TEXTURE2D_DESC tex_desc;
         ComPtr<ID3D11Texture2D> tex = nullptr;

         ComPtr<ID3D11UnorderedAccessView> uav = nullptr;
         
         ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      }

      namespace Normals0
      {
         D3D11_TEXTURE2D_DESC tex_desc;
         ComPtr<ID3D11Texture2D> tex = nullptr;

         ComPtr<ID3D11UnorderedAccessView> uav = nullptr;
         
         ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      }
      
      namespace Normals1
      {
         D3D11_TEXTURE2D_DESC tex_desc;
         ComPtr<ID3D11Texture2D> tex = nullptr;
      
         ComPtr<ID3D11UnorderedAccessView> uav = nullptr;
         
         ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      }
      
      namespace Main0
      {
         D3D11_TEXTURE2D_DESC tex_desc;
         ComPtr<ID3D11Texture2D> tex = nullptr;

         ComPtr<ID3D11UnorderedAccessView> uav = nullptr;
         
         ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      }
      
      namespace Main1
      {
         // D3D11_TEXTURE2D_DESC tex_desc; // same as Main0
         ComPtr<ID3D11Texture2D> tex = nullptr;

         ComPtr<ID3D11UnorderedAccessView> uav = nullptr;
         
         ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      }
      
      // namespace MainColorDuped
      // {
      //    D3D11_TEXTURE2D_DESC tex_desc;
      //    ComPtr<ID3D11Texture2D> tex = nullptr;
      //    
      //    ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      // }

      ComPtr<ID3D11BlendState> blend_state_multiply = nullptr;

      ComPtr<ID3D11Buffer> cb = nullptr;
      struct CB
      {
         float2 SizeBase;
         float2 SizeBaseInv;

         float2 SizeHalf;
         float2 SizeHalfInv;
         
         float2 NDCToViewMul;
         float2 NDCToViewAdd;

         float2 NDCToViewMul_x_PixelSize;
         float DepthNearInv;
         float DepthFarInv;
      };
      CB cb_data = {};
      float cb_aspect;
      
      void Create(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint2 size, bool is_half)
      {
         // gatekeep: created
         [[likely]] if (initialized) return;
         initialized = true;

         size_base = size;
         if (is_half) size_base = uint2(size.x / 2, size.y / 2);
         size_half = uint2(size_base.x / 2, size_base.y / 2);
         
         // PreFilteredDepth
         {
            // tex desc
            PreFilteredDepth::tex_desc = {};
            PreFilteredDepth::tex_desc.Width  = size_base.x;
            PreFilteredDepth::tex_desc.Height = size_base.y;
            PreFilteredDepth::tex_desc.MipLevels = DEPTH_MIP_LEVELS;
            PreFilteredDepth::tex_desc.ArraySize = 1;
            PreFilteredDepth::tex_desc.Format = /*DXGI_FORMAT_R32_FLOAT*/ DXGI_FORMAT_R16_FLOAT;
            PreFilteredDepth::tex_desc.SampleDesc.Count = 1;
            PreFilteredDepth::tex_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;

            // tex
            auto hr0 = native_device->CreateTexture2D(&PreFilteredDepth::tex_desc, nullptr, PreFilteredDepth::tex.put());
            ASSERT_MSG(SUCCEEDED(hr0), "PreFilteredDepth hr0");

            // uavs
            D3D11_UNORDERED_ACCESS_VIEW_DESC uav_desc = {};
            uav_desc.Format = PreFilteredDepth::tex_desc.Format;
            uav_desc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
            for (int i = 0; i < PreFilteredDepth::uavs.size(); ++i)
            {
               uav_desc.Texture2D.MipSlice = i;
               auto hr = native_device->CreateUnorderedAccessView(PreFilteredDepth::tex.get(), &uav_desc, &PreFilteredDepth::uavs[i]);
               ASSERT_MSG(SUCCEEDED(hr), "PreFilteredDepth loop hr");
            }
            
            // srv
            auto hr2 = native_device->CreateShaderResourceView(PreFilteredDepth::tex.get(), nullptr, PreFilteredDepth::srv.put());
            ASSERT_MSG(SUCCEEDED(hr2), "PreFilteredDepth hr2");
         }

         // Depth32
         {
            // tex desc
            Depth32::tex_desc = {};
            Depth32::tex_desc.Width  = size_base.x;
            Depth32::tex_desc.Height = size_base.y;
            Depth32::tex_desc.MipLevels = 1;
            Depth32::tex_desc.ArraySize = 1;
            Depth32::tex_desc.Format = DXGI_FORMAT_R32_FLOAT;
            Depth32::tex_desc.SampleDesc.Count = 1;
            Depth32::tex_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;

            // tex
            auto hr0 = native_device->CreateTexture2D(&Depth32::tex_desc, nullptr, Depth32::tex.put());
            ASSERT_MSG(SUCCEEDED(hr0), "Depth32 hr0");

            // uav
            auto hr1 = native_device->CreateUnorderedAccessView(Depth32::tex.get(), nullptr, Depth32::uav.put());
            ASSERT_MSG(SUCCEEDED(hr1), "Depth32 hr1");

            // srv
            auto hr2 = native_device->CreateShaderResourceView(Depth32::tex.get(), nullptr, Depth32::srv.put());
            ASSERT_MSG(SUCCEEDED(hr2), "Depth32 hr2");
         }

         // Normals 0 & 1
         {
            // tex desc
            Normals0::tex_desc = {};
            Normals0::tex_desc.Width  = size_half.x;
            Normals0::tex_desc.Height = size_half.y;
            Normals0::tex_desc.MipLevels = 1;
            Normals0::tex_desc.ArraySize = 1;
            Normals0::tex_desc.Format = DXGI_FORMAT_R10G10B10A2_UNORM /*DXGI_FORMAT_R16G16B16A16_SNORM*/ /*DXGI_FORMAT_R11G11B10_FLOAT*/;
            Normals0::tex_desc.SampleDesc.Count = 1;
            Normals0::tex_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;

            // tex
            auto hr0 = native_device->CreateTexture2D(&Normals0::tex_desc, nullptr, Normals0::tex.put());
            ASSERT_MSG(SUCCEEDED(hr0), "Normals hr0");
            auto hr0_1 = native_device->CreateTexture2D(&Normals0::tex_desc, nullptr, Normals1::tex.put());
            ASSERT_MSG(SUCCEEDED(hr0_1), "Normals hr0_1");

            // uav
            auto hr1 = native_device->CreateUnorderedAccessView(Normals0::tex.get(), nullptr, Normals0::uav.put());
            ASSERT_MSG(SUCCEEDED(hr1), "Normals hr1");
            auto hr1_1 = native_device->CreateUnorderedAccessView(Normals1::tex.get(), nullptr, Normals1::uav.put());
            ASSERT_MSG(SUCCEEDED(hr1_1), "Normals hr1_1");
            
            // srv
            auto hr2 = native_device->CreateShaderResourceView(Normals0::tex.get(), nullptr, Normals0::srv.put());
            ASSERT_MSG(SUCCEEDED(hr2), "Normals hr2");
            auto hr2_1 = native_device->CreateShaderResourceView(Normals1::tex.get(), nullptr, Normals1::srv.put());
            ASSERT_MSG(SUCCEEDED(hr2_1), "Normals hr2_1");
         }
         
         // Main 0 & 1
         {
            // tex desc
            Main0::tex_desc = {};
            Main0::tex_desc.Width  = size_base.x;
            Main0::tex_desc.Height = size_base.y;
            Main0::tex_desc.MipLevels = 1;
            Main0::tex_desc.ArraySize = 1;
            Main0::tex_desc.Format = DXGI_FORMAT_R8G8_UNORM;
            Main0::tex_desc.SampleDesc.Count = 1;
            Main0::tex_desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;

            // tex
            auto hr0_0 = native_device->CreateTexture2D(&Main0::tex_desc, nullptr, Main0::tex.put());
            ASSERT_MSG(SUCCEEDED(hr0_0), "Main0 hr0_0");
            auto hr0_1 = native_device->CreateTexture2D(&Main0::tex_desc, nullptr, Main1::tex.put());
            ASSERT_MSG(SUCCEEDED(hr0_1), "Main1 hr0_1");

            // uav
            auto hr1_0 = native_device->CreateUnorderedAccessView(Main0::tex.get(), nullptr, Main0::uav.put());
            ASSERT_MSG(SUCCEEDED(hr1_0), "Main0 hr1_0");
            auto hr1_1 = native_device->CreateUnorderedAccessView(Main1::tex.get(), nullptr, Main1::uav.put());
            ASSERT_MSG(SUCCEEDED(hr1_1), "Main1 hr1_1");

            // srv
            auto hr2_0 = native_device->CreateShaderResourceView(Main0::tex.get(), nullptr, Main0::srv.put());
            ASSERT_MSG(SUCCEEDED(hr2_0), "Main0 hr2_0");
            auto hr2_1 = native_device->CreateShaderResourceView(Main1::tex.get(), nullptr, Main1::srv.put());
            ASSERT_MSG(SUCCEEDED(hr2_1), "Main1 hr2_1");
         }

         // // MainColorDuped
         // {
         //    // tex desc
         //    MainColorDuped::tex_desc = {};
         //    MainColorDuped::tex_desc.Width  = size.x;
         //    MainColorDuped::tex_desc.Height = size.y;
         //    MainColorDuped::tex_desc.MipLevels = 1;
         //    MainColorDuped::tex_desc.ArraySize = 1;
         //    MainColorDuped::tex_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
         //    MainColorDuped::tex_desc.SampleDesc.Count = 1;
         //    MainColorDuped::tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE /*| D3D11_BIND_RENDER_TARGET*/;
         //
         //    // tex
         //    auto hr0 = native_device->CreateTexture2D(&MainColorDuped::tex_desc, nullptr, MainColorDuped::tex.put());
         //    ASSERT_MSG(SUCCEEDED(hr0), "MainColorDuped hr0");
         //
         //    // srv
         //    auto hr1 = native_device->CreateShaderResourceView(MainColorDuped::tex.get(), nullptr, MainColorDuped::srv.put());
         //    ASSERT_MSG(SUCCEEDED(hr1), "MainColorDuped hr1");
         //    
         //    // // rtv
         //    // auto hr2 = native_device->CreateRenderTargetView(MainColorDuped::tex.get(), nullptr, MainColorDuped::rtv.put());
         //    // ASSERT_MSG(SUCCEEDED(hr2), "MainColorDuped hr2");
         // }

         // blend state
         {
            D3D11_BLEND_DESC blend_desc = {};
            blend_desc.AlphaToCoverageEnable = FALSE;
            blend_desc.IndependentBlendEnable = FALSE;
            blend_desc.RenderTarget[0].BlendEnable = TRUE;
            blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ZERO;
            blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_SRC_COLOR;
            blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
            blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
            blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
            blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
            blend_desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
            auto hr0 = native_device->CreateBlendState(&blend_desc, blend_state_multiply.put());
            ASSERT_MSG(SUCCEEDED(hr0), "XeGTAO TryDraw() failed to create BlendState");
         }

         // Constant Buffer
         {
            cb_data.SizeBase = float2(size_base.x, size_base.y);
            cb_data.SizeBaseInv = float2(1.f / size_base.x, 1.f / size_base.y);
            cb_data.SizeHalf = float2(size_half.x, size_half.y);
            cb_data.SizeHalfInv = float2(1.f / size_half.x, 1.f / size_half.y);
            cb_aspect = static_cast<float>(size_base.x) / static_cast<float>(size_base.y);
            
            D3D11_BUFFER_DESC desc = {};
            desc.ByteWidth = sizeof(CB);
            desc.Usage = D3D11_USAGE_DYNAMIC; // later use D3D11_MAP_WRITE_DISCARD
            desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

            D3D11_SUBRESOURCE_DATA init_data = { &cb_data, 0, 0 };
            auto hr0 = native_device->CreateBuffer(&desc, &init_data, cb.put());
            ASSERT_MSG(SUCCEEDED(hr0), "XeGTAO TryDraw() failed to create constant buffer");
         }

         // log
         LogMessage(3, std::format("XeGTAO::Resource::Create() Created resources for size {}x{}", size.x, size.y).c_str());
      }

      void Reset()
      {
         initialized = false;
         
         PreFilteredDepth::tex.reset();
         for (auto& uav : PreFilteredDepth::uavs) uav = nullptr;
         PreFilteredDepth::srv.reset();

         Depth32::tex.reset();
         Depth32::uav.reset();
         Depth32::srv.reset();

         Normals0::tex.reset();
         Normals0::uav.reset();
         Normals0::srv.reset();
         
         Main0::tex.reset();
         Main0::uav.reset();
         Main0::srv.reset();
         Main1::tex.reset();
         Main1::uav.reset();
         Main1::srv.reset();

         // MainColorDuped::tex.reset();
         // MainColorDuped::srv.reset();
         
         blend_state_multiply.reset();
      }
   }

   namespace FoundResource
   {
      uint2 size = { 0, 0 };
      bool IsSizeValid() { return size.x > 0 && size.y > 0; }
      
      namespace Depth
      {
         ComPtr<ID3D11Resource> res = nullptr;
         ComPtr<ID3D11ShaderResourceView> srv = nullptr; // created from RES
      }

      namespace Color
      {
         ComPtr<ID3D11Resource> res = nullptr;
         ComPtr<ID3D11RenderTargetView> rtv = nullptr; // created from RES, our own RTV
         ComPtr<ID3D11ShaderResourceView> srv = nullptr; // created from RES, our own SRV
      }

      namespace SceneCB
      {
         ComPtr<ID3D11Buffer> cb = nullptr;
      }

      ComPtr<ID3D11DepthStencilState> testonly_dss = nullptr;

      void Reset()
      {
         size = { 0, 0 };
         
         Depth::res.reset();
         Depth::srv.reset();
         
         Color::res.reset();
         Color::rtv.reset();
         Color::srv.reset();

         SceneCB::cb.reset();

         testonly_dss.reset();
      }
   }

   namespace ThreadCount
   {
      struct ThreadCount
      {
         int8_t thread_count = -1;
         UINT x = 0;
         UINT y = 0;
         UINT x_half = 0;
         UINT y_half = 0;

         void Update(int new_thread_count, uint2 size)
         {
            [[unlikely]] if (new_thread_count != thread_count) // dirty?
            {
               thread_count = new_thread_count;
               
               x = (size.x + thread_count - 1) / thread_count;
               x_half = (size.x + (thread_count * 2) - 1) / (thread_count * 2);
               
               y = (size.y + thread_count - 1) / thread_count;
               y_half = (size.y + (thread_count * 2) - 1) / (thread_count * 2);
            }
         }

         void Update(uint32_t shader_def, uint2 size)
         {
            int new_thread_count = !ShaderDefineInfo::Get(shader_def) ? 8 : 16;
            Update(new_thread_count, size);
         }
         
         UINT GetXEffective(bool is_checkboard) const { return is_checkboard ? x_half : x; }
         UINT GetYEffective(bool is_checkboard) const { return is_checkboard ? y_half : y; }
      };

      ThreadCount def_8 = {};
      ThreadCount def_8_half = {};
      ThreadCount main_pass = {};

      void Reset()
      {
         def_8 = {};
         def_8_half = {};
         main_pass = {};
      }
   }

   void HardReset()
   {
      state = Unknown;
      FoundResource::Reset();
      CreatedResource::Reset();
      ThreadCount::Reset();
   }

   void ResetCreatedResource()
   {
      state = Unknown;
      CreatedResource::Reset();
      ThreadCount::Reset();
   }

   bool TrySetFromViews(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps, uint32_t vs)
   {
      // update FoundResource?
      if (!FoundResource::IsSizeValid())
      {
         //////////////////////
         // Stage 1: Tonemap //
         //////////////////////
         // failed: still not found
         if (!RenderTracker::res_main_color) return false;
         //if (!RenderTracker::res_main_depth) return false;
         
         /////////////////////////////////////////////
         // Stage 2: Main draw for color, depth, cb //
         /////////////////////////////////////////////
         // gatekeep: not relevant
         if (!RenderTracker::IsMainColorBeingOrHasBeenDrawnTo()) return false; // too early
         if (TonemapInfo::GetIsDrawnTonemapOrFinal(cb_luma_global_settings.GameSettings.TonemapInfo)) return false; // too late

         // gatekeep: must be character rendering (spin warmup guarantees setup)
         constexpr std::array<uint32_t, 4> relevant_vs =
         {
            0x163FFFFE, // cloth
            0x8A058E28, // eye
            0x392DBD67, // skin
            0xB826AF2E, // hair
         };
         if (!std::ranges::contains(relevant_vs, vs)) return false; // avoid false pos
    
         // get DSV and RTV0 from original draw
         ComPtr<ID3D11DepthStencilView> dsv = nullptr;
         ComPtr<ID3D11RenderTargetView> rtv = nullptr;
         native_device_context->OMGetRenderTargets(1, rtv.put(), dsv.put());
         if (!rtv || !dsv) return false;

         // Scene CB1
         native_device_context->PSGetConstantBuffers(1, 1, FoundResource::SceneCB::cb.put());
         if (!FoundResource::SceneCB::cb) return false;
         
         // get res from DSV & RTV
         ComPtr<ID3D11Resource> depth_res = nullptr;
         dsv->GetResource(depth_res.put());
         ComPtr<ID3D11Resource> color_res = nullptr;
         rtv->GetResource(color_res.put());

         // failed: color_res != FoundResource::correct_main_color_res_handle (i.e. X Song Pack HQ Mirrored World Reflections)
         auto color_res_handle = reinterpret_cast<uint64_t>(color_res.get());
         if (color_res_handle != RenderTracker::res_main_color_handle && color_res_handle != reinterpret_cast<uint64_t>(MSAA::Resources::color_tex.get())) return false; // TODO: stop subservient to MSAA?

         // Depth
         FoundResource::Depth::res.attach(RenderTracker::res_main_depth.get());
         {
            // create our own SRV from RES
            D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
            srv_desc.Format = DXGI_FORMAT_R32_FLOAT; // view is D32_FLOAT, res is R32_TYPELESS
            srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            srv_desc.Texture2D.MipLevels = 1;
            
            auto hr0 = native_device->CreateShaderResourceView(RenderTracker::res_main_depth.get(), &srv_desc, FoundResource::Depth::srv.put());
            ASSERT_MSG(SUCCEEDED(hr0), "FoundResource Depth hr0");
         }

         // Color
         FoundResource::Color::res.attach(RenderTracker::res_main_color.get());
         {
            // create our own RTV & SRV from RES
            D3D11_RENDER_TARGET_VIEW_DESC rtv_desc = {};
            rtv_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
            rtv_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
            auto hr0 = native_device->CreateRenderTargetView(RenderTracker::res_main_color.get(), &rtv_desc, FoundResource::Color::rtv.put());
            ASSERT_MSG(SUCCEEDED(hr0), "FoundResource Color hr0");

            D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
            srv_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
            srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            srv_desc.Texture2D.MipLevels = 1;
            auto hr0a = native_device->CreateShaderResourceView(RenderTracker::res_main_color.get(), &srv_desc, FoundResource::Color::srv.put());
            ASSERT_MSG(SUCCEEDED(hr0a), "FoundResource Color hr0a");

            FoundResource::size = { RenderTracker::res_main_color_size.x, RenderTracker::res_main_color_size.y };
         }

         // log
         LogMessage(3, std::format("XeGTAO::TrySetFromViews() FoundResource updated from shader {:08X} with size {}x{}", ps, FoundResource::size.x, FoundResource::size.y).c_str());
      }

      // Create XeGTAO resources
      bool is_size_valid = FoundResource::IsSizeValid();
      if (is_size_valid) CreatedResource::Create(native_device, native_device_context, cmd_list_data, device_data, FoundResource::size, ShaderDefineInfo::GetB(ShaderDefineInfo::XEGTAO_HALFRES));
      
      // success?
      return CreatedResource::initialized;
   }

   bool TryDraw(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps, int8_t main_color_index)
   {
      // get bound main color RES from original draw
      ComPtr<ID3D11Resource> main_color_res = nullptr;
      if (main_color_index >= 0)
      {
         // SRV
         ComPtr<ID3D11ShaderResourceView> main_color_srv = nullptr;
         native_device_context->PSGetShaderResources(main_color_index, 1, main_color_srv.put());
         ASSERT_MSG(main_color_srv != nullptr, "XeGTAO::TryDraw() main_color_srv is nullptr");
         main_color_srv->GetResource(main_color_res.put());
      }
      else
      {
         // RTV 0
         ComPtr<ID3D11RenderTargetView> main_color_rtv = nullptr;
         native_device_context->OMGetRenderTargets(1, main_color_rtv.put(), nullptr);
         ASSERT_MSG(main_color_rtv != nullptr, "XeGTAO::TryDraw() main_color_rtv is nullptr");
         main_color_rtv->GetResource(main_color_res.put());
      }

      // failed: incorrect RES
      bool isMSAA = MSAA::IsDrawing();
      if (!isMSAA)
      {
         // i.e. X Song Pack HQ Mirrored World Reflections
         if (main_color_res.get() != FoundResource::Color::res.get()) return false;
      }
      else
      {
         // check with MSAA RES
         // if (main_color_res.get() != MSAA::Resources::color0_tex.get()) return false;
         ASSERT_ONCE_MSG(main_color_res.get() == MSAA::Resources::color_tex.get(), "XeGTAO::TryDraw() main_color_res != MSAA::Resources::color0_tex");
      }
      
      // Thread counts setup
      int checkerboard_mode = ShaderDefineInfo::Get(ShaderDefineInfo::XEGTAO_CHECKBOARD);
      ThreadCount::main_pass.Update(ShaderDefineInfo::XEGTAO_THREADS_AO, CreatedResource::size_base);
      ThreadCount::def_8.Update(8, CreatedResource::size_base);
      ThreadCount::def_8_half.Update(8, CreatedResource::size_half);
      UINT thread_x_effective;
      UINT thread_y_effective;

      int denoise_count_effective = denoise_count;
      constexpr std::array<int, 3> denoise_count_effective_table = { 0, 1, 3 };
      if (checkerboard_mode)
      {
         denoise_count = std::clamp(denoise_count, 0, 2);
         denoise_count_effective = denoise_count_effective_table[denoise_count];
      }

      // Update our CB
      static float fov_prev = 0;
      float fov = *MemoryHack::ptr_CameraFovVertDegrees();
      if (fov != fov_prev)
      {
         fov_prev = fov;

         constexpr float pi_over_360 = 0.00872664625997f; 
         float tanFOV = std::tanf(fov * pi_over_360); // degrees -> radians -> tan
         float aspect = CreatedResource::cb_aspect;
         CreatedResource::cb_data.NDCToViewMul.x = 2.0f * aspect * tanFOV;
         CreatedResource::cb_data.NDCToViewMul.y = -2.0f * tanFOV;
         CreatedResource::cb_data.NDCToViewAdd.x = -1.0f * aspect * tanFOV;
         CreatedResource::cb_data.NDCToViewAdd.y = 1.0f * tanFOV;
         CreatedResource::cb_data.NDCToViewMul_x_PixelSize.x = CreatedResource::cb_data.NDCToViewMul.x * CreatedResource::cb_data.SizeBaseInv.x;
         CreatedResource::cb_data.NDCToViewMul_x_PixelSize.y = CreatedResource::cb_data.NDCToViewMul.y * CreatedResource::cb_data.SizeBaseInv.y;
         CreatedResource::cb_data.DepthNearInv = 1.0f / *MemoryHack::ptr_CameraNear();
         CreatedResource::cb_data.DepthFarInv = 1.0f / *MemoryHack::ptr_CameraFar();
         
         D3D11_MAPPED_SUBRESOURCE mapped_resource;
         native_device_context->Map(CreatedResource::cb.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
         memcpy(mapped_resource.pData, &CreatedResource::cb_data, sizeof(CreatedResource::CB));
         native_device_context->Unmap(CreatedResource::cb.get(), 0);
      }
      
      // Back up draw 
      DrawStateStack<DrawStateStackType::SimpleGraphics> dss;
      dss.Cache(native_device_context, 0);

      // Resolve MSAA to non-MSAA resources
      if (isMSAA) MSAA::ResolveMSAA_XeGTAO(native_device_context, device_data, ps);
      
      // unbind OM RTV0 and DSV, avoid conflict
      if (main_color_index < 0)
      {
         constexpr ID3D11RenderTargetView* null_rtv = nullptr;
         constexpr ID3D11DepthStencilView* null_dsv = nullptr;
         native_device_context->OMSetRenderTargets(1, &null_rtv, null_dsv);
         constexpr ID3D11DepthStencilState* null_dss = nullptr;
         native_device_context->OMSetDepthStencilState(null_dss, 0);
      }

      // Bind samplers
      const std::array<ID3D11SamplerState*, 2> samplers = { device_data.sampler_state_point.get(), device_data.sampler_state_linear.get() };
      native_device_context->CSSetSamplers(0, samplers.size(), samplers.data());

      // CB bind
      const std::array<ID3D11Buffer*, 2> cbs = { CreatedResource::cb.get(), FoundResource::SceneCB::cb.get() };
      native_device_context->CSSetConstantBuffers(0, cbs.size(), cbs.data());
      SetLumaConstantBuffers(native_device_context, cmd_list_data, device_data, ShaderStages::Compute, LumaConstantBufferType::LumaSettings);
      
      // PreFilterDepth bind and draw
      const std::array<ID3D11UnorderedAccessView*, DEPTH_MIP_LEVELS + 1> uavs_depth = {
         CreatedResource::Depth32::uav.get(),
         CreatedResource::PreFilteredDepth::uavs[0],
         CreatedResource::PreFilteredDepth::uavs[1],
         CreatedResource::PreFilteredDepth::uavs[2],
         CreatedResource::PreFilteredDepth::uavs[3],
         CreatedResource::PreFilteredDepth::uavs[4]
      };
      native_device_context->CSSetUnorderedAccessViews(0, uavs_depth.size(), uavs_depth.data(), nullptr); //out: prefiltered depth mips
      native_device_context->CSSetShader(device_data.native_compute_shaders.at(CompileTimeStringHash(Luma_XeGTAO_Prefilter)).get(), nullptr, 0);
      native_device_context->CSSetShaderResources(0, 1, &FoundResource::Depth::srv); //in: depth
      native_device_context->Dispatch((CreatedResource::PreFilteredDepth::tex_desc.Width + 16 - 1) / 16, (CreatedResource::PreFilteredDepth::tex_desc.Height + 16 - 1) / 16, 1);
      
      // Unbind PreFilteredDepth UAVs
      constexpr std::array<ID3D11UnorderedAccessView*, DEPTH_MIP_LEVELS + 1> null_uavs_depth = { };
      native_device_context->CSSetUnorderedAccessViews(0, null_uavs_depth.size(), null_uavs_depth.data(), nullptr);
      
      // NormalGenerate bind and draw
      native_device_context->CSSetUnorderedAccessViews(0, 1, &CreatedResource::Normals0::uav, nullptr); //out: normals
      native_device_context->CSSetShader(device_data.native_compute_shaders.at(CompileTimeStringHash(Luma_XeGTAO_NormalGenerate)).get(), nullptr, 0);
      const std::array<ID3D11ShaderResourceView*, 2> srvs_normals_gen = { CreatedResource::Depth32::srv.get(), CreatedResource::PreFilteredDepth::srv.get() }; //in: depth, prefiltered depth
      native_device_context->CSSetShaderResources(0, srvs_normals_gen.size(), srvs_normals_gen.data()); //in: depth
      {
         thread_x_effective = ThreadCount::def_8_half.GetXEffective(checkerboard_mode >= 1);
         thread_y_effective = ThreadCount::def_8_half.GetYEffective(checkerboard_mode >= 2);
      }
      native_device_context->Dispatch(thread_x_effective, thread_y_effective, 1);
      ID3D11ShaderResourceView* normals_srv_effective = CreatedResource::Normals0::srv.get();
      
      if (!debug_skipsmooth)
      {
         // NormalsSmooth 1 bind and draw
         {
            thread_x_effective = ThreadCount::def_8_half.GetXEffective(checkerboard_mode >= 1);
            thread_y_effective = ThreadCount::def_8_half.GetYEffective(checkerboard_mode >= 2);
         }
         native_device_context->CSSetUnorderedAccessViews(0, 1, &CreatedResource::Normals1::uav, nullptr); //out: normals smoothed 1
         native_device_context->CSSetShader(device_data.native_compute_shaders.at(CompileTimeStringHash(Luma_XeGTAO_NormalSmooth1)).get(), nullptr, 0);
         const std::array<ID3D11ShaderResourceView*, 3> srvs_normals_smooth_1 = { CreatedResource::Depth32::srv.get(), CreatedResource::PreFilteredDepth::srv.get(), CreatedResource::Normals0::srv.get() }; //in: prefiltered depth, generated normals
         native_device_context->CSSetShaderResources(0, srvs_normals_smooth_1.size(), srvs_normals_smooth_1.data());
         native_device_context->Dispatch(thread_x_effective, thread_y_effective, 1);
         normals_srv_effective = CreatedResource::Normals1::srv.get();
         
         // NormalsSmooth 2 bind and draw
         if (ShaderDefineInfo::Get(ShaderDefineInfo::XEGTAO_NORMALSMOOTH_QUALITY) > 0)
         {
            native_device_context->CSSetUnorderedAccessViews(0, 1, &CreatedResource::Normals0::uav, nullptr); //out: normals smoothed 2 (will be used in main pass)
            native_device_context->CSSetShader(device_data.native_compute_shaders.at(CompileTimeStringHash(Luma_XeGTAO_NormalSmooth2)).get(), nullptr, 0);
            const std::array<ID3D11ShaderResourceView*, 3> srvs_normals_smooth_2 = { CreatedResource::Depth32::srv.get(), CreatedResource::PreFilteredDepth::srv.get(), CreatedResource::Normals1::srv.get() }; //in: prefiltered depth, normals smoothed 1
            native_device_context->CSSetShaderResources(0, srvs_normals_smooth_2.size(), srvs_normals_smooth_2.data());
            native_device_context->Dispatch(thread_x_effective, thread_y_effective, 1);
            normals_srv_effective = CreatedResource::Normals0::srv.get();
         }
      }

      // XeGTAO Main Pass bind and draw
      native_device_context->CSSetUnorderedAccessViews(0, 1, &CreatedResource::Main0::uav, nullptr); //out: AO term and edges
      native_device_context->CSSetShader(device_data.native_compute_shaders.at(!is_fog_dodge ? CompileTimeStringHash(Luma_XeGTAO_MainPass) : CompileTimeStringHash(Luma_XeGTAO_MainPassFog)).get(), nullptr, 0);
      const std::array<ID3D11ShaderResourceView*, 4> srvs_main_pass = { CreatedResource::Depth32::srv.get(), CreatedResource::PreFilteredDepth::srv.get(), FoundResource::Depth::srv.get(), normals_srv_effective }; //in: depth, generated normals
      native_device_context->CSSetShaderResources(0, srvs_main_pass.size(), srvs_main_pass.data());
      {
         thread_x_effective = ThreadCount::main_pass.GetXEffective(checkerboard_mode >= 1);
         thread_y_effective = ThreadCount::main_pass.GetYEffective(checkerboard_mode >= 2);
      }
      native_device_context->Dispatch(thread_x_effective, thread_y_effective, 1);
      
      // Denoise bind and draw loop
      bool ao_flipflop = false;
      {
         thread_x_effective = ThreadCount::def_8.x_half;
         thread_y_effective = ThreadCount::def_8.y;
      }
      for (int i = 0; i < denoise_count_effective; i++)
      {
         // flipflop
         ID3D11ShaderResourceView*  ao_in  = !ao_flipflop ? CreatedResource::Main0::srv.get() : CreatedResource::Main1::srv.get();
         ID3D11UnorderedAccessView* ao_out = !ao_flipflop ? CreatedResource::Main1::uav.get() : CreatedResource::Main0::uav.get();
         ao_flipflop = !ao_flipflop;
         
         // final?
         auto cs = i < denoise_count_effective - 1 ? CompileTimeStringHash(Luma_XeGTAO_DenoisePass1) : CompileTimeStringHash(Luma_XeGTAO_DenoisePass2);

         // bind & draw
         native_device_context->CSSetUnorderedAccessViews(0, 1, &ao_out, nullptr); //out: denoised
         native_device_context->CSSetShader(device_data.native_compute_shaders.at(cs).get(), nullptr, 0);
         native_device_context->CSSetShaderResources(0, 1, &ao_in); //in: AO term and edges
         native_device_context->Dispatch(thread_x_effective, thread_y_effective,1); // half width, but cs does 2 pixels
      }
      ID3D11ShaderResourceView* ao_srv = !ao_flipflop ? CreatedResource::Main0::srv.get() : CreatedResource::Main1::srv.get();
      
      // Unbind CS
      constexpr std::array<ID3D11UnorderedAccessView*, 1> null_uavs = { };
      native_device_context->CSSetUnorderedAccessViews(0, null_uavs.size(), null_uavs.data(), nullptr);
      
      constexpr std::array<ID3D11ShaderResourceView*, 4> null_srvs = { };
      native_device_context->CSSetShaderResources(0, null_srvs.size(), null_srvs.data());
      
       constexpr std::array<ID3D11Buffer*, 2> null_cbs = { nullptr, nullptr };
       native_device_context->CSSetConstantBuffers(0, null_cbs.size(), null_cbs.data());
       native_device_context->CSSetConstantBuffers(luma_data_cbuffer_index, 1, null_cbs.data());
      
       constexpr ID3D11ComputeShader* null_cs = nullptr;
       native_device_context->CSSetShader(null_cs, nullptr, 0);
      
       constexpr std::array<ID3D11SamplerState*, 2> null_2samplers = { };
       native_device_context->CSSetSamplers(0, null_2samplers.size(), null_2samplers.data());

      // CopyResource() to MainColorDuped (has to be, since original main color is not UAV-able) // TODO: del, too costly
      // if (!isMSAA) native_device_context->CopyResource(CreatedResource::MainColorDuped::tex.get(), FoundResource::Color::res.get());
      
      // Apply XeGTAO to main color RTV0 bind and draw (will also be cleaned up by dss)
      {
         // debug views
         constexpr std::array<uint32_t, 4> ps_hashes = {
            CompileTimeStringHash(Luma_XeGTAO_Apply),
            CompileTimeStringHash(Luma_XeGTAO_ApplyDbgAO),
            CompileTimeStringHash(Luma_XeGTAO_ApplyDbgNormals),
            CompileTimeStringHash(Luma_XeGTAO_ApplyDbgDepth)
         };
         uint32_t ps_hash = ps_hashes[std::clamp(static_cast<uint32_t>(debug_out), 0u, static_cast<uint32_t>(ps_hashes.size() - 1))];
         const std::array<ID3D11ShaderResourceView*, 4> ps_srvs = { ao_srv, FoundResource::Depth::srv.get(), CreatedResource::PreFilteredDepth::srv.get(), normals_srv_effective };

         // save index 3+
         ASSERT_ONCE_MSG(dss.srv_num == 3, "WTH! Is DrawStateStackType::SimpleGraphics srv_num != 3?!?!");
         ASSERT_ONCE_MSG(dss.samplers_num == 1, "WTH! Is DrawStateStackType::SimpleGraphics samplers_num != 1?!?!");
         std::array<ID3D11ShaderResourceView*, 1> ps_srvs_saved = { };
         native_device_context->PSGetShaderResources(3, ps_srvs_saved.size(), ps_srvs_saved.data());
         
         const auto vs = device_data.native_vertex_shaders.find(Math::CompileTimeStringHash("Copy VS"));
         ASSERT_MSG(vs != device_data.native_vertex_shaders.end() && vs->second.get(), "XeGTAO TryDraw() failed to find Copy VS");
         ID3D11DepthStencilState* depth_stencil_state = nullptr;
         constexpr ID3D11BlendState* blend_state_null = nullptr;

         constexpr FLOAT blend_factor[4] = { 1.f, 1.f, 1.f, 0.f };
         native_device_context->OMSetBlendState(debug_out == 0 ? CreatedResource::blend_state_multiply.get() : blend_state_null, blend_factor, 0xFFFFFFFF);
         native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
         // native_device_context->RSSetScissorRects(0, nullptr);
         D3D11_VIEWPORT viewport;
         viewport.TopLeftX = 0;
         viewport.TopLeftY = 0;
         viewport.Width = FoundResource::size.x;
         viewport.Height = FoundResource::size.y;
         viewport.MinDepth = 0;
         viewport.MaxDepth = 1;
         native_device_context->RSSetViewports(1, &viewport);
         native_device_context->PSSetShaderResources(0, ps_srvs.size(), ps_srvs.data());
         // native_device_context->OMSetDepthStencilState(depth_stencil_state, 0);
         // native_device_context->PSSetSamplers(0, samplers.size(), samplers.data()); // DrawStateStackType::SimpleGraphics only saves 1, so just be safe and only use 1
            const std::array<ID3D11SamplerState*, 1> samplers1 = { device_data.sampler_state_point.get() };
            native_device_context->PSSetSamplers(0, samplers1.size(), samplers1.data());
         native_device_context->OMSetRenderTargets(1, !isMSAA ? &FoundResource::Color::rtv : &MSAA::Resources::color_rtv, nullptr);
         native_device_context->VSSetShader(vs->second.get(), nullptr, 0);
         native_device_context->PSSetShader(device_data.native_pixel_shaders.at(ps_hash).get(), nullptr, 0);
         native_device_context->IASetInputLayout(nullptr);
         native_device_context->RSSetState(nullptr);
         const std::array<ID3D11Buffer*, 2> ps_cbs = { CreatedResource::cb.get(), FoundResource::SceneCB::cb.get() };
         native_device_context->PSSetConstantBuffers(0, ps_cbs.size(), ps_cbs.data());
         SetLumaConstantBuffers(native_device_context, cmd_list_data, device_data, ShaderStages::Pixel, LumaConstantBufferType::LumaSettings);
         native_device_context->Draw(4, 0);

         // restore index 3+ (rest is by dss.Restore())
         native_device_context->PSSetShaderResources(3, ps_srvs_saved.size(), ps_srvs_saved.data());
         ResetCOMArray(ps_srvs_saved);
      }
      
      // restore draw state
      dss.Restore(native_device_context, true, true);

      return true;
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps, uint32_t vs)
   {
      // gatekeep: not enabled
      if (!enabled) return DrawOrDispatchOverrideType::None;
      if (disallow_for_npr && RenderTracker::IsDrawnNPRContourLastFrame()) return DrawOrDispatchOverrideType::None;
      if (DEVELOPMENT && !IsModEnabled()) return DrawOrDispatchOverrideType::None;

      /*
       * Super irrelevant shaders that doesn't use depth, or uses some other depth (e.g. shadows)
       * Skin SSS shader precompute: RTV 0 main color, DSV depth
       * Skin SSS shader final resolve (0x54415551): no info
       * 2 Clear Resources for SSS (i think SSS)
       * Depth Write lighting resolve: RTV 0 main color, DSV depth write
       * 0xF94D4A4A: some blit before transparency (sun_no_textured_ps)
       * Depth Read lighting resolve: RTV 0 main color, DSV depth read
       * Depth of Field
       * Downsample for Bloom & Auto Exposure
       */
      switch (state)
      {
         [[unlikely]] case Unknown:
         {
            // try set/saving original resources
            if (TrySetFromViews(native_device, native_device_context, cmd_list_data, device_data, ps, vs))
               state = Ready; //next state

            break; 
         }
         case Ready:
         {
            if (RenderTracker::IsMainColorBeingOrHasBeenDrawnTo())
            {
               // init
               int8_t main_color_index = -2;

               // failed: debug only allows dof or downsample shaders   
               if (debug_late && ps != 0x043F4B65 && ps != 0x68722F15) break;

               // failed: not Test Only DSS (e.g. Wintry Winds w/o sun_no_textured_ps)
               if (FoundResource::testonly_dss)
               {
                  ComPtr<ID3D11DepthStencilState> dss = nullptr;
                  native_device_context->OMGetDepthStencilState(dss.put(), nullptr);
                  if (dss.get() != FoundResource::testonly_dss.get()) break;
                  main_color_index = -1; // skips relevant shaders lookup
               }
               else if (ps == 0xF94D4A4A) // else find it from sun_no_textured_ps
               {
                  native_device_context->OMGetDepthStencilState(FoundResource::testonly_dss.put(), nullptr);
                  if constexpr (DEVELOPMENT)
                  {
                     ASSERT_MSG(FoundResource::testonly_dss.get() != nullptr, "XeGTAO::OnDrawOrDispatchOverride() failed to get testonly_dss");
                     D3D11_DEPTH_STENCIL_DESC dss_desc = {};
                     FoundResource::testonly_dss->GetDesc(&dss_desc);
                     ASSERT_MSG(dss_desc.DepthEnable == TRUE && dss_desc.DepthWriteMask == D3D11_DEPTH_WRITE_MASK_ZERO, "XeGTAO::OnDrawOrDispatchOverride() testonly_dss is not DepthEnable=TRUE and DepthWriteMask=ZERO");
                  }
               }
            
               // failed: no relevant_shaders_to_main_color_srv
               if (main_color_index == -2)
               {
                  auto i = relevant_shaders_to_main_color_srv.find(ps);
                  if (i == relevant_shaders_to_main_color_srv.end()) break;
                  main_color_index = i->second;
               }
               
               // try drawing XeGTAO
               if (TryDraw(native_device, native_device_context, cmd_list_data, device_data, ps, main_color_index))
                  state = Done;
            }
            
            break;
         }
         case Done:
         default:
            break;
      }

      return DrawOrDispatchOverrideType::None;
   }

   void OnPresent()
   {
      // reset state (if not unknown)
      if (state != Unknown) state = Ready;
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
      UserConfigGet(reshadesave_disallow_for_npr, disallow_for_npr);
      UserConfigGet(reshadesave_denoise, denoise_count);
   }

   void OnInitSwapchain(bool is_resolution_changed)
   {
      if (is_resolution_changed) HardReset();
   }
}

namespace SSS
{
   constexpr const char* reshadesave_enabled = "SSSEnabled";
   bool enabled = false;

   enum State : uint8_t
   {
      Unknown, // start
      Setup,  // Setup skin surface buffer 0x93881580 drawn
      SubsequentSetups,
      PBR_Downsample,
      PBR_Widen,
      NPR_Contour,
      NPR_Downsample,
      NPR_SSSPrep,
      SSS,
      Done, // done for this frame
   };
   State state = Unknown; // denotes which shader has drawn prev

   uint32_t curr_pv_id = 0;

   constexpr const char* Luma_MegaMix_SSS = "Luma_MegaMix_SSS"; // file name
   constexpr const char* Luma_MegaMix_PreSSS = "Luma_MegaMix_PreSSS"; // shader name
   constexpr const char* Luma_MegaMix_SSSBlur = "Luma_MegaMix_SSSBlur"; // shader name
   constexpr const char* Luma_MegaMix_SSS0 = "Luma_MegaMix_SSS0"; // shader name

   namespace Resources
   {
      struct Item
      {
         uint64_t original_res_handle; // original full res setup RES
         uint64_t replacement_res_handle = 0; // SRV16 to replace
         uint2 size = {0, 0};
         uint2 size_down = {0, 0};
         bool IsOriginalMainColor() const { return original_res_handle == RenderTracker::res_main_color_handle; }

         // orig (our own created to original)
         ComPtr<ID3D11ShaderResourceView> original_srv;
         ComPtr<ID3D11RenderTargetView> original_rtv;

         // new
         ComPtr<ID3D11ShaderResourceView> new_draw_srv; // > 1 mips
         ComPtr<ID3D11RenderTargetView> new_draw_rtv;

         ComPtr<ID3D11ShaderResourceView> new_drawblur_srv; // same size as new_draw's last mip in which we blur into
         ComPtr<ID3D11RenderTargetView> new_drawblur_rtv;
         
         ComPtr<ID3D11ShaderResourceView> new_aux_srv;
         ComPtr<ID3D11RenderTargetView> new_aux_rtv;
         
         ComPtr<ID3D11ShaderResourceView> new_use_srv;
         ComPtr<ID3D11RenderTargetView> new_use_rtv;

         // cb
         struct CB
         {
            float2 size_down_inv;
            int mip_to_sample;
            float p0;
         };
         ComPtr<ID3D11Buffer> cb;
         
         bool IsValid() const { return original_res_handle > 0; }
         void Reset()
         {
            size = { 0, 0 };
            size_down = {0, 0};
            original_res_handle = 0; replacement_res_handle = 0;
            original_srv.reset(); original_rtv.reset();
            new_draw_srv.reset(); new_draw_rtv.reset();
            new_drawblur_srv.reset(); new_drawblur_rtv.reset();
            new_aux_srv.reset(); new_aux_rtv.reset();
            new_use_srv.reset(); new_use_rtv.reset();
            cb.reset();
         }
      };

      std::array<Item, 2> items = { };
      int GetItemCount() { return std::count_if(items.begin(), items.end(), [](const Item& item) { return item.IsValid(); }); }

      Item* TryGetItemForOriginal(uint64_t original_res_handle)
      {
         for (Item& item : items)
         {
            if (item.original_res_handle == original_res_handle) return &item;
         }
         return nullptr;
      }

      Item* TryGetItemForReplace(uint64_t replacement_res_handle)
      {
         for (Item& item : items)
         {
            ASSERT_MSG(!item.IsValid() || item.replacement_res_handle > 0, "SSS::Resources::TryGetItemForReplace() IsValid() but replacement_res_handle == 0");
            if (item.IsValid() && item.replacement_res_handle == replacement_res_handle) return &item;
         }
         return nullptr;
      }

      Item* TryGetEmptyItem()
      {
         for (Item& item : items)
         {
            if (!item.IsValid()) return &item;
         }
         return nullptr;
      }

      void Reset(bool avoid_main_color = false)
      {
         for (Item& item : items)
         {
            if (avoid_main_color && item.IsOriginalMainColor()) continue;
            item.Reset();
         }
      }
   }

   // return only Skip or None (continues normal exec)
   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      /*
         PBR
         0x93881580 & 0xCF8047E0: geo setup
         0x26AF16B8: downsample
         0xF2254A92: edges wider
         0x54415551: sss0

         NPR
         0x93881580 & 0xCF8047E0: geo setup (with edge outline precompute)
         0x8E7027B5: npr contour1 resolve (slightly unrelated)
         0x26AF16B8: downsample
         0x086EEB5C: geo setup resolved to sss0 usable
         0x54415551: sss0
       */
      if (!enabled) return DrawOrDispatchOverrideType::None;
      if (DEVELOPMENT && !IsModEnabled()) return DrawOrDispatchOverrideType::None;

      // if SSS setup shader, force state (aka sss_skina_ps & sss_skinas_ps)
      if (ShaderHashesLists::IsSSSSetupShader(ps) && state != SubsequentSetups) state = Setup;

      static Resources::Item* current_item = nullptr; // acts like token
      static uint8_t replace_remaining = 0; // acts like token
      static bool is_pbr = false; // valid for the frame
      
      switch (state) // alert: denotes what has drawn prev
      {
         case Unknown: return DrawOrDispatchOverrideType::None;
         case Setup:
         {            
            // get RTV0
            ComPtr<ID3D11RenderTargetView> rtv0;
            ComPtr<ID3D11DepthStencilView> dsv0;
            native_device_context->OMGetRenderTargets(1, rtv0.put(), dsv0.put());
            ASSERT_MSG(rtv0 != nullptr, "SSS::OnDrawOrDispatchOverride() rtv0 is nullptr");
            ASSERT_MSG(dsv0 != nullptr, "SSS::OnDrawOrDispatchOverride() dsv0 is nullptr");
            
            // init item (only once per set)
            if (!current_item) 
            {
               // get RES from RTV0
               ComPtr<ID3D11Resource> res0;
               rtv0->GetResource(res0.put());
         
               // RES handle
               auto res_handle = reinterpret_cast<uint64_t>(res0.get());
         
               // get item
               current_item = Resources::TryGetItemForOriginal(res_handle);
         
               // create new
               [[unlikely]] if (!current_item)
               {
                  // query TEX
                  ComPtr<ID3D11Texture2D> tex0;
                  auto hr0a = res0->QueryInterface(tex0.put());
                  ASSERT_MSG(SUCCEEDED(hr0a), "SSS::OnDrawOrDispatchOverride() res0->QueryInterface(tex0) failed");
         
                  // get DESC for size
                  D3D11_TEXTURE2D_DESC tex_desc = {};
                  tex0->GetDesc(&tex_desc);
                  uint2 size = { tex_desc.Width, tex_desc.Height };
                  
                  // create item
                  current_item = Resources::TryGetEmptyItem();
                  ASSERT_MSG(current_item != nullptr, "SSS::Resources::CreateItem() no empty item slot");

                  // resolve needed mips
                  uint mips = 1;
                  {
                     uint2 r = size;
                     while (r.x > 481 && r.y > 270) // down until target
                     {
                        r.x >>= 1;
                        r.y >>= 1;
                        mips++;
                     }
                     mips = max(1, mips); // safe
                     current_item->size_down = r;

                     // TODO: mip offset user settings
                  }

                  // cb
                  D3D11_BUFFER_DESC cb_desc = {};
                  cb_desc.ByteWidth = sizeof(Resources::Item::CB);
                  cb_desc.Usage = D3D11_USAGE_IMMUTABLE;
                  cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
                  cb_desc.CPUAccessFlags = 0;

                  Resources::Item::CB cb_data = {};
                  cb_data.size_down_inv = float2(1.f / current_item->size_down.x, 1.f / current_item->size_down.y);
                  cb_data.mip_to_sample = mips - 1; // last mip

                  D3D11_SUBRESOURCE_DATA cb_init_data = {};
                  cb_init_data.pSysMem = &cb_data;
                  auto hr0 = native_device->CreateBuffer(&cb_desc, &cb_init_data, current_item->cb.put());
                  ASSERT_MSG(SUCCEEDED(hr0), "SSS::Resources::CreateItem() hr0");

                  // log
                  LogMessage(3, std::format("SSS::Resources::CreateItem() size_down = ({}, {})", current_item->size_down.x, current_item->size_down.y).c_str());

                  // tex setup
                  current_item->size = size;
                  ComPtr<ID3D11Texture2D> tex;
                  tex_desc.ArraySize = 1;
                  tex_desc.SampleDesc.Count = 1;
                  tex_desc.SampleDesc.Quality = 0;
                  tex_desc.Usage = D3D11_USAGE_DEFAULT;
                  tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
                  tex_desc.CPUAccessFlags = 0;

                  // new draw (0th -> mips_index)
                  tex_desc.Width = current_item->size.x;
                  tex_desc.Height = current_item->size.y;
                  tex_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; // SSS setup can tint (not grayscale), requiring RGB (and A is strength)
                  tex_desc.MipLevels = mips; // use hardware mips blur
                  tex_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
                  auto hr0aa = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
                  ASSERT_MSG(SUCCEEDED(hr0aa), "SSS::Resources::Item::CreateReplacement() hr0aa");
                  auto hr0bb = native_device->CreateShaderResourceView(tex.get(), nullptr, current_item->new_draw_srv.put());
                  ASSERT_MSG(SUCCEEDED(hr0bb), "SSS::Resources::Item::CreateReplacement() hr0bb");
                  auto hr0cc = native_device->CreateRenderTargetView(tex.get(), nullptr, current_item->new_draw_rtv.put());
                  ASSERT_MSG(SUCCEEDED(hr0cc), "SSS::Resources::Item::CreateReplacement() hr0cc");

                  // new draw blur (mips_index+1)
                  tex_desc.Width = current_item->size_down.x; // down size
                  tex_desc.Height = current_item->size_down.y;
                  tex_desc.MipLevels = 1; // we will have ps blur
                  tex_desc.MiscFlags = 0;
                  auto hr1 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
                  ASSERT_MSG(SUCCEEDED(hr1), "SSS::Resources::Item::CreateReplacement() hr1");
                  auto hr2 = native_device->CreateShaderResourceView(tex.get(), nullptr, current_item->new_drawblur_srv.put());
                  ASSERT_MSG(SUCCEEDED(hr2), "SSS::Resources::Item::CreateReplacement() hr2");
                  auto hr2b = native_device->CreateRenderTargetView(tex.get(), nullptr, current_item->new_drawblur_rtv.put());
                  ASSERT_MSG(SUCCEEDED(hr2b), "SSS::Resources::Item::CreateReplacement() hr2b");

                  // new use
                  tex_desc.Width = current_item->size.x; // full size again
                  tex_desc.Height = current_item->size.y;
                  tex_desc.Format = DXGI_FORMAT_R11G11B10_FLOAT; // alpha is ignored by forward lighting shaders
                  auto hr3 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
                  ASSERT_MSG(SUCCEEDED(hr3), "SSS::Resources::Item::CreateReplacement() hr3");
                  auto hr4 = native_device->CreateShaderResourceView(tex.get(), nullptr, current_item->new_use_srv.put());
                  ASSERT_MSG(SUCCEEDED(hr4), "SSS::Resources::Item::CreateReplacement() hr4");
                  auto hr5 = native_device->CreateRenderTargetView(tex.get(), nullptr, current_item->new_use_rtv.put());
                  ASSERT_MSG(SUCCEEDED(hr5), "SSS::Resources::Item::CreateReplacement() hr5");

                  // save original
                  current_item->original_res_handle = res_handle;
                  auto hr6 = native_device->CreateShaderResourceView(res0.get(), nullptr, current_item->original_srv.put());
                  ASSERT_MSG(SUCCEEDED(hr6), "SSS::Resources::Item::CreateReplacement() hr6");
                  auto hr7 = native_device->CreateRenderTargetView(res0.get(), nullptr, current_item->original_rtv.put());
                  ASSERT_MSG(SUCCEEDED(hr7), "SSS::Resources::Item::CreateReplacement() hr7");
               }
            }
            ASSERT_MSG(current_item, "SSS::OnDrawOrDispatchOverride() Setup current_item is nullptr right after create!?!?");
            ASSERT_ONCE_MSG(RenderTracker::count_main_color_clears_draws_after == 1 || !current_item->IsOriginalMainColor(), "SSS::OnDrawOrDispatchOverride() Setup() main_color_clears_draws_after != 1");

            // clear
            constexpr FLOAT clear_black[4] = { 0.f, 0.f, 0.f, 0.f };
            native_device_context->ClearRenderTargetView(current_item->new_draw_rtv.get(), clear_black);

            // set RTV as ours, for the rest of setup draws
            native_device_context->OMSetRenderTargets(1, &current_item->new_draw_rtv, dsv0.get());

            // next
            state = SubsequentSetups;
            return DrawOrDispatchOverrideType::None;
         }
         case SubsequentSetups:
         {
            ASSERT_MSG(current_item, "SSS::OnDrawOrDispatchOverride() Wait current_item is nullptr!");
            
            // verify that game didnt rebind RTV0
            if (DEVELOPMENT && ShaderHashesLists::IsSSSSetupShader(ps))
            {
               ComPtr<ID3D11RenderTargetView> rtv0;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
               ASSERT_MSG(rtv0 != nullptr, "SSS::OnDrawOrDispatchOverride() Wait rtv0 is nullptr");
               ComPtr<ID3D11Resource> res0;
               rtv0->GetResource(res0.put());
               auto res_handle = reinterpret_cast<uint64_t>(res0.get());

               ComPtr<ID3D11Resource> res_new;
               current_item->new_draw_rtv->GetResource(res_new.put());
               auto res_new_handle = reinterpret_cast<uint64_t>(res_new.get());
               
               ASSERT_MSG(res_handle == res_new_handle, "SSS::OnDrawOrDispatchOverride() Wait rtv0 res_handle != new_draw_rtv res_handle");
            }
            
            // PBR_Downsample
            if (ps == 0x26AF16B8) // "sprite simple"
            {
               native_device_context->GenerateMips(current_item->new_draw_srv.get()); // generate mips as downsample
               
               state = PBR_Downsample; // next
               return DrawOrDispatchOverrideType::Skip; // skip downsample
            }

            // NPR_Contour (legit unused by vanilla game. only like 2 PVs from Megpoid has this.)
            if (ps == ShaderHashesLists::NPRContourEdgesSSS) // "nprcontour1" 
            {
               // create new aux
               [[unlikely]] if (!current_item->new_aux_srv)
               {
                  D3D11_TEXTURE2D_DESC tex_desc = {};
                  ComPtr<ID3D11Texture2D> replacement_tex;
                  tex_desc.Width = current_item->size.x;
                  tex_desc.Height = current_item->size.y;
                  tex_desc.ArraySize = 1;
                  tex_desc.SampleDesc.Count = 1;
                  tex_desc.SampleDesc.Quality = 0;
                  tex_desc.Usage = D3D11_USAGE_DEFAULT;
                  tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
                  tex_desc.CPUAccessFlags = 0;

                  tex_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT; // SSS setup can tint (not grayscale) requiring RGB
                  tex_desc.MipLevels = 4;
                  tex_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
                  auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, replacement_tex.put());
                  ASSERT_MSG(SUCCEEDED(hr0), "SSS::Resources::Item::CreateReplacement() hr0");
                  auto hr1 = native_device->CreateShaderResourceView(replacement_tex.get(), nullptr, current_item->new_aux_srv.put());
                  ASSERT_MSG(SUCCEEDED(hr1), "SSS::Resources::Item::CreateReplacement() hr1");
                  auto hr2 = native_device->CreateRenderTargetView(replacement_tex.get(), nullptr, current_item->new_aux_rtv.put());
                  ASSERT_MSG(SUCCEEDED(hr2), "SSS::Resources::Item::CreateReplacement() hr2");
               }

               // set SRV0 as new draw
               native_device_context->PSSetShaderResources(0, 1, &current_item->new_draw_srv);
               
               state = NPR_Contour; // next
               return DrawOrDispatchOverrideType::None; // allow this draw to continue
            }
            
            return DrawOrDispatchOverrideType::None;
         }
         case PBR_Downsample:
         {
            // PBR_Widen
            // ASSERT_MSG(ps == 0xF2254A92, "SSS::OnDrawOrDispatchOverride() PBR_Downsample unexpected ps"); // this can false positive once when PV starts
            state = PBR_Widen; // next
            return DrawOrDispatchOverrideType::Skip; // skip, completely useless to expand SSS surfaces at native res
         }
         case NPR_Contour:
         {
            // NPR_Downsample
            ASSERT_MSG(ps == 0x26AF16B8, "SSS::OnDrawOrDispatchOverride() NPR_Edges unexpected ps");
            state = NPR_Downsample;
            return DrawOrDispatchOverrideType::Skip;
         }
         case NPR_Downsample:
         {
            // NPR_SSSPrep
            ASSERT_MSG(ps == 0x086EEB5C, "SSS::OnDrawOrDispatchOverride() NPR_Downsample unexpected ps");
            
            native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_PreSSS)).get(), nullptr, 0);
            native_device_context->PSSetShaderResources(0, 1, &current_item->new_draw_srv); // SRV0 full res
            native_device_context->OMSetRenderTargets(1, &current_item->new_aux_rtv, nullptr); // RTV0 new res

            // viewport full
            D3D11_VIEWPORT viewport = {0, 0, static_cast<FLOAT>(current_item->size.x), static_cast<FLOAT>(current_item->size.y), 0.f, 1.f};
            native_device_context->RSSetViewports(1, &viewport);

            native_device_context->Draw(4, 0); // draw
            native_device_context->GenerateMips(current_item->new_aux_srv.get()); // generate mips as downsample
               
            state = NPR_SSSPrep;
            return DrawOrDispatchOverrideType::Replaced;
         }
         case NPR_SSSPrep: 
         case PBR_Widen:
         {
            // SSS resolve
            ASSERT_MSG(ps == 0x54415551, "SSS::OnDrawOrDispatchOverride() NPR_SSSPrep/PBR_Widen unexpected ps");
            
            ASSERT_MSG(current_item, "SSS::OnDrawOrDispatchOverride() PBR_Widen current_item is nullptr");
            is_pbr = state == PBR_Widen;

            // save RTV0 RES handle for replacement
            ComPtr<ID3D11RenderTargetView> rtv0 = nullptr;
            native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
            ASSERT_MSG(rtv0 != nullptr, "SSS::OnDrawOrDispatchOverride() PBR_Widen rtv0 is nullptr");
            
            ComPtr<ID3D11Resource> replacement_res = nullptr;
            rtv0->GetResource(replacement_res.put());
            current_item->replacement_res_handle = reinterpret_cast<uint64_t>(replacement_res.get()); 

            // Blur //////////////// // TODO: avoid XSongPack reflections

            // cache PS
            ComPtr<ID3D11PixelShader> ps_before;
            if (!current_item->IsOriginalMainColor()) native_device_context->PSGetShader(ps_before.put(), nullptr, 0);
            
            // NPR uses aux from pre-sss pass, PBR uses original
            ID3D11ShaderResourceView* effective_draw_srv = is_pbr ? current_item->new_draw_srv.get() : current_item->new_aux_srv.get();

            // Luma_MegaMix_SSSBlur (just use bound VS sss_copy)
            native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_SSSBlur)).get(), nullptr, 0);
            native_device_context->PSSetConstantBuffers(5, 1, &current_item->cb);
            native_device_context->OMSetRenderTargets(1, &current_item->new_drawblur_rtv, nullptr);
            native_device_context->PSSetShaderResources(0, 1, &effective_draw_srv); // NPR uses aux from pre-sss pass, PBR uses original

            D3D11_VIEWPORT viewport = {0, 0, static_cast<float>(current_item->size_down.x), static_cast<float>(current_item->size_down.y), 0.f, 1.f};
            native_device_context->RSSetViewports(1, &viewport);
            native_device_context->Draw(4, 0);

            // Resolve ////////////////

            // Luma_MegaMix_SSS0
            native_device_context->OMSetRenderTargets(1, &current_item->new_use_rtv, nullptr); // BRUUHHH, MUST SET FIRST TO NOT CONFLICT!!!!! always set RTV first!
            native_device_context->PSSetShaderResources(1, 1, &current_item->new_drawblur_srv); 
            
            // replace SSS0 with our own (only if main color, aka no X Song Pack waste HQ resolve)
            native_device_context->PSSetShader(!ps_before ? device_data.native_pixel_shaders.at(CompileTimeStringHash(Luma_MegaMix_SSS0)).get() : ps_before.get(), nullptr, 0);

            // viewport full
            viewport.Width = current_item->size.x;
            viewport.Height = current_item->size.y;
            native_device_context->RSSetViewports(1, &viewport);

            // next state
            current_item = nullptr; // consume
            replace_remaining = Resources::GetItemCount(); // rearm
            state = SSS;
            return DrawOrDispatchOverrideType::None; // allow orig draw
         }
         case SSS:
         {
            // done?
            if (replace_remaining == 0 || TonemapInfo::GetIsDrawnTonemapOrFinal(cb_luma_global_settings.GameSettings.TonemapInfo))
            {
               state = Done;
               break;
            }

            // get SRV16
            ComPtr<ID3D11ShaderResourceView> srv16;
            native_device_context->PSGetShaderResources(16, 1, srv16.put());

            // skip: null SRV16
            if (!srv16) break;

            // get RES from SRV16
            ComPtr<ID3D11Resource> res16;
            srv16->GetResource(res16.put());

            // replace?
            Resources::Item* item = Resources::TryGetItemForReplace(reinterpret_cast<uint64_t>(res16.get()));
            if (item)
            {
               // set SRV16 as our new
               native_device_context->PSSetShaderResources(16, 1, &item->new_use_srv);

               // eye dodge
               if (/*cb_luma_global_settings.GameSettings.SSSEyeDodge > 0.f */ ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_SSS_EYEDODGE))
               {
                  // check SRV32 is null
                  if (DEVELOPMENT) // should be... only up to SRV20 is used
                  {
                     ComPtr<ID3D11ShaderResourceView> srv32;
                     native_device_context->PSGetShaderResources(32, 1, srv32.put());
                     ASSERT_MSG(!srv32, "SSS::OnDrawOrDispatchOverride() SSS SRV32 is not null.");
                  }
                  // set SRV32 as setup
                  native_device_context->PSSetShaderResources(32, 1, is_pbr ? &item->new_draw_srv : &item->new_aux_srv); // for SSS in NPR path, use aux as it is monochrome 
               }
               
               replace_remaining--; // use`
            }

            // TODO: X Song Pack guarantees "swapchain final" shader to draw for HQ mirrored world reflections before switching sides
            
            return DrawOrDispatchOverrideType::None;
         }
         case Done:
         default:
            return DrawOrDispatchOverrideType::None;
      }
      
      return DrawOrDispatchOverrideType::None;
   }

   void OnInit()
   {
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_PreSSS), ShaderDefinition{ Luma_MegaMix_SSS, D3D11_SHVER_PIXEL_SHADER, nullptr, "pre_sss", {}});
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_SSSBlur), ShaderDefinition{Luma_MegaMix_SSS, D3D11_SHVER_PIXEL_SHADER, nullptr, "sss_blur", {}});
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_SSS0),   ShaderDefinition{ Luma_MegaMix_SSS, D3D11_SHVER_PIXEL_SHADER, nullptr, "sss0", {}});
   }
   
   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
   }

   void HardReset()
   {
      Resources::Reset();
      state = Unknown;
   }

   void OnPresent()
   {
      if (!enabled) return;

      // reset state
      state = Unknown;
   }
}

namespace Bloom
{
   constexpr const char* reshadesave_enabled = "BloomEnabled";
   bool enabled = false;

   constexpr const char* reshadesave_sigma = "BloomSigma";
   constexpr float sigma_def = 0.10f;
   float sigma = sigma_def;

   constexpr const char* reshadesave_sigma_increase = "BloomSigmaIncrease";
   constexpr float sigma_increase_def = 0.36f;
   float sigma_increase = sigma_increase_def;

   constexpr const char* reshadesave_use_highest_mip = "BloomUseHighestMip";
   constexpr bool use_highest_mip_def = false;
   bool use_highest_mip = use_highest_mip_def;

   PUBLISHING_CONSTEXPR bool is_vanilla_bloom_blur_rtv_hq = true;

   namespace Shaders
   {
      // file name
      constexpr const char* Luma_MegaMix_Bloom = "Luma_MegaMix_Bloom"; 

      // shader names
      constexpr const char* Bloom_VS = "Bloom VS";
      constexpr const char* Bloom_DownsampleBeforePrefilter_PS = "Bloom Downsample Before Prefilter PS";
      constexpr const char* Bloom_Prefilter_PS = "Bloom Prefilter PS";
      constexpr const char* Bloom_Downsample_PS = "Bloom Downsample PS";
      constexpr const char* Bloom_Upsample_PS = "Bloom Upsample PS";
      constexpr const char* Bloom_Combine_PS = "Bloom Combine PS";
      
      constexpr const char* Bloom_Blur0_VS = "Bloom Blur0 VS";
      constexpr const char* Bloom_Blur0_PS = "Bloom Blur0 PS";

      void OnInit()
      {
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_VS), ShaderDefinition{ Luma_MegaMix_Bloom, D3D11_SHVER_VERTEX_SHADER, nullptr, "bloom_main_vs", {} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_Prefilter_PS), ShaderDefinition{ Luma_MegaMix_Bloom, D3D11_SHVER_PIXEL_SHADER, nullptr, "bloom_prefilter_ps", {} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_Downsample_PS), ShaderDefinition{ Luma_MegaMix_Bloom, D3D11_SHVER_PIXEL_SHADER, nullptr, "bloom_downsample_ps", {} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_Upsample_PS), ShaderDefinition{ Luma_MegaMix_Bloom, D3D11_SHVER_PIXEL_SHADER, nullptr, "bloom_upsample_ps", {} });
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_DownsampleBeforePrefilter_PS), ShaderDefinition(Luma_MegaMix_Bloom, D3D11_SHVER_PIXEL_SHADER, nullptr, "bloom_downsamplebeforeprefilter_ps"));
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_Combine_PS), ShaderDefinition(Luma_MegaMix_Bloom, D3D11_SHVER_PIXEL_SHADER, nullptr, "bloom_combine_ps"));

         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_Blur0_VS), ShaderDefinition(Luma_MegaMix_Bloom, D3D11_SHVER_VERTEX_SHADER, nullptr, "bloom_blur0_vs"));
         native_shaders_definitions.emplace(CompileTimeStringHash(Bloom_Blur0_PS), ShaderDefinition(Luma_MegaMix_Bloom, D3D11_SHVER_PIXEL_SHADER, nullptr, "bloom_blur0_ps"));
      }

      struct alignas(16) CBMegaMixBloom
      {
         float2 src_size;
         float2 inv_src_size;

         float2 axis;
         float2 blur_scale;

         float sigma;
      };
      ComPtr<ID3D11Buffer> bloom_cb;

      ComPtr<ID3D11BlendState> bloom_blend_state;
   }
   
   enum State : uint8_t
   {
      Downsample0, // 0x68722F15 (higher res = more downsampling passes)
      Downsample1, // 0x41C419EE
      // Downsample2, // 0x68722F15
      // Downsample3, // 0x68722F15
      // Downsample4, // 0x68722F15
      // Downsample5, // 0x543E9A5B
      BloomDown0, // 0x7B4E4533
      BloomDown1, // 0x7B4E4533
      BloomDown2, // 0x7B4E4533
      BloomDown3, // 0x7B4E4533
      BloomDown4, // 0x7B4E4533
      BloomDown5, // 0x7B4E4533
      BloomBlur0, // 0x466D68A8
      BloomCombine, // 0xCD83E95E
      // AutoExposure0, // 0xA58C1868
      // AutoExposure1, // 0xDF1AC023
      Tonemap,
      Done,
   };
   State state = Downsample0; // denotes which shader is being drawn next.
   
   namespace Resources
   {
      int nmips = 0;
      
      ComPtr<ID3D11ShaderResourceView> orig_full_srv = nullptr;

      std::vector<ID3D11RenderTargetView*> rtv_mips_x(8); // width is one level higher than height
      std::vector<ID3D11ShaderResourceView*> srv_mips_x(8);
      
      std::vector<ID3D11RenderTargetView*> rtv_mips_y(8); // also used as bloom upsample outputs
      std::vector<ID3D11ShaderResourceView*> srv_mips_y(8);

      std::vector<ID3D11RenderTargetView*> rtv_mips_y1(8); // used to replace blurring
      std::vector<ID3D11ShaderResourceView*> srv_mips_y1(8);

      std::vector<D3D11_VIEWPORT> rtv_mips_y_viewports(8); // TODO: this needs copied to in-scope instance to successfully set 

      // bool IsValid() { return rtv_mips_x[0]; }

      void ResetArrays()
      {
         ResetCOMArray(rtv_mips_x);
         ResetCOMArray(srv_mips_x);
         ResetCOMArray(rtv_mips_y);
         ResetCOMArray(srv_mips_y);
         ResetCOMArray(rtv_mips_y1);
         ResetCOMArray(srv_mips_y1);
      }

      void HardReset()
      {
         ResetArrays();
         nmips = 0;
      }
   }

   // None allows continuing execution
   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      if (!enabled) return DrawOrDispatchOverrideType::None;
      if (DEVELOPMENT && !IsModEnabled()) return DrawOrDispatchOverrideType::None;
      
      switch (state)
      {
         case Downsample0:
         {
            // SRV0 is full res
            // RTV0 is 0.5x downsampled

            // wait until shader
            if (ps != 0x68722F15) break;
            if (!RenderTracker::res_main_ui) break; // required for downsample

            // SRV0 orig_full_srv
            native_device_context->PSGetShaderResources(0, 1, Resources::orig_full_srv.put());
            
            state = Downsample1;
            break;
         }
         case Downsample1:
         {
            // SRV0 is downsampled
            // RTV0 is forced 255x144
            
            // wait until shader
            if (ps != 0x41C419EE) break;
            
            // Draw Bloom
            {
               // Backup TODO: del unneeded backups
               D3D11_PRIMITIVE_TOPOLOGY primitive_topology_original;
               native_device_context->IAGetPrimitiveTopology(&primitive_topology_original);

               ComPtr<ID3D11VertexShader> vs_original;
               native_device_context->VSGetShader(vs_original.put(), nullptr, nullptr);

               ComPtr<ID3D11PixelShader> ps_original;
               native_device_context->PSGetShader(ps_original.put(), nullptr, nullptr);

               ComPtr<ID3D11Buffer> cb_original;
               native_device_context->PSGetConstantBuffers(11, 1, cb_original.put());

               ComPtr<ID3D11SamplerState> ps_sampler_original;
               native_device_context->PSGetSamplers(0, 1, ps_sampler_original.put());

               ComPtr<ID3D11ShaderResourceView> ps_srv_original;
               native_device_context->PSGetShaderResources(0, 1, ps_srv_original.put());

               UINT num_viewports = 1;
               std::array<D3D11_VIEWPORT, 1> viewports_original;
               native_device_context->RSGetViewports(&num_viewports, viewports_original.data());

               ComPtr<ID3D11RasterizerState> rasterizer_original;
               native_device_context->RSGetState(rasterizer_original.put());

               ComPtr<ID3D11BlendState> blend_original;
               FLOAT blend_factor_original[4];
               UINT sample_mask_original;
               native_device_context->OMGetBlendState(blend_original.put(), blend_factor_original, &sample_mask_original);

               std::array<ID3D11RenderTargetView*, 1> rtvs_original = {};
               ComPtr<ID3D11DepthStencilView> dsv_original;
               native_device_context->OMGetRenderTargets(rtvs_original.size(), rtvs_original.data(), dsv_original.put());
               
               // Get the scene resource and texture description from the SRV.
               static UINT scene_width   = 0;
               static UINT scene_height  = 0;
               static UINT x_mip0_width  = 0;
               static UINT x_mip0_height = 0;
               static UINT y_mip0_width  = 0;
               static UINT y_mip0_height = 0;
                  
               [[unlikely]] if (Resources::nmips == 0)
               {
                  // Setup
                  D3D11_TEXTURE2D_DESC tex_desc;
                  ComPtr<ID3D11Texture2D> tex;
                  ComPtr<ID3D11Texture2D> tex1;
                  ComPtr<ID3D11Resource> resource;
                  
                  Resources::orig_full_srv->GetResource(resource.put());
                  auto hr = resource->QueryInterface(tex.put());
                  ASSERT_MSG(SUCCEEDED(hr), "Bloom resource->QueryInterface(tex) failed");
                  tex->GetDesc(&tex_desc);

                  // size calc (TODO: merge with below, but honestly whatever)
                  scene_width  = tex_desc.Width;
                  scene_height = tex_desc.Height;
               
                  x_mip0_width  = tex_desc.Width / 2;
                  x_mip0_height = tex_desc.Height;
               
                  y_mip0_width  = tex_desc.Width / 2;
                  y_mip0_height = tex_desc.Height / 2;
                  
                  // while loop to find when x <= 32 and resize nmips
                  Resources::nmips = 0;
                  {
                     uint w = y_mip0_width;
                     while (w > 33)
                     {
                        w /= 2;
                        Resources::nmips++;
                     }
                     Resources::nmips = std::clamp(Resources::nmips, 4, static_cast<int>(Resources::rtv_mips_x.size()));
                  }
                  Resources::ResetArrays();
                  
                  // Create Y MIPs and views.
                  tex_desc.Width = y_mip0_width;
                  tex_desc.Height = y_mip0_height;
                  tex_desc.MipLevels = Resources::nmips;
                  tex_desc.Format = /*DXGI_FORMAT_R16G16B16A16_FLOAT*/ DXGI_FORMAT_R11G11B10_FLOAT;
                  tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
                  auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
                  ASSERT_MSG(SUCCEEDED(hr0), "Bloom hr0");
                  auto hr0a = native_device->CreateTexture2D(&tex_desc, nullptr, tex1.put());
                  ASSERT_MSG(SUCCEEDED(hr0a), "Bloom hr0a");
            
                  D3D11_RENDER_TARGET_VIEW_DESC rtv_desc = {};
                  rtv_desc.Format = tex_desc.Format;
                  rtv_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
            
                  D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
                  srv_desc.Format = tex_desc.Format;
                  srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
                  srv_desc.Texture2D.MipLevels = 1;

                  for (int i = 0; i < Resources::nmips; ++i)
                  {
                     rtv_desc.Texture2D.MipSlice = i;
                     auto hr1 = native_device->CreateRenderTargetView(tex.get(), &rtv_desc, &Resources::rtv_mips_y[i]);
                     ASSERT_MSG(SUCCEEDED(hr1), "Bloom hr1");
                     auto hr1a = native_device->CreateRenderTargetView(tex1.get(), &rtv_desc, &Resources::rtv_mips_y1[i]);
                     ASSERT_MSG(SUCCEEDED(hr1a), "Bloom hr1a");
                     
                     srv_desc.Texture2D.MostDetailedMip = i;
                     auto hr2 = native_device->CreateShaderResourceView(tex.get(), &srv_desc, &Resources::srv_mips_y[i]);
                     ASSERT_MSG(SUCCEEDED(hr2), "Bloom hr2");
                     auto hr2a = native_device->CreateShaderResourceView(tex1.get(), &srv_desc, &Resources::srv_mips_y1[i]);
                     ASSERT_MSG(SUCCEEDED(hr2a), "Bloom hr2a");

                     Resources::rtv_mips_y_viewports[i].TopLeftX = 0.f;
                     Resources::rtv_mips_y_viewports[i].TopLeftY = 0.f;
                     Resources::rtv_mips_y_viewports[i].Width  = y_mip0_width  >> i;
                     Resources::rtv_mips_y_viewports[i].Height = y_mip0_height >> i;
                     Resources::rtv_mips_y_viewports[i].MinDepth = 0.f;
                     Resources::rtv_mips_y_viewports[i].MaxDepth = 1.f;
                  }
                  
                  // Create X MIP0 and views.
                  tex_desc.Width = x_mip0_width;
                  tex_desc.Height = x_mip0_height;
                  tex_desc.MipLevels = 1;
                  auto hr6 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
                  ASSERT_MSG(SUCCEEDED(hr6), "Bloom hr6");
                  auto hr7 = native_device->CreateRenderTargetView(tex.get(), nullptr, &Resources::rtv_mips_x[0]);
                  ASSERT_MSG(SUCCEEDED(hr7), "Bloom hr7");
                  auto hr8 = native_device->CreateShaderResourceView(tex.get(), nullptr, &Resources::srv_mips_x[0]);
                  ASSERT_MSG(SUCCEEDED(hr8), "Bloom hr8");
            
                  // Create rest of X MIPs and views.
                  for (UINT i = 1; i < Resources::nmips; ++i)
                  {
                     tex_desc.Width = max(1u, x_mip0_width >> i);
                     tex_desc.Height = max(1u, x_mip0_height >> i);
                     auto hr9 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
                     ASSERT_MSG(SUCCEEDED(hr9), "Bloom hr9");
                     auto hr10 = native_device->CreateRenderTargetView(tex.get(), nullptr, &Resources::rtv_mips_x[i]);
                     ASSERT_MSG(SUCCEEDED(hr10), "Bloom hr10");
                     auto hr11 = native_device->CreateShaderResourceView(tex.get(), nullptr, &Resources::srv_mips_x[i]);
                     ASSERT_MSG(SUCCEEDED(hr11), "Bloom hr11");
                  }

                  LogMessage(3, std::format("Bloom: created textures and views for {} mips", Resources::nmips).c_str());
               }

               //
               // Create bloom CB.
               //

               [[unlikely]] if (!Shaders::bloom_cb.get())
               {
                  D3D11_BUFFER_DESC buffer_desc = {};
                  buffer_desc.ByteWidth = sizeof(Shaders::CBMegaMixBloom);
                  buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
                  buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
                  buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
                  auto hr = native_device->CreateBuffer(&buffer_desc, nullptr, Shaders::bloom_cb.put());
                  ASSERT_MSG(SUCCEEDED(hr), "Bloom hr bloom_cb");
                  LogMessage(3, "Bloom: created constant buffer");
               }
            
               Shaders::CBMegaMixBloom cb_data;
            
               auto update_constant_buffer = [&]()
               {
                  D3D11_MAPPED_SUBRESOURCE mapped_subresource;
                  auto hr = native_device_context->Map(Shaders::bloom_cb.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
                  ASSERT_MSG(SUCCEEDED(hr), "Bloom hr bloom_cb map");
                  std::memcpy(mapped_subresource.pData, &cb_data, sizeof(Shaders::CBMegaMixBloom));
                  native_device_context->Unmap(Shaders::bloom_cb.get(), 0);
               };
            
               //
               // Prefilter + downsample pass
               //
            
               // X
               D3D11_VIEWPORT viewport_x = {};
               viewport_x.Width = x_mip0_width;
               viewport_x.Height = x_mip0_height;
               
               cb_data.src_size = float2(scene_width, scene_height);
               cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
               cb_data.axis = float2(1.0f, 0.0f);
               float2 ui_size_f = float2(RenderTracker::res_main_ui_size.x, RenderTracker::res_main_ui_size.y);
               float aspect_scale = (cb_data.src_size.x / cb_data.src_size.y) / (ui_size_f.x / ui_size_f.y);
               cb_data.blur_scale = float2(max(1.0f, aspect_scale), max(1.0f, 1.0f/aspect_scale));
               cb_data.sigma = sigma;
               update_constant_buffer();
               
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_x[0], nullptr);
               native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
               native_device_context->VSSetShader(device_data.native_vertex_shaders.at(CompileTimeStringHash(Shaders::Bloom_VS)).get(), nullptr, 0);
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Bloom_DownsampleBeforePrefilter_PS)).get(), nullptr, 0);
               native_device_context->PSSetConstantBuffers(11, 1, &Shaders::bloom_cb);
               const std::array<ID3D11SamplerState*, 1> ps_samplers = { device_data.sampler_state_linear.get() };
               native_device_context->PSSetSamplers(0, ps_samplers.size(), ps_samplers.data());
               native_device_context->PSSetShaderResources(0, 1, &Resources::orig_full_srv);
               native_device_context->RSSetViewports(1, &viewport_x);
               native_device_context->RSSetState(nullptr);
            
               native_device_context->Draw(3, 0);

               // Y
               std::vector<D3D11_VIEWPORT> viewports_y(Resources::nmips);
               viewports_y[0].Width = y_mip0_width;
               viewports_y[0].Height = y_mip0_height;
            
               cb_data.src_size = float2(x_mip0_width, x_mip0_height);
               cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
               cb_data.axis = float2(0.0f, 1.0f);
               update_constant_buffer();
            
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y[0], nullptr);
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Bloom_Prefilter_PS)).get(), nullptr, 0);
               native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_x[0]);
               native_device_context->RSSetViewports(1, &viewports_y[0]);
            
               native_device_context->Draw(3, 0);
            
               //
               // Downsample passes
               //
            
               // Render downsample passes.
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Bloom_Downsample_PS)).get(), nullptr, 0);
               for (UINT i = 1; i < Resources::nmips; i++)
               {
                  // X
                  viewport_x.Width = max(1u, x_mip0_width >> i);
                  viewport_x.Height = max(1u, x_mip0_height >> i);
            
                  cb_data.src_size = float2(viewports_y[i - 1].Width, viewports_y[i - 1].Height);
                  cb_data.axis = float2(1.0f, 0.0f);
                  cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
                  cb_data.sigma += sigma_increase;
                  update_constant_buffer();
            
                  native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_x[i], nullptr);
                  native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y[i - 1]);
                  native_device_context->RSSetViewports(1, &viewport_x);
                  
                  native_device_context->Draw(3, 0);

                  // Y
                  viewports_y[i].Width = max(1u, y_mip0_width >> i);
                  viewports_y[i].Height = max(1u, y_mip0_height >> i);
            
                  cb_data.src_size = float2(viewport_x.Width, viewport_x.Height);
                  cb_data.axis = float2(0.0f, 1.0f);
                  cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
                  update_constant_buffer();
            
                  native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y[i], nullptr);
                  native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_x[i]);
                  native_device_context->RSSetViewports(1, &viewports_y[i]);
            
                  native_device_context->Draw(3, 0);
               }
            
               //
               // Upsample passes
               //

               // blend
               [[unlikely]] if (!Shaders::bloom_blend_state)
               {
                  CD3D11_BLEND_DESC blend_desc(D3D11_DEFAULT);
                  blend_desc.RenderTarget[0].BlendEnable = TRUE;
                  blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_BLEND_FACTOR;
                  blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_BLEND_FACTOR;
                  ensure(native_device->CreateBlendState(&blend_desc, Shaders::bloom_blend_state.put()), >= 0);
               }

               // upsample 4 mips up
               uint8_t budget = 4;
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Bloom_Upsample_PS)).get(), nullptr, 0);
               for (int i = Resources::nmips - 1; i > 0; i--)
               {
                  // do only necessary
                  if (budget == 0) break; //TODO: use i
                  budget--;
                  
                  // If both dst and src are D3D10_BLEND_BLEND_FACTOR
                  // factor of 0.5 will be energy preserving.
                  static constexpr FLOAT blend_factor[] = { 0.5f, 0.5f, 0.5f, 0.0f };
               
                  // Update CB.
                  cb_data.src_size = float2(viewports_y[i].Width, viewports_y[i].Height);
                  cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
                  update_constant_buffer();
               
                  native_device_context->OMSetRenderTargets(1, budget == 1 ? &Resources::rtv_mips_y1[i - 1] : &Resources::rtv_mips_y[i - 1], nullptr); // #WeirdSwap
                  native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y[i]);
                  native_device_context->RSSetViewports(1, &viewports_y[i - 1]);
                  native_device_context->OMSetBlendState(Shaders::bloom_blend_state.get(), blend_factor, UINT_MAX);
               
                  native_device_context->Draw(3, 0);
               }
            
               // Restore.
               native_device_context->OMSetBlendState(blend_original.get(), blend_factor_original, sample_mask_original);
               native_device_context->OMSetRenderTargets(rtvs_original.size(), rtvs_original.data(), dsv_original.get());
               native_device_context->IASetPrimitiveTopology(primitive_topology_original);
               native_device_context->VSSetShader(vs_original.get(), nullptr, 0);
               native_device_context->PSSetShader(ps_original.get(), nullptr, 0);
               native_device_context->PSSetConstantBuffers(11, 1, &cb_original);
               native_device_context->PSSetSamplers(0, 1, &ps_sampler_original);
               native_device_context->PSSetShaderResources(0, 1, &ps_srv_original);
               native_device_context->RSSetViewports(viewports_original.size(), viewports_original.data());
               native_device_context->RSSetState(rasterizer_original.get());
            
               // Release com arrays.
               ResetCOMArray(rtvs_original);
            }
            
            state = BloomDown0;
            break;
         }
         // (Auto Exposure downsample is independent from our new bloom)
         case BloomDown0: 
         {
            // wait until shader
            if (ps != 0x7B4E4533) break;

            // SRV0 set to 3rd last mip
            native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y[Resources::nmips - 3]);

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // RTV0 set to 3rd last mip
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y1[Resources::nmips - 3], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 3];
               native_device_context->RSSetViewports(1, &viewport);
            }

            state = BloomDown1;
            break;
         }
         case BloomDown1:
         {
            // wait until shader
            if (ps != 0x7B4E4533) break;

            // SRV0 set to 2nd last mip
            native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y[Resources::nmips - 2]);

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // RTV0 set to 2nd last mip
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y1[Resources::nmips - 2], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 2];
               native_device_context->RSSetViewports(1, &viewport);
            }

            state = BloomDown2;
            break;
         }
         case BloomDown2:
         {
            // wait until shader
            if (ps != 0x7B4E4533) break;
            
            // SRV0 set to last mip
            native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y[Resources::nmips - 1]);

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // RTV0 set to last mip
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y1[Resources::nmips - 1], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 1];
               native_device_context->RSSetViewports(1, &viewport);
            }
            
            state = BloomDown3;
            break;
         }
         case BloomDown3:
         {
            // wait until shader
            if (ps != 0x7B4E4533) break;

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // SRV0 set to 3rd last mip (flipped)
               native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y1[Resources::nmips - 3]);
            
               // RTV0 set to 3rd last mip (flipped)
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y[Resources::nmips - 3], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 3];
               native_device_context->RSSetViewports(1, &viewport);
            }
            
            state = BloomDown4;
            break;
         }
         case BloomDown4:
         {
            // wait until shader
            if (ps != 0x7B4E4533) break;

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // SRV0 set to 2nd last mip (flipped)
               native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y1[Resources::nmips - 2]);
            
               // RTV0 set to 2nd last mip (flipped)
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y[Resources::nmips - 2], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 2];
               native_device_context->RSSetViewports(1, &viewport);
            }

            state = BloomDown5;
            break;
         }
         case BloomDown5:
         {
            // wait until shader
            if (ps != 0x7B4E4533) break;

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // SRV0 set to last mip (flipped)
               native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y1[Resources::nmips - 1]);
            
               // RTV0 set to last mip (flipped)
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y[Resources::nmips - 1], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 1];
               native_device_context->RSSetViewports(1, &viewport);
            }

            state = BloomBlur0;
            break;
         }
         case BloomBlur0:
         {
            // wait until shader
            if (ps != 0x466D68A8) break;

            // SRV0 set to 4rd last mip
            native_device_context->PSSetShaderResources(0, 1, &Resources::srv_mips_y1[Resources::nmips - 4]); // #WeirdSwap

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // RTV0 set to 4rd last mip
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y[Resources::nmips - 4], nullptr);
            
               // viewport
               D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[Resources::nmips - 4];
               native_device_context->RSSetViewports(1, &viewport);
            }
            
            // Set VS PS
            native_device_context->VSSetShader(device_data.native_vertex_shaders.at(CompileTimeStringHash(Shaders::Bloom_Blur0_VS)).get(), nullptr, 0);
            native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Bloom_Blur0_PS)).get(), nullptr, 0);

            state = BloomCombine;
            break;
         }
         case BloomCombine:
         {
            // skip until shader
            if (ps != 0xCD83E95E) return DrawOrDispatchOverrideType::Skip;

            if (is_vanilla_bloom_blur_rtv_hq)
            {
               // SRV 0-3 are last 4 mip levels of bloom, descending order (0 is largest, 3 is smallest)
               const std::array<ID3D11ShaderResourceView*, 4> bloom_srvs = { Resources::srv_mips_y[Resources::nmips - 4], Resources::srv_mips_y[Resources::nmips - 3], Resources::srv_mips_y[Resources::nmips - 2], Resources::srv_mips_y[Resources::nmips - 1] };
               native_device_context->PSSetShaderResources(0, bloom_srvs.size(), bloom_srvs.data());
            }

            // set RTV0 as our buffer
            int mip = use_highest_mip ? 0 : 1;
            native_device_context->OMSetRenderTargets(1, &Resources::rtv_mips_y1[mip], nullptr);

            // set our combine shader
            native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Bloom_Combine_PS)).get(), nullptr, 0);
            
            // viewport to size of mip0
            D3D11_VIEWPORT viewport = Resources::rtv_mips_y_viewports[mip];
            native_device_context->RSSetViewports(1, &viewport);
            
            state = Tonemap;
            break;
         }
         case Tonemap:
         case Done:
            break;
      }

      return DrawOrDispatchOverrideType::None;
   }

   void OnTonemapDraw(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      if (state != Tonemap) return;

      // set SRV1 as out new bloom output
      int mip = use_highest_mip ? 0 : 1;
      native_device_context->PSSetShaderResources(1, 1, &Resources::srv_mips_y1[mip]);
      
      state = Done;
   }

   void OnInit()
   {
      Shaders::OnInit();
   }

   void OnPresent()
   {
      state = Downsample0;
   }

   void HardReset()
   {
      Resources::HardReset();
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
      UserConfigGet(reshadesave_sigma, sigma);
      UserConfigGet(reshadesave_sigma_increase, sigma_increase);
      UserConfigGet(reshadesave_use_highest_mip, use_highest_mip);
   }
}

namespace SpotLightShadows // lit_proj
{
   bool enabled = false;
   constexpr const char* reshadesave_enabled = "SpotLightShadowsEnabled";

   // TODO: ESM resolution multiplier

   constexpr std::array<uint32_t, 2> silhouette_shaders = {
      0xE0689ABB, // completely opaque
      0x08335994, // has alpha 
   };
   constexpr std::array<uint32_t, 2> litproj_shaders = { 0x1CE07171, 0x03C8D536 };

   enum State : uint8_t
   {
      // (0x61BC28E7 reduce_tex_reduce_2_yuv blurs CPU written resource)
      ESMSilhouette, 
      ESMGaussian0, // 0xC1A00F28 esm_gauss_litproj horizontal
      ESMGaussian1, // 0xC1A00F28 esm_gauss_litproj vertical
      LitProjResolve, // 0x1CE07171 (lit_proj/lit_projs) (writes DVS / opaque), 0x03C8D536 (lit_proja/lit_projas) (reads DSV / transparent)
      TonemapUse, // Tonemap variants
      Done,
   };
   State state = ESMSilhouette; // denotes next shader to be drawn

   namespace Shaders
   {
      constexpr const char* Luma_MegaMix_ESMLitProjGaussian = "Luma_MegaMix_ESMLitProjGaussian";

      void OnInit()
      {
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMLitProjGaussian), ShaderDefinition{ Luma_MegaMix_ESMLitProjGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "Gaussian", {{}}});
      }
   }

   namespace Resources
   {
      ComPtr<ID3D11ShaderResourceView> color_srv = nullptr;
      ComPtr<ID3D11RenderTargetView> color_rtv = nullptr;

      ComPtr<ID3D11ShaderResourceView> esm0_srv = nullptr;
      ComPtr<ID3D11RenderTargetView> esm0_rtv = nullptr;

      ComPtr<ID3D11ShaderResourceView> esm1_srv = nullptr;
      ComPtr<ID3D11RenderTargetView> esm1_rtv = nullptr;

      ComPtr<ID3D11DepthStencilView> esm_dsv = nullptr;

      void Reset()
      {
         color_srv.reset(); color_rtv.reset();
         esm0_srv.reset(); esm0_rtv.reset();
         esm1_srv.reset(); esm1_rtv.reset();
         esm_dsv.reset();
      }
   }

   void OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      if (!enabled) return;
      if (DEVELOPMENT && !IsModEnabled()) return;

      constexpr uint2 new_size = {2048*2, 512*2}; // TODO: user settings ESM buffer size
      switch (state)
      {
         case ESMSilhouette:
         {
            // wait until shader
            if (std::find(silhouette_shaders.begin(), silhouette_shaders.end(), ps) == silhouette_shaders.end()) break;
            
            [[unlikely]] if (!Resources::color_srv)
            {
               // wait for RenderTracker
               if (!RenderTracker::res_main_color || !RenderTracker::res_main_depth_dsv)
               {
                  state = Done; // fail
                  return;
               }
               ASSERT_MSG(RenderTracker::res_main_color_size.x > 0 && RenderTracker::res_main_color_size.y > 0, "SpotLightShadows: OnTonemapDraw res_main_color_size invalid");

               // check viewport == 2048x512
               if (DEVELOPMENT)
               {
                  D3D11_VIEWPORT viewport;
                  UINT num_viewports = 1;
                  native_device_context->RSGetViewports(&num_viewports, &viewport);
                  ASSERT_MSG(num_viewports == 1, "SpotLightShadows: OnTonemapDraw num_viewports != 1");
                  ASSERT_MSG(viewport.Width == 2048 && viewport.Height == 512, "SpotLightShadows: OnTonemapDraw viewport != 2048x512");
               }
               
               // setup
               ComPtr<ID3D11Texture2D> tex;
               D3D11_TEXTURE2D_DESC tex_desc;
               tex_desc.Width  = RenderTracker::res_main_color_size.x;
               tex_desc.Height = RenderTracker::res_main_color_size.y;
               tex_desc.MipLevels = 1;
               tex_desc.ArraySize = 1;
               tex_desc.SampleDesc.Count = 1;
               tex_desc.SampleDesc.Quality = 0;
               tex_desc.Usage = D3D11_USAGE_DEFAULT;
               tex_desc.CPUAccessFlags = 0;
               tex_desc.MiscFlags = 0;

               // color
               tex_desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
               tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
               auto hr2 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
               ASSERT_MSG(SUCCEEDED(hr2), "SpotLightShadows: OnTonemapDraw hr2");

               auto hr3 = native_device->CreateRenderTargetView(tex.get(), nullptr, Resources::color_rtv.put());
               ASSERT_MSG(SUCCEEDED(hr3), "SpotLightShadows: OnTonemapDraw hr3");

               auto hr4 = native_device->CreateShaderResourceView(tex.get(), nullptr, Resources::color_srv.put());
               ASSERT_MSG(SUCCEEDED(hr4), "SpotLightShadows: OnTonemapDraw hr4");

               // esm0
               tex_desc.Format = DXGI_FORMAT_R32_FLOAT;
               tex_desc.Width  = new_size.x;
               tex_desc.Height = new_size.y;
               auto hr5 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
               ASSERT_MSG(SUCCEEDED(hr5), "SpotLightShadows: OnTonemapDraw hr5");
               auto hr6 = native_device->CreateRenderTargetView(tex.get(), nullptr, Resources::esm0_rtv.put());
               ASSERT_MSG(SUCCEEDED(hr6), "SpotLightShadows: OnTonemapDraw hr6");
               auto hr7 = native_device->CreateShaderResourceView(tex.get(), nullptr, Resources::esm0_srv.put());
               ASSERT_MSG(SUCCEEDED(hr7), "SpotLightShadows: OnTonemapDraw hr7");

               // esm1
               auto hr8 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
               ASSERT_MSG(SUCCEEDED(hr8), "SpotLightShadows: OnTonemapDraw hr8");
               auto hr9 = native_device->CreateRenderTargetView(tex.get(), nullptr, Resources::esm1_rtv.put());
               ASSERT_MSG(SUCCEEDED(hr9), "SpotLightShadows: OnTonemapDraw hr9");
               auto hr10 = native_device->CreateShaderResourceView(tex.get(), nullptr, Resources::esm1_srv.put());
               ASSERT_MSG(SUCCEEDED(hr10), "SpotLightShadows: OnTonemapDraw hr10");

               // esm_dsv
               tex_desc.Format = DXGI_FORMAT_R32_TYPELESS;
               tex_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL /*| D3D11_BIND_SHADER_RESOURCE*/; // used only for rasterizer
               auto hr11 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
               ASSERT_MSG(SUCCEEDED(hr11), "SpotLightShadows: OnTonemapDraw hr11");
               D3D11_DEPTH_STENCIL_VIEW_DESC dsv_desc = {};
               dsv_desc.Format = DXGI_FORMAT_D32_FLOAT;
               dsv_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
               auto hr12 = native_device->CreateDepthStencilView(tex.get(), &dsv_desc, Resources::esm_dsv.put());
               ASSERT_MSG(SUCCEEDED(hr12), "SpotLightShadows: OnTonemapDraw hr12");
               
               LogMessage(3, "SpotLightShadows: created new color buffer and views");
            }

            // clear to 0
            const FLOAT clear_color[4] = { 0.f, 0.f, 0.f, 0.f };
            native_device_context->ClearRenderTargetView(Resources::color_rtv.get(), clear_color);
            native_device_context->ClearRenderTargetView(Resources::esm0_rtv.get(), clear_color);
            // native_device_context->ClearRenderTargetView(Resources::esm1_rtv.get(), clear_color); // unneeded by later fullscreen pass
            native_device_context->ClearDepthStencilView(Resources::esm_dsv.get(), D3D11_CLEAR_DEPTH, 0.0f, 0);
            
            // replace RTV0 & DSV
            native_device_context->OMSetRenderTargets(1, &Resources::esm0_rtv, Resources::esm_dsv.get());

            // replace viewport
            D3D11_VIEWPORT vp;
            vp.TopLeftX = 0;
            vp.TopLeftY = 0;
            vp.Width  = new_size.x;
            vp.Height = new_size.y;
            vp.MinDepth = 0;
            vp.MaxDepth = 1;
            native_device_context->RSSetViewports(1, &vp);

            state = ESMGaussian0;
            break;
         }
         case ESMGaussian0:
         {
            // wait until shader
            if (ps != 0xC1A00F28) break;

            // ps
            native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMLitProjGaussian)).get(), nullptr, 0);

            // ESM0 -> ESM1
            native_device_context->PSSetShaderResources(0, 1, &Resources::esm0_srv);
            native_device_context->OMSetRenderTargets(1, &Resources::esm1_rtv, nullptr);

            // vp
            D3D11_VIEWPORT vp;
            vp.TopLeftX = 0;
            vp.TopLeftY = 0;
            vp.Width  = new_size.x;
            vp.Height = new_size.y;
            vp.MinDepth = 0;
            vp.MaxDepth = 1;
            native_device_context->RSSetViewports(1, &vp);

            // next state
            state = ESMGaussian1;
            break;
         }
         case ESMGaussian1:
         {
            // wait until shader
            ASSERT_MSG(ps == 0xC1A00F28, "SpotLightShadows: ESMGaussian1 shader not detected next!");

            // ps (prob not needed, but whatever)
            native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMLitProjGaussian)).get(), nullptr, 0);
            
            // ESM1 -> ESM0
            native_device_context->PSSetShaderResources(0, 1, &Resources::esm1_srv);
            native_device_context->OMSetRenderTargets(1, &Resources::esm0_rtv, nullptr);

            // vp (prob not needed, but whatever)
            D3D11_VIEWPORT vp;
            vp.TopLeftX = 0;
            vp.TopLeftY = 0;
            vp.Width  = new_size.x;
            vp.Height = new_size.y;
            vp.MinDepth = 0;
            vp.MaxDepth = 1;
            native_device_context->RSSetViewports(1, &vp);

            // next state
            state = LitProjResolve;
            break;
         }
         case LitProjResolve: // replace once for the rest of pass
         {
            ASSERT_MSG(std::find(litproj_shaders.begin(), litproj_shaders.end(), ps) != litproj_shaders.end(), "SpotLightShadows: LitProjResolve shader not detected next!");
            
            // clear (DSV is required, while RTV fullscreen overwrites)
            native_device_context->ClearDepthStencilView(RenderTracker::res_main_depth_dsv.get(), D3D11_CLEAR_DEPTH, 0.0f, 0); // borrow main depth buffer ez

            // Blurred ESM -> SRV18
            native_device_context->PSSetShaderResources(18, 1, &Resources::esm0_srv);

            // replace RTV0 & DSV
            native_device_context->OMSetRenderTargets(1, &Resources::color_rtv, RenderTracker::res_main_depth_dsv.get()); // borrow main depth buffer ez

            // viewport full
            D3D11_VIEWPORT vp;
            vp.TopLeftX = 0;
            vp.TopLeftY = 0;
            vp.Width  = RenderTracker::res_main_color_size.x;
            vp.Height = RenderTracker::res_main_color_size.y;
            vp.MinDepth = 0;
            vp.MaxDepth = 1;
            native_device_context->RSSetViewports(1, &vp);

            // next state
            state = TonemapUse;
            break;
         }
         case TonemapUse:
         case Done:
            break;
      }
   }

   void OnTonemapDraw(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      // replace SRV7
      if (state == TonemapUse)
      {
         native_device_context->PSSetShaderResources(7, 1, &Resources::color_srv);
         state = Done;
      }
   }

   void OnPresent()
   {
      ASSERT_MSG(state == ESMSilhouette || state == Done, "SpotLightShadows: OnPresent never finished.");
      state = ESMSilhouette;
   }

   void OnInit()
   {
      Shaders::OnInit();
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
   }

   void HardReset()
   {
      Resources::Reset();
      state = ESMSilhouette;
   }
}
   
namespace DepthOfField
{
   enum Enabled : uint8_t
   {
      Vanilla,
      Disable,
      Enhanced,
   };
   Enabled enabled = Vanilla;
   constexpr const char* reshadesave_enabled = "DepthOfFieldEnabled";

   enum State : uint8_t
   {
      TileCreate, // 0x83AE9A79
      TileExpand, // 0x8814AF0D
      Presort, // 0x043F4B65
      Blur, // 0x7D2DE42C
      Resolve, // 0xD7064E88
      Done,
   };
   State state; // denotes next shader to be drawn

   namespace Shaders
   {
      // file name
      constexpr const char* Luma_MegaMix_DepthOfField = "Luma_MegaMix_DepthOfField";

      // shader names      
      constexpr const char* Luma_MegaMix_DepthOfField_Prefilter = "Luma_MegaMix_DepthOfField_Prefilter";
      constexpr const char* Luma_MegaMix_DepthOfField_BokehSim0 = "Luma_MegaMix_DepthOfField_BokehSim0";
      constexpr const char* Luma_MegaMix_DepthOfField_BokehSim1 = "Luma_MegaMix_DepthOfField_BokehSim1";
      constexpr const char* Luma_MegaMix_DepthOfField_BokehSim2 = "Luma_MegaMix_DepthOfField_BokehSim2";
      constexpr const char* Luma_MegaMix_DepthOfField_Upsample  = "Luma_MegaMix_DepthOfField_Upsample";

      void OnInit()
      {
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DepthOfField_Prefilter), ShaderDefinition{ Luma_MegaMix_DepthOfField, D3D11_SHVER_PIXEL_SHADER,   nullptr, "Prefilter", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DepthOfField_BokehSim0), ShaderDefinition{ Luma_MegaMix_DepthOfField, D3D11_SHVER_PIXEL_SHADER,   nullptr, "BokehSim0", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DepthOfField_BokehSim1), ShaderDefinition{ Luma_MegaMix_DepthOfField, D3D11_SHVER_PIXEL_SHADER,   nullptr, "BokehSim1", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DepthOfField_BokehSim2), ShaderDefinition{ Luma_MegaMix_DepthOfField, D3D11_SHVER_PIXEL_SHADER,   nullptr, "BokehSim2", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DepthOfField_Upsample), ShaderDefinition{ Luma_MegaMix_DepthOfField, D3D11_SHVER_PIXEL_SHADER,   nullptr, "Upsample", {{}}});
      }
   }

   namespace Resources
   {
      uint2 size = { 0, 0 };
      uint2 size_half = { 0, 0 };
      uint2 size_quarter = { 0, 0 };
      
      ComPtr<ID3D11ShaderResourceView> half0_srv = nullptr;
      ComPtr<ID3D11RenderTargetView> half0_rtv = nullptr;

      ComPtr<ID3D11ShaderResourceView> half1_srv = nullptr;
      ComPtr<ID3D11RenderTargetView> half1_rtv = nullptr;

      ComPtr<ID3D11ShaderResourceView> quarter0_srv = nullptr;
      ComPtr<ID3D11RenderTargetView> quarter0_rtv = nullptr;

      struct CB
      {
         int2 sizeFull;
         float2 sizeFullInv;
         
         int2 sizeHalf;
         float2 sizeHalfInv;
         
         int2 sizeQuarter;
         float2 sizeQuarterInv;

         float swapchainAspectRatio;
         float swapchainAspectRatioInv;
         float radiusEnd;
         float coverageConfidence;
      };
      ComPtr<ID3D11Buffer> cb = nullptr;
      
      void Reset()
      {
         size = size_half = size_quarter = { 0, 0 };
         half0_srv.reset(); half0_rtv.reset();
         half1_srv.reset(); half1_rtv.reset();
         quarter0_srv.reset(); quarter0_rtv.reset();
         cb.reset();
      }

      // returns: is ready
      bool Create(ID3D11Device* native_device)
      {
         [[likely]] if (size.x != 0) return true;
         if (!RenderTracker::res_main_ui) return false;

         size.x = RenderTracker::res_main_color_size.x;
         size.y = RenderTracker::res_main_color_size.y;

         size_half.x = size.x/2;
         size_half.y = size.y/2;

         size_quarter.x = size.x/4;
         size_quarter.y = size.y/4;
         
         ComPtr<ID3D11Texture2D> tex;
         D3D11_TEXTURE2D_DESC tex_desc;
         tex_desc.Width  = size_half.x;
         tex_desc.Height = size_half.y;
         tex_desc.MipLevels = 1;
         tex_desc.ArraySize = 1;
         tex_desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
         tex_desc.SampleDesc.Count = 1;
         tex_desc.SampleDesc.Quality = 0;
         tex_desc.Usage = D3D11_USAGE_DEFAULT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.CPUAccessFlags = 0;
         tex_desc.MiscFlags = 0;

         auto hr3 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr3), "DepthOfField: Create hr3");
         auto hr4 = native_device->CreateShaderResourceView(tex.get(), nullptr, half0_srv.put());
         ASSERT_MSG(SUCCEEDED(hr4), "DepthOfField: Create hr4");
         auto hr5 = native_device->CreateRenderTargetView(tex.get(), nullptr, half0_rtv.put());
         ASSERT_MSG(SUCCEEDED(hr5), "DepthOfField: Create hr5");

         auto hr6 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr6), "DepthOfField: Create hr6");
         auto hr7 = native_device->CreateShaderResourceView(tex.get(), nullptr, half1_srv.put());
         ASSERT_MSG(SUCCEEDED(hr7), "DepthOfField: Create hr7");
         auto hr8 = native_device->CreateRenderTargetView(tex.get(), nullptr, half1_rtv.put());
         ASSERT_MSG(SUCCEEDED(hr8), "DepthOfField: Create hr8");

         if (SSAA::enabled)
         {
            tex_desc.Width  = size_quarter.x;
            tex_desc.Height = size_quarter.y;
            auto hr9 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
            ASSERT_MSG(SUCCEEDED(hr9), "DepthOfField: Create hr9");
            auto hr10 = native_device->CreateShaderResourceView(tex.get(), nullptr, quarter0_srv.put());
            ASSERT_MSG(SUCCEEDED(hr10), "DepthOfField: Create hr10");
            auto hr11 = native_device->CreateRenderTargetView(tex.get(), nullptr, quarter0_rtv.put());
            ASSERT_MSG(SUCCEEDED(hr11), "DepthOfField: Create hr11");
         }

         // cb (IMMUTABLE)
         {
            D3D11_BUFFER_DESC cb_desc = {};
            cb_desc.ByteWidth = sizeof(CB);
            cb_desc.Usage = D3D11_USAGE_IMMUTABLE;
            cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            cb_desc.CPUAccessFlags = 0;
         
            CB cb_data = {}; // https://www.desmos.com/calculator/br41ccc1il
            cb_data.radiusEnd = 16 * size.y / 2160.f; //std::clamp(-24.08951f + 5.26172f * std::logf(size.y), 0.f, 16.f);
            cb_data.coverageConfidence = std::clamp(-0.000138889f * size.y + 0.8f, 0.5f, 0.7f); // unused
            
            cb_data.sizeFull.x = size.x;
            cb_data.sizeFull.y = size.y;
            cb_data.sizeFullInv.x = 1.f / size.x;
            cb_data.sizeFullInv.y = 1.f / size.y;

            //cb_data.aspectRatio = static_cast<float>(size.x) / static_cast<float>(size.y);
            //cb_data.aspectRatioInv = static_cast<float>(size.y) / static_cast<float>(size.x);
            float2 ui_size_f = float2(RenderTracker::res_main_ui_size.x, RenderTracker::res_main_ui_size.y);
            cb_data.swapchainAspectRatio = ui_size_f.x / ui_size_f.y;
            cb_data.swapchainAspectRatioInv = ui_size_f.y / ui_size_f.x;

            cb_data.sizeHalf.x = size_half.x;
            cb_data.sizeHalf.y = size_half.y;
            cb_data.sizeHalfInv.x = 1.f / size_half.x;
            cb_data.sizeHalfInv.y = 1.f / size_half.y;
            
            cb_data.sizeQuarter.x = size_quarter.x;
            cb_data.sizeQuarter.y = size_quarter.y;
            cb_data.sizeQuarterInv.x = 1.f / size_quarter.x;
            cb_data.sizeQuarterInv.y = 1.f / size_quarter.y;

            D3D11_SUBRESOURCE_DATA cb_init_data = { &cb_data, 0, 0 };
            auto hrcb = native_device->CreateBuffer(&cb_desc, &cb_init_data, cb.put());
            ASSERT_MSG(SUCCEEDED(hrcb), "DepthOfField: Create hrcb");
         }
         
         LogMessage(3, std::format("DepthOfField: Created Resources for size {}x{}", tex_desc.Width, tex_desc.Height).c_str());
         return true;
      }
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;
      if (enabled == Vanilla) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;

      switch (state)
      {
         case TileCreate:
         {
            if (ps != 0x83AE9A79) break; // wait
            state = TileExpand; // next
            
            if (enabled >= Disable) result = DrawOrDispatchOverrideType::Skip;
            break;
         }
         case TileExpand:
         {
            ASSERT_MSG(ps == 0x8814AF0D, "DepthOfField: TileExpand shader not detected next!");
            state = Presort; // next
            
            if (enabled >= Disable) result = DrawOrDispatchOverrideType::Skip;
            break;
         }
         case Presort:
         {
            ASSERT_MSG (ps == 0x043F4B65, "DepthOfField: Presort shader not detected next!");
            state = Blur; // next
            
            if (enabled >= Disable) result = DrawOrDispatchOverrideType::Skip;
            break;
         }
         case Blur:
         {
            ASSERT_MSG(ps == 0x7D2DE42C, "DepthOfField: Blur shader not detected next!");
            state = Resolve; // next
            
            if (enabled >= Disable) result = DrawOrDispatchOverrideType::Skip;
            break;
         }
         case Resolve:
         {
            ASSERT_MSG(ps == 0xD7064E88, "DepthOfField: Resolve shader not detected next!");
            state = TileCreate; // restart for 2nd pass if exists, will disarm on Tonemap/Final
            
            if (enabled == Disable)
            {
               // CopyResource SRV3 to RTV0
               ComPtr<ID3D11ShaderResourceView> srv3; 
               native_device_context->PSGetShaderResources(3, 1, srv3.put());
               ComPtr<ID3D11Resource> srv3_resource;
               srv3->GetResource(srv3_resource.put());

               ComPtr<ID3D11RenderTargetView> rtv0;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
               ComPtr<ID3D11Resource> rtv0_resource;
               rtv0->GetResource(rtv0_resource.put());

               native_device_context->CopyResource(rtv0_resource.get(), srv3_resource.get());

               result = DrawOrDispatchOverrideType::Replaced;
            }
            else if (enabled == Enhanced && Resources::Create(native_device))
            {
               // bind cb
               SetLumaConstantBuffers(native_device_context, cmd_list_data, device_data, ShaderStages::Pixel, LumaConstantBufferType::LumaSettings);
               native_device_context->PSSetConstantBuffers(5, 1, &Resources::cb);

               // // get fullscreen color & depth SRV3-4
               // std::array<ID3D11ShaderResourceView*, 2> srvs;
               // native_device_context->PSGetShaderResources(3, 2, srvs.data());

               // get RTV0 (final output)
               ComPtr<ID3D11RenderTargetView> rtv0;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);

               // set samplers
               const std::array<ID3D11SamplerState*, 2> samplers = { device_data.sampler_state_point.get(), device_data.sampler_state_linear.get() };
               native_device_context->PSSetSamplers(0, samplers.size(), samplers.data());

               // PASS: Prefilter
               D3D11_VIEWPORT viewport;
               viewport.TopLeftX = 0;
               viewport.TopLeftY = 0;
               viewport.Width  = Resources::size_half.x;
               viewport.Height = Resources::size_half.y;
               viewport.MinDepth = 0;
               viewport.MaxDepth = 1;
               native_device_context->RSSetViewports(1, &viewport);
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DepthOfField_Prefilter)).get(), nullptr, 0);
               native_device_context->OMSetRenderTargets(1, &Resources::half0_rtv, nullptr);
               native_device_context->Draw(4, 0);

               // PASS: Bokeh Sim 0
               native_device_context->OMSetRenderTargets(1, &Resources::half1_rtv, nullptr);
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DepthOfField_BokehSim0)).get(), nullptr, 0);
               native_device_context->PSSetShaderResources(5, 1, &Resources::half0_srv);
               native_device_context->Draw(4, 0);

               // PASS: Bokeh Sim 1
               native_device_context->OMSetRenderTargets(1, &Resources::half0_rtv, nullptr);
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DepthOfField_BokehSim1)).get(), nullptr, 0);
               native_device_context->PSSetShaderResources(5, 1, &Resources::half1_srv);
               native_device_context->Draw(4, 0);

               // PASS: Bokeh Sim 2
               if (SSAA::enabled)
               {
                  viewport.Width  = Resources::size_quarter.x;
                  viewport.Height = Resources::size_quarter.y;
                  native_device_context->RSSetViewports(1, &viewport);
                  native_device_context->OMSetRenderTargets(1, &Resources::quarter0_rtv, nullptr);
                  native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DepthOfField_BokehSim2)).get(), nullptr, 0);
                  native_device_context->PSSetShaderResources(5, 1, &Resources::half0_srv);
                  native_device_context->Draw(4, 0);
               }
               
               // PASS: Upsample
               viewport.Width  = Resources::size.x;
               viewport.Height = Resources::size.y;
               native_device_context->RSSetViewports(1, &viewport);
               native_device_context->OMSetRenderTargets(1, &rtv0, nullptr);
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DepthOfField_Upsample)).get(), nullptr, 0);
               native_device_context->PSSetShaderResources(5, 1, !SSAA::enabled ? &Resources::half0_srv : &Resources::quarter0_srv);
               native_device_context->Draw(4, 0);

               // // clean
               // srvs[0] = nullptr;
               // srvs[1] = nullptr;

               result = DrawOrDispatchOverrideType::Replaced;
            }
            break;
         }
         case Done:
         default:
            break;
      }

      return result;
   }

   void OnInit()
   {
      Shaders::OnInit();
   }

   void OnTonemapAndFinalDraw()
   {
      state = Done; // reset for next frame
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
   }

   void OnPresent()
   {
      state = TileCreate;
   }

   void HardReset()
   {
      Resources::Reset();
   }
}

namespace PS4Blur
{
   // accum
   constexpr int accum_frames = 64;
   constexpr float accum_mul = 1.f / accum_frames;
   uint8_t accum_state = 0;
   constexpr int accum_state_max = accum_frames + 3;
   bool IsAccumulateComplete() { return accum_state >= accum_state_max; }

   namespace Resources
   {
      ComPtr<ID3D11ShaderResourceView> srv0 = nullptr;
      ComPtr<ID3D11RenderTargetView> rtv0 = nullptr;

      ComPtr<ID3D11ShaderResourceView> srv1 = nullptr;
      ComPtr<ID3D11RenderTargetView> rtv1 = nullptr;

      uint2 size = { 0, 0 };

      bool flipflop = false; // false = srv0/rtv0, true = srv1/rtv1

      void Reset()
      {
         srv0.reset(); rtv0.reset();
         srv1.reset(); rtv1.reset();
         size = { 0, 0 };
         flipflop = false;
      }

      void Create(ID3D11Device* native_device, uint2 s)
      {
         size = s;

         D3D11_TEXTURE2D_DESC tex_desc;
         tex_desc.Width = size.x;
         tex_desc.Height = size.y;
         tex_desc.MipLevels = 1;
         tex_desc.ArraySize = 1;
         tex_desc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
         tex_desc.SampleDesc.Count = 1;
         tex_desc.SampleDesc.Quality = 0;
         tex_desc.Usage = D3D11_USAGE_DEFAULT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.CPUAccessFlags = 0;
         tex_desc.MiscFlags = 0;

         ComPtr<ID3D11Texture2D> tex0;
         auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex0.put());
         ASSERT_MSG(SUCCEEDED(hr0), "PS4Blur: Create tex0 hr0");
         auto hr1 = native_device->CreateShaderResourceView(tex0.get(), nullptr, srv0.put());
         ASSERT_MSG(SUCCEEDED(hr1), "PS4Blur: Create srv0 hr1");
         auto hr2 = native_device->CreateRenderTargetView(tex0.get(), nullptr, rtv0.put());
         ASSERT_MSG(SUCCEEDED(hr2), "PS4Blur: Create rtv0 hr2");

         auto hr3 = native_device->CreateTexture2D(&tex_desc, nullptr, tex0.put());
         ASSERT_MSG(SUCCEEDED(hr3), "PS4Blur: Create tex1 hr3");
         auto hr4 = native_device->CreateShaderResourceView(tex0.get(), nullptr, srv1.put());
         ASSERT_MSG(SUCCEEDED(hr4), "PS4Blur: Create srv1 hr4");
         auto hr5 = native_device->CreateRenderTargetView(tex0.get(), nullptr, rtv1.put());
         ASSERT_MSG(SUCCEEDED(hr5), "PS4Blur: Create rtv1 hr5");

         LogMessage(3, std::format("PS4Blur: Created Resources for size {}x{}", size.x, size.y).c_str());
      }
   }

   // returns if requires RTV bind
   ID3D11RenderTargetView* OnDrawFinal(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      ID3D11RenderTargetView* result = nullptr;
      const int mode = ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_PS4BLUR);
      if (mode == 0) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;

      // create resources
      [[unlikely]] if (Resources::size.x == 0)
      {
         if (RenderTracker::res_main_ui_size.x == 0 || RenderTracker::res_main_ui_size.y == 0) return result; // wait until ready
         Resources::Create(native_device, RenderTracker::res_main_ui_size); // slight px offset to SRV is negligible
      }

      // bind SRV1 to out new blur result
      native_device_context->PSSetShaderResources(1, 1, !Resources::flipflop ? &Resources::srv0 : &Resources::srv1);

      // set RTV to {orig, prev frame}
      result = !Resources::flipflop ? Resources::rtv1.get() : Resources::rtv0.get();

      // ++
      Resources::flipflop = !Resources::flipflop;

      // automate blend ratio for TAA while paused
      if (mode == 4 && Camera::Jitter::only_while_paused)
      {
         // reset
         [[likely]] if (!MemoryHack::IsPausedInPV() || Camera::Jitter::mode == Camera::Jitter::Off || device_data.sr_type != SR::Type::None)
         {
            accum_state = 0;
            cb_luma_global_settings.GameSettings.FrameBlendRatio = -1;
         }
         else
         {
            // off
            if (accum_state <= 1)
            {
               cb_luma_global_settings.GameSettings.FrameBlendRatio = -1;
            }
            // accumulate frames
            else if (accum_state < accum_state_max - 1)
            {
               cb_luma_global_settings.GameSettings.FrameBlendRatio = accum_mul;
            }
            // freeze
            else
            {
               cb_luma_global_settings.GameSettings.FrameBlendRatio = 0;
            }

            // ++
            if (accum_state < accum_state_max) accum_state++;
         }
      }

      return result;
   }

   void HardReset()
   {
      accum_state = 0;
      Resources::Reset();
   }
}

namespace LUTBuilderGPU
{
   constexpr const char* Luma_MegaMix_LUTBuilderGPU = "Luma_MegaMix_LUTBuilderGPU";

   constexpr int LUT_SIZE = 1024; // remember to change in HLSL too! Original is 512, but wew ballin

   constexpr const char* reshadesave_saturate_power = "LUTBuilderGPUSaturatePower";
   constexpr float saturate_power_def = 1.0f;
   float saturate_power = saturate_power_def;

   constexpr const char* reshadesave_saturate_power_hdrstops = "LUTBuilderGPUSaturatePowerHDRStops";
   constexpr float saturate_power_hdrstops_def = 0.667f;
   float saturate_power_hdrstops = saturate_power_hdrstops_def;
   
   PUBLISHING_CONSTEXPR bool bypass = false; // if true, will skip LUTBuilderGPU and use original LUTBias

   namespace Patch
   {
      bool patched = false;

      // 1404a42aa 44 39 a3 88 11 00 00  CMP dword ptr [RBX + 0x1188],R12D "if (!update_lut) JMP skip "
      constexpr uintptr_t cmp_addr = MemoryHack::base_game + 0x04A42AA;
      constexpr byte cmp_old[7] = { 0x44, 0x39, 0xA3, 0x88, 0x11, 0x00, 0x00 };
      constexpr byte cmp_new[7] = { 0x45, 0x39, 0xE4, 0x90, 0x90, 0x90, 0x90 };

      void FirstTime()
      {
         LogMessage(3, std::format("LUTBuilderGPU: Patching LUTBuilderGPU at {:X}", cmp_addr).c_str());
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(cmp_addr), &cmp_old[0], sizeof(cmp_old)))
         {
            MessageBoxA(nullptr, std::format("Fatal! LUTBuilderGPU:\nUnexpected bytes at {:X}!", cmp_addr).c_str(), "Luma", MB_ICONERROR);
            std::exit(EXIT_FAILURE);
         }
      }
      
      void Patch()
      {
         [[likely]] if (patched) return;
         patched = true;

         // // replace: consume update_lut token (1404a444d, 4c 89 a3 88 11 00 00, MOV qword ptr [RBX + 0x1188],R12)
         
         // replace 45 39 E4 90 90 90 90 (CMP R12D, R12D, always true so JZ next (jump to consume token) (should also stop lut_texture[2] index flipflop)
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(cmp_addr), &cmp_new[0], sizeof(cmp_new), true);
      }

      void Unpatch()
      {
         [[likely]] if (!patched) return;
         patched = false;
         
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(cmp_addr), &cmp_old[0], sizeof(cmp_old), true);
      }
   }
   
   namespace Resources
   {
      ComPtr<ID3D11ShaderResourceView> srv = nullptr;
      ComPtr<ID3D11UnorderedAccessView> uav = nullptr;
      ComPtr<ID3D11Buffer> cb = nullptr;

      struct CB
      {
         float exponent;
         float saturate_coeff;
         float saturate_power;
         float p0;
      };
      CB cb_data = {};
   }

   struct LastSettings // r->update_lut is actually useless, as it can spam for no reason: Summer Idol
   {
      float gamma;
      float gamma_rate;
      float saturate_coeff;
      byte saturate_power;
      float lut_scale;
      float hdr_peak;
      float hdr_scene;
      bool operator!=(const LastSettings& other) const
      {
         return gamma != other.gamma
         || gamma_rate != other.gamma_rate
         || saturate_coeff != other.saturate_coeff
         || saturate_power != other.saturate_power
         || lut_scale != other.lut_scale
         || hdr_peak != other.hdr_peak
         || hdr_scene != other.hdr_scene;
      }
   };
   LastSettings last_settings = {};
   void ForceDirty() { last_settings.gamma = -1.f; }

   // // 1404a4220 void Renderer_Tonemap(uint64_t *Render,undefined8 param_2,undefined8 param_3)
   // using RenderTonemapFunction = void(__fastcall*)(MemoryHack::RenderLite* render, uint64_t param_2, uint64_t param_3);
   // RenderTonemapFunction OriginalRendererTonemap = nullptr;
   
   void OnDLLMainLate(DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      
      Patch::FirstTime();
      Patch::Patch();
   }

   void OnInit()
   {
      native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_LUTBuilderGPU), ShaderDefinition(Luma_MegaMix_LUTBuilderGPU, D3D11_SHVER_COMPUTE_SHADER));
   }
   
   void OnTonemapDraw(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      // gatekeep
      if (bypass || (DEVELOPMENT && !IsModEnabled()))
      {
         if constexpr (DEVELOPMENT) Patch::Unpatch();
      }
      if constexpr (DEVELOPMENT) Patch::Patch();

      // nulls
      constexpr ID3D11UnorderedAccessView* null_uav = nullptr;
      constexpr ID3D11ShaderResourceView* null_srv = nullptr;
      constexpr ID3D11ComputeShader* null_cs = nullptr;
      constexpr ID3D11SamplerState* null_sampler = nullptr;
      constexpr ID3D11Buffer* null_cb = nullptr;

      // create resources
      [[unlikely]] if (!Resources::srv.get())
      {
         D3D11_TEXTURE2D_DESC tex_desc;
         tex_desc.Width = LUT_SIZE;
         tex_desc.Height = 1;
         tex_desc.MipLevels = 1;
         tex_desc.ArraySize = 1;
         tex_desc.Format = DXGI_FORMAT_R16G16_FLOAT;
         tex_desc.SampleDesc.Count = 1;
         tex_desc.SampleDesc.Quality = 0;
         tex_desc.Usage = D3D11_USAGE_DEFAULT;
         tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
         tex_desc.CPUAccessFlags = 0;
         tex_desc.MiscFlags = 0;

         ComPtr<ID3D11Texture2D> tex;
         auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr0), "LUTBiasCache: Create hr0");
         auto hr1 = native_device->CreateShaderResourceView(tex.get(), nullptr, Resources::srv.put());
         ASSERT_MSG(SUCCEEDED(hr1), "LUTBiasCache: Create hr1");
         auto hr2 = native_device->CreateUnorderedAccessView(tex.get(), nullptr, Resources::uav.put());
         ASSERT_MSG(SUCCEEDED(hr2), "LUTBiasCache: Create hr2");

         D3D11_BUFFER_DESC cb_desc = {};
         cb_desc.ByteWidth = sizeof(Resources::CB);
         cb_desc.Usage = D3D11_USAGE_DYNAMIC;
         cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
         cb_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
         auto hr3 = native_device->CreateBuffer(&cb_desc, nullptr, Resources::cb.put());
         ASSERT_MSG(SUCCEEDED(hr3), "LUTBiasCache: Create hr3");
      }

      // get
      ComPtr<ID3D11ShaderResourceView> srv2;
      native_device_context->PSGetShaderResources(2, 1, srv2.put());
      if (!srv2) return; // skip if null (so tonemap will also not use LUT)
      
      // dirty?
      MemoryHack::RenderManagerLite* rm = MemoryHack::ptr_RenderManagerLite(); ASSERT_MSG(rm, "LUTBiasCache: RenderManagerLite is null");
      MemoryHack::RenderLite* r = rm->render; ASSERT(r);
      MemoryHack::RenderDataLite* d = r->data; ASSERT(d);
      LastSettings current_settings = { r->gamma, r->gamma_rate, r->saturate_coeff[r->saturate_select], static_cast<byte>(r->saturate_power), d->lut_scale, cb_luma_global_settings.ScenePeakWhite, cb_luma_global_settings.ScenePaperWhite };

      // update
      if (current_settings != last_settings)
      {
         // update
         last_settings = current_settings;

         // these never get used...
         ASSERT_ONCE_MSG(last_settings.lut_scale == 1.0f, "LUTBiasCache: unexpected lut_scale != 1.0f");
         ASSERT_ONCE_MSG(last_settings.gamma_rate == 1.0f, "LUTBiasCache: unexpected gamma_rate != 1.0f");
         
         // update/map cb
         D3D11_MAPPED_SUBRESOURCE mapped_resource;
         auto hr = native_device_context->Map(Resources::cb.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_resource);
         ASSERT_MSG(SUCCEEDED(hr), "LUTBiasCache: Map cb failed");
         
         Resources::cb_data.exponent = last_settings.gamma * last_settings.gamma_rate * std::clamp(d->lut_scale, 0.1f, 1.f) * 1.5f;
         Resources::cb_data.saturate_coeff = last_settings.saturate_coeff;
         Resources::cb_data.saturate_power = static_cast<float>(last_settings.saturate_power) * saturate_power * (Nits::GetStops(last_settings.hdr_peak, last_settings.hdr_scene) * saturate_power_hdrstops + 1);
         
         memcpy(mapped_resource.pData, &Resources::cb_data, sizeof(Resources::CB));
         native_device_context->Unmap(Resources::cb.get(), 0);

         // draw CS
         native_device_context->CSSetUnorderedAccessViews(0, 1, &Resources::uav, nullptr);
         // const std::array<ID3D11SamplerState*, 1> samplers = { device_data.sampler_state_point.get() };
         // native_device_context->CSSetSamplers(0, samplers.size(), samplers.data());
         native_device_context->CSSetConstantBuffers(0, 1, &Resources::cb);
         native_device_context->CSSetShader(device_data.native_compute_shaders.at(CompileTimeStringHash(Luma_MegaMix_LUTBuilderGPU)).get(), nullptr, 0);
         native_device_context->Dispatch((LUT_SIZE + 63) / 64, 1, 1);

         // clean CS
         native_device_context->CSSetUnorderedAccessViews(0, 1, &null_uav, nullptr);
         native_device_context->CSSetShader(null_cs, nullptr, 0);
         // native_device_context->CSSetSamplers(0, 1, &null_sampler);
         native_device_context->CSSetConstantBuffers(0, 1, &null_cb);
      }
      
      // bind PS SRV2 override
      native_device_context->PSSetShaderResources(2, 1, &Resources::srv);
   }

   void OnPresent()
   {
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_saturate_power, saturate_power);
      UserConfigGet(reshadesave_saturate_power_hdrstops, saturate_power_hdrstops);
   }
}

namespace ShadowMap
{
   /*
      Main buffer: 2048x2048 RGBA8 & R32F
         Used by both character and world
         Downsamples to 512x512 RGBA8 & R32F

      Usage:
         - SRV6 World A (g_shadow_textures_0_) 512x512 RGBA8
            - Used by forward render lighting after SSS
         - SRV7 World B (g_shadow_textures_1_) 512x512 RGBA8
            - Used by forward render lighting after SSS
         - SRV19 Depth High (g_shadow_depth_textures_0_) 2048x2048 R32F
            - Used by SSS setup 0x93881580 SRV19
         - SRV20 Depth Low (g_shadow_depth_textures_1_) 512x512 R32F
            - Used by forward render lighting after SSS
   */
   
   uint GetEnabledDepthSize()
   {
      switch (ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE))
      {
         case 1: return 1024; // index is also parsed in shader HLSL!
         case 2: return 2048;
         case 3: return 4096;
         case 4: return 8192;
         default: return 0;
      }
   }
   
   constexpr const char* reshadesave_enabled_color_mips = "ShadowMapEnabledColorMips";
   constexpr int enabled_color_mips_def = 2;
   int enabled_color_mips = enabled_color_mips_def;

   constexpr const char* reshadesave_color_mips_skip = "ShadowMapColorMipsSkip";
   constexpr int color_mips_skip_def = -1;
   int color_mips_skip = color_mips_skip_def;
   
   bool IsEnabled() {return ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE);}
   void DisableCompletely() {ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE, 0);}

   // ps that draws to shadow map tex before expand/downsample/blur
   constexpr std::array<uint32_t, 2> silhouette_shaders = {
      0x8BD626DD, // completely opaque
      0xF2368D1C, // has alpha 
      // (there are other named variants, but the cso's are the exact same)
      // ONLY THESE 2 ARE NEEDED! Spotlights/lit_proj uses 2 other ones
   };

   // shadow map & render progress state
   enum State : uint8_t
   {
      Silhouette,
      
      TexBDownsample0, // 0x58A712B5
      TexB4TapBlur0, // 0x4E2A88FE
      TexBCopy0, // 0x58A712B5
      
      DepthExpand0, // 0x54B1FF52 (this means silhouettes are done) (aka gaussian horizontal blur)
      DepthExpand1, // 0x54B1FF52 (aka gaussian vertical blur)
      DepthDownsample0, // 0x5F8E8C7E (aka minimize)
      DepthExpand2, // 0x723E27C4 (aka erosion)
      
      TexADownsample0, // 0x58A712B5
      Tex4TapBlur0, // 0x4E2A88FE
      TexACopy0, // 0x58A712B5
      
      SSSSetup, // 0x93881580,
      
      // then 2nd/duplicated world reflection rendering
      // then BG Sprites rendering (maybe before 2nd world reflection rendering?)

      MainRender,

      Done,
      Unused,
   };
   State state = Silhouette; // denotes next shader to be drawn
   bool state_texa_drawn = false; // denotes if TexA was drawn to this frame
   [[maybe_unused]] bool state_texa_drawn_imgui;
   bool state_texb_drawn = false; // denotes if multiple objects was drawn this frame (therefore TexB), skipping unnecessary stuff if not
   [[maybe_unused]] bool state_texb_drawn_imgui;
   uint8_t state_silhouette_draw_count = 0; // counts how many shadow cast shaders have been drawn this frame
   bool state_replacetoken_silhouette = true; // only needs RTV/DSV replacement once at start and another after TexB use
   bool state_replacetoken_sss = true; // only needs SRV replacement once for the whole pass
   bool state_noreset_is_pbr = true; // determined by 1st gaussian blur shader, if it uses normalize variant for NPR. (not reset by OnPresent())
   bool state_silhouette_clear_token_color = true; // token to clear if needed (OnClearRenderTargetViewMegaMix will also grant)
   bool state_silhouette_clear_token_depth = true; // token to clear if needed
   bool state_silhouette_clear_token_color_granted_this_frame = false; // granted by OnClearRenderTargetViewMegaMix
   uint64_t state_texdowna_rtv_handle = 0; // handle of TexA downsample that was used this frame. if !state_texa_used_this_frame, this is 0.


   void ResetState()
   {
      ASSERT_ONCE_MSG(state != MainRender, "ShadowMap: ResetState called while in MainRender state."); // this means we thought we need to replace more SRV usage, but it never happened!
      state = Silhouette;
      
      state_texa_drawn_imgui = state_texa_drawn;
      state_texb_drawn_imgui = state_texb_drawn;
      state_texa_drawn = false;
      state_texb_drawn = false;
      
      state_silhouette_draw_count = 0;
      
      state_replacetoken_silhouette = true;
      state_replacetoken_sss = true;
      
      state_silhouette_clear_token_color = true; // OnClearRenderTargetViewMegaMix will also grant
      state_silhouette_clear_token_depth = true;
      state_silhouette_clear_token_color_granted_this_frame = false;
   }

   namespace Shaders
   {
      constexpr const char* Luma_MegaMix_ESMDepthGaussian = "Luma_MegaMix_ESMDepthGaussian"; // file name
      constexpr const char* Luma_MegaMix_ESMDepthGaussian_Default = "Luma_MegaMix_ESMDepthGaussian_Default"; // shader name: gaussian as expected
      constexpr const char* Luma_MegaMix_ESMDepthGaussian_NPRNormalize = "Luma_MegaMix_ESMDepthGaussian_NPRNormalize"; // shader name: gaussian with normalization (x * 0.5 + 0.5) per sample for NPR

      constexpr const char* Luma_MegaMix_ESMColorGaussian = "Luma_MegaMix_ESMColorGaussian"; // file name
      constexpr const char* Luma_MegaMix_ESMColorGaussian_MainVS = "Luma_MegaMix_ESMColorGaussian_MainVS"; // shader name: fullscreen
      constexpr const char* Luma_MegaMix_ESMColorGaussian_DownPreFilter = "Luma_MegaMix_ESMColorGaussian_DownPreFilter"; // shader name: downsample gaussian, prefilter o0.xy = r0.xxxw
      constexpr const char* Luma_MegaMix_ESMColorGaussian_Down = "Luma_MegaMix_ESMColorGaussian_Down"; // shader name: downsample gaussian as expected 
      constexpr const char* Luma_MegaMix_ESMColorGaussian_Up = "Luma_MegaMix_ESMColorGaussian_Up"; // shader name: upsample
      constexpr const char* Luma_MegaMix_ESMColorGaussian_UpPostFilter = "Luma_MegaMix_ESMColorGaussian_UpPostFilter"; // shader name: upsample, postfilter o0.xyzw = r0.xxxy
      
      void OnInit()
      {
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMDepthGaussian_Default), ShaderDefinition{ Luma_MegaMix_ESMDepthGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "main", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMDepthGaussian_NPRNormalize), ShaderDefinition{ Luma_MegaMix_ESMDepthGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "main", {{"CUSTOM_ESM_DEPTH_NORMALIZE", "1"}}});

         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMColorGaussian_MainVS), ShaderDefinition{ Luma_MegaMix_ESMColorGaussian, D3D11_SHVER_VERTEX_SHADER,   nullptr, "MainVS", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMColorGaussian_DownPreFilter), ShaderDefinition{ Luma_MegaMix_ESMColorGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "DownPreFilter", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMColorGaussian_Down), ShaderDefinition{ Luma_MegaMix_ESMColorGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "Down", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMColorGaussian_Up), ShaderDefinition{ Luma_MegaMix_ESMColorGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "Up", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_ESMColorGaussian_UpPostFilter), ShaderDefinition{ Luma_MegaMix_ESMColorGaussian, D3D11_SHVER_PIXEL_SHADER,   nullptr, "UpPostFilter", {{}}});
      }
   }

   namespace Resources
   {
      // resource/handle search state
      enum State : uint8_t
      {
         FindDepthDrawHandle,
         FindDepthUseHandle,
         FindDepthDownHandle,
         FindColor,
         Done,
      };
      State state = FindDepthDrawHandle;
      bool IsOriginalSearchReady() { return state >= Done; }
      
      uint64_t orig_depthdraw_handle = 0; // 2048x2048 R32F
      uint64_t orig_depthuse_handle = 0; // 2048x2048 R32F, bound SRV19
      uint64_t orig_depthusedown_handle = 0; // 512x512 R32F, bound SRV20
      uint depth_size_orig = 0; // should not be 0 when State IsReady()

      uint64_t orig_tex_handle = 0; // 2048x2048 RGBA8
      // uint64_t orig_texdowna_handle = 0; // 512x512 RGBA8
      // uint64_t orig_texdownb_handle = 0; // 512x512 RGBA8
      uint tex_size_orig = 0; // should not be 0 when State IsReady()

      void Reset_Handles()
      {
         state = FindDepthDrawHandle;
         
         orig_depthdraw_handle = 0;
         orig_depthuse_handle = 0;
         orig_depthusedown_handle = 0;
         depth_size_orig = 0;
         
         orig_tex_handle = 0;
         // orig_texdowna_handle = 0;
         // orig_texdownb_handle = 0;
         tex_size_orig = 0;
      }

      uint depth_size_new = 0; // if 0, resources are not created
      bool IsDepthNewReady() { return depth_size_new > 0; }

      ComPtr<ID3D11ShaderResourceView> draw_depth_srv = nullptr; // r32f
      ComPtr<ID3D11DepthStencilView> draw_depth_dsv = nullptr;
      
      ComPtr<ID3D11ShaderResourceView> draw_depth_aux_srv = nullptr; // r32f
      ComPtr<ID3D11RenderTargetView> draw_depth_aux_rtv = nullptr;
      
      ComPtr<ID3D11ShaderResourceView> draw_depth_use_srv = nullptr; // r32f
      ComPtr<ID3D11RenderTargetView> draw_depth_use_rtv = nullptr;

      ComPtr<ID3D11ShaderResourceView> draw_depth_use_eroded_srv = nullptr; // r32f
      ComPtr<ID3D11RenderTargetView> draw_depth_use_eroded_rtv = nullptr;

      ComPtr<ID3D11ShaderResourceView> draw_color_srv = nullptr; // rgba8u
      ComPtr<ID3D11RenderTargetView> draw_color_rtv = nullptr;

      uint color_size_new = 0; // if 0, resources are not created. 1/2 of depth_size_new
      bool IsColorNewReady() { return color_size_new > 0; } // TODO: this is tied to depth, so remove
      int color_mips_new = 0;
      int color_mips_skip_new = 0;
      UINT x_mip0_width  = 0;
      UINT x_mip0_height = 0;
      UINT y_mip0_width  = 0;
      UINT y_mip0_height = 0;
      bool is_dirty_check_token = true; // grant by ImGui open, so we dont have to recheck all each

      std::vector<ID3D11ShaderResourceView*> color_aux_x_srvs(8); // height = width * 2
      std::vector<ID3D11RenderTargetView*>   color_aux_x_rtvs(8); 

      std::vector<ID3D11ShaderResourceView*> color_aux_y_srvs(8); // height = width
      std::vector<ID3D11RenderTargetView*>   color_aux_y_rtvs(8); 
      
      ComPtr<ID3D11ShaderResourceView> color_use_a_srv; // mip0 is use
      ComPtr<ID3D11RenderTargetView>   color_use_a_rtv;

      ComPtr<ID3D11ShaderResourceView> color_use_b_srv; // mip0 is use
      ComPtr<ID3D11RenderTargetView>   color_use_b_rtv;

      struct alignas(16) CBMegaMixColorAux
      {
         float2 src_size;
         float2 inv_src_size;
         float2 axis;
      };
      ComPtr<ID3D11Buffer> color_aux_cb;
      
      ComPtr<ID3D11BlendState> color_aux_blendstate;

      void Reset_Resources()
      {
         depth_size_new = 0;
         draw_depth_srv.reset(); draw_depth_dsv.reset();
         draw_color_srv.reset(); draw_color_rtv.reset();
         draw_depth_aux_srv.reset(); draw_depth_aux_rtv.reset();
         draw_depth_use_srv.reset(); draw_depth_use_rtv.reset();
         draw_depth_use_eroded_srv.reset(); draw_depth_use_eroded_rtv.reset();

         color_size_new = 0; 
         ResetCOMArray(color_aux_x_srvs); ResetCOMArray(color_aux_x_rtvs);
         ResetCOMArray(color_aux_y_srvs); ResetCOMArray(color_aux_y_rtvs);
         color_use_a_srv.reset(); color_use_a_rtv.reset();
         color_use_b_srv.reset(); color_use_b_rtv.reset();
      }
      
      void Reset()
      {
         is_dirty_check_token = true; // grant
         Reset_Resources();
         Reset_Handles();
      }

      void CreateIfDirty(ID3D11Device* native_device)
      {
         // token?
         [[likely]] if (!is_dirty_check_token) return;
         is_dirty_check_token = false; // consume

         // dirty?
         bool is_dirty = false;
         {
            // depth size
            static int prev_enabled_depth;
            int new_enabled_depth = ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE);

            // color mips
            static int prev_enabled_color_mips;
            color_mips_new = enabled_color_mips;
            color_mips_new = max(color_mips_new, 1);
            color_mips_new = min(color_mips_new, color_aux_x_srvs.size());
            int new_enabled_tex_mips = color_mips_new;

            // color mips skip
            static int prev_color_mips_skip;
            color_mips_skip_new = color_mips_skip;
            if (color_mips_skip_new < 0) color_mips_skip_new = max(0, new_enabled_depth - 2); // treat as if always 2048x2048, so first mip0 is 1024x1024

            // dirty?
            is_dirty = !IsColorNewReady() || !IsDepthNewReady()
            || prev_enabled_depth != new_enabled_depth
            || prev_enabled_color_mips != new_enabled_tex_mips
            || prev_color_mips_skip != color_mips_skip;

            // save to prev
            prev_enabled_depth = new_enabled_depth;
            prev_enabled_color_mips = new_enabled_tex_mips;
            prev_color_mips_skip = color_mips_skip;
         }
         if (!is_dirty) return;
         
         // reset
         if (is_dirty) Reset_Resources();

         // set
         depth_size_new = GetEnabledDepthSize();
         color_size_new = depth_size_new / pow(2, 1 + color_mips_skip_new);

         ComPtr<ID3D11Texture2D> tex_ptr;

         // depth
         D3D11_TEXTURE2D_DESC depth_desc;
         depth_desc.Width = depth_size_new;
         depth_desc.Height = depth_size_new;
         depth_desc.MipLevels = 1;
         depth_desc.ArraySize = 1;
         depth_desc.Format = DXGI_FORMAT_R32_TYPELESS;
         depth_desc.SampleDesc.Count = 1;
         depth_desc.SampleDesc.Quality = 0;
         depth_desc.Usage = D3D11_USAGE_DEFAULT;
         depth_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL;
         depth_desc.CPUAccessFlags = 0;
         depth_desc.MiscFlags = 0;
         
         ASSERT_MSG(depth_size_new > 0, "ShadowMap: TryCreate() depth_size_new is 0");
         {
            D3D11_DEPTH_STENCIL_VIEW_DESC depth_dsv_desc;
            depth_dsv_desc.Format = DXGI_FORMAT_D32_FLOAT;
            depth_dsv_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
            depth_dsv_desc.Flags = 0;
            depth_dsv_desc.Texture2D.MipSlice = 0;

            D3D11_SHADER_RESOURCE_VIEW_DESC depth_srv_desc;
            depth_srv_desc.Format = DXGI_FORMAT_R32_FLOAT;
            depth_srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            depth_srv_desc.Texture2D.MostDetailedMip = 0;
            depth_srv_desc.Texture2D.MipLevels = 1;

            D3D11_RENDER_TARGET_VIEW_DESC depth_rtv_desc;
            depth_rtv_desc.Format = DXGI_FORMAT_R32_FLOAT;
            depth_rtv_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
            depth_rtv_desc.Texture2D.MipSlice = 0;
            
            // depth draw
            auto hr0 = native_device->CreateTexture2D(&depth_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr0), "ShadowMap: Create() hr0");
            auto hr1 = native_device->CreateShaderResourceView(tex_ptr.get(), &depth_srv_desc, draw_depth_srv.put());
            ASSERT_MSG(SUCCEEDED(hr1), "ShadowMap: Create() hr1");
            auto hr2 = native_device->CreateDepthStencilView(tex_ptr.get(), &depth_dsv_desc, draw_depth_dsv.put());
            ASSERT_MSG(SUCCEEDED(hr2), "ShadowMap: Create() hr2");

            // depth aux & use
            depth_desc.Format = DXGI_FORMAT_R32_FLOAT;
            depth_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;

            auto hr3 = native_device->CreateTexture2D(&depth_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr3), "ShadowMap: Create() hr3");
            auto hr4 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, draw_depth_aux_srv.put());
            ASSERT_MSG(SUCCEEDED(hr4), "ShadowMap: Create() hr4");
            auto hr5 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, draw_depth_aux_rtv.put());
            ASSERT_MSG(SUCCEEDED(hr5), "ShadowMap: Create() hr5");

            auto hr6 = native_device->CreateTexture2D(&depth_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr6), "ShadowMap: Create() hr6");
            auto hr7 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, draw_depth_use_srv.put());
            ASSERT_MSG(SUCCEEDED(hr7), "ShadowMap: Create() hr7");
            auto hr8 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, draw_depth_use_rtv.put());
            ASSERT_MSG(SUCCEEDED(hr8), "ShadowMap: Create() hr8");

            // tex draw
            D3D11_TEXTURE2D_DESC tex_desc = depth_desc;
            tex_desc.Format = DXGI_FORMAT_R8G8_UNORM; // why does the game even use rgba for monochrome shadows?
            tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
            
            auto hr9 = native_device->CreateTexture2D(&tex_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr9), "ShadowMap: Create() hr9");
            auto hr10 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, draw_color_srv.put());
            ASSERT_MSG(SUCCEEDED(hr10), "ShadowMap: Create() hr10");
            auto hr11 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, draw_color_rtv.put());
            ASSERT_MSG(SUCCEEDED(hr11), "ShadowMap: Create() hr11");

            // log
            LogMessage(3, std::format("ShadowMap: Created Resources for depth {}x{}", depth_size_new, depth_size_new).c_str());
         }
         
         ASSERT_MSG(color_size_new > 0, "ShadowMap: TryCreate() color_size_new is 0");
         {
            // tex use a & b
            D3D11_TEXTURE2D_DESC tex_desc = depth_desc;
            tex_desc.Width = color_size_new;
            tex_desc.Height = color_size_new;
            tex_desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
            
            tex_desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // TODO: why does the game even use rgba for monochrome shadows?
            tex_desc.MipLevels = 4;
            tex_desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS; // farther away = higher mip

            auto hr15 = native_device->CreateTexture2D(&tex_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr15), "ShadowMap: Create() hr15");
            auto hr16 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, color_use_a_srv.put());
            ASSERT_MSG(SUCCEEDED(hr16), "ShadowMap: Create() hr16");
            auto hr17 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, color_use_a_rtv.put());
            ASSERT_MSG(SUCCEEDED(hr17), "ShadowMap: Create() hr17");

            auto hr18 = native_device->CreateTexture2D(&tex_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr18), "ShadowMap: Create() hr18");
            auto hr19 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, color_use_b_srv.put());
            ASSERT_MSG(SUCCEEDED(hr19), "ShadowMap: Create() hr19");
            auto hr20 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, color_use_b_rtv.put());
            ASSERT_MSG(SUCCEEDED(hr20), "ShadowMap: Create() hr20");

            // tex aux: setup // TODO: make helper to remove duplicate code in DuplicateWorldReflections
            tex_desc.MiscFlags = 0;
            tex_desc.Format = DXGI_FORMAT_R8G8_UNORM;
            tex_desc.MipLevels = color_mips_new;
            
            x_mip0_width  = color_size_new * 2; // size / 2 (x pass is first)
            x_mip0_height = color_size_new;     // size
            
            y_mip0_width  = color_size_new; // size / 2
            y_mip0_height = color_size_new; // size / 2

            // tex aux: y (mipmap chain)
            tex_desc.Width = y_mip0_width;
            tex_desc.Height = y_mip0_height;

            auto hr21 = native_device->CreateTexture2D(&tex_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr21), "ShadowMap: Create() hr21");

            D3D11_RENDER_TARGET_VIEW_DESC rtv_desc = {};
            rtv_desc.Format = tex_desc.Format;
            rtv_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
            
            D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
            srv_desc.Format = tex_desc.Format;
            srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            srv_desc.Texture2D.MipLevels = 1; // allow only 1 mip to get accessed

            for (int i = 0; i < color_mips_new; i++)
            {
               rtv_desc.Texture2D.MipSlice = i;
               auto hr22 = native_device->CreateRenderTargetView(tex_ptr.get(), &rtv_desc, &color_aux_y_rtvs[i]);
               ASSERT_MSG(SUCCEEDED(hr22), "ShadowMap: Create() hr22");
                     
               srv_desc.Texture2D.MostDetailedMip = i;
               auto hr23 = native_device->CreateShaderResourceView(tex_ptr.get(), &srv_desc, &color_aux_y_srvs[i]);
               ASSERT_MSG(SUCCEEDED(hr23), "ShadowMap: Create() hr23");
            }

            // tex aux: x (unlike y, needs individual tex)
            tex_desc.Width = x_mip0_width;
            tex_desc.Height = x_mip0_height;
            tex_desc.MipLevels = 1;
            
            auto hr24 = native_device->CreateTexture2D(&tex_desc, nullptr, tex_ptr.put());
            ASSERT_MSG(SUCCEEDED(hr24), "ShadowMap: Create() hr24");
            auto hr25 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, &color_aux_x_rtvs[0]);
            ASSERT_MSG(SUCCEEDED(hr25), "ShadowMap: Create() hr25");
            auto hr26 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, &color_aux_x_srvs[0]);
            ASSERT_MSG(SUCCEEDED(hr26), "ShadowMap: Create() hr26");

            for (UINT i = 1; i < color_mips_new; i++)
            {
               tex_desc.Width = max(1u, x_mip0_width >> i);
               tex_desc.Height = max(1u, x_mip0_height >> i);
               
               auto hr27 = native_device->CreateTexture2D(&tex_desc, nullptr, tex_ptr.put());
               ASSERT_MSG(SUCCEEDED(hr27), "ShadowMap: Create() hr27");
               auto hr28 = native_device->CreateRenderTargetView(tex_ptr.get(), nullptr, &color_aux_x_rtvs[i]);
               ASSERT_MSG(SUCCEEDED(hr28), "ShadowMap: Create() hr28");
               auto hr29 = native_device->CreateShaderResourceView(tex_ptr.get(), nullptr, &color_aux_x_srvs[i]);
               ASSERT_MSG(SUCCEEDED(hr29), "ShadowMap: Create() hr29");
            }

            // cb
            [[unlikely]] if (!color_aux_cb)
            {
               D3D11_BUFFER_DESC buffer_desc = {};
               buffer_desc.ByteWidth = sizeof(CBMegaMixColorAux);
               buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
               buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
               buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
               
               auto hr30 = native_device->CreateBuffer(&buffer_desc, nullptr, color_aux_cb.put());
               ASSERT_MSG(SUCCEEDED(hr30), "ShadowMap: Create() hr30");
            }
            

            // blend
            [[unlikely]] if (!color_aux_blendstate)
            {
               CD3D11_BLEND_DESC blend_desc(D3D11_DEFAULT);
               blend_desc.RenderTarget[0].BlendEnable = TRUE;
               blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_BLEND_FACTOR;
               blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_BLEND_FACTOR;
               
               auto hr31 = native_device->CreateBlendState(&blend_desc, color_aux_blendstate.put());
               ASSERT_MSG(SUCCEEDED(hr31), "ShadowMap: Create() hr31");
            }
            
            // log
            LogMessage(3, std::format("ShadowMap: Created Resources for tex {}x{}", color_size_new, color_size_new).c_str());
         }
      }
   }

   void DrawWorldDownsamplePass(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, bool is_texb)
   {
      ASSERT_MSG(Resources::IsDepthNewReady(), "ShadowMap: DrawWorldDownsamplePass() Resources::IsDepthNewReady() false");
      ASSERT_MSG(Resources::IsColorNewReady(), "ShadowMap: DrawWorldDownsamplePass() Resources::IsColorNewReady() false");
      ASSERT_MSG(Resources::color_aux_cb, "ShadowMap: DrawWorldDownsamplePass() Resources::color_aux_cb null");

      // Backup TODO: del unneeded backups
      D3D11_PRIMITIVE_TOPOLOGY primitive_topology_original;
      native_device_context->IAGetPrimitiveTopology(&primitive_topology_original);
      
      // ComPtr<ID3D11VertexShader> vs_original;
      // native_device_context->VSGetShader(vs_original.put(), nullptr, nullptr);
      
      // ComPtr<ID3D11PixelShader> ps_original;
      // native_device_context->PSGetShader(ps_original.put(), nullptr, nullptr);
      
      // ComPtr<ID3D11Buffer> cb_original;
      // native_device_context->PSGetConstantBuffers(11, 1, cb_original.put());
      
      ComPtr<ID3D11SamplerState> ps_sampler_original;
      native_device_context->PSGetSamplers(0, 1, ps_sampler_original.put());
      
      // ComPtr<ID3D11ShaderResourceView> ps_srv_original;
      // native_device_context->PSGetShaderResources(0, 1, ps_srv_original.put());
      
      // UINT num_viewports = 1;
      // std::array<D3D11_VIEWPORT, 1> viewports_original;
      // native_device_context->RSGetViewports(&num_viewports, viewports_original.data());
      
      // ComPtr<ID3D11RasterizerState> rasterizer_original;
      // native_device_context->RSGetState(rasterizer_original.put());
      
      // ComPtr<ID3D11BlendState> blend_original;
      // FLOAT blend_factor_original[1];
      // UINT sample_mask_original;
      // native_device_context->OMGetBlendState(blend_original.put(), blend_factor_original, &sample_mask_original);
      
      // std::array<ID3D11RenderTargetView*, 1> rtvs_original = {};
      // ComPtr<ID3D11DepthStencilView> dsv_original;
      // native_device_context->OMGetRenderTargets(rtvs_original.size(), rtvs_original.data(), dsv_original.put());
      
      // cb
      Resources::CBMegaMixColorAux cb_data;
      auto update_constant_buffer = [&]()
      {
         D3D11_MAPPED_SUBRESOURCE mapped_subresource;
         auto hr = native_device_context->Map(Resources::color_aux_cb.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
         ASSERT_MSG(SUCCEEDED(hr), "DrawWorldDownsamplePass: Map() failed");
         std::memcpy(mapped_subresource.pData, &cb_data, sizeof(Resources::CBMegaMixColorAux));
         native_device_context->Unmap(Resources::color_aux_cb.get(), 0);
      };

      // 0th Downsample: X w/ Prefilter
      D3D11_VIEWPORT viewport_x = {};
      viewport_x.Width = Resources::x_mip0_width;
      viewport_x.Height = Resources::x_mip0_height;

      cb_data.src_size = float2(Resources::color_size_new, Resources::color_size_new);
      cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
      cb_data.axis = float2(1.0f, 0.0f);
      // cb_data.sigma = sigma;
      update_constant_buffer();

      native_device_context->OMSetRenderTargets(1, &Resources::color_aux_x_rtvs[0], nullptr);
      native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      native_device_context->VSSetShader(device_data.native_vertex_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMColorGaussian_MainVS)).get(), nullptr, 0); // same for the rest
      native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMColorGaussian_DownPreFilter)).get(), nullptr, 0);
      native_device_context->PSSetConstantBuffers(11, 1, &Resources::color_aux_cb); // same for the rest
      const std::array<ID3D11SamplerState*, 1> ps_samplers = { device_data.sampler_state_linear.get() }; // same for the rest
      native_device_context->PSSetSamplers(0, ps_samplers.size(), ps_samplers.data());
      native_device_context->PSSetShaderResources(0, 1, &Resources::draw_color_srv);
      native_device_context->RSSetViewports(1, &viewport_x);
      native_device_context->RSSetState(nullptr);

      native_device_context->Draw(3, 0);

      // 0th Downsample: Y
      std::vector<D3D11_VIEWPORT> viewports_y(Resources::color_mips_new);
      viewports_y[0].Width = Resources::y_mip0_width;
      viewports_y[0].Height = Resources::y_mip0_height;
      
      cb_data.src_size = float2(Resources::x_mip0_width, Resources::x_mip0_height);
      cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
      cb_data.axis = float2(0.0f, 1.0f);
      update_constant_buffer();
      
      native_device_context->OMSetRenderTargets(1, &Resources::color_aux_y_rtvs[0], nullptr);
      native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMColorGaussian_Down)).get(), nullptr, 0);
      native_device_context->PSSetShaderResources(0, 1, &Resources::color_aux_x_srvs[0]);
      native_device_context->RSSetViewports(1, &viewports_y[0]);
      
      native_device_context->Draw(3, 0);

      // Downsample
      for (UINT i = 1; i < Resources::color_mips_new; i++)
      {
         // X
         viewport_x.Width  = max(1u, Resources::x_mip0_width >> i);
         viewport_x.Height = max(1u, Resources::x_mip0_height >> i);
         
         cb_data.src_size = float2(viewports_y[i - 1].Width, viewports_y[i - 1].Height);
         cb_data.axis = float2(1.0f, 0.0f);
         cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
         // cb_data.sigma += color_sigma_increase;
         update_constant_buffer();
         
         native_device_context->OMSetRenderTargets(1, &Resources::color_aux_x_rtvs[i], nullptr);
         native_device_context->PSSetShaderResources(0, 1, &Resources::color_aux_y_srvs[i - 1]);
         native_device_context->RSSetViewports(1, &viewport_x);
          
         native_device_context->Draw(3, 0);

         // Y
         viewports_y[i].Width  = max(1u, Resources::y_mip0_width >> i);
         viewports_y[i].Height = max(1u, Resources::y_mip0_height >> i);
            
         cb_data.src_size = float2(viewport_x.Width, viewport_x.Height);
         cb_data.axis = float2(0.0f, 1.0f);
         cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
         update_constant_buffer();
         
         native_device_context->OMSetRenderTargets(1, &Resources::color_aux_y_rtvs[i], nullptr);
         native_device_context->PSSetShaderResources(0, 1, &Resources::color_aux_x_srvs[i]);
         native_device_context->RSSetViewports(1, &viewports_y[i]);
         
         native_device_context->Draw(3, 0);
      }

      // Upsample (climb up Y mips, until final where we postfilter into use a/b)
      native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMColorGaussian_Up)).get(), nullptr, 0);
      constexpr FLOAT blend_factor_half[] = { 0.5f, 0.5f, 0.5f, 0.5f };
      constexpr FLOAT blend_factor_1[] = { 1.0f, 1.0f, 1.0f, 1.0f };
      for (int i = Resources::color_mips_new - 1; i > 0; i--)
      {
         bool is_final = i == 1;
      
         cb_data.src_size = float2(viewports_y[i].Width, viewports_y[i].Height);
         cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
         update_constant_buffer();
      
         if (is_final) native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMColorGaussian_UpPostFilter)).get(), nullptr, 0); // final: postfilter
         native_device_context->OMSetRenderTargets(1, !is_final ? &Resources::color_aux_y_rtvs[i - 1] : (!is_texb ? &Resources::color_use_a_rtv : &Resources::color_use_b_rtv), nullptr);
         native_device_context->PSSetShaderResources(0, 1, &Resources::color_aux_y_srvs[i]);
         native_device_context->RSSetViewports(1, &viewports_y[i - 1]);
         native_device_context->OMSetBlendState(!is_final ? Resources::color_aux_blendstate.get() : nullptr, !is_final ? blend_factor_half : blend_factor_1, UINT_MAX); // final: full blend to stop prev frame bleed
      
         native_device_context->Draw(3, 0);
      }

      // Restore and Clean
      // native_device_context->OMSetBlendState(blend_original.get(), blend_factor_original, sample_mask_original);
      // native_device_context->OMSetRenderTargets(rtvs_original.size(), rtvs_original.data(), dsv_original.get());
      native_device_context->IASetPrimitiveTopology(primitive_topology_original);
      // native_device_context->VSSetShader(vs_original.get(), nullptr, 0);
      // native_device_context->PSSetShader(ps_original.get(), nullptr, 0);
      // native_device_context->PSSetConstantBuffers(11, 1, &cb_original);
      native_device_context->PSSetSamplers(0, 1, &ps_sampler_original);
      // native_device_context->PSSetShaderResources(0, 1, &ps_srv_original);
      // native_device_context->RSSetViewports(viewports_original.size(), viewports_original.data());
      // native_device_context->RSSetState(rasterizer_original.get());
      // ResetCOMArray(rtvs_original);
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;
      if (!IsEnabled()) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;
      
      // force state
      if (state_silhouette_draw_count > 0)
      {
         // skip: DepthExpand0
         if (state <= DepthExpand0 && (ps == 0x54B1FF52 || ps == 0xCEDAC7C0))
            state = DepthExpand0;
         
         // skip: Tex B Downsample0
         else if (state == Silhouette && ps == ShaderHashesLists::CopyWithMultiplier)
            state = TexBDownsample0;

         // skip: Tex A not used
         else if (state == TexADownsample0 && ps != ShaderHashesLists::CopyWithMultiplier)
            state = SSSSetup;
         
         // backtrack: X Song Pack 100% res duplicate world reflections SSS again
         else if (state == MainRender && ShaderHashesLists::IsSSSSetupShader(ps)) 
         {
            ASSERT_MSG(!RenderTracker::IsMainColorBeingOrHasBeenDrawnTo(), "ShadowMap: OnDrawOrDispatchOverride() backtrack to MainRender, but RenderTracker::IsMainColorBeingOrHasBeenDrawnTo() true");
            state = SSSSetup;
            state_replacetoken_sss = true; // grant token again
         }
         
         // backtrack: X Song Pack 100% res duplicate world reflections usage again
         else if (state == Done && (ps == ShaderHashesLists::ToSwapchain || ps == ShaderHashesLists::Blur4Tap) && !TonemapInfo::GetIsDrawnTonemapOrFinal(cb_luma_global_settings.GameSettings.TonemapInfo))
         {
            ASSERT_MSG(RenderTracker::IsMainColorBeingOrHasBeenDrawnTo(), "ShadowMap: OnDrawOrDispatchOverride() backtrack to MainRender, but RenderTracker::IsMainColorBeingOrHasBeenDrawnTo() false");
            state = MainRender;
         }
      }
      else
      {
         // skip: not used this frame
         if (state == Silhouette && RenderTracker::IsMainColorBeingOrHasBeenDrawnTo())
         {
            state = Unused;
         }
      }

      switch (state)
      {
         case Silhouette:
         {
            ASSERT_MSG(!RenderTracker::IsMainColorBeingOrHasBeenDrawnTo(), "ShadowMap: OnDrawOrDispatchOverride() Silhouette state, but RenderTracker::IsMainColorBeingOrHasBeenDrawnTo() true");

            // shadow caster ps?
            bool is_shadow_cast_shader = std::find(silhouette_shaders.begin(), silhouette_shaders.end(), ps) != silhouette_shaders.end();
            if (is_shadow_cast_shader) state_silhouette_draw_count++; // count++
            
            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsDepthNewReady() && is_shadow_cast_shader && state_replacetoken_silhouette)
            {
               // verify RTV0 & DSV are expected handles (this will correctly fail when PBR vs NPR switches. late 1 frame, but whatever since the game always uses transition effects when switching)
               ComPtr<ID3D11RenderTargetView> rtv0;
               ComPtr<ID3D11DepthStencilView> dsv;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), dsv.put());
               ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null ShadowCast");
               ASSERT_MSG(dsv != nullptr, "ShadowMap: DSV null ShadowCast");
               
               ComPtr<ID3D11Resource> rtv0_res;
               ComPtr<ID3D11Resource> dsv_res;
               rtv0->GetResource(rtv0_res.put());
               dsv->GetResource(dsv_res.put());
               
               uint64_t rtv0_handle = reinterpret_cast<uint64_t>(rtv0_res.get());
               uint64_t dsv_handle = reinterpret_cast<uint64_t>(dsv_res.get());
               if (rtv0_handle != Resources::orig_tex_handle || dsv_handle != Resources::orig_depthdraw_handle)
               {
                  Resources::Reset_Handles();
                  break;
               }

               // clear
               if (state_silhouette_clear_token_color)
               {
                  state_silhouette_clear_token_color = false; // consume
                  constexpr float clear_color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
                  native_device_context->ClearRenderTargetView(Resources::draw_color_rtv.get(), clear_color);
               }
               if (state_silhouette_clear_token_depth)
               {
                  state_silhouette_clear_token_depth = false; // consume
                  native_device_context->ClearDepthStencilView(Resources::draw_depth_dsv.get(), D3D11_CLEAR_DEPTH, 1.0f, 0);
               }
               
               // RTV0 & DSV as ours
               state_replacetoken_silhouette = false; // consume
               native_device_context->OMSetRenderTargets(1, &Resources::draw_color_rtv, Resources::draw_depth_dsv.get());

               // viewport to size
               float ratio = static_cast<float>(Resources::depth_size_new) / static_cast<float>(Resources::depth_size_orig);
               D3D11_VIEWPORT viewport;
               viewport.TopLeftX = ratio; // TODO: 1px, why?
               viewport.TopLeftY = ratio;
               float size = Resources::depth_size_new - (2 * ratio); // TODO: original is 2046x2046, 2px margin, why?
               viewport.Width = size;
               viewport.Height = size;
               viewport.MinDepth = 0;
               viewport.MaxDepth = 1;
               native_device_context->RSSetViewports(1, &viewport);
            }
            
            break;
         }
         // (multiple ShadowCast shader draws expected in between) ///////////////////////////
         case TexBDownsample0:
         {
            // gatekeep: ps
            if (ps != ShaderHashesLists::CopyWithMultiplier) break;
            ASSERT_MSG(!state_texb_drawn, "ShadowMap: TexBDownsample0 state_texb_used_this_frame true already! Is there a Tex C?");
            ASSERT_MSG(state_silhouette_draw_count > 0, "ShadowMap: TexBDownsample0 state_shadow_cast_count 0! There are no shadows to downsample!");

            // // not ready
            // [[unlikely]] if (Resources::state == Resources::FindTexBHandle)
            // {
            //    Resources::state = Resources::Done; // next
            //
            //    // get RTV0 handle
            //    ComPtr<ID3D11RenderTargetView> rtv0;
            //    native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
            //    ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null WorldBDownsample0 FindTexBHandle");
            //    ComPtr<ID3D11Resource> rtv0_resource;
            //    rtv0->GetResource(rtv0_resource.put());
            //    Resources::orig_texdownb_handle = reinterpret_cast<uint64_t>(rtv0_resource.get()); // save
            // }
            
            // ready
            if (Resources::IsOriginalSearchReady())
            {
               if (Resources::IsDepthNewReady())
               {
                  // replace
                  native_device_context->PSSetShaderResources(0, 1, &Resources::draw_color_srv); // SRV0: tex draw
               }

               if (Resources::IsColorNewReady())
               {
                  // replace with downsample gaussian pass
                  DrawWorldDownsamplePass(native_device, native_device_context, cmd_list_data, device_data, true);
                  result = DrawOrDispatchOverrideType::Replaced; // replaced
               }
            }

            // next
            state = TexB4TapBlur0;
            break;
         }
         case TexB4TapBlur0:
         {
            // gatekeep: ps
            if (ps != ShaderHashesLists::Blur4Tap)
            {
               ASSERT_MSG(false, "ShadowMap: TexB4TapBlur0 ps not 0x4E2A88FE!?!?!");
               break;
            }

            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsColorNewReady())
            {
               result = DrawOrDispatchOverrideType::Replaced; // replaced prior
            }

            // next
            state = TexBCopy0;
            break;
         }
         case TexBCopy0:
         {
            // gatekeep: ps
            if (ps != ShaderHashesLists::CopyWithMultiplier)
            {
               ASSERT_MSG(false, "ShadowMap: TexBCopy0 ps not 0x58A712B5!?!?!");
               break;
            }

            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsColorNewReady())
            {
               result = DrawOrDispatchOverrideType::Replaced; // replaced prior
            }
            
            // state
            state_texb_drawn = true;

            // next (continues casting shadows)
            state = Silhouette;
            state_replacetoken_silhouette = true; // grant
            break;
         }
         // (multiple ShadowCast shader draws expected in between) ///////////////////////////
         case DepthExpand0: // ("main entry" is here, in a sense) (more accurately as esm_gauss horizontal blur)
         {
            // gatekeep: ps (PBR or NPR)
            ASSERT_MSG(ps == 0x54B1FF52 || ps == 0xCEDAC7C0, "ShadowMap: DepthExpand0 reached when ps not 0x54B1FF52 or 0xCEDAC7C0!");
            state_noreset_is_pbr = ps == 0x54B1FF52;

            // create resources
            Resources::CreateIfDirty(native_device);

            // not ready
            [[unlikely]] if (Resources::state == Resources::FindDepthDrawHandle) 
            {
               Resources::state = Resources::FindDepthUseHandle; // next

               // get SRV0 handle
               ComPtr<ID3D11ShaderResourceView> srv0;
               native_device_context->PSGetShaderResources(0, 1, srv0.put());
               ASSERT_MSG(srv0 != nullptr, "ShadowMap: SRV0 null DepthExpand0 FindDepthHandle");
               ComPtr<ID3D11Resource> res;
               srv0->GetResource(res.put());
               Resources::orig_depthdraw_handle = reinterpret_cast<uint64_t>(res.get()); // save

               // query SRV0 tex desc
               ComPtr<ID3D11Texture2D> tex;
               auto hr = res->QueryInterface(tex.put());
               ASSERT_MSG(SUCCEEDED(hr), "ShadowMap: QueryInterface srv0_texture DepthExpand0 FindDepthHandle");
               D3D11_TEXTURE2D_DESC tex_desc;
               tex->GetDesc(&tex_desc);
               Resources::depth_size_orig = tex_desc.Width; // save

               // confirm 2048x2048 or 1024x1024 R32F (99% confidence, but just be sure)
               [[unlikely]] if ((state_noreset_is_pbr && tex_desc.Width != 2048) || (!state_noreset_is_pbr && tex_desc.Width != 1024) || tex_desc.Height != tex_desc.Width || tex_desc.Format != DXGI_FORMAT_R32_TYPELESS)
               {
                  MessageBoxA(nullptr, "Unexpected behavior: Shadow Map is not 2048x2048 (PBR/FutureTone) or 1024x1024 (NPR/MegaMix)!\n\nAre you on highest graphics settings?\nIs there another mod that is already changing quality?\n\nNew Shadow Map features will now disable.", "Shadow Map", MB_OK | MB_ICONERROR);
                  Resources::Reset();
                  DisableCompletely();
                  break;
               }
            }

            // ready
            else if (Resources::IsOriginalSearchReady() && Resources::IsDepthNewReady())
            {
               // replace
               native_device_context->PSSetShaderResources(0, 1, &Resources::draw_depth_srv); // SRV0: depth draw
               native_device_context->OMSetRenderTargets(1, &Resources::draw_depth_aux_rtv, nullptr); // RTV0: depth aux
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(state_noreset_is_pbr ? CompileTimeStringHash(Shaders::Luma_MegaMix_ESMDepthGaussian_Default) : CompileTimeStringHash(Shaders::Luma_MegaMix_ESMDepthGaussian_NPRNormalize)).get(), nullptr, 0); // PS: higher quality depth gaussian blur

               // viewport to size
               D3D11_VIEWPORT viewport;
               viewport.TopLeftX = 0;
               viewport.TopLeftY = 0;
               viewport.Width  = Resources::depth_size_new;
               viewport.Height = Resources::depth_size_new;
               viewport.MinDepth = 0;
               viewport.MaxDepth = 1;
               native_device_context->RSSetViewports(1, &viewport);
            }

            // next
            state = DepthExpand1;
            break;
         }
         case DepthExpand1: // (more accurately as esm_gauss vertical blur)
         {
            // gatekeep: ps
            if (ps != 0x54B1FF52)
            {
               ASSERT_MSG(false, "ShadowMap: DepthExpand1 ps not 0x54B1FF52!?!?!");
               break;
            }

            // not ready
            [[unlikely]] if (Resources::state == Resources::FindDepthUseHandle)
            {
               Resources::state = Resources::FindDepthDownHandle; // next

               // get RTV0 handle
               ComPtr<ID3D11RenderTargetView> rtv0;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
               ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null DepthExpand1 FindDepthUseHandle");
               ComPtr<ID3D11Resource> rtv0_res;
               rtv0->GetResource(rtv0_res.put());
               Resources::orig_depthuse_handle = reinterpret_cast<uint64_t>(rtv0_res.get());
            }

            // ready
            else if (Resources::IsOriginalSearchReady() && Resources::IsDepthNewReady())
            {
               // verify handle
               if (DEVELOPMENT)
               {
                  ComPtr<ID3D11RenderTargetView> rtv0;
                  native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
                  ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null DepthExpand1 IsReady");
                  
                  ComPtr<ID3D11Resource> rtv0_res;
                  rtv0->GetResource(rtv0_res.put());
                  
                  uint64_t rtv0_handle = reinterpret_cast<uint64_t>(rtv0_res.get());
                  ASSERT_MSG(rtv0_handle == Resources::orig_depthuse_handle, "ShadowMap: DepthExpand1 RTV0 handle does not match expected orig_depthuse_handle");
               }
               
               // replace
               native_device_context->PSSetShaderResources(0, 1, &Resources::draw_depth_aux_srv); // SRV0: depth aux
               native_device_context->OMSetRenderTargets(1, &Resources::draw_depth_use_rtv, nullptr); // RTV0: depth use (no more RTV use starting here! used as SRV19 later)
               native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_ESMDepthGaussian_Default)).get(), nullptr, 0); // PS: higher quality depth gaussian blur
            }

            // next
            state = DepthDownsample0;
            break;
         }
         case DepthDownsample0: // esm_filter_min
         {
            // gatekeep: ps
            if (ps != 0x5F8E8C7E)
            {
               ASSERT_MSG(false, "ShadowMap: DepthDownsample0 ps not 0x5F8E8C7E!?!?!");
               break;
            }

            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsDepthNewReady())
            {
               native_device_context->PSSetShaderResources(0, 1, &Resources::draw_depth_use_srv); // SRV0: depth use
            }

            // next
            state = DepthExpand2;
            break;
         }
         case DepthExpand2: // esm_filter_erosion
         {
            // gatekeep: ps
            if (ps != 0x723E27C4)
            {
               ASSERT_MSG(false, "ShadowMap: DepthExpand2 ps not 0x723E27C4!?!?!");
               break;
            }

            // not ready
            [[unlikely]] if (Resources::state == Resources::FindDepthDownHandle)
            {
               Resources::state = Resources::FindColor; // next

               // get RTV0 handle
               ComPtr<ID3D11RenderTargetView> rtv0;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
               ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null DepthExpand2 FindDepthDownHandle");
               ComPtr<ID3D11Resource> rtv0_res;
               rtv0->GetResource(rtv0_res.put());
               Resources::orig_depthusedown_handle = reinterpret_cast<uint64_t>(rtv0_res.get());
            }

            // next
            state = TexADownsample0;
            break;
         }
         case TexADownsample0: // copy
         {
            // gatekeep: ps
            if (ps != ShaderHashesLists::CopyWithMultiplier)
            {
               ASSERT_MSG(false, "ShadowMap: TexADownsample0 ps not 0x58A712B5!?!?!");
               break;
            }

            // not ready
            [[unlikely]] if (Resources::state == Resources::FindColor)
            {
               Resources::state = Resources::Done; // next

               // get RTV0 handle
               ComPtr<ID3D11RenderTargetView> rtv0;
               native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
               ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null WorldADownsample0 FindTexAHandle");
               ComPtr<ID3D11Resource> rtv0_resource;
               rtv0->GetResource(rtv0_resource.put());
               // Resources::orig_texdowna_handle = reinterpret_cast<uint64_t>(rtv0_resource.get()); // save

               // query RTV0 tex desc
               ComPtr<ID3D11Texture2D> tex;
               auto hr = rtv0_resource->QueryInterface(tex.put());
               ASSERT_MSG(SUCCEEDED(hr), "ShadowMap: QueryInterface rtv0_texture WorldADownsample0 FindTexAHandle");
               D3D11_TEXTURE2D_DESC tex_desc;
               tex->GetDesc(&tex_desc);
               Resources::tex_size_orig = tex_desc.Width; // save

               // confirm 512x512 RGBA8
               [[unlikely]] if (tex_desc.Width != 512 || tex_desc.Width != tex_desc.Height || tex_desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM)
               {
                  MessageBoxA(nullptr, "Unexpected behavior: Shadow Map downsampled is not 512x512!\n\nAre you on highest graphics settings?\nIs there another mod that is already changing quality?\n\nNew Shadow Map features will now disable.", "Shadow Map", MB_OK | MB_ICONERROR);
                  Resources::Reset();
                  DisableCompletely();
                  break;
               }

               // get SRV0 handle
               ComPtr<ID3D11ShaderResourceView> srv0;
               native_device_context->PSGetShaderResources(0, 1, srv0.put());
               ASSERT_MSG(srv0 != nullptr, "ShadowMap: SRV0 null WorldADownsample0 FindTexAHandle");
               ComPtr<ID3D11Resource> srv0_resource;
               srv0->GetResource(srv0_resource.put());
               Resources::orig_tex_handle = reinterpret_cast<uint64_t>(srv0_resource.get());
            }

            // ready
            else if (Resources::IsOriginalSearchReady())
            {
               if (Resources::IsDepthNewReady())
               {
                  // replace
                  native_device_context->PSSetShaderResources(0, 1, &Resources::draw_color_srv); // SRV0: tex draw
               }

               if (Resources::IsColorNewReady())
               {
                  // The game can "random = funny" use either Tex A or B for downsample.
                  // We are consistent with Tex A & B, so we must detect original to flip accordingly.
                  if (state_texb_drawn)
                  {
                     // RTV0 handle
                     ComPtr<ID3D11RenderTargetView> rtv0;
                     native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
                     ASSERT_MSG(rtv0 != nullptr, "ShadowMap: RTV0 null WorldADownsample0 IsReady");
                     ComPtr<ID3D11Resource> rtv0_res;
                     rtv0->GetResource(rtv0_res.put());
                     uint64_t rtv0_handle = reinterpret_cast<uint64_t>(rtv0_res.get());

                     state_texdowna_rtv_handle = rtv0_handle;
                  }
                  
                  // replace with downsample gaussian pass
                  DrawWorldDownsamplePass(native_device, native_device_context, cmd_list_data, device_data, false);
                  result = DrawOrDispatchOverrideType::Replaced; // replaced

                  // bind aux for debug view (effective in capture next draw call)
                  if (DEVELOPMENT)
                  {
                     const std::array<ID3D11ShaderResourceView*, 9> srvs = {
                        Resources::color_aux_y_srvs[0], // has all mips
                        Resources::color_aux_x_srvs[0], Resources::color_aux_x_srvs[1], Resources::color_aux_x_srvs[2], Resources::color_aux_x_srvs[3], Resources::color_aux_x_srvs[4], Resources::color_aux_x_srvs[5], Resources::color_aux_x_srvs[6], Resources::color_aux_x_srvs[7]
                     };
                     native_device_context->PSSetShaderResources(64, srvs.size(), srvs.data());
                  }
               }
            }

            // next
            state = Tex4TapBlur0;
            break;
         }
         case Tex4TapBlur0: // box4
         {
            // gatekeep: ps
            if (ps != ShaderHashesLists::Blur4Tap)
            {
               ASSERT_ONCE_MSG(false, "ShadowMap: Tex4TapBlur0 ps not 0x4E2A88FE!?!?!");
               if (DEVELOPMENT) LogMessage(2, std::format("ShadowMap: Tex4TapBlur0 ps not 0x4E2A88FE!?!?!. ps={:#010X}", ps).c_str());
               break;
            }

            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsColorNewReady())
            {
               result = DrawOrDispatchOverrideType::Replaced; // replaced prior
            }

            // next
            state = TexACopy0;
            break;
         }
         case TexACopy0: // copy
         {
            // gatekeep: ps
            if (ps != ShaderHashesLists::CopyWithMultiplier)
            {
               ASSERT_MSG(false, "ShadowMap: TexACopy0 ps not 0x58A712B5!?!?!");
               break;
            }

            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsColorNewReady())
            {
               // generate mips
               native_device_context->GenerateMips(Resources::color_use_a_srv.get());
               if (state_texb_drawn) native_device_context->GenerateMips(Resources::color_use_b_srv.get());
               
               result = DrawOrDispatchOverrideType::Replaced; // replaced prior
            }

            // state use
            state_texa_drawn = true;

            // next
            state = SSSSetup;
            break;
         }
         case SSSSetup: 
         {
            // skip: to MainRender
            if (ps == 0x54415551 || !state_noreset_is_pbr) // SSS resolve shader drawn, or NPR no SSS
            {
               state = MainRender;
               break;
            }
            
            // gatekeep: ps
            if (!ShaderHashesLists::IsSSSSetupShader(ps)) break;

            // ready
            if (Resources::IsOriginalSearchReady() && Resources::IsDepthNewReady() && state_replacetoken_sss)
            {
               // verify SRV19-20 are expected handles (SRV6-7 are bound here too)
               if (DEVELOPMENT) // 100% confidence
               {
                  ComPtr<ID3D11ShaderResourceView> srv19;
                  native_device_context->PSGetShaderResources(19, 1, srv19.put());
                  ComPtr<ID3D11Resource> srv19_res;
                  srv19->GetResource(srv19_res.put());
                  uint64_t srv19_handle = reinterpret_cast<uint64_t>(srv19_res.get());
                  if (srv19_handle != Resources::orig_depthuse_handle)
                  {
                     ASSERT_ONCE_MSG(srv19_handle == Resources::orig_depthuse_handle, "ShadowMap: SSSSetup SRV19 handle does not match expected orig_depthuse_handle");
                     break;
                  }
               }

               // replace SRV 19
               state_replacetoken_sss = false; // consume
               native_device_context->PSSetShaderResources(19, 1, &Resources::draw_depth_use_srv);
            }
            
            break;
         }
         case MainRender:
         {
            // replace
            if (Resources::IsOriginalSearchReady())
            {
               // gatekeep: not used // TODO: instead of searching, register ReShade event for resource binding 
               ComPtr<ID3D11ShaderResourceView> srv19;
               native_device_context->PSGetShaderResources(19, 1, srv19.put());
               if (!srv19) break; // failed: null
               
               ComPtr<ID3D11Resource> srv19_res;
               srv19->GetResource(srv19_res.put());
               uint64_t srv19_handle = reinterpret_cast<uint64_t>(srv19_res.get());
               if (srv19_handle != Resources::orig_depthuse_handle) break; // failed: not expected handle
               
               if (Resources::IsColorNewReady())
               {
                  if (state_texa_drawn && !state_texb_drawn)
                  {
                     native_device_context->PSSetShaderResources(6, 1, &Resources::color_use_a_srv); // set A like normal
                  }
                  else if (state_texa_drawn && state_texb_drawn)
                  {
                     // SRV6 handle
                     ComPtr<ID3D11ShaderResourceView> srv6;
                     native_device_context->PSGetShaderResources(6, 1, srv6.put());
                     ComPtr<ID3D11Resource> srv6_res;
                     srv6->GetResource(srv6_res.put());
                     uint64_t srv6_handle = reinterpret_cast<uint64_t>(srv6_res.get());
                     
                     bool is_flipped = srv6_handle != state_texdowna_rtv_handle;
                     const std::array<ID3D11ShaderResourceView*, 2> srvs = {
                        !is_flipped ? Resources::color_use_a_srv.get() : Resources::color_use_b_srv.get(),
                        !is_flipped ? Resources::color_use_b_srv.get() : Resources::color_use_a_srv.get()
                     };
                     native_device_context->PSSetShaderResources(6, srvs.size(), srvs.data());
                  }
                  else if (!state_texa_drawn && state_texb_drawn)
                  {
                     native_device_context->PSSetShaderResources(6, 1, &Resources::color_use_b_srv); // set B like as A (BRUH)
                  }
               }
               if (Resources::IsDepthNewReady())
               {
                  // replace SRV 19
                  native_device_context->PSSetShaderResources(19, 1, &Resources::draw_depth_use_srv);
               }
               
               // next
               state = Done;
            }
            
            break;
         }
         case Done:
         case Unused:
         default: break;
      }

      return result;
   }

   bool OnClearRenderTargetViewMegaMix(uint64_t rtv_handle)
   {
      bool is_prevent = false; // result

      // gatekeeps
      if (!IsEnabled()) return is_prevent;
      if (DEVELOPMENT && !IsModEnabled()) return is_prevent;

      // relevant?
      bool is_cleared_original_color = rtv_handle == Resources::orig_tex_handle;
      
      // grant color clear token (depth is not cleared)
      if (is_cleared_original_color && state_silhouette_draw_count > 0)
      {
         ASSERT_ONCE_MSG(!state_silhouette_clear_token_color_granted_this_frame, "ShadowMap: OnClearRenderTargetViewMegaMix already grant clear."); // max of 1 extra clear
         state_silhouette_clear_token_color = true; // grant
         state_silhouette_clear_token_color_granted_this_frame = true; // state
         state_replacetoken_silhouette = true; // grant token again (especially if TexB is never used, skipping its grant)
         is_prevent = true; // dont need to waste
      }

      return is_prevent;
   }

   void OnPresent()
   {
      if (!IsEnabled()) return;
      ResetState();
   }

   void HardReset()
   {
      Resources::Reset();
   }
   
   void OnInit()
   {
      Shaders::OnInit();
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled_color_mips, enabled_color_mips);
      UserConfigGet(reshadesave_color_mips_skip, color_mips_skip);
   }
}

namespace DuplicateWorldReflections
{
   const std::unordered_set<uint32_t> draw_shaders = {
      0x208EEA46,
      0x8C19842C,
      0x74805C84,
      0x5890C15A, // unwitnessed
      // 0x4579859D, // default skin shader (PBR)
      // 0xA263A14B, // default skin shader (no SSS) (NPR)
   };

   // 512x256 rgba16f (but alpha is a waste!)
   // (doesnt have 0x58A712B5 before!)
   // 0x4E2A88FE: 4 taps
   // 0x58A712B5: copy with multiplier
   // (used as SRV15)

   constexpr const char* reshadesave_enabled = "DuplicateWorldReflectionsEnabled";
   bool enabled = false;

   constexpr const char* reshadesave_blur_mips = "DuplicateWorldReflectionsBlurMips";
   constexpr int blur_mips_def = 2;
   int blur_mips = blur_mips_def;

   constexpr const char* reshadesave_desired_resolution_x = "DuplicateWorldReflectionsDesiredResolutionX";
   constexpr const char* reshadesave_desired_resolution_y = "DuplicateWorldReflectionsDesiredResolutionY";
   constexpr uint2 desired_resolution_def = {512, 256};
   uint2 desired_resolution = desired_resolution_def;

   constexpr const char* reshadesave_desired_msaa = "DuplicateWorldReflectionsDesiredMSAA";
   constexpr int desired_msaa_def = 0;
   int desired_msaa = desired_msaa_def;

   constexpr const char* reshadesave_override_full_resolution = "DuplicateWorldReflectionsOverrideFullResolution";
   constexpr bool override_full_resolution_def = true;
   bool override_full_resolution = override_full_resolution_def; // X Song Pack 100% res duplicate world reflections
   
   enum State : uint8_t
   {
      Wait, // waits for SSS if PBR
      Draw, // replace draw_shaders with our resource and viewport
      AfterDraw, 
      Blur, // 4 tap blur, bypassed for our own downsample, accounting g_color_scale & g_color_offset
      Copy, // copies back to original resource, bypassed for our own upsample, accounting for g_color_scale
      Use, // scan for SRV15 usage to replace with our resource
      Done,
   };
   State state = Wait; // denotes what comes next
   bool state_dof = false; // if true, dof is started and needs to be skipped
   void ResetState()
   {
      ASSERT_MSG(state != Use || *MemoryHack::ptr_pvTimeSec() <= 1, "DuplicateWorldReflections: ResetState() called while in Use state!"); // meaning: setup without any usage???
      state = Wait;
      state_dof = false;
   }

   namespace Shaders
   {
      constexpr const char* Luma_MegaMix_DuplicateWorldReflections = "Luma_MegaMix_DuplicateWorldReflections"; // file
      constexpr const char* Luma_MegaMix_DuplicateWorldReflections_MainVS = "Luma_MegaMix_DuplicateWorldReflections_MainVS"; // shader
      constexpr const char* Luma_MegaMix_DuplicateWorldReflections_Down = "Luma_MegaMix_DuplicateWorldReflections_Down"; // shader
      constexpr const char* Luma_MegaMix_DuplicateWorldReflections_DownFilter = "Luma_MegaMix_DuplicateWorldReflections_DownFilter"; // shader (Blur's g_color_scale & g_color_offset)
      constexpr const char* Luma_MegaMix_DuplicateWorldReflections_UpFilter = "Luma_MegaMix_DuplicateWorldReflections_UpFilter"; // shader (Copy's g_color_scale)
      constexpr const char* Luma_MegaMix_DuplicateWorldReflections_Up = "Luma_MegaMix_DuplicateWorldReflections_Up"; // shader
      
      void OnInit()
      {
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DuplicateWorldReflections_MainVS), ShaderDefinition{ Luma_MegaMix_DuplicateWorldReflections, D3D11_SHVER_VERTEX_SHADER, nullptr, "MainVS", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DuplicateWorldReflections_Down), ShaderDefinition{ Luma_MegaMix_DuplicateWorldReflections, D3D11_SHVER_PIXEL_SHADER, nullptr, "Down", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DuplicateWorldReflections_DownFilter), ShaderDefinition{ Luma_MegaMix_DuplicateWorldReflections, D3D11_SHVER_PIXEL_SHADER,nullptr, "DownFilter", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DuplicateWorldReflections_UpFilter), ShaderDefinition{ Luma_MegaMix_DuplicateWorldReflections, D3D11_SHVER_PIXEL_SHADER, nullptr, "UpFilter", {{}}});
         native_shaders_definitions.emplace(CompileTimeStringHash(Luma_MegaMix_DuplicateWorldReflections_Up), ShaderDefinition{ Luma_MegaMix_DuplicateWorldReflections, D3D11_SHVER_PIXEL_SHADER, nullptr, "Up", {{}}});
      }
   }

   namespace Resources
   {
      bool IsSizeOriginalDownsample(uint2 resolution) { return resolution.x == 512 && resolution.y == 256; }
      bool IsSizeFullResolution(uint2 resolution) { return resolution.x == RenderTracker::res_main_color_size.x && resolution.y == RenderTracker::res_main_color_size.y; }
      bool IsSizeEitherValid(uint2 resolution) { return IsSizeOriginalDownsample(resolution) || IsSizeFullResolution(resolution); }
      
      struct HandleItem
      {
         bool is_verified = false;
         uint64_t handle = 0;
         bool is_full_resolution = false;
         
         bool IsValid() { return handle != 0; }
         
         void Reset()
         {
            is_verified = false;
            handle = 0;
            is_full_resolution = false;
         }
      };

      std::array<HandleItem, 2> handles = {};
      HandleItem* handles_current = nullptr;

      HandleItem Handles_Get(bool i) {return handles[i];}

      HandleItem* Handles_Find(uint64_t handle)
      {
         for (auto& item : handles) if (item.handle == handle) return &item;
         return nullptr;
      }

      HandleItem* Handles_CreateCandidate(uint64_t handle, uint2 size, ID3D11Texture2D* color_tex, ID3D11Device* native_device)
      {
         HandleItem* result = nullptr;
         for (auto& item : handles)
            if (!item.is_verified)
               result = &item;

         [[unlikely]] if (!result)
         {
            ASSERT_MSG(false, "DuplicateWorldReflections: Handles_Create() failed to find a free slot!");
            for (HandleItem& item : handles) item.Reset();
            result = &handles[0];
         }
         
         result->is_verified = false;
         result->handle = handle;
         result->is_full_resolution = IsSizeFullResolution(size);
         
         return result;
      }
      
      void Reset_Handles()
      {
         for (HandleItem& item : handles) item.Reset();
         Resources::handles_current = nullptr;
      }

      uint2 effective_resolution = {0,0};
      bool IsReadyResource() { return effective_resolution.x > 0; }
      uint effective_mips = 0;
      uint effective_samplecount = 0;
      uint2 x_mip0 = {0,0};
      uint2 y_mip0 = {0,0};
      bool is_dirty_token = true;

      ComPtr<ID3D11DepthStencilView> dsv;

      ComPtr<ID3D11Texture2D> tex_color;
      ComPtr<ID3D11ShaderResourceView> srv_color;
      ComPtr<ID3D11RenderTargetView>   rtv_color;

      ComPtr<ID3D11Texture2D> tex_msaaresolve;
      ComPtr<ID3D11ShaderResourceView> srv_msaaresolve;
      ComPtr<ID3D11RenderTargetView>   rtv_msaaresolve;
      
      std::vector<ID3D11ShaderResourceView*> srvs_x(8);
      std::vector<ID3D11RenderTargetView*>   rtvs_x(8);
      
      std::vector<ID3D11ShaderResourceView*> srvs_y(8);
      std::vector<ID3D11RenderTargetView*>   rtvs_y(8);

      std::array<uint2, 8> viewport_y_sizes = {};

      struct alignas(16) CBMegaMixDuplicateWorldReflections
      {
         float2 src_size;
         float2 inv_src_size;
         float2 axis;
      };
      ComPtr<ID3D11Buffer> cb;
      CBMegaMixDuplicateWorldReflections cb_data = {};
      void CBUpdate(ID3D11DeviceContext* native_device_context)
      {
         D3D11_MAPPED_SUBRESOURCE mapped_subresource;
         auto hr = native_device_context->Map(cb.get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped_subresource);
         ASSERT_MSG(SUCCEEDED(hr), "CBUpdate: Map() failed");
         std::memcpy(mapped_subresource.pData, &cb_data, sizeof(CBMegaMixDuplicateWorldReflections));
         native_device_context->Unmap(cb.get(), 0);
      }
      
      ComPtr<ID3D11BlendState> blendstate;

      void Reset_Resources()
      {
         effective_resolution = {0,0};
         dsv = nullptr;
         srv_color = nullptr; rtv_color = nullptr;
         srv_msaaresolve = nullptr; rtv_msaaresolve = nullptr;
         ResetCOMArray(srvs_x); ResetCOMArray(rtvs_x);
         ResetCOMArray(srvs_y); ResetCOMArray(rtvs_y);
      }

      void Reset()
      {
         is_dirty_token = true; // grant
         Reset_Handles();
         Reset_Resources();
      }

      void CreateOrRecreateIfDirty(ID3D11Device* native_device, HandleItem* item)
      {
         ASSERT_MSG(item, "DuplicateWorldReflections: CreateIfDirty() called with null item!");
         
         // gatekeep: token
         [[likely]] if (!is_dirty_token) return;
         is_dirty_token = false;

         // setup
         static uint2 effective_resolution_prev = {0,0}; // resolution
         uint2 effective_resolution_new = desired_resolution; 
         effective_resolution_new.x = max(16u, effective_resolution_new.x);
         effective_resolution_new.y = max(16u, effective_resolution_new.y);

         static uint8_t effective_mips_prev = 0; // mips count
         uint8_t effective_mips_new = blur_mips;
         effective_mips_new = min(effective_mips_new, srvs_x.size());
         effective_mips_new = max(1, effective_mips_new);

         static uint8_t effective_samplecount_prev = 0; // sample count
         uint8_t effective_samplecount_new = MSAA::GetSampleCountFromUser(desired_msaa);
         int quality = MSAA::TryGetQualityFromUser(native_device, desired_msaa);
         [[unlikely]] if (quality < 0)
         {
            MessageBoxA(nullptr, std::format("Duplicate World Reflections:\nYour GPU denied MSAA {}x.\nDisabling feature.", effective_samplecount_new).c_str(), "Luma", MB_ICONWARNING | MB_OK);
            LogMessage(2, std::format("DuplicateWorldReflections MSAA {}x not supported.", effective_samplecount_new).c_str());
            effective_samplecount_new = 0;
            desired_msaa = 0;
            UserConfigSet(reshadesave_desired_msaa, desired_msaa);
         }

         // dirty?
         bool is_dirty = !IsReadyResource()
         || effective_resolution_new != effective_resolution_prev
         || effective_mips_new != effective_mips_prev
         || effective_samplecount_new != effective_samplecount_prev;

         // save to prev
         effective_resolution_prev = effective_resolution_new;
         effective_mips_prev = effective_mips_new;
         effective_samplecount_prev = effective_samplecount_new;

         // gatekeep: dirty
         if (!is_dirty) return;

         // clear
         Reset_Resources();
         ASSERT_MSG(!IsReadyResource(), "DuplicateWorldReflections: ready after reset!?");
         effective_resolution = effective_resolution_new;
         effective_mips = effective_mips_new;
         effective_samplecount = effective_samplecount_new;

         // create setup
         ComPtr<ID3D11Texture2D> tex;
         
         D3D11_TEXTURE2D_DESC tex_desc = {};
         tex_desc.Width = effective_resolution.x;
         tex_desc.Height = effective_resolution.y;
         tex_desc.ArraySize = 1;
         tex_desc.SampleDesc.Count = effective_samplecount;
         tex_desc.SampleDesc.Quality = quality;
         tex_desc.Usage = D3D11_USAGE_DEFAULT;
         tex_desc.MiscFlags = 0;

         // depth
         tex_desc.Format = DXGI_FORMAT_R32_TYPELESS;
         tex_desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
         tex_desc.MipLevels = 1;

         auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr0), "DuplicateWorldReflections: Create hr0");

         D3D11_DEPTH_STENCIL_VIEW_DESC dsv_desc = {};
         dsv_desc.Format = DXGI_FORMAT_D32_FLOAT;
         dsv_desc.ViewDimension = tex_desc.SampleDesc.Count > 1 ? D3D11_DSV_DIMENSION_TEXTURE2DMS : D3D11_DSV_DIMENSION_TEXTURE2D;
         dsv_desc.Flags = 0;
         dsv_desc.Texture2D.MipSlice = 0;
         auto hr1 = native_device->CreateDepthStencilView(tex.get(), &dsv_desc, dsv.put());
         ASSERT_MSG(SUCCEEDED(hr1), "DuplicateWorldReflections: Create hr1");

         // color  
         tex_desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.MipLevels = 1;

         auto hr2 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr2), "DuplicateWorldReflections: Create hr2");
         auto hr3 = native_device->CreateShaderResourceView(tex.get(), nullptr, srv_color.put());
         ASSERT_MSG(SUCCEEDED(hr3), "DuplicateWorldReflections: Create hr3");
         auto hr4 = native_device->CreateRenderTargetView(tex.get(), nullptr, rtv_color.put());
         ASSERT_MSG(SUCCEEDED(hr4), "DuplicateWorldReflections: Create hr4");
         tex_color.attach(tex.get());

         // color msaa resolve
         tex_desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.SampleDesc.Count = 1;
         tex_desc.SampleDesc.Quality = 0;
         tex_desc.MipLevels = 1;
         
         if (effective_samplecount > 1)
         {
            auto hrMSAA0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
            ASSERT_MSG(SUCCEEDED(hrMSAA0), "DuplicateWorldReflections: Create hrMSAA0");
            auto hrMSAA1 = native_device->CreateShaderResourceView(tex.get(), nullptr, srv_msaaresolve.put());
            ASSERT_MSG(SUCCEEDED(hrMSAA1), "DuplicateWorldReflections: Create hrMSAA1");
            auto hrMSAA2 = native_device->CreateRenderTargetView(tex.get(), nullptr, rtv_msaaresolve.put());
            ASSERT_MSG(SUCCEEDED(hrMSAA2), "DuplicateWorldReflections: Create hrMSAA2");
            tex_msaaresolve.attach(tex.get());
         }

         // color mips setup
         tex_desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.SampleDesc.Count = 1;
         tex_desc.SampleDesc.Quality = 0;
         tex_desc.MipLevels = effective_mips;

         x_mip0.x = effective_resolution.x / 2; // size / 2 (x pass is first)
         x_mip0.y = effective_resolution.y;     // size 
         
         y_mip0.x = effective_resolution.x / 2; // size / 2
         y_mip0.y = effective_resolution.y / 2; // size / 2

         // color y (mipmap chain)
         tex_desc.Width = y_mip0.x;
         tex_desc.Height = y_mip0.y;

         auto hr5 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr5), "DuplicateWorldReflections: Create hr5");

         D3D11_RENDER_TARGET_VIEW_DESC rtv_desc = {};
         rtv_desc.Format = tex_desc.Format;
         rtv_desc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
         
         D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
         srv_desc.Format = tex_desc.Format;
         srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
         srv_desc.Texture2D.MipLevels = 1; // allow only 1 mip to get accessed 

         for (int i = 0; i < effective_mips; i++)
         {
            rtv_desc.Texture2D.MipSlice = i;
            auto hr6 = native_device->CreateRenderTargetView(tex.get(), &rtv_desc, &rtvs_y[i]);
            ASSERT_MSG(SUCCEEDED(hr6), "DuplicateWorldReflections: Create hr6");
                     
            srv_desc.Texture2D.MostDetailedMip = i;
            auto hr7 = native_device->CreateShaderResourceView(tex.get(), &srv_desc, &srvs_y[i]);
            ASSERT_MSG(SUCCEEDED(hr7), "DuplicateWorldReflections: Create hr7");
         }

         // color x (needs individual tex)
         tex_desc.Width = x_mip0.x;
         tex_desc.Height = x_mip0.y;
         tex_desc.MipLevels = 1;

         auto hr8 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
         ASSERT_MSG(SUCCEEDED(hr8), "DuplicateWorldReflections: Create hr8");
         auto hr9 = native_device->CreateShaderResourceView(tex.get(), nullptr, &srvs_x[0]);
         ASSERT_MSG(SUCCEEDED(hr9), "DuplicateWorldReflections: Create hr9");
         auto hr10 = native_device->CreateRenderTargetView(tex.get(), nullptr, &rtvs_x[0]);
         ASSERT_MSG(SUCCEEDED(hr10), "DuplicateWorldReflections: Create hr10");

         for (UINT i = 1; i < effective_mips; i++)
         {
            tex_desc.Width  = max(1u, x_mip0.x >> i);
            tex_desc.Height = max(1u, x_mip0.y >> i);

            auto hr11 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put());
            ASSERT_MSG(SUCCEEDED(hr11), "DuplicateWorldReflections: Create hr11");
            auto hr12 = native_device->CreateRenderTargetView(tex.get(), nullptr, &rtvs_x[i]);
            ASSERT_MSG(SUCCEEDED(hr12), "DuplicateWorldReflections: Create hr12");
            auto hr13 = native_device->CreateShaderResourceView(tex.get(), nullptr, &srvs_x[i]);
            ASSERT_MSG(SUCCEEDED(hr13), "DuplicateWorldReflections: Create hr13");
         }

         // cb
         [[unlikely]] if (!cb)
         {
            D3D11_BUFFER_DESC buffer_desc = {};
            buffer_desc.ByteWidth = sizeof(CBMegaMixDuplicateWorldReflections);
            buffer_desc.Usage = D3D11_USAGE_DYNAMIC;
            buffer_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            buffer_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
               
            auto hr14 = native_device->CreateBuffer(&buffer_desc, nullptr, cb.put());
            ASSERT_MSG(SUCCEEDED(hr14), "DuplicateWorldReflections: Create hr14");
         }

         // blend
         [[unlikely]] if (!blendstate)
         {
            CD3D11_BLEND_DESC blend_desc(D3D11_DEFAULT);
            blend_desc.RenderTarget[0].BlendEnable = TRUE;
            blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_BLEND_FACTOR;
            blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_BLEND_FACTOR;
               
            auto hr15 = native_device->CreateBlendState(&blend_desc, blendstate.put());
            ASSERT_MSG(SUCCEEDED(hr15), "DuplicateWorldReflections: Create hr15");
         }

         ASSERT_MSG(IsReadyResource(), "DuplicateWorldReflections: not ready after create!?");
         LogMessage(3, std::format("DuplicateWorldReflections: Created resources {}x{}, {} mips", effective_resolution.x, effective_resolution.y, effective_mips).c_str());
      }

      void DrawDownsample(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, DeviceData& device_data, HandleItem* handle_item)
      {
         // MSAA resolve
         bool isMSAA = effective_samplecount > 1;
         if (isMSAA)
         {
            ASSERT_MSG(tex_msaaresolve, "DuplicateWorldReflections: DrawDownsample() MSAA but tex_msaaresolve is null!");
            native_device_context->ResolveSubresource(tex_msaaresolve.get(), 0, tex_color.get(), 0, DXGI_FORMAT_R11G11B10_FLOAT);
         }
         
         // 0th Downsample: X
         D3D11_VIEWPORT viewport_x = {};
         viewport_x.Width = x_mip0.x;
         viewport_x.Height = x_mip0.y;

         cb_data.src_size = float2(effective_resolution.x, effective_resolution.y);
         cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
         cb_data.axis = float2(1.0f, 0.0f);
         // cb_data.sigma = sigma;
         CBUpdate(native_device_context);

         native_device_context->OMSetRenderTargets(1, &Resources::rtvs_x[0], nullptr);
         native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
         native_device_context->VSSetShader(device_data.native_vertex_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DuplicateWorldReflections_MainVS)).get(), nullptr, 0); // same for the rest
         native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DuplicateWorldReflections_Down)).get(), nullptr, 0);
         native_device_context->PSSetConstantBuffers(11, 1, &cb);
         const std::array ps_samplers = { device_data.sampler_state_linear.get() };
         native_device_context->PSSetSamplers(0, ps_samplers.size(), ps_samplers.data());
         native_device_context->PSSetShaderResources(0, 1, !isMSAA ? &srv_color : &srv_msaaresolve);
         native_device_context->RSSetViewports(1, &viewport_x);
         native_device_context->RSSetState(nullptr);

         native_device_context->Draw(3, 0);
         
         // 0th Downsample: Y
         D3D11_VIEWPORT viewport_y = {};
         viewport_y.Width  = y_mip0.x;
         viewport_y.Height = y_mip0.y;
         viewport_y_sizes[0] = y_mip0; // save for upsample later
      
         cb_data.src_size = float2(viewport_y.Width, viewport_y.Height);
         cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
         cb_data.axis = float2(0.0f, 1.0f);
         CBUpdate(native_device_context);
      
         native_device_context->OMSetRenderTargets(1, &rtvs_y[0], nullptr);
         native_device_context->PSSetShaderResources(0, 1, &srvs_x[0]);
         native_device_context->RSSetViewports(1, &viewport_y);
      
         native_device_context->Draw(3, 0);

         // Downsample
         for (uint i = 1; i < effective_mips; i++)
         {
            bool is_last = i + 1 >= effective_mips;
            
            // X
            viewport_x.Width  = max(1u, x_mip0.x >> i);
            viewport_x.Height = max(1u, x_mip0.y >> i);
         
            cb_data.src_size = float2(viewport_y_sizes[i - 1].x, viewport_y_sizes[i - 1].y);
            cb_data.axis = float2(1.0f, 0.0f);
            cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
            // cb_data.sigma += color_sigma_increase;
            CBUpdate(native_device_context);
         
            native_device_context->OMSetRenderTargets(1, &rtvs_x[i], nullptr);
            native_device_context->PSSetShaderResources(0, 1, &srvs_y[i - 1]);
            native_device_context->RSSetViewports(1, &viewport_x);
          
            native_device_context->Draw(3, 0);

            // Y
            viewport_y_sizes[i].x = max(1u, y_mip0.x >> i);
            viewport_y_sizes[i].y = max(1u, y_mip0.y >> i);
            viewport_y.Width  = viewport_y_sizes[i].x;
            viewport_y.Height = viewport_y_sizes[i].y;

            cb_data.src_size = float2(viewport_x.Width, viewport_x.Height);
            cb_data.axis = float2(0.0f, 1.0f);
            cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
            CBUpdate(native_device_context);

            if (is_last) native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DuplicateWorldReflections_DownFilter)).get(), nullptr, 0); // filter
            native_device_context->OMSetRenderTargets(1, &rtvs_y[i], nullptr);
            native_device_context->PSSetShaderResources(0, 1, &srvs_x[i]);
            native_device_context->RSSetViewports(1, &viewport_y);

            native_device_context->Draw(3, 0);
         }
      }

      void DrawUpsample(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, DeviceData& device_data)
      {
         native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
         native_device_context->VSSetShader(device_data.native_vertex_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DuplicateWorldReflections_MainVS)).get(), nullptr, 0); // same for the rest
         native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DuplicateWorldReflections_UpFilter)).get(), nullptr, 0);
         // native_device_context->PSSetConstantBuffers(11, 1, &cb);
         // const std::array ps_samplers = { device_data.sampler_state_linear.get() };
         // native_device_context->PSSetSamplers(0, ps_samplers.size(), ps_samplers.data());

         D3D11_VIEWPORT viewport_y = {};
         constexpr FLOAT blend_factor_half[] = { 0.5f, 0.5f, 0.5f, 0.5f };
         for (int i = effective_mips - 1; i > 0; i--)
         {
            bool is_2nd_draw = (effective_mips - 1 - 1) == i;
            
            viewport_y.Width  = viewport_y_sizes[i - 1].x;
            viewport_y.Height = viewport_y_sizes[i - 1].y;
      
            cb_data.src_size = float2(viewport_y_sizes[i].x, viewport_y_sizes[i].y);
            cb_data.inv_src_size = float2(1.0f / cb_data.src_size.x, 1.0f / cb_data.src_size.y);
            CBUpdate(native_device_context);
      
            if (is_2nd_draw) native_device_context->PSSetShader(device_data.native_pixel_shaders.at(CompileTimeStringHash(Shaders::Luma_MegaMix_DuplicateWorldReflections_Up)).get(), nullptr, 0); // filter only once
            native_device_context->OMSetRenderTargets(1, &rtvs_y[i - 1], nullptr);
            native_device_context->PSSetShaderResources(0, 1, &srvs_y[i]);
            native_device_context->RSSetViewports(1, &viewport_y);
            native_device_context->OMSetBlendState(blendstate.get(), blend_factor_half, UINT_MAX);
      
            native_device_context->Draw(3, 0);
         }

         // restore (mainly for rare WaterWavesNormals0)
         constexpr FLOAT blend_factor_1[] = { 1.0f, 1.0f, 1.0f, 1.0f };
         native_device_context->OMSetBlendState(nullptr, blend_factor_1, UINT_MAX); // most likely not needed, but just in case
         native_device_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP); // revert
      }
   }
   
   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;

      // gatekeeps:
      if (!enabled) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;
      if (!RenderTracker::IsDrawnNPRContourLastFrame() && !RenderTracker::IsMainColorBeingOrHasBeenDrawnTo()) return result; // reflections are always drawn after SSS (but only if not NPR garbo skipping everything)
      if (TonemapInfo::GetIsDrawnTonemapOrFinal(cb_luma_global_settings.GameSettings.TonemapInfo)) return result; // too late

      // force state: stop waiting
      if (state == Wait && (RenderTracker::IsDrawnNPRContourLastFrame() || RenderTracker::IsMainColorBeingOrHasBeenDrawnTo())) state = Draw; // TODO: IsDrawnNPRContourLastFrame() is bandaid since we can't detect usage if trashy NPR
      // force state: relevant (Copy wasn't prev) 4Tap Blur draw
      if (ps == ShaderHashesLists::Blur4Tap && RenderTracker::ps_prev != ShaderHashesLists::CopyWithMultiplier) state = Blur;
      
      switch (state) // denotes next expected
      {
         case Wait:
            break;
         case Draw:
         {
            // gatekeeps:
            if (!Resources::handles_current || !Resources::handles_current->is_verified) break; // no / unverified item
            if (!Resources::IsReadyResource()) break; // new resources not created

            // tokens
            bool is_replace_token = false;
            
            // is_replace_token: via draw shader check (only for 512x256 as it uses low quality variants)
            if (/*!is_replace_token &&*/ !Resources::handles_current->is_full_resolution)
               is_replace_token = draw_shaders.contains(ps); // grant?

            // is_replace_token: via RTV handle check (full resolution required)
            if (!is_replace_token)
            {
               ComPtr<ID3D11RenderTargetView> rtv;
               native_device_context->OMGetRenderTargets(1, rtv.put(), nullptr);
               if (!rtv) goto AfterRTVHandleCheck; // failed: null

               ComPtr<ID3D11Resource> res;
               rtv->GetResource(res.put());
               uint64_t handle = reinterpret_cast<uint64_t>(res.get());
               
               is_replace_token = Resources::handles_current->handle == handle; // grant?
            }
            AfterRTVHandleCheck:

            // replace?
            if (is_replace_token)
            {
               // clear
               constexpr float clear_color[4] = {0,0,0,0}; // always
               native_device_context->ClearRenderTargetView(Resources::rtv_color.get(), clear_color);
               native_device_context->ClearDepthStencilView(Resources::dsv.get(), D3D11_CLEAR_DEPTH, 0.0f, 0);
               
               // replace RTV & DSV
               native_device_context->OMSetRenderTargets(1, &Resources::rtv_color, Resources::dsv.get());

               // verify viewport size
               if (DEVELOPMENT)
               {
                  D3D11_VIEWPORT viewport;
                  UINT num_viewports = 1;
                  native_device_context->RSGetViewports(&num_viewports, &viewport);
                  uint2 expected_res = Resources::handles_current->is_full_resolution ? RenderTracker::res_main_color_size : uint2{512, 256};
                  ASSERT_MSG(uint2(viewport.Width, viewport.Height) == expected_res, "DuplicateWorldReflections: Viewport size not expected!");
               }
               
               // replace viewport
               ASSERT_MSG(Resources::effective_resolution.x > 0 && Resources::effective_resolution.y > 0, "DuplicateWorldReflections: effective_resolution not valid");
               D3D11_VIEWPORT viewport;
               viewport.TopLeftX = 0;
               viewport.TopLeftY = 0;
               viewport.Width  = Resources::effective_resolution.x;
               viewport.Height = Resources::effective_resolution.y;
               viewport.MinDepth = 0;
               viewport.MaxDepth = 1;
               native_device_context->RSSetViewports(1, &viewport);

               // next
               state = AfterDraw;
            }
            
            break;
         }
         case AfterDraw:
         {
            // full resolution: skip wasteful DoF
            if (Resources::handles_current->is_full_resolution)
            {
               if (!state_dof && ShaderHashesLists::DepthOfFieldShaders.contains(ps)) state_dof = true; // DoF started
               if (state_dof) result = DrawOrDispatchOverrideType::Skip; // skip DoF
            }
            break;
         }
         case Blur:
         {
            // SRV0
            ComPtr<ID3D11ShaderResourceView> srv0;
            native_device_context->PSGetShaderResources(0, 1, srv0.put());
            ASSERT_MSG(srv0, "DuplicateWorldReflections: srv0 null Blur");

            ComPtr<ID3D11Resource> res;
            srv0->GetResource(res.put());
            uint64_t handle = reinterpret_cast<uint64_t>(res.get());

            // dirty handle?
            [[unlikely]] if (Resources::handles_current && Resources::handles_current->handle != handle)
               Resources::handles_current = Resources::Handles_Find(handle);

            // create candidate?
            [[unlikely]] if (!Resources::handles_current)
            {
               // TEX
               ComPtr<ID3D11Texture2D> tex;
               auto hr = res->QueryInterface(tex.put());
               ASSERT_MSG(SUCCEEDED(hr), "DuplicateWorldReflections: QueryInterface rtv_texture Blur");
               D3D11_TEXTURE2D_DESC tex_desc;
               tex->GetDesc(&tex_desc);

               // failed: bad size
               [[unlikely]] if (!Resources::IsSizeEitherValid(uint2(tex_desc.Width, tex_desc.Height)))
               {
                  ASSERT_MSG(false, "DuplicateWorldReflections: RTV size not valid Blur");
                  Resources::handles_current = nullptr; // reset
                  break;
               }

               // create
               Resources::handles_current = Resources::Handles_CreateCandidate(handle, {tex_desc.Width, tex_desc.Height}, tex.get(), native_device);
               LogMessage(3, std::format("DuplicateWorldReflections: Creating new candidate! 0x{:016X} {}x{}", handle, tex_desc.Width, tex_desc.Height).c_str());
            }
            ASSERT_MSG(Resources::handles_current, "DuplicateWorldReflections: Blur, current_item null");
            ASSERT_MSG(Resources::handles_current->IsValid(), "DuplicateWorldReflections: Blur, current_item not valid");
            
            // try create resources
            Resources::CreateOrRecreateIfDirty(native_device, Resources::handles_current);

            // ready
            if (Resources::handles_current->is_verified && Resources::IsReadyResource())
            {
               Resources::DrawDownsample(native_device, native_device_context, device_data, Resources::handles_current);
               result = DrawOrDispatchOverrideType::Skip;
            }

            // next
            state = Copy;
            break;
         }
         case Copy:
         {
            ASSERT_MSG(ps == ShaderHashesLists::CopyWithMultiplier, "DuplicateWorldReflections: Unexpected, Copy shader 0x58A712B5 not next!"); // this is always next
            ASSERT_MSG(Resources::handles_current->IsValid(), "DuplicateWorldReflections: Copy, current_item not valid");

            // upsample
            if (Resources::handles_current->is_verified && Resources::IsReadyResource())
            {
               Resources::DrawUpsample(native_device, native_device_context, device_data);
               result = DrawOrDispatchOverrideType::Skip;
            }

            state = Use;
            break;
         }
         case Use:
         {
            ASSERT_MSG(Resources::handles_current->IsValid(), "DuplicateWorldReflections: Use, current_item not valid");

            // force fail: full resolution but not allowed/overriding
            if (Resources::handles_current->is_full_resolution && !override_full_resolution)
            {
               Resources::handles_current->is_verified = false; // always invalidate
               state = Done; // next
               break;
            }
            
            // scan SRV15 usage to replace with our resource
            ComPtr<ID3D11ShaderResourceView> srv15;
            native_device_context->PSGetShaderResources(15, 1, srv15.put());
            if (!srv15) break; // failed: null
            
            ComPtr<ID3D11Resource> srv15_res;
            srv15->GetResource(srv15_res.put());
            
            uint64_t srv15_handle = reinterpret_cast<uint64_t>(srv15_res.get());

            // verify if not yet
            [[unlikely]] if (!Resources::handles_current->is_verified)
            {
               if (Resources::handles_current->handle == srv15_handle)
               {
                  Resources::handles_current->is_verified = true;
                  LogMessage(3, std::format("DuplicateWorldReflections: Verified! Is Full Resolution? {}", Resources::handles_current->is_full_resolution).c_str());
               }
            }
            // use
            else [[likely]]
            {
               native_device_context->PSSetShaderResources(15, 1, &Resources::srvs_y[0]);
               state = Done;
               
               // bind SRVs for debug
               if (DEVELOPMENT)
               {
                  const std::array<ID3D11ShaderResourceView*, 9> srvs_debug = {
                     Resources::srvs_y[0], // mipchain
                     Resources::srvs_x[0], Resources::srvs_x[1], Resources::srvs_x[2], Resources::srvs_x[3], Resources::srvs_x[4], Resources::srvs_x[5], Resources::srvs_x[6], Resources::srvs_x[7]
                  };
                  native_device_context->PSSetShaderResources(94, srvs_debug.size(), srvs_debug.data());
               }
            }
         }
         case Done:
            break;
      }

      return result;
   }

   void OnInit()
   {
      Shaders::OnInit();
   }

   void HardReset()
   {
      Resources::Reset();
   }
   
   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
      UserConfigGet(reshadesave_blur_mips, blur_mips);
      UserConfigGet(reshadesave_desired_resolution_x, desired_resolution.x);
      UserConfigGet(reshadesave_desired_resolution_y, desired_resolution.y);
      UserConfigGet(reshadesave_desired_msaa, desired_msaa);
      UserConfigGet(reshadesave_override_full_resolution, override_full_resolution);
   }

   void OnPresent()
   {
      ResetState();
   }
}

namespace PictureInPicture
{
   enum Enabled : uint8_t
   {
      Off,
      Full,
      Half,
      Quarter,
      Eighth,
      Sixteenth,
   };
   constexpr const char* reshadesave_enabled = "PictureInPictureEnabled";
   Enabled enabled = Off;
   
   // MLAA Resolve
   // Option A. CopyResource() full res (dont care case)
   // Option B. 0x006BE25F reduce_tex_reduce_4_noalpha
   // Option C. 0x68722F15 reduce_tex_reduce_4/magnify_cone
   // Final
   enum State : uint8_t
   {
      Replace,
      MLAAResolve,
      Draw,
      Final,
      Done,
   };
   State state = MLAAResolve;
   uint64_t state_resource_to_replace = 0; // token

   namespace Resources
   {
      uint2 size = { 0, 0 };
      Enabled prev_enabled = Off;
      
      ComPtr<ID3D11Texture2D> tex;
      ComPtr<ID3D11ShaderResourceView> srv;
      ComPtr<ID3D11RenderTargetView> rtv;

      void Reset()
      {
         size = { 0, 0 };
         tex.reset();
         srv.reset();
         rtv.reset();
      }

      void Create(ID3D11Device* native_device)
      {
         [[likely]] if (prev_enabled == enabled) return;
         prev_enabled = enabled;

         size = RenderTracker::res_main_color_size;
         int enabled_parsed = std::pow(2, static_cast<int>(enabled));
         size.x /= enabled_parsed;
         size.y /= enabled_parsed;
         
         D3D11_TEXTURE2D_DESC tex_desc = {};
         tex_desc.Width = size.x;
         tex_desc.Height = size.y;
         tex_desc.Format = DXGI_FORMAT_R11G11B10_FLOAT; // alpha is never used for RGBA8
         tex_desc.ArraySize = 1;
         tex_desc.SampleDesc.Count = 1;
         tex_desc.SampleDesc.Quality = 0;
         tex_desc.Usage = D3D11_USAGE_DEFAULT;
         tex_desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
         tex_desc.MipLevels = 1;

         auto hr0 = native_device->CreateTexture2D(&tex_desc, nullptr, tex.put()); ASSERT_MSG(SUCCEEDED(hr0), "PictureInPicture: Create hr0");
         auto hr1 = native_device->CreateShaderResourceView(tex.get(), nullptr, srv.put()); ASSERT_MSG(SUCCEEDED(hr1), "PictureInPicture: Create hr1");
         auto hr2 = native_device->CreateRenderTargetView(tex.get(), nullptr, rtv.put()); ASSERT_MSG(SUCCEEDED(hr2), "PictureInPicture: Create hr2");
      }
   }

   DrawOrDispatchOverrideType OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;
      if (enabled <= 0) return result;
      if (DEVELOPMENT && !IsModEnabled()) return result;

      bool draws_in_final = 0;

      // skip state
      if (state == Replace && ps == 0x5C5FD160) state = MLAAResolve;

      switch (state)
      {
         case Replace:
         {
            // failed: wait for main color use
            if (!RenderTracker::IsDrawnNPRContourLastFrame() && !RenderTracker::IsMainColorBeingOrHasBeenDrawnTo()) break; // results can be used by DuplicateWorldReflections, which draws before main color use for NPR non-SSS
            ASSERT_MSG(state_resource_to_replace > 0, "PictureInPicture: Replace state but no resource to replace!");

            // failed: wait for use at SRV0 // TODO: subscribe to some Luma 1.5 resource bind event instead of scanning
            ComPtr<ID3D11ShaderResourceView> srv0;
            native_device_context->PSGetShaderResources(0, 1, srv0.put());
            if (!srv0) break; // failed: null
            
            ComPtr<ID3D11Resource> srv0_res;
            srv0->GetResource(srv0_res.put());
            uint64_t srv0_handle = reinterpret_cast<uint64_t>(srv0_res.get());
            if (srv0_handle != state_resource_to_replace) break;

            // replace SRV0
            ASSERT_MSG(Resources::srv, "PictureInPicture: Resources::srv null Replace");
            native_device_context->PSSetShaderResources(0, 1, &Resources::srv);
            break;
         }
         case MLAAResolve:
         {
            if (ps != 0x5C5FD160) break;
            state_resource_to_replace = 0; // reset/consume
            state = Draw;
            break;
         }
         case Draw:
         {
            // expected ps?
            constexpr std::array<uint32_t, 2> expected_shaders = { 0x006BE25F, 0x68722F15 };
            bool is_expected = std::ranges::contains(expected_shaders, ps);
            if (!is_expected)
            {
               state = Done;
               break;
            }

            // create resources
            Resources::Create(native_device);

            // save RTV0
            ComPtr<ID3D11RenderTargetView> rtv0;
            native_device_context->OMGetRenderTargets(1, rtv0.put(), nullptr);
            ASSERT_MSG(rtv0, "PictureInPicture: rtv0 null Draw");
            ComPtr<ID3D11Resource> rtv0_res;
            rtv0->GetResource(rtv0_res.put());
            state_resource_to_replace = reinterpret_cast<uint64_t>(rtv0_res.get()); // grant

            // draw
            // TODO: replace PS for HQ blur?
            native_device_context->OMSetRenderTargets(1, &Resources::rtv, nullptr);

            D3D11_VIEWPORT vp;
            vp.TopLeftX = 0;
            vp.TopLeftY = 0;
            vp.Width = Resources::size.x;
            vp.Height = Resources::size.y;
            vp.MinDepth = 0;
            vp.MaxDepth = 1;
            native_device_context->RSSetViewports(1, &vp);
            
            // result = DrawOrDispatchOverrideType::Replaced; // we will do our own
            state = Final;
            draws_in_final = 0;
            break;
         }
         case Final:
         {
            ASSERT_MSG(!draws_in_final, "PictureInPicture: OnFinalDraw() wasn't called next!!!");
            draws_in_final = 1;
         }
         case Done:
         default:
            break;
      }

      return result;
   }

   void OnTonemapDraw()
   {
      state = MLAAResolve; // wait for MLAA
   }

   void OnFinalDraw()
   {
      state = Done;
   }

   void OnPresent()
   {
      state = state_resource_to_replace > 0 ? Replace : MLAAResolve;
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_enabled, enabled);
   }

   void OnInitSwapchain()
   {
      Resources::Reset();
   }
}

#if DEVELOPMENT
namespace LUTBuilderScan
{
   std::unordered_set<uint64_t> scanned_lut_res;
   uint64_t prev_used_res = 0;

   void OnDrawOrDispatchOverride(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData&device_data, uint32_t ps)
   {
      // LUT isn't built by GPU (TEX DESC doesn't allow RTV)
   }

   void OnTonemapDraw(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {
      // get SRV2 (LUT)
      ComPtr<ID3D11ShaderResourceView> srv;
      native_device_context->PSGetShaderResources(2, 1, srv.put());

      // skip if null
      if (!srv) return;

      // RES
      ComPtr<ID3D11Resource> res;
      srv->GetResource(res.put());
      prev_used_res = reinterpret_cast<uint64_t>(res.get());

      // skip if old
      if (scanned_lut_res.contains(reinterpret_cast<uint64_t>(res.get()))) return;

      // // query for tex2d desc
      // ComPtr<ID3D11Texture2D> tex;
      // auto hr = res->QueryInterface(tex.put());
      //
      // D3D11_TEXTURE2D_DESC tex_desc;
      // tex->GetDesc(&tex_desc);
      //
      // LogMessage(3, )

      // insert
      scanned_lut_res.insert(reinterpret_cast<uint64_t>(res.get()));
      LogMessage(3, std::format("LUTBuilderScan: Found LUTBuilder LUT at SRV2, res={}.", reinterpret_cast<uint64_t>(res.get())).c_str());
      ASSERT_ONCE_MSG(scanned_lut_res.size() <= 2, "LUTBuilderScan: Found 3 LUTBuilder LUTs, check log!"); // only expect 2
   }

   void OnInitSwapchain()
   {
      scanned_lut_res.clear();
      LogMessage(3, "LUTBuilderScan: Cleared resource_hashes on swapchain init.");
   }
}
#endif

namespace DrawModeHandler // inspired by RenderWhilePaused https://gamebanana.com/mods/571095
{
   // imgui: user
   constexpr const char* reshadesave_draw_when_imgui = "DrawModeHandlerDrawWhenImGui";
   constexpr bool draw_when_imgui_default = true;
   bool draw_when_imgui = draw_when_imgui_default;

   // imgui: token
   bool token_imgui = false;

   // mode
   enum Mode : int8_t // matches rndr::Render::Data + 0x04E4 (ofc no -1)
   {
      Unpatched = -1,
      Draw = 0,
      DrawAndSaveToPauseTex = 1,
      SkipDrawToShowPauseTex = 2,
   };
   const char* ModeToString(Mode mode)
   {
      switch (mode)
      {
         case Unpatched: return "Unpatched";
         case Draw: return "Draw";
         case DrawAndSaveToPauseTex: return "Draw & Save To Pause Texture";
         case SkipDrawToShowPauseTex: return "Skip Draw & Show Pause Texture";
         default: return "Unknown";
      }
   }

   namespace Patch
   {
      // 14049c3cf 41 89 87 e4 04 00 00  MOV dword ptr [R15 + DAT_000004e4],EAX (move desired mode to rndr::Render::Data + 0x09D8)
      // (RenderWhilePaused doesn't change this... idk where it hooks)
      constexpr byte orig[7] = { 0x41, 0x89, 0x87, 0xe4, 0x04, 0x00, 0x00 };
      constexpr byte noop[7] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
      constexpr uintptr_t addr = MemoryHack::base_game + 0x049c3cf;
      bool patch_applied = false;

      void FirstTime()
      {
         // verify
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(addr), &orig[0], sizeof(orig)) != 0)
         {
            MessageBoxA(nullptr, "FATAL! DrawModeHandler:\nUnexpected bytes at patch location!", "Luma", MB_ICONERROR);
            std::exit(EXIT_FAILURE);
         }
      }

      void Apply(Mode mode)
      {
         // unpatch
         [[likely]] if (mode == Unpatched)
         {
            if (patch_applied)
            {
               MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(addr), &orig[0], sizeof(orig), true);
               patch_applied = false;
            }
            return;
         }
         
         // patch
         if (!patch_applied)
         {
            MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(addr), &noop[0], sizeof(noop), true);
            patch_applied = true;
         }
         
         // set
         auto rm = MemoryHack::ptr_RenderManagerLite(); ASSERT(rm);
         auto r = rm->render; ASSERT(r);
         auto d = r->data; ASSERT(d);

         d->draw_mode = static_cast<int>(mode);
      }
   }

   void OnDLLMainLate(DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      if (Installation::DLLs::RenderWhilePaused) return;

      Patch::FirstTime();
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_draw_when_imgui, draw_when_imgui);
   }

   void OnPresent(DeviceData& device_data)
   {
      // unpatched
      [[likely]] if (Installation::DLLs::RenderWhilePaused || !MemoryHack::IsPausedInPV())
      {
         Patch::Apply(Unpatched);
         return;
      }

      // parse
      Mode desired_mode = Unpatched;

      #if DEVELOPMENT
        if (Trace::captured_count > 0) desired_mode = DrawAndSaveToPauseTex; // Frame Capture override
      #endif
      
      if (token_imgui) desired_mode = DrawAndSaveToPauseTex; // ImGui override
      token_imgui = false; // consume
      
      if (Camera::DrawModeHandler_IsRequireDraw() && !PS4Blur::IsAccumulateComplete()) desired_mode = DrawAndSaveToPauseTex; // TAA override
      
      // apply
      Patch::Apply(desired_mode);
   }

   void OnImGui()
   {
      token_imgui = draw_when_imgui; // grant

      ImGui::PushID("###DrawModeHandler");
      if (DrawCollapsingHeaderEnabledColored("Force Draw", Patch::patch_applied))
      {
         auto rm = MemoryHack::ptr_RenderManagerLite(); ASSERT(rm);
         auto r = rm->render; ASSERT(r);
         auto d = r->data; ASSERT(d);
         
         DrawColoredSubHeader("Overrides if the game should draw the scene.");
         ImGui::BeginDisabled(Installation::DLLs::RenderWhilePaused);
         
         if (ImGui::Checkbox("Luma Tab", &draw_when_imgui))
            UserConfigSet(reshadesave_draw_when_imgui, draw_when_imgui);
         if (ImGui::IsItemHovered()) ImGui::SetTooltip("Force the game to draw if the Luma tab is open.");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
            ImGui::BulletText("Current: %s", ModeToString(static_cast<Mode>(d->draw_mode)));
            ImGui::PopStyleColor();
         }
         
         ImGui::EndDisabled();

         if (!Installation::DLLs::RenderWhilePaused)
         {
            ImGui::BulletText("Inspired by:"); ImGui::SameLine();
            if (ImGui::Button("Render While Paused by mok244 (GameBanana)")) OpenURL("https://gamebanana.com/mods/571095");
         }
         else
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGreen());
            DrawBulletTextWrapped("Currently controlled by Render While Paused.");
            ImGui::PopStyleColor();
         }

      }
      ImGui::PopID();
   }
}

namespace ExactResolution
{
   constexpr const char* reshadesave_inner_res_mul_x = "ExactResolutionInnerResMulX";
   constexpr const char* reshadesave_inner_res_mul_y = "ExactResolutionInnerResMulY";
   float2 inner_res_mul = {0, 0}; // 0 means no override

   bool IsExact16x9(uint2 r)
   {
      return r.x * 9 == r.y * 16;
   }

   bool IsMultipleOf16(uint2 r)
   {
      return (r.x % 16 == 0) && (r.y % 16 == 0);
   }

   namespace Patch
   {
      enum State : int8_t
      {
         Error = -1,
         Unpatched = 0,
         Patched = 1,
      };
      State state = Unpatched;
      
      // 1404a20ca    74 05    JZ   LAB_1404a20d1 (if not ssaa mode, force multiple of 16) 
      constexpr byte orig[] = { 0x74, 0x05 }; 
      constexpr byte patch[] = { 0x90, 0x90 }; // noop
      constexpr uintptr_t addr = MemoryHack::base_game + 0x04a20ca;
      
      void Apply(bool is_apply)
      {
         // gatekeep
         if (state == Error) return;
         if (is_apply && state == Patched) return;
         if (!is_apply && state == Unpatched) return;

         // log
         LogMessage(3, std::format("ExactResolution: {} at {:#X}", is_apply ? "Patching" : "Unpatching", addr).c_str());

         // apply if changed
         MemoryHack::PatchBytesMemcpy(reinterpret_cast<void*>(addr), is_apply ? &patch[0] : &orig[0], sizeof(orig), true);
         state = is_apply ? Patched : Unpatched;
      }
      
      void FirstTime()
      {
         if (!MemoryHack::IsExpectedBytesForLoop(reinterpret_cast<void*>(addr), &orig[0], sizeof(orig))) state = Error;
         Apply(true);
      }
   }

   namespace PatchOverride
   {
      // 1404a1110  Renderer_InitRenderResolutionCaller (RenderLite* param_1, int width, int height, int inner_width, int inner_height, int ssaa, int hd_res, int render_post_min)
      // (SSAAEnable hacks the function that calls this, so this takes precedence/overrides.)
      using InitRenderResolutionCallerFunction = void(__fastcall*)(MemoryHack::RenderDataLite* d, int width, int height, int inner_width, int inner_height, int ssaa, int hd_res, int render_post_min);
      InitRenderResolutionCallerFunction OriginalInitRenderResolutionCaller = nullptr;
      void __fastcall InitRenderResolutionCallerOverride(MemoryHack::RenderDataLite* d, int width, int height, int inner_width, int inner_height, int ssaa, int hd_res, int render_post_min)
      {
         LogMessage(3, std::format("ExactResolution: InitRenderResolutionCaller() 0x1404a1110 (Original) width={} height={} inner_width={} inner_height={} ssaa={} hd_res={} render_post_min={}", width, height, inner_width, inner_height, ssaa, hd_res, render_post_min).c_str());
         if (Installation::DLLs::SSAAEnable)
         {
            inner_width *= 2;
            inner_height *= 2;
         }
         else if (inner_res_mul.x > 0 && inner_res_mul.y > 0)
         {
            inner_width *= inner_res_mul.x;
            inner_height *= inner_res_mul.y;
         }
         texture_format_upgrades_2d_custom_aspect_ratios = {static_cast<float>(inner_width) / static_cast<float>(inner_height)};
         ssaa = false; // suppress SSAA bool so no goofy shader variant for Final
         hd_res = false; // true breaks to minimum res always
         LogMessage(3, std::format("ExactResolution: InitRenderResolutionCaller() 0x1404a1110 (Edited) width={} height={} inner_width={} inner_height={} ssaa={} hd_res={} render_post_min={}", width, height, inner_width, inner_height, ssaa, hd_res, render_post_min).c_str());
         OriginalInitRenderResolutionCaller(d, width, height, inner_width, inner_height, ssaa, hd_res, render_post_min);
      }

      void FirstTime()
      {
         OriginalInitRenderResolutionCaller = reinterpret_cast<InitRenderResolutionCallerFunction>(MemoryHack::base_game + 0x04a1110);
         MemoryHack::HookDetour(reinterpret_cast<PVOID*>(&OriginalInitRenderResolutionCaller), reinterpret_cast<PVOID>(&InitRenderResolutionCallerOverride), "InitRenderResolutionCaller");
      }
   }

   void OnLoad()
   {
      UserConfigGet(reshadesave_inner_res_mul_x, inner_res_mul.x);
      UserConfigGet(reshadesave_inner_res_mul_y, inner_res_mul.y);
   }

   void OnDLLMainLate(DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      Patch::FirstTime();
      PatchOverride::FirstTime();
   }

   void DrawAltTabInfo() 
   {
      if (Installation::DLLs::SSAAEnable) return;

      float2 inner_res_desired = cb_luma_global_settings.SwapchainSize;
      if (inner_res_mul.x > 0 && inner_res_mul.y > 0)
      {
         inner_res_desired.x = inner_res_desired.x * inner_res_mul.x;
         inner_res_desired.y = inner_res_desired.y * inner_res_mul.y;
      }
      uint2 inner_res_desired_i = uint2(inner_res_desired.x, inner_res_desired.y);

      if (inner_res_desired_i.x == RenderTracker::res_main_color_size.x && inner_res_desired_i.y == RenderTracker::res_main_color_size.y) return;

      ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGreen(GetPulseMultiplier(0.1, 0.1)));
      DrawBulletTextWrapped("To apply Render Resolution, ALT+ENTER and re-fullscreen!");
      ImGui::PopStyleColor();
   }

   void OnImGui()
   {
      uint2 output_res = uint2(cb_luma_global_settings.SwapchainSize.x, cb_luma_global_settings.SwapchainSize.y);
      bool is_swapchain_16x9 = IsExact16x9(output_res);
      
      ImGui::PushID("###ExactResolution");
      if (DrawCollapsingHeaderEnabledColored("Exact Resolution", inner_res_mul.x > 0 && inner_res_mul.y > 0 && !Installation::DLLs::SSAAEnable, false))
      {
         DrawColoredSubHeader("Override Render Resolution");

         ImGui::BeginDisabled(Installation::DLLs::SSAAEnable);

         bool is_inner_changed = false;
         const char* format = "%.2f";
         if (inner_res_mul.x <= 0.f && inner_res_mul.y <= 0.f) format = "%.2f (No Override)";
         if (ImGui::SliderFloat2("Multiplier", &inner_res_mul.x, 0.0f, 2.0f, format))
         {
            if (inner_res_mul.x < 0) inner_res_mul.x = 0.f;
            if (inner_res_mul.y < 0) inner_res_mul.y = 0.f;
            is_inner_changed = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Per-axis multiplier.");

         if (ImGui::Button("Reset"))
         {
            inner_res_mul.x = 0;
            inner_res_mul.y = 0;
            is_inner_changed = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("No override.");

         ImGui::SameLine(); ImGui::Text("|");

         ImGui::SameLine();
         if (ImGui::Button("SSAA 1x2"))
         {
            inner_res_mul = {1, 2};
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_SSAA_FILTER, 3);
            is_inner_changed = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("2 samples per-pixel along vertical axis.");

         ImGui::SameLine();
         if (ImGui::Button("SSAA 2x1"))
         {
            inner_res_mul = {2, 1};
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_SSAA_FILTER, 4);
            is_inner_changed = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("2 samples per-pixel along horizontal axis.");

         ImGui::SameLine();
         if (ImGui::Button("SSAA 2x2"))
         {
            inner_res_mul = {2, 2};
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_SSAA_FILTER, 2);
            is_inner_changed = true;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("4 samples per-pixel.\n(Same as SSAA Enable mod.)");

         ImGui::SameLine();
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
         ImGui::Text("(Also sets Anti-Aliasing: SSAA Filter)");
         ImGui::PopStyleColor();

         if (is_inner_changed)
         {
            UserConfigSet(reshadesave_inner_res_mul_x, inner_res_mul.x);
            UserConfigSet(reshadesave_inner_res_mul_y, inner_res_mul.y);
         }

         //if (ImGui::Button("Apply Now"))
         //{
         //   auto s = *MemoryHack::ptr_RecreateBuffersStruct; ASSERT(s);
         //   s->is_recreate_buffers = true;
         //}
         //if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Recreates texture resources to desired override.\nElse, this it'll be effective next launch.");
         //ImGui::SameLine();
         //ImGui::TextColored(Color_TextYellow(), "(Safest to change in Customization menu)!");

         DrawAltTabInfo();

         ImGui::EndDisabled();

         if (Installation::DLLs::SSAAEnable)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
            DrawBulletTextWrapped("Currently giving way to SSAA Enable (SSAA 2x2).");
            ImGui::PopStyleColor();
         }

         if (!is_swapchain_16x9 && !Installation::DLLs::MegaMixPlusFix)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Ultrawide");
            ImGui::BulletText("Consider:"); ImGui::SameLine();
            if (ImGui::Button("MegaMixPlusFix by Lyall (GitHub)")) OpenURL("https://github.com/Lyall/MegaMixPlusFix");
         }
      }
      ImGui::PopID();
   }
}

namespace RenderTracker // partial
{
   //void OnPushDescriptors(reshade::api::command_list* cmd_list, reshade::api::shader_stage stages, reshade::api::pipeline_layout layout, uint32_t layout_param, const reshade::api::descriptor_table_update& update)
   //{
   //   SKIP_UNSUPPORTED_DEVICE_API(cmd_list->get_device()->get_api());

   //   // TODO: ShadowMap override usage bindings
   //   // TODO: SSS override usage bindings
   //}

   bool PreClearRenderTargetViewMegaMix(ID3D11DeviceContext* context, ID3D11RenderTargetView* rtv, const FLOAT color[4])
   {
      ComPtr<ID3D11Resource> rtv_res;
      rtv->GetResource(rtv_res.put());
      last_cleared_rtv_res_handle = reinterpret_cast<uint64_t>(rtv_res.get());

      bool is_prevent = false;
      // (Note: SSS setup RTV0 == main forward lit RTV0 == tonemap SRV0, cleared at SSS start)
      // (Note: MLAA never clears)
      // (Note: Final never clears)
      // (Note: back buffer clears right before usage)
      
      if (last_cleared_rtv_res_handle == res_main_color_handle)
      {
         count_main_color_clears++;
         count_main_color_clears_draws_after = 0;
      }

      // event
      is_prevent |= ShadowMap::OnClearRenderTargetViewMegaMix(last_cleared_rtv_res_handle);

      return is_prevent;
   }

   bool PreCopyResourceMegaMix(ID3D11DeviceContext* context, ID3D11Resource* destination, ID3D11Resource* source)
   {
      // setup
      bool is_prevent = false;
      uint64_t dst_handle = reinterpret_cast<uint64_t>(destination);
      uint64_t src_handle = reinterpret_cast<uint64_t>(source);

      // event
      is_prevent |= MSAA::OnCopyResource(src_handle, dst_handle);

      return is_prevent;
   }

   // TODO: PreDrawIndexed to store vertex count for mvs

   DrawOrDispatchOverrideType OnDrawOrDispatchEarly(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, uint32_t ps)
   {
      DrawOrDispatchOverrideType result = DrawOrDispatchOverrideType::None;
      
      // ps_prev
      static uint32_t ps_prev_aux = 0; // since this is called at beginning of OnDrawOrDispatchOverride(), we need 2 variables to correctly store prev
      ps_prev = ps_prev_aux;
      ps_prev_aux = ps;

      // draw_index
      draw_index++;

      // setup main color & depth
      [[unlikely]] if (!res_main_color)
      {
         // RenderManager
         auto rm = MemoryHack::ptr_RenderManagerLite(); ASSERT(rm);
         auto r = rm->render; ASSERT(r);
         auto rt = &r->rend_texture[0]; ASSERT(rt);

         // color
         auto t = rt->m_txhd_color0; ASSERT(t);
         auto tex2d = t->GetTex2D(); ASSERT(tex2d);
         res_main_color.attach(tex2d);
         res_main_color_tex.attach(tex2d);
         res_main_color_handle = reinterpret_cast<uint64_t>(tex2d);
         res_main_color_size = t->GetSize();

         // depth
         t = rt->m_txhd_depth; ASSERT(t);
         tex2d = t->GetTex2D(); ASSERT(tex2d);
         res_main_depth.attach(tex2d);
         res_main_depth_tex.attach(tex2d);
         res_main_depth_handle = reinterpret_cast<uint64_t>(tex2d);
         res_main_depth_size = t->GetSize();

         // size upload to cb
         ASSERT(res_main_color_size.x > 0 && res_main_color_size.y > 0);
         ASSERT(res_main_color_size.x == res_main_depth_size.x && res_main_color_size.y == res_main_depth_size.y);
         ASSERT(r->inner_size.x > 0 && r->inner_size.y > 0);
         cb_luma_global_settings.RenderSize = float2(res_main_color_size.x, res_main_color_size.y);
         cb_luma_global_settings.RenderInvSize = float2(1.0f / cb_luma_global_settings.RenderSize.x, 1.0f / cb_luma_global_settings.RenderSize.y);

         // our own DSV
         D3D11_DEPTH_STENCIL_VIEW_DESC dsv_desc = {};
         dsv_desc.Format = DXGI_FORMAT_D32_FLOAT;
         dsv_desc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
         auto hr_dsv = native_device->CreateDepthStencilView(res_main_depth.get(), &dsv_desc, res_main_depth_dsv.put());
         ASSERT_MSG(SUCCEEDED(hr_dsv), "RenderTracker: hr_dsv");

         // event
         SSAA::OnRenderResolutionFound(res_main_color_size, device_data);

         LogMessage(3, std::format("RenderTracker: Found main color & depth, res_main_color_handle={} res_main_depth_handle={} size={}x{}", res_main_color_handle, res_main_depth_handle, res_main_color_size.x, res_main_color_size.y).c_str());
      }
      
      // main_color_clears_draws_after ++
      if (count_main_color_clears > 0) count_main_color_clears_draws_after++;

      // sss_state
      switch (sss_state)
      {
         case SSSState_Unknown:
         {
            // depending on immediate subsequent ps of first main_color clear, we can determine if SSS is setup or skipped
            static const std::unordered_set<uint32_t> sss_draw_shaders = { ShaderHashesLists::SSSSetup0, ShaderHashesLists::SSSSetup1, 0x26AF16B8, ShaderHashesLists::NPRContourEdgesSSS }; // setups, sprite simple, nprcontour1
            // ASSERT_MSG(ps != 0x54415551, "RenderTracker: Unexpected, SSS resolve 0x54415551 called before setup!"); // TODO: X Song Pack path will fail this
            if (count_main_color_clears == 1) sss_state = sss_draw_shaders.contains(ps) ? SSSState_Setup : SSSState_Skipped;
            break;
         }
         case SSSState_Setup:
         {
            if (ps == 0x54415551) sss_state = SSSState_Resolved;
            break;
         }
         case SSSState_Skipped:
         case SSSState_Resolved:
            break;
      }

      // // is_drawing_main_color_3d // TODO: capture ID3DUserDefinedAnnotation::BeginEvent() & ID3DUserDefinedAnnotation::EndEvent()
      // if (IsMainColorBeingOrHasBeenDrawnTo())
      // {
      //    // check by RTV & DSV use
      //    ComPtr<ID3D11RenderTargetView> rtv;
      //    ComPtr<ID3D11DepthStencilView> dsv;
      //    native_device_context->OMGetRenderTargets(1, rtv.put(), dsv.put());
      //    
      //    if (rtv && dsv)
      //    {
      //       ComPtr<ID3D11Resource> rtv_res;
      //       rtv->GetResource(rtv_res.put());
      //       ComPtr<ID3D11Resource> dsv_res;
      //       dsv->GetResource(dsv_res.put());
      //       
      //       if (rtv_res.get() == res_main_color.get() && dsv_res.get() == res_main_depth.get())
      //          is_drawing_main_color_3d = true;
      //    }
      // }

      // is_drawn_npr_contour
      if (ps == ShaderHashesLists::NPRContourEdgesNonSSS || ps == ShaderHashesLists::NPRContourEdgesSSS)
      {
         ASSERT_MSG(!is_drawn_npr_contour, "RenderTracker: Unexpected, is_drawn_npr_contour already true!");
         is_drawn_npr_contour = true;
      }

      return result;
   }

   //void OnDLLMainAttachEarly(HMODULE hModule)
   //{

   //}
   
   void OnDLLMainAfterCore(DWORD ul_reason_for_call)
   {
      if (ul_reason_for_call != DLL_PROCESS_ATTACH) return;
      Passes::OnDLLMainAttachLate();
   }

   void OnInitSwapchain() // TODO: if user is insane enough to change resolution mid-game inside a PV where DoF is active, gg...
   {
      // reset
      Reset_Handles();
      Reset_State();
   }

   void OnTonemapDraw(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data)
   {

   }

   void OnDrawToSwapchain(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, const CommandListData& command_list_data, const DeviceData& device_data)
   {
      // save main ui
      [[unlikely]] if (!res_main_ui)
      {
         // SRV0 for RES
         ComPtr<ID3D11ShaderResourceView> srv;
         native_device_context->PSGetShaderResources(0, 1, srv.put());
         ASSERT_MSG(srv != nullptr, "DuplicateWorldReflections: SRV0 null OnDrawToSwapchain");
         srv->GetResource(res_main_ui.put());
         res_main_ui_handle = reinterpret_cast<uint64_t>(res_main_ui.get());

         // TEX for size
         auto hr = res_main_ui->QueryInterface(res_main_ui_tex.put());
         D3D11_TEXTURE2D_DESC tex_desc;
         res_main_ui_tex->GetDesc(&tex_desc);
         res_main_ui_size = {tex_desc.Width, tex_desc.Height};
      }
   }
   
   void OnPresent()
   {
      // reset
      // ASSERT_MSG(!(IsSSSResolved() && count_main_color_clears == 1), "DuplicateWorldReflections OnPresent: SSS for main color resolved, but nothing used it."); // TODO: del, safely triggers when loading
      Reset_State();
      Passes::OnPresent();
   }
}

namespace UserPresets
{
   namespace Quality
   {
      struct UserPreset
      {
         bool  ao_enabled = true;
         int   ao_slice = 1;
         bool  ao_halfres = true;
         bool  sss_enabled = true;
         int   shadows_baseres = 2;
         int   bloom_neutral = 1;
         bool  bloom_hq = true;
         AntiAliasing::Enabled aa_mode = AntiAliasing::Vanilla;
         int   aa_ssaafilter = 1;
         int   aa_msaa = 1;
         bool  reflections_enabled = true;
         float reflections_ratio = 0.5f;
         int   reflections_msaa = 1;  
         bool  spotlights_enabled = true;
         DepthOfField::Enabled dof_enabled = DepthOfField::Enhanced;
         PictureInPicture::Enabled pip_enabled = PictureInPicture::Half;
         bool tonemap = 1;
         float2 exact_resolution_mul = {0, 0};

         void Apply()
         {
            XeGTAO::enabled = ao_enabled;
            UserConfigSet(XeGTAO::reshadesave_enabled, XeGTAO::enabled);

            ShaderDefineInfo::Set(ShaderDefineInfo::XEGTAO_SLICECOUNT, ao_slice);
            
            ShaderDefineInfo::Set(ShaderDefineInfo::XEGTAO_HALFRES, ao_halfres);
            XeGTAO::HardReset();

            SSS::enabled = sss_enabled;
            UserConfigSet(SSS::reshadesave_enabled, SSS::enabled);

            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE, shadows_baseres);

            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_BLOOM_THRESHOLD, bloom_neutral);

            Bloom::enabled = bloom_hq;
            UserConfigSet(Bloom::reshadesave_enabled, Bloom::enabled);

            AntiAliasing::enabled = aa_mode;
            UserConfigSet(AntiAliasing::reshadesave_enabled, AntiAliasing::enabled);
            
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_SSAA_FILTER, aa_ssaafilter);

            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_MSAA, aa_msaa);

            DuplicateWorldReflections::enabled = reflections_enabled;
            UserConfigSet(DuplicateWorldReflections::reshadesave_enabled, DuplicateWorldReflections::enabled);

            DuplicateWorldReflections::desired_resolution = uint2(RenderTracker::res_main_color_size.x * reflections_ratio, RenderTracker::res_main_color_size.y * reflections_ratio);
            if (DuplicateWorldReflections::desired_resolution.x > 1920) DuplicateWorldReflections::desired_resolution = uint2(1920, static_cast<uint32_t>(DuplicateWorldReflections::desired_resolution.y * (1920.f / DuplicateWorldReflections::desired_resolution.x)));
            UserConfigSet(DuplicateWorldReflections::reshadesave_desired_resolution_x, DuplicateWorldReflections::desired_resolution.x);
            UserConfigSet(DuplicateWorldReflections::reshadesave_desired_resolution_y, DuplicateWorldReflections::desired_resolution.y);

            DuplicateWorldReflections::desired_msaa = reflections_msaa;
            UserConfigSet(DuplicateWorldReflections::reshadesave_desired_msaa, DuplicateWorldReflections::desired_msaa);

            SpotLightShadows::enabled = spotlights_enabled;
            UserConfigSet(SpotLightShadows::reshadesave_enabled, SpotLightShadows::enabled);

            DepthOfField::enabled = dof_enabled;
            UserConfigSet(DepthOfField::reshadesave_enabled, DepthOfField::enabled);

            PictureInPicture::enabled = pip_enabled;
            UserConfigSet(PictureInPicture::reshadesave_enabled, PictureInPicture::enabled);

            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_HDRTONEMAPONSDR, tonemap);

            ExactResolution::inner_res_mul = exact_resolution_mul;
            UserConfigSet(ExactResolution::reshadesave_inner_res_mul_x, ExactResolution::inner_res_mul.x);
            UserConfigSet(ExactResolution::reshadesave_inner_res_mul_y, ExactResolution::inner_res_mul.y);
         }
      };

      void ApplyOn()
      {
         UserPreset preset = {};
         preset.Apply();
      }

      void ApplyOff()
      {
         UserPreset preset = {};
         preset.ao_enabled = false;
         // preset.ao_slice = 1;
         // preset.ao_halfres = true;
         preset.sss_enabled = false;
         preset.shadows_baseres = 0;
         preset.bloom_neutral = 0;
         preset.bloom_hq = false;
         // preset.aa_mode = AntiAliasing::Vanilla;
         preset.aa_msaa = 0;
         preset.aa_ssaafilter = 0;
         preset.reflections_enabled = false;
         // preset.reflections_ratio = 0.5f;
         // preset.reflections_msaa = 0;
         preset.spotlights_enabled = false;
         preset.dof_enabled = DepthOfField::Vanilla;
         preset.pip_enabled = PictureInPicture::Off;
         preset.tonemap = false;
         preset.Apply();
      }

      void ApplyOnHigh()
      {
         UserPreset preset = {};
         //preset.ao_halfres = false;
         //preset.ao_slice++;
         preset.shadows_baseres++;
         preset.aa_mode = AntiAliasing::SMAA;
         preset.aa_msaa++;
         preset.reflections_msaa++;
         preset.Apply();
      }
      

      void ApplySSAAHigh(int ssaa_mode)
      {
         UserPreset preset = {};
         //preset.ao_slice++;
         preset.shadows_baseres++;
         preset.aa_mode = AntiAliasing::DLAA;
         // preset.aa_msaa++;
         preset.reflections_msaa++;

         switch (ssaa_mode)
         {
            case 0: // 1x2
               preset.aa_ssaafilter = 3;
               preset.exact_resolution_mul = {1, 2};
               break;
            case 1: // 2x1
               preset.aa_ssaafilter = 4;
               preset.exact_resolution_mul = {2, 1};
               break;
            case 2: // 2x2
               preset.aa_ssaafilter = 2;
               preset.exact_resolution_mul = {2, 2};
               break;
         }
         preset.Apply();
      }
   }

   namespace PS4
   {
      void Apply(bool enable)
      {
         ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_HDTVREC709, enable);
         ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_PS4BLUR, enable);
      }
   }

   namespace HDR
   {
      void Apply(float stops, float scene_pw)
      {
         int peak = Nits::GetPeak(stops, scene_pw);

         cb_luma_global_settings.ScenePeakWhite = peak;
         UserConfigSet("ScenePeakWhite", cb_luma_global_settings.ScenePeakWhite);

         cb_luma_global_settings.ScenePaperWhite = scene_pw;
         UserConfigSet("ScenePaperWhite", cb_luma_global_settings.ScenePaperWhite);
         
         cb_luma_global_settings.UIPaperWhite = scene_pw;
         UserConfigSet("UIPaperWhite", cb_luma_global_settings.UIPaperWhite);

         SeparateUIBrightness::brightness_game = scene_pw;
         UserConfigSet(SeparateUIBrightness::reshadesave_game, scene_pw);
      }
   }
}

namespace ImGuiStyleHandler 
{
   void Apply()
   {
      // Font (merge ahh idk)
      ImGuiIO& io = ImGui::GetIO();
      ImFontAtlas* atlas = io.Fonts;
      if (!atlas || atlas->Locked || atlas->Fonts.empty())
      {
         Luma::Utils::Log::Error("ImGuiStyleHandler: failed merge font.");
      }
      else
      {
         ImFont* old_font = io.FontDefault ? io.FontDefault : atlas->Fonts[0];
         static const ImWchar non_ascii[] = { 0x7F, IM_UNICODE_CODEPOINT_MAX, 0 };
         ImFontConfig config;
         config.GlyphExcludeRanges = non_ascii;
         ImFont* new_font = atlas->AddFontFromMemoryCompressedTTF(NotoSansTTF, sizeof(NotoSansTTF), 15.f, &config);

         bool merged = true;
         const int source_count = old_font->Sources.Size;
         for (int i = 0; i < source_count; i++)
         {
            ImFontConfig source = *old_font->Sources[i];
            source.MergeMode = true;
            source.DstFont = new_font;
            source.FontDataOwnedByAtlas = false;
            source.FontLoaderData = nullptr;
            if (!atlas->AddFont(&source))
            {
               merged = false;
               break;
            }
         }
         if (merged) io.FontDefault = new_font;
      }

      // "MESSAGE FROM DEAR IMGUI"
      io.ConfigDebugHighlightIdConflicts = DEVELOPMENT;

      // Cursor
      io.MouseDrawCursor = !UserSettingsMisc::imgui_hide_cursor;

      // Style https://github.com/ocornut/imgui/issues/707
      ImGuiStyle& style = ImGui::GetStyle();
      ASSERT(style.Colors != nullptr);
      ImVec4* colors = style.Colors;

      // --- 1. Sizing and Spacing (Modern & Tight) ---
      style.WindowPadding = ImVec2(8.0f, 8.0f);
      style.FramePadding = ImVec2(5.0f, 3.0f);
      style.CellPadding = ImVec2(6.0f, 4.0f);
      style.ItemSpacing = ImVec2(6.0f, 4.0f);
      style.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
      style.ScrollbarSize = 13.0f;
      style.GrabMinSize = 10.0f;

      // --- 2. Borders & Rounding ---
      style.WindowBorderSize = 1.0f;
      style.ChildBorderSize = 1.0f;
      style.PopupBorderSize = 1.0f;
      style.FrameBorderSize = 1.0f;

      style.WindowRounding = 4.0f;
      style.ChildRounding = 3.0f;
      style.FrameRounding = 3.0f;
      style.PopupRounding = 3.0f;
      style.ScrollbarRounding = 9.0f;
      style.GrabRounding = 3.0f;
      style.TabRounding = 3.0f;

      // --- 3. Color Palette ---

      // Text
      colors[ImGuiCol_Text] = ImVec4(0.90f, 0.93f, 0.97f, 1.00f);
      colors[ImGuiCol_TextDisabled] = ImVec4(0.40f, 0.50f, 0.65f, 1.00f);

      // Backgrounds
      colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.09f, 0.12f, 1.00f); // Deep midnight
      colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.12f, 0.16f, 1.00f);
      colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.09f, 0.12f, 0.95f);

      // Borders
      colors[ImGuiCol_Border] = ImVec4(0.15f, 0.25f, 0.35f, 0.70f);
      colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

      // Frames (Inputs, Checkboxes, etc.)
      colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.18f, 0.26f, 1.00f);
      colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.28f, 0.40f, 1.00f);
      colors[ImGuiCol_FrameBgActive] = ImVec4(0.25f, 0.38f, 0.55f, 1.00f);

      // Title Bars
      colors[ImGuiCol_TitleBg] = ImVec4(0.09f, 0.12f, 0.18f, 1.00f);
      colors[ImGuiCol_TitleBgActive] = ImVec4(0.14f, 0.22f, 0.35f, 1.00f);
      colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.05f, 0.08f, 0.12f, 1.00f);

      // Menus
      colors[ImGuiCol_MenuBarBg] = ImVec4(0.12f, 0.16f, 0.22f, 1.00f);

      // Scrollbars
      colors[ImGuiCol_ScrollbarBg] = ImVec4(0.06f, 0.08f, 0.11f, 1.00f);
      colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.20f, 0.32f, 0.48f, 1.00f);
      colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.28f, 0.42f, 0.60f, 1.00f);
      colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.35f, 0.50f, 0.75f, 1.00f);

      // Interactables
      colors[ImGuiCol_CheckMark] = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
      colors[ImGuiCol_SliderGrab] = ImVec4(0.30f, 0.55f, 0.85f, 1.00f);
      colors[ImGuiCol_SliderGrabActive] = ImVec4(0.45f, 0.75f, 1.00f, 1.00f);
      colors[ImGuiCol_Button] = ImVec4(0.18f, 0.35f, 0.55f, 1.00f);
      colors[ImGuiCol_ButtonHovered] = ImVec4(0.25f, 0.48f, 0.75f, 1.00f);
      colors[ImGuiCol_ButtonActive] = ImVec4(0.35f, 0.60f, 0.90f, 1.00f);
      colors[ImGuiCol_Header] = ImVec4(0.18f, 0.35f, 0.55f, 1.00f);
      colors[ImGuiCol_HeaderHovered] = ImVec4(0.25f, 0.48f, 0.75f, 1.00f);
      colors[ImGuiCol_HeaderActive] = ImVec4(0.35f, 0.60f, 0.90f, 1.00f);

      // Tabs
      colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.20f, 0.32f, 1.00f);
      colors[ImGuiCol_TabHovered] = ImVec4(0.25f, 0.45f, 0.70f, 1.00f);
      colors[ImGuiCol_TabSelected] = ImVec4(0.18f, 0.35f, 0.55f, 1.00f);
      colors[ImGuiCol_TabDimmed] = ImVec4(0.08f, 0.12f, 0.18f, 1.00f);
      colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.12f, 0.20f, 0.32f, 1.00f);

      // Tables
      colors[ImGuiCol_TableHeaderBg] = ImVec4(0.15f, 0.25f, 0.40f, 1.00f);
      colors[ImGuiCol_TableBorderStrong] = ImVec4(0.20f, 0.35f, 0.55f, 1.00f);
      colors[ImGuiCol_TableBorderLight] = ImVec4(0.15f, 0.25f, 0.40f, 1.00f);
      colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.05f);

      // Misc
      colors[ImGuiCol_TextSelectedBg] = ImVec4(0.30f, 0.55f, 0.85f, 0.40f);
      colors[ImGuiCol_DragDropTarget] = ImVec4(0.50f, 0.80f, 1.00f, 0.90f);
      colors[ImGuiCol_NavHighlight] = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
      colors[ImGuiCol_PlotHistogram] = Color_ButtonAltPurple();

#ifdef IMGUI_HAS_DOCK
      colors[ImGuiCol_DockingPreview] = ImVec4(0.25f, 0.50f, 0.80f, 0.50f);
      colors[ImGuiCol_DockingEmptyBg] = ImVec4(0.07f, 0.09f, 0.12f, 1.00f);
#endif
   }

   void OnImGui() 
   {
      static bool done = false;
      [[unlikely]] if (!done)
      {
         done = true;
         Apply();
      }
   }
}

void ResetAllGraphicsStates(bool is_resolution_changed)
{
   // event
   RenderTracker::OnInitSwapchain();
   MSAA::OnInitSwapchain();
   SeparableUI::OnInitSwapchain(is_resolution_changed);
   XeGTAO::OnInitSwapchain(is_resolution_changed);
   SSS::HardReset();
   Bloom::HardReset();
   SpotLightShadows::HardReset();
   AntiAliasing::HardReset();
   DepthOfField::HardReset();
   PS4Blur::HardReset();
#if DEVELOPMENT
   LUTBuilderScan::OnInitSwapchain();
#endif
   ShadowMap::HardReset();
   DuplicateWorldReflections::HardReset();
   PictureInPicture::OnInitSwapchain();
}
} // unnamed namespace

class ProjectDivaMegaMix final : public Game
{
public:
   void OnInit(bool async) override
   {
      // log
      LogMessage(3, "OnInit()");
      
      // ShaderDefines
      ShaderDefineInfo::OnInit();
      if (!DEVELOPMENT) ShaderDefineInfo::Set(DEVELOPMENT_HASH, false);

      // cb
      luma_settings_cbuffer_index = 13;
      luma_data_cbuffer_index = 12;

      // event
      OutputHandling::OnInit();
      ShaderHashesLists::OnInit();
      SSAA::OnInit();
      XeGTAO::OnInit();
      SSS::OnInit();
      Bloom::OnInit();
      AntiAliasing::OnInit();
      LUTBuilderGPU::OnInit();
      ShadowMap::OnInit();
      DuplicateWorldReflections::OnInit();
      DepthOfField::OnInit();
      MSAA::OnInit();
      SpotLightShadows::OnInit();
      
      // GameSettings default
      default_luma_global_game_settings.BloomStrength = cb_luma_global_settings.GameSettings.BloomStrength = 1.f;
      default_luma_global_game_settings.BloomStrengths = cb_luma_global_settings.GameSettings.BloomStrengths = float4(1.f, 1.f, 1.f, 1.f);
      default_luma_global_game_settings.PerChannelLuminanceReductionEmulateStrength = cb_luma_global_settings.GameSettings.PerChannelLuminanceReductionEmulateStrength = 0.25f;
      
      default_luma_global_game_settings.GammaCorrection22PaperWhite = cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite = PAPER_WHITE;
      default_luma_global_game_settings.GammaPerceptualChrominanceCorrect = cb_luma_global_settings.GameSettings.GammaPerceptualChrominanceCorrect = 0.25f;
      
      default_luma_global_game_settings.FakeBT2020Chroma = cb_luma_global_settings.GameSettings.FakeBT2020Chroma = 0.125f;
      default_luma_global_game_settings.FakeBT2020Luma = cb_luma_global_settings.GameSettings.FakeBT2020Luma = 0.125f;

      default_luma_global_game_settings.CGContrast = cb_luma_global_settings.GameSettings.CGContrast = 1.f;
      default_luma_global_game_settings.CGContrastMidGray = cb_luma_global_settings.GameSettings.CGContrastMidGray = 36.f;
      default_luma_global_game_settings.CGSaturation = cb_luma_global_settings.GameSettings.CGSaturation = 1.0275f;
      default_luma_global_game_settings.CGHighlightsStrength = cb_luma_global_settings.GameSettings.CGHighlightsStrength = 1.f;
      default_luma_global_game_settings.CGHighlightsMidGray = cb_luma_global_settings.GameSettings.CGHighlightsMidGray = 36.f;
      default_luma_global_game_settings.CGShadowsStrength = cb_luma_global_settings.GameSettings.CGShadowsStrength = 1.f;
      default_luma_global_game_settings.CGShadowsMidGray = cb_luma_global_settings.GameSettings.CGShadowsMidGray = 36.f;
      
      default_luma_global_game_settings.XeGTAOFinalPower = cb_luma_global_settings.GameSettings.XeGTAOFinalPower = 1.f;
      
      default_luma_global_game_settings.SSSRadius = cb_luma_global_settings.GameSettings.SSSRadius = 1.f;
      default_luma_global_game_settings.SSSEyeDodge = cb_luma_global_settings.GameSettings.SSSEyeDodge = 0.5f;
      default_luma_global_game_settings.SkinSpecular = cb_luma_global_settings.GameSettings.SkinSpecular = 1.f;
      default_luma_global_game_settings.SkinSpecularNPRWithSSS = cb_luma_global_settings.GameSettings.SkinSpecularNPRWithSSS = 1.f;

      default_luma_global_game_settings.FrameBlendRatio = cb_luma_global_settings.GameSettings.FrameBlendRatio = 0.33f;

      default_luma_global_game_settings.NPRContourStrength = cb_luma_global_settings.GameSettings.NPRContourStrength = 1.0f;
      default_luma_global_game_settings.NPRContourRadius = cb_luma_global_settings.GameSettings.NPRContourRadius = 1.0f;
      
      default_luma_global_game_settings.RCAS = cb_luma_global_settings.GameSettings.RCAS = 0.0f;
      
      default_luma_global_game_settings.UITransparency = cb_luma_global_settings.GameSettings.UITransparency = 1.0f;

#if DEVELOPMENT
      // debug_draw_options edit
      Trace::debug_draw_options = Trace::debug_draw_options & ~(uint)Trace::DebugDrawTextureOptionsMask::Tonemap;
#endif

#if DAV_CORE == 1 // always show Brightness sliders
      // Display Composition is only useful for Frame Capture
      force_disable_display_composition = !DEVELOPMENT || !OutputHandling::IsSCRGB();
#endif
   }
   
   void OnCreateDevice(ID3D11Device* native_device, DeviceData& device_data) override
   {
      // log
      LogMessage(3, "OnCreateDevice()");
   }

   void LogSwapchainDesc(DXGI_SWAP_CHAIN_DESC& desc) 
   {
      // log EVERYTHING of DESC
      ASSERT(desc.BufferDesc.Format == DXGI_FORMAT_R8G8B8A8_UNORM || desc.BufferDesc.Format == DXGI_FORMAT_R10G10B10A2_UNORM || desc.BufferDesc.Format == DXGI_FORMAT_R16G16B16A16_FLOAT);
      LogMessage(3, std::format("BufferDesc Width {}, Height {}, RefreshRate {}/{}hz, Format {}, ScanlineOrdering {}, Scaling {}", (int)desc.BufferDesc.Width, (int)desc.BufferDesc.Height, (int)desc.BufferDesc.RefreshRate.Numerator, (int)desc.BufferDesc.RefreshRate.Denominator, (int)desc.BufferDesc.Format, (int)desc.BufferDesc.ScanlineOrdering, (int)desc.BufferDesc.Scaling).c_str());
      bool usage_shader_input = (desc.BufferUsage & DXGI_USAGE_SHADER_INPUT) != 0;
      bool usage_render_target_output = (desc.BufferUsage & DXGI_USAGE_RENDER_TARGET_OUTPUT) != 0;
      bool usage_back_buffer = (desc.BufferUsage & DXGI_USAGE_BACK_BUFFER) != 0;
      bool usage_shared = (desc.BufferUsage & DXGI_USAGE_SHARED) != 0;
      bool usage_read_only = (desc.BufferUsage & DXGI_USAGE_READ_ONLY) != 0;
      bool usage_discard_on_present = (desc.BufferUsage & DXGI_USAGE_DISCARD_ON_PRESENT) != 0;
      bool usage_unordered_access = (desc.BufferUsage & DXGI_USAGE_UNORDERED_ACCESS) != 0;
      LogMessage(3, std::format("BufferUsage ShaderInput {}, RenderTargetOutput {}, BackBuffer {}, Shared {}, ReadOnly {}, DiscardOnPresent {}, UnorderedAccess {}", usage_shader_input, usage_render_target_output, usage_back_buffer, usage_shared, usage_read_only, usage_discard_on_present, usage_unordered_access).c_str());
      LogMessage(3, std::format("BufferCount {}", desc.BufferCount).c_str());
      LogMessage(3, std::format("OutputWindow {}, Windowed {}", (void*)desc.OutputWindow, desc.Windowed).c_str());
      auto SwapEffectToString = [](DXGI_SWAP_EFFECT swap_effect) -> std::string
      {
         switch (swap_effect)
         {
         case DXGI_SWAP_EFFECT_DISCARD:
            return "DISCARD";
         case DXGI_SWAP_EFFECT_SEQUENTIAL:
            return "SEQUENTIAL";
         case DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL:
            return "FLIP_SEQUENTIAL";
         case DXGI_SWAP_EFFECT_FLIP_DISCARD:
            return "FLIP_DISCARD";
         default:
            return std::format("UNKNOWN ({})", (int)swap_effect);
         }
      };
      LogMessage(3, std::format("SwapEffect {}", SwapEffectToString(desc.SwapEffect)).c_str());
      bool flag_nonprerotated = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_NONPREROTATED) != 0;
      bool flag_allow_mode_switch = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH) != 0;
      bool flag_gdi_compatible = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_GDI_COMPATIBLE) != 0;
      bool flag_restricted_content = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT) != 0;
      bool flag_restrict_shared_resource_driver = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_RESTRICT_SHARED_RESOURCE_DRIVER) != 0;
      bool flag_display_only = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY) != 0;
      bool flag_frame_latency_waitable_object = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT) != 0;
      bool flag_foreground_layer = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER) != 0;
      bool flag_fullscreen_video = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_FULLSCREEN_VIDEO) != 0;
      bool flag_yuv_video = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_YUV_VIDEO) != 0;
      bool flag_hw_protected = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED) != 0;
      bool flag_allow_tearing = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING) != 0;
      bool flag_restricted_to_all_holographic_displays = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_RESTRICTED_TO_ALL_HOLOGRAPHIC_DISPLAYS) != 0;
      bool flag_use_default_color_space = (desc.Flags & DXGI_SWAP_CHAIN_FLAG_USE_DEFAULT_COLOR_SPACE) != 0;
      LogMessage(3, std::format("Flags NonPrerotated {}, AllowModeSwitch {}, GDICompatible {}, RestrictedContent {}, RestrictSharedResourceDriver {}, DisplayOnly {}, FrameLatencyWaitableObject {}, ForegroundLayer {}, FullscreenVideo {}, YUVVideo {}, HWProtected {}, AllowTearing {}, RestrictedToAllHolographicDisplays {}, UseDefaultColorSpace {}", flag_nonprerotated, flag_allow_mode_switch, flag_gdi_compatible, flag_restricted_content, flag_restrict_shared_resource_driver, flag_display_only, flag_frame_latency_waitable_object, flag_foreground_layer, flag_fullscreen_video, flag_yuv_video, flag_hw_protected, flag_allow_tearing, flag_restricted_to_all_holographic_displays, flag_use_default_color_space).c_str());
   }

   void PreCreateSwapChain(DXGI_SWAP_CHAIN_DESC& desc) override
   {
      // log
      LogMessage(3, "PreCreateSwapChain() (before Luma modifies)");
      LogSwapchainDesc(desc);
   }

   void OnInitSwapchain(IDXGISwapChain* swapchain) override
   {
      // log
      LogMessage(3, "OnInitSwapchain()");
      
      auto& device_data = *GetSwapchainData(swapchain)->device_data;

      // DESC
      DXGI_SWAP_CHAIN_DESC desc = {};
      auto hr = swapchain->GetDesc(&desc); ASSERT(SUCCEEDED(hr));
      LogSwapchainDesc(desc);

      // refresh rate
      ComPtr<IDXGIOutput> output;
      DXGI_MODE_DESC output_closest;
      if (SUCCEEDED(swapchain->GetContainingOutput(output.put())) && SUCCEEDED(output.get()->FindClosestMatchingMode(&desc.BufferDesc, &output_closest, nullptr)))
      {
         SwapchainInfo::refresh_rate = (float)output_closest.RefreshRate.Numerator / (float)output_closest.RefreshRate.Denominator;
      }

      // resolution changed?
      static uint2 last_size = {};
      uint2 size = uint2(device_data.output_resolution.x, device_data.output_resolution.y);
      bool is_resolution_changed = size != last_size;

      // log
      if (is_resolution_changed) LogMessage(3, std::format("OnInitSwapchain(): resolution changed to {}x{} {}hz", device_data.output_resolution.x, device_data.output_resolution.y, SwapchainInfo::refresh_rate).c_str());

      // event
      Installation::OnInitSwapchain(SwapchainInfo::change_count);
      ResetAllGraphicsStates(is_resolution_changed);
      HighFPS::OnInitSwapchain(SwapchainInfo::change_count);

      // ++
      SwapchainInfo::change_count++;
   }

   bool PreClearRenderTargetView(ID3D11DeviceContext* context, ID3D11RenderTargetView* view, const FLOAT color[4]) override
   {
      return RenderTracker::PreClearRenderTargetViewMegaMix(context, view, color);
   }

   bool PreCopyResource(ID3D11DeviceContext* context, ID3D11Resource* destination, ID3D11Resource* source) override
   {
      return RenderTracker::PreCopyResourceMegaMix(context, destination, source);
   }
   
   DrawOrDispatchOverrideType OnDrawOrDispatch(ID3D11Device* native_device, ID3D11DeviceContext* native_device_context, CommandListData& cmd_list_data, DeviceData& device_data, ShaderStages stages, const ShaderHashesList<OneShaderPerPipeline>& original_shader_hashes, bool is_custom_pass, bool& updated_cbuffers, std::function<void()>* original_draw_dispatch_func) override
   {
      // original shaders
      auto vs = original_shader_hashes.vertex_shaders[0];
      auto ps = original_shader_hashes.pixel_shaders[0];
      auto cs = original_shader_hashes.compute_shaders[0]; // should always be 0
      ShaderHashesLists::OnDrawOrDispatch(native_device, native_device_context, cmd_list_data, device_data, vs, ps, cs);

      // RenderTracker
      RenderTracker::OnDrawOrDispatchEarly(native_device, native_device_context, cmd_list_data, device_data, ps);

      //// HighFPS
      //if (RenderTracker::draw_index == 0) HighFPS::Tracking::OnFirstDrawImmediateContext();

      // Camera
      Camera::OnDrawOrDispatchEarly(native_device, native_device_context, cmd_list_data, device_data, ps);

      auto IsDrawFinal = [&]() -> bool { return ps == ShaderHashesLists::Final /*|| ps == ShaderHashesLists::FinalMagnify*/ /*|| SSAA::IsFinalDrawing(native_device, native_device_context, cmd_list_data, device_data, ps)*/; };

      // is_skip_until_ui // TODO: use rndr draw mode instead
      [[unlikely]] if (UserSettingsMisc::is_skip_until_ui && RenderTracker::HasAllOriginalResources())
      {
         // detect final
         if (!TonemapInfo::GetDrawnFinal(cb_luma_global_settings.GameSettings.TonemapInfo))
         {
            if (IsDrawFinal())
            {
               // drawn final
               cb_luma_global_settings.GameSettings.TonemapInfo = TonemapInfo::SetDrawnFinalTrue(cb_luma_global_settings.GameSettings.TonemapInfo);
               device_data.has_drawn_main_post_processing = true;

               // clear ui color
               constexpr float clear_color[4] = { 0.f, 0.f, 0.f, 1.f };
               ComPtr<ID3D11RenderTargetView> rtv;
               native_device_context->OMGetRenderTargets(1, rtv.put(), nullptr);
               native_device_context->ClearRenderTargetView(rtv.get(), clear_color);
            }

            return DrawOrDispatchOverrideType::Skip;
         }
      }

      // LUTBuilderScan
#if DEVELOPMENT
      LUTBuilderScan::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
#endif

      // Swapchain ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

      OutputHandling::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);

      // SpotLightShadows ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

      SpotLightShadows::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);

      // MSAA ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

      MSAA::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);

      // XeGTAO ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

      XeGTAO::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps, vs);

      // ShadowMap ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = ShadowMap::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // SSS ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = SSS::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // DuplicateWorldReflections ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = DuplicateWorldReflections::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // Bloom ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = Bloom::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // AutoExposureFix ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = AutoExposureFix::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // Depth of Field /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = DepthOfField::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // Picture in Picture /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = PictureInPicture::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // TONEMAP UBER //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      if (!TonemapInfo::GetDrawnFinal(cb_luma_global_settings.GameSettings.TonemapInfo) && //if final drawn, no tonemap possible
         !TonemapInfo::GetDrawnTonemap(cb_luma_global_settings.GameSettings.TonemapInfo))
      {
         // get
         int ti = cb_luma_global_settings.GameSettings.TonemapInfo;

         // set?
         auto it = ShaderHashesLists::Tonemaps.find(ps); // we can detect vs 0x2DA54FCE if we dont care for info
         if (it != ShaderHashesLists::Tonemaps.end())
         {
            ti = TonemapInfo::SetIndexAndDrawnTonemapTrue(ti, it->second);
            
            cb_luma_global_settings.GameSettings.TonemapInfo = ti;

            // event
            RenderTracker::OnTonemapDraw(native_device, native_device_context, cmd_list_data, device_data);
            Bloom::OnTonemapDraw(native_device, native_device_context, cmd_list_data, device_data);
            SpotLightShadows::OnTonemapDraw(native_device, native_device_context, cmd_list_data, device_data);
            DepthOfField::OnTonemapAndFinalDraw();
            MSAA::OnTonemapAndFinalDraw();
            PictureInPicture::OnTonemapDraw();
#if DEVELOPMENT
            LUTBuilderScan::OnTonemapDraw(native_device, native_device_context, cmd_list_data, device_data);
#endif
            LUTBuilderGPU::OnTonemapDraw(native_device, native_device_context, cmd_list_data, device_data);
            
            return DrawOrDispatchOverrideType::None;
         }
      }

      // AA ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      {
         auto r = AntiAliasing::OnDrawOrDispatchOverride(native_device, native_device_context, cmd_list_data, device_data, ps);
         if (r != DrawOrDispatchOverrideType::None) return r;
      }
      // FINAL /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      
      if (!TonemapInfo::GetDrawnFinal(cb_luma_global_settings.GameSettings.TonemapInfo) && IsDrawFinal())
      {
         // drawn
         cb_luma_global_settings.GameSettings.TonemapInfo = TonemapInfo::SetDrawnFinalTrue(cb_luma_global_settings.GameSettings.TonemapInfo);
         device_data.has_drawn_main_post_processing = true;
         
         // event
         SSAA::OnDrawFinal(native_device, native_device_context, cmd_list_data, device_data); // can replace PS
         auto ps4blur_rtv = PS4Blur::OnDrawFinal(native_device, native_device_context, cmd_list_data, device_data); // can replace SRV1 (RTV1 & Viewport resolved below)
         auto sepui_rtv = SeparableUI::OnDrawFinal(native_device, native_device_context, cmd_list_data, device_data); // (RTV2 & Viewports resolved below)
         DepthOfField::OnTonemapAndFinalDraw();
         MSAA::OnTonemapAndFinalDraw();
         PictureInPicture::OnFinalDraw();
         AntiAliasing::OnDrawFinal(native_device, native_device_context, cmd_list_data, device_data); // can replace SRV0

         // 0-3 RTVs & Viewports
         if (ps4blur_rtv != nullptr || sepui_rtv != nullptr)
         {
            ComPtr<ID3D11RenderTargetView> rtv0;
            ComPtr<ID3D11DepthStencilView> dsv;
            native_device_context->OMGetRenderTargets(1, rtv0.put(), dsv.put());
         
            std::array<ID3D11RenderTargetView*, 3> rtvs = { rtv0.get(), ps4blur_rtv, sepui_rtv };
            native_device_context->OMSetRenderTargets(rtvs.size(), rtvs.data(), dsv.get());

            D3D11_VIEWPORT vp0;
            vp0.Width  = static_cast<float>(RenderTracker::res_main_ui_size.x);
            vp0.Height = static_cast<float>(RenderTracker::res_main_ui_size.y);
            vp0.MinDepth = 0.f;
            vp0.MaxDepth = 1.f;
            vp0.TopLeftX = 0.f;
            vp0.TopLeftY = 0.f;
            native_device_context->RSSetViewports(1, &vp0);
         }

         return DrawOrDispatchOverrideType::None;
      }

      // SeparableUI /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

      SeparableUI::OnDrawOrDispatch(native_device, native_device_context, cmd_list_data, device_data, ps);
      
      // UI /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

      // //Mov // TODO: save this for next frame so we can turn off stuff like XeGTAO to not waste performance
      // if (TonemapInfo::GetDrawnFinal(cb_luma_global_settings.GameSettings.TonemapInfo) &&
      //    ps == ShaderHashesLists::Mov/*original_shader_hashes.Contains(ShaderHashesLists::Mov)*/)
      // {
      //    //flag
      //    cb_luma_global_settings.GameSettings.TonemapInfo = TonemapInfo::SetIsFMVTrue(cb_luma_global_settings.GameSettings.TonemapInfo);
      //
      //    return DrawOrDispatchOverrideType::None;
      // }

      // TO SWAPCHAIN /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      
      if (TonemapInfo::GetDrawnFinal(cb_luma_global_settings.GameSettings.TonemapInfo) &&
         !RenderTracker::is_drawn_to_swapchain &&
         ps == ShaderHashesLists::ToSwapchain)
      {
         // RenderTracker
         RenderTracker::is_drawn_to_swapchain = true;
         RenderTracker::OnDrawToSwapchain(native_device, native_device_context, cmd_list_data, device_data);

         // event
         SeparableUI::OnDrawToSwapchain(native_device, native_device_context, cmd_list_data, device_data); // can replace SRV0-1
         
         return DrawOrDispatchOverrideType::None;
      }

      // EXTRA /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
      
      // UI
      if (TonemapInfo::GetDrawnFinal(cb_luma_global_settings.GameSettings.TonemapInfo) &&
         !RenderTracker::is_drawn_to_swapchain &&
         ps != ShaderHashesLists::Mov)
      {
         // skip IsUI
         if (!UserSettingsMisc::is_draw_game_ui) return DrawOrDispatchOverrideType::Skip;

         // skip SpritesText
         if (ps == ShaderHashesLists::UISpritesText)
         {
            if (UserSettingsMisc::draw_game_ui_text == 0) return DrawOrDispatchOverrideType::Skip; 
            else if (UserSettingsMisc::draw_game_ui_text == 2 && MemoryHack::IsPausedInPV()) return DrawOrDispatchOverrideType::Skip;
         }
      }
      
      return DrawOrDispatchOverrideType::None;
   }

   void PrePresent(IDXGISwapChain* swapchain) override
   {
      HighFPS::PrePresent();
   }

   void PostPresent(IDXGISwapChain* swapchain) override
   {
      HighFPS::PostPresent();
   }

   void OnPresent(ID3D11Device* native_device, DeviceData& device_data)
   {
      // event
      PVTracker::OnPresent();
      RenderTracker::OnPresent();
      Camera::OnPresent();
      MSAA::OnPresent();
      CachedCB::OnPresent(); 
      ProgressBar::OnPresent();
      SeparateUIBrightness::OnPresent();
      SSAA::OnPresent();
      SeparableUI::OnPresent();
      XeGTAO::OnPresent();
      SSS::OnPresent();
      Bloom::OnPresent();
      SpotLightShadows::OnPresent();
      AntiAliasing::OnPresent();
      DepthOfField::OnPresent();
      LUTBuilderGPU::OnPresent();
      ShadowMap::OnPresent();
      DuplicateWorldReflections::OnPresent();
      PictureInPicture::OnPresent();
      DrawModeHandler::OnPresent(device_data);
      // TimerTimestamp::OnPresent();

      // reset TonemapInfo
      TonemapInfo::tonemapinfo_prev = cb_luma_global_settings.GameSettings.TonemapInfo;
      cb_luma_global_settings.GameSettings.TonemapInfo = TonemapInfo::GetDefaultReset();
      device_data.has_drawn_main_post_processing = false;

      // late to allow limiter to be as close to Present() as possible
      HighFPS::OnPresent(native_device, device_data);
   }

   void LoadConfigs() override
   {
      // log
      LogMessage(3, "LoadConfigs()");

      // try force 400 nits
      if (!UserConfigGet("ScenePeakWhite", cb_luma_global_settings.ScenePeakWhite))
         cb_luma_global_settings.ScenePeakWhite = PAPER_WHITE;

      if (!UserConfigGet("ScenePaperWhite", cb_luma_global_settings.ScenePaperWhite))
         cb_luma_global_settings.ScenePaperWhite = PAPER_WHITE;

      if (!UserConfigGet("UIPaperWhite", cb_luma_global_settings.UIPaperWhite))
         cb_luma_global_settings.UIPaperWhite = PAPER_WHITE;
      
      // cb
      UserConfigGet("BloomStrength", cb_luma_global_settings.GameSettings.BloomStrength);
      UserConfigGet("BloomStrengthsX", cb_luma_global_settings.GameSettings.BloomStrengths.x);
      UserConfigGet("BloomStrengthsY", cb_luma_global_settings.GameSettings.BloomStrengths.y);
      UserConfigGet("BloomStrengthsZ", cb_luma_global_settings.GameSettings.BloomStrengths.z);
      UserConfigGet("BloomStrengthsW", cb_luma_global_settings.GameSettings.BloomStrengths.w);
      UserConfigGet("PerChannelLuminanceReductionEmulateStrength", cb_luma_global_settings.GameSettings.PerChannelLuminanceReductionEmulateStrength);
      
      UserConfigGet("GammaCorrection22PaperWhite", cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite);
      UserConfigGet("GammaPerceptualChrominanceCorrect", cb_luma_global_settings.GameSettings.GammaPerceptualChrominanceCorrect);
      
      UserConfigGet("FakeBT2020Chroma", cb_luma_global_settings.GameSettings.FakeBT2020Chroma);
      UserConfigGet("FakeBT2020Luma", cb_luma_global_settings.GameSettings.FakeBT2020Luma);

      UserConfigGet("CGContrast", cb_luma_global_settings.GameSettings.CGContrast);
      UserConfigGet("CGContrastMidGray", cb_luma_global_settings.GameSettings.CGContrastMidGray);
      UserConfigGet("CGSaturation", cb_luma_global_settings.GameSettings.CGSaturation);
      UserConfigGet("CGHighlightsStrength", cb_luma_global_settings.GameSettings.CGHighlightsStrength);
      UserConfigGet("CGHighlightsMidGray", cb_luma_global_settings.GameSettings.CGHighlightsMidGray);
      UserConfigGet("CGShadowsStrength", cb_luma_global_settings.GameSettings.CGShadowsStrength);
      UserConfigGet("CGShadowsMidGray", cb_luma_global_settings.GameSettings.CGShadowsMidGray);
      
      UserConfigGet("XeGTAOFinalPower", cb_luma_global_settings.GameSettings.XeGTAOFinalPower);
      
      UserConfigGet("SSSRadius", cb_luma_global_settings.GameSettings.SSSRadius);
      UserConfigGet("SSSEyeDodge", cb_luma_global_settings.GameSettings.SSSEyeDodge);
      UserConfigGet("SkinSpecular", cb_luma_global_settings.GameSettings.SkinSpecular);
      UserConfigGet("SkinSpecular", cb_luma_global_settings.GameSettings.SkinSpecularNPRWithSSS);
      
      UserConfigGet("FrameBlendRatio", cb_luma_global_settings.GameSettings.FrameBlendRatio);
      
      UserConfigGet("NPRContourStrength", cb_luma_global_settings.GameSettings.NPRContourStrength);
      UserConfigGet("NPRContourRadius", cb_luma_global_settings.GameSettings.NPRContourRadius);
      
      UserConfigGet("RCAS", cb_luma_global_settings.GameSettings.RCAS);
      
      UserConfigGet("IsUI", UserSettingsMisc::is_draw_game_ui);
      UserConfigGet("IsUIText", UserSettingsMisc::draw_game_ui_text);
      UserConfigGet("IsSkipUntilUI", UserSettingsMisc::is_skip_until_ui); 
      UserConfigGet("UITransparency", cb_luma_global_settings.GameSettings.UITransparency);

      UserConfigGet("UIIsAdvanced", UserSettingsMisc::imgui_show_advanced);
      UserConfigGet("UIIsReadmeDone", UserSettingsMisc::imgui_readme_done);
      UserConfigGet("UIHideCursor", UserSettingsMisc::imgui_hide_cursor);
      
      UserConfigGet("IsGammaCorrectionSyncPaperWhite", UserSettingsMisc::is_gamma_correction_sync_paper_white);
      if (UserSettingsMisc::is_gamma_correction_sync_paper_white) cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite = cb_luma_global_settings.ScenePaperWhite; // init sync

      // event
      Camera::OnLoad();
      HighFPS::OnLoad();
      AutoExposureFix::OnLoad();
      ProgressBar::OnLoad();
      SeparateUIBrightness::OnLoad();
      XeGTAO::OnLoad();
      SSS::OnLoad();
      Bloom::OnLoad();
      SpotLightShadows::OnLoad();
      AntiAliasing::OnLoad();
      SSAA::OnLoad();
      DepthOfField::OnLoad();
      ShadowMap::OnLoad();
      DuplicateWorldReflections::OnLoad();
      PictureInPicture::OnLoad();
      LUTBuilderGPU::OnLoad();
      DrawModeHandler::OnLoad();
      ExactResolution::OnLoad();
      CachedCB::OnLoad();

      // force open imgui
      if (!UserSettingsMisc::imgui_readme_done) Luma::Overlay::SetOpen(true);
   }

   void OnDisplayModeChanged() override
   {
      CachedCB::OnPresent(true);
   }

   void DrawImGuiSettings(DeviceData& device_data) override
   {
      ImGuiStyleHandler::OnImGui();

      bool is_disabled; //for Begin/EndDisabled();

      // CUSTOM_SDR sync
      bool is_sdr = cb_luma_global_settings.DisplayMode != DisplayModeType::HDR;
      if (!is_sdr && OutputHandling::IsSDR8bit()) // don't allow HDR if can't
      {
         cb_luma_global_settings.DisplayMode = DisplayModeType::SDR;
         is_sdr = true;
      }
      ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_SDR, is_sdr);

      // SWAPCHAIN_TEST_USER_PEAK
      {
         if (cb_luma_global_settings.DisplayMode != DisplayModeType::SDR) ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::SWAPCHAIN_TEST_USER_PEAK, "Test Display Peak", "3 rectangles within a bigger one.\n\nTo find display maximum, set to:\n- Left: Not Visible (2x Peak)\n- Middle: Barely Visible (1x Peak)\n- Right: Easily Visible (0.5x Peak)\n\nOtherwise, just don't let Middle fully disappear/clip!");
         else ShaderDefineInfo::Set(ShaderDefineInfo::SWAPCHAIN_TEST_USER_PEAK, 0); //force off in SDR
      }

      // ui_brightness_slider_enabled
#ifdef DAV_CORE
      ui_brightness_slider_enabled = is_sdr || !SeparateUIBrightness::enabled;
#endif

      // CUSTOM_SSS_EYEDODGE
      ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_SSS_EYEDODGE, SSS::enabled && cb_luma_global_settings.GameSettings.SSSEyeDodge > 0.f);

      // Default Built-in force
      ShaderDefineInfo::Set(POST_PROCESS_SPACE_TYPE_HASH, 1);
      ShaderDefineInfo::Set(EARLY_DISPLAY_ENCODING_HASH, 0);
      ShaderDefineInfo::Set(VANILLA_ENCODING_TYPE_HASH, 0);
      ShaderDefineInfo::Set(GAMMA_CORRECTION_TYPE_HASH, 0);
      ShaderDefineInfo::Set(UI_DRAW_TYPE_HASH, 2);

      if (Installation::DLLs::Misaki)
      {
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextRed());
         ImGui::BulletText("Misaki & Max Song Pack's post effects (SekaiPostEffects.dll) are currently not supported!");
         ImGui::PopStyleColor();
      }

      if (Installation::DLLs::HighFrameRate)
      {
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextRed());
         DrawBulletTextWrapped("High Frame Rate mod detected! Conflicting with \"FPS Limiter\"?");
         ImGui::PopStyleColor();
      }

      // Info
      if (UserSettingsMisc::imgui_show_advanced)
      {
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
         
         // Stops
         float stops = Nits::GetStopsCurrent();
         std::string label_hdr_stops_plural = stops > 1.f ? "s" : "";
         std::string label_hdr_stops_sign = stops > 0.f ? "+" : "";
         ImGui::BulletText(std::format("HDR Stop{} from Peak & Paper White: {}{:.2f}", label_hdr_stops_plural, label_hdr_stops_sign, stops).c_str());

         // OutputHandling
         auto output_mode = OutputHandling::IsHDR10() ? "HDR10 10-bit" : OutputHandling::IsSDR8bit() ? "SDR 8-bit" : "scRGB 16-bit";
         ImGui::BulletText("Output: %s (Display HDR Supported: %s) (Display HDR Enabled: %s)", output_mode, hdr_supported_display ? "true" : "false", hdr_enabled_display ? "true" : "false");
         ImGui::BulletText("Luma Display Composition: %s", force_disable_display_composition ? "false" : "true");

         // backbuffers
         ImGui::BulletText("Swapchain's Back Buffers: %d", device_data.back_buffers.size());

         // Render Resolution
         ASSERT_ONCE_MSG(RenderTracker::res_main_color_size.x == RenderTracker::res_main_depth_size.x && RenderTracker::res_main_color_size.y == RenderTracker::res_main_depth_size.y, "Color and Depth resolution mismatch!");
         ImGui::BulletText("Resolution: (Scene: %dx%d) -> (UI: %dx%d) -> (Output: %dx%d)",
            RenderTracker::res_main_color_size.x, RenderTracker::res_main_color_size.y,
            RenderTracker::res_main_ui_size.x, RenderTracker::res_main_ui_size.y,
            (uint)cb_luma_global_settings.SwapchainSize.x, (uint)cb_luma_global_settings.SwapchainSize.y);

         // device data shaders loaded
         ImGui::BulletText("Replacement Shaders: %d", CountFileClones(device_data));
        
         ImGui::PopStyleColor();
      }

      // Force SDR mode
      if (OutputHandling::IsSDR8bit())
      {
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
         ImGui::BulletText("Force 8-bit SDR Mode");
         ImGui::PopStyleColor();
      }
     
      if (!UserSettingsMisc::imgui_readme_done)
      {
         ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

         ImGui::TextColored(Color_TextHeader(GetPulseMultiplier(0.1f, 0.4f)), "[Thanks for downloading!]");

         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
         ImGui::Bullet(); ImGui::SameLine(); ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow(GetPulseMultiplier(0.15f, 0.2f))); ImGui::TextWrapped("INSERT"); ImGui::PopStyleColor(); ImGui::SameLine(); ImGui::TextWrapped("to toggle the Luma tab.");
         DrawBulletTextWrapped("The quickest setup is use Presets below.");
         DrawBulletTextWrapped("CTRL click a slider for keyboard input.");
         ImGui::PopStyleColor();

         ImGui::PushStyleColor(ImGuiCol_Button, Color_ButtonAltTeal());
         if (ImGui::Button("Dismiss"))
         {
            UserSettingsMisc::imgui_readme_done = true;
            UserConfigSet("UIIsReadmeDone", UserSettingsMisc::imgui_readme_done);
         }
         ImGui::PopStyleColor();
      }
      static bool presets_is_open_always = !UserSettingsMisc::imgui_readme_done;
      if (DrawCollapsingHeaderEnabledColored("Presets", false, presets_is_open_always))
      {
         DrawColoredSubHeader("Quality: Beyond vanilla.");

         static bool is_show_resolution_warning = false;
         if (ImGui::Button("Off")) UserPresets::Quality::ApplyOff(); ImGui::SameLine();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Disabled, like vanilla.");

         if (ImGui::Button("High")) UserPresets::Quality::ApplyOn(); ImGui::SameLine();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("New FXs are on, but probably unsatifactory.");

         ImGui::PushStyleColor(ImGuiCol_Button, Color_ButtonAltTeal());
         if (ImGui::Button("Extreme")) UserPresets::Quality::ApplyOnHigh(); ImGui::SameLine();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("My go-to, tested on 4k, with hard to spot issues.");
         ImGui::PopStyleColor();

         ImGui::SameLine();
         ImGui::Text("|");
         ImGui::SameLine();

         if (ImGui::Button("Extreme (SSAA 1x2)")) UserPresets::Quality::ApplySSAAHigh(0); ImGui::SameLine();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Like Extreme, but some FXs use variants better fit for Super Sampling.\n(2 samples per-pixel along vertical axis.)");

         //if (ImGui::Button("Extreme (SSAA 2x1)")) UserPresets::Quality::ApplySSAAHigh(1); ImGui::SameLine();
         //if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Like Extreme, but some FXs use variants better fit for Super Sampling.\n(2 samples per-pixel along horizontal axis.)");

         ImGui::PushStyleColor(ImGuiCol_Button, Color_ButtonAltTeal());
         if (ImGui::Button("Extreme (SSAA 2x2)")) UserPresets::Quality::ApplySSAAHigh(2); /*ImGui::SameLine();*/
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Like Extreme, but some FXs use variants better fit for Super Sampling.\n(4 samples per-pixel, SSAA Enable mod behavior.)");
         ImGui::PopStyleColor();

         ExactResolution::DrawAltTabInfo();

         ImGui::BeginDisabled(cb_luma_global_settings.DisplayMode != DisplayModeType::HDR);
         {
            ImGui::NewLine();
            DrawColoredSubHeader("HDR: Brightness presets.");

            static int pw_anchor = PAPER_WHITE;
            ImGui::SliderInt("Paper White Anchor", &pw_anchor, 80, 400);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("The anchor in which peak is calculated.");

            ImGui::PushStyleColor(ImGuiCol_Button, Color_ButtonAltTeal());
            if (ImGui::Button("SDR Grade")) UserPresets::HDR::Apply(0, pw_anchor); ImGui::SameLine();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Heavy clipping for maximum compatibility.\n(This is used for SDR if allowed.)");
            
            if (ImGui::Button("Extend")) UserPresets::HDR::Apply(0.584962500721f, pw_anchor); ImGui::SameLine();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("My best interpretation of the original grade extended.\nIt's enough to reduce nearly all undeserved clipping, accompanied by highlights saturation restore.");
            ImGui::PopStyleColor();

            ImGui::SameLine();
            ImGui::Text("|");
            ImGui::SameLine();

            if (ImGui::Button("Pushing It")) UserPresets::HDR::Apply(1.f, pw_anchor);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Red and blues are obviously glowing.\nIntentional white clip is lost.");
         }
         ImGui::EndDisabled();
         
         ImGui::NewLine();
         DrawColoredSubHeader("PS4: Enables gamma and frame blending seen on PS4.");
         if (ImGui::Button("Off (Arcade, PC, Other Consoles)")) UserPresets::PS4::Apply(false); ImGui::SameLine();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Arcade machines are Windows based, \nand afaik, PSP & PS3 didn't explcitly use the Rec. 709 gamma curve.");
         if (ImGui::Button("On (PS4)")) UserPresets::PS4::Apply(true);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Strong Rec. 709 gamma curve that modern consoles use.\nAlso restored previous frame blending.");
         if (!Installation::DLLs::ps4) {ImGui::BulletText("Consider:"); ImGui::SameLine(); if (ImGui::Button("Future Tone UI by CoolChar (GameBanana)")) OpenURL("https://gamebanana.com/mods/471147");}
      }

      ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      HighFPS::OnUI(device_data);
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      if (DrawCollapsingHeaderEnabledColored("Gamma", (!is_sdr && ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_GAMMACORRECT22)) || (ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_HDTVREC709))))
      {
         if (!is_sdr)
         {
            DrawColoredSubHeader("Reintroduce SDR's gamma mismatch to lower shadows as probably intended.");
         
            // sync
            if (ImGui::Checkbox("Sync to Scene Paper White", &UserSettingsMisc::is_gamma_correction_sync_paper_white))
            {
               UserConfigSet("IsGammaCorrectionSyncPaperWhite", UserSettingsMisc::is_gamma_correction_sync_paper_white);
               if (UserSettingsMisc::is_gamma_correction_sync_paper_white) cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite = cb_luma_global_settings.ScenePaperWhite;
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Encodes weaker sRGB and decodes stronger 2.2, lowering shadows like SDR.");
            
            //paper white
            // if (GlobalsMegaMix::IsGammaCorrectionSyncPaperWhite) ImGui::BeginDisabled();
            if (!UserSettingsMisc::is_gamma_correction_sync_paper_white)
            {
               if (ImGui::SliderFloat("Threshold", &cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite, 0.f, 500.f, "%.0f"))
                  UserConfigSet("GammaCorrection22PaperWhite", cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite);
               if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("This is the threshold, so values only needed/lower are affected.");
            }
            // if (GlobalsMegaMix::IsGammaCorrectionSyncPaperWhite) ImGui::EndDisabled();
            
            //link test
            if (ImGui::Button("Further Explanation (Google Slides)"))
               OpenURL("https://docs.google.com/presentation/d/e/2PACX-1vSXeLHlbm6repcS7fels1-SXYGRmzziRrnuJ8nDO8J5rsWV3dT1-nVyCKp0Tj_stwx-9qlCI-N6rYIT/pub?start=false&loop=false&slide=id.g3e007eafba8_0_0");

            if (UserSettingsMisc::imgui_show_advanced)
            {
               ImGui::NewLine();////////////////
            
               //mode
               is_disabled = ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_GAMMACORRECT22) == 0; 
               if (is_disabled) ImGui::BeginDisabled();
               {            
                  //CUSTOM_GAMMA_CORRECTION_MODE dropdown
                  {
                     ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_GAMMA_CORRECTION_MODE, "Gamma Correction Mode",
                         { "Per-Channel (Hue Shifts)", "Perceptual (Hue Corrected)" },
                         "The darkening can be corrected leave hues alone.");
                  }

                  //GammaPerceptualChrominanceCorrect
                  bool is_disabled_perceptual = ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_GAMMA_CORRECTION_MODE) != 1;
                  if (is_disabled_perceptual) ImGui::BeginDisabled();
                  {
                     if (ImGui::SliderFloat("Perceptual Chrominance Gain Reduction", &cb_luma_global_settings.GameSettings.GammaPerceptualChrominanceCorrect, 0.f, 1.f, "%.4f"))
                        UserConfigSet("GammaPerceptualChrominanceCorrect", cb_luma_global_settings.GameSettings.GammaPerceptualChrominanceCorrect);
                     if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Reduce saturation game from Perceptual mode,\npreventing it from becoming too artificial.");
                     DrawResetButton(cb_luma_global_settings.GameSettings.GammaPerceptualChrominanceCorrect, default_luma_global_game_settings.GammaPerceptualChrominanceCorrect, "GammaPerceptualChrominanceCorrect");
                  }
                  if (is_disabled_perceptual) ImGui::EndDisabled();
               }
               if (is_disabled) ImGui::EndDisabled();
            }
            
            ImGui::NewLine();////////////////
         }
         
         DrawColoredSubHeader("PS4 Gamma");

         //CUSTOM_HDTVREC709
         {
            bool b = ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_HDTVREC709);
            if (ImGui::Checkbox("HDTV Rec. 709 Gamma", &b)) ShaderDefineInfo::ToggleBool(ShaderDefineInfo::CUSTOM_HDTVREC709);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Do stronger HDTV Rec. 709 gamma like PS4 Future Tone."
                                                                                             "\n"
                                                                                             "\n(Btw, since the original arcade on Sega RingEdge & Nu are Windows based,"
                                                                                             "\nit is PS4's Rec. 709 gamma curve that is the outlier.)"
                                                                                             "\n"
                                                                                             "\n(Another btw, the Rec. 709 gamma curve is for SDR display gamma BT.1886 (2.4) as recommended by ITU,"
                                                                                             "\nthough this will completely deep fry shadows.)");
         }
      }

      //set CUSTOM_GAMMACORRECT22 define based on if paper white is above 0 or not
      ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_GAMMACORRECT22, cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite > 0.f);

      // sync?
      if (UserSettingsMisc::is_gamma_correction_sync_paper_white) cb_luma_global_settings.GameSettings.GammaCorrection22PaperWhite = cb_luma_global_settings.ScenePaperWhite;

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      ImGui::PushID("###SeparateUIBrightness");
      SeparateUIBrightness::OnUIAlways();
      if (!is_sdr && DrawCollapsingHeaderEnabledColored("Separate UI Paper White", SeparateUIBrightness::enabled))
      {
         DrawColoredSubHeader("Detects when in gameplay to change UI Brightness accordingly.");
         SeparateUIBrightness::OnUI();
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      DrawModeHandler::OnImGui();
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ExactResolution::OnImGui();

      ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###XeGTAO");
      if (DrawCollapsingHeaderEnabledColored("Ambient Occlusion", XeGTAO::enabled))
      {
         DrawColoredSubHeader("Simulate how light cannot illuminate crevices.");
         
         if (ImGui::Checkbox("Enabled", &XeGTAO::enabled))
            UserConfigSet(XeGTAO::reshadesave_enabled, XeGTAO::enabled);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Insert Intel's implementation of Ground Truth Ambient Occlusion (XeGTAO).\n\nDebuting in Call of Duty: Black Ops 3 (or Advanced Warfare?),\nit's a screen space AO solution estimating path tracing level quality at a fraction of the cost.");

         if (ImGui::Checkbox("Disallow NPR", &XeGTAO::disallow_for_npr))
            UserConfigSet(XeGTAO::reshadesave_disallow_for_npr, XeGTAO::disallow_for_npr);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("When NPR (toon lighting and contour) detected, this will not draw.\n\n(This doesn't discern the style of a scene, e.g. \"Two-Faced Lovers\".\nAll 3D is indiscriminately treated as an occluder.)");
         
         ImGui::NewLine();
         DrawColoredSubHeader("Quality");
         
         if (ImGui::SliderFloat("Final Power", &cb_luma_global_settings.GameSettings.XeGTAOFinalPower, 0.f, 2.f))
            UserConfigSet("XeGTAOFinalPower", cb_luma_global_settings.GameSettings.XeGTAOFinalPower);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Final power of the AO effect, after sample accumulation.\n(Increasing this will reveal noise, so you will probably need to increase quality.)");
         DrawResetButton(cb_luma_global_settings.GameSettings.XeGTAOFinalPower, default_luma_global_game_settings.XeGTAOFinalPower, "XeGTAOFinalPower");
         
         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::XEGTAO_SLICECOUNT, "Slice Count", { "(3) Easy", "(6) Normal", "(8) Hard (Worth for 4K?)", "(12) Extreme", "(16) Extra Extreme", "(24) Uhhh", "(32) ..." }, "More samples = less noise.\n(Perhaps more denoise passes can achieve similar results?)");
         if (UserSettingsMisc::imgui_show_advanced) ShaderDefineInfo::UIDropDown(ShaderDefineInfo::XEGTAO_STEPSPERSLICE, "Steps Per Slice", { "(3) Normal", "(4) Hard" }, "Within a slice, how many search steps.\nIncrease to have more darkening for harder to reach small crevices, but at a great cost to performance.");

         if (UserSettingsMisc::imgui_show_advanced) ShaderDefineInfo::UIDropDown(ShaderDefineInfo::XEGTAO_NORMALSMOOTH_QUALITY, "Smooth Normals", { "Very Low", "Low"/*, "Normal"*/ }, "Surface normal map doesn't exist natively. Instead it's generated from depth.\nSmoothing is required to mask low poly models.");
         
         if (UserSettingsMisc::imgui_show_advanced) ShaderDefineInfo::UIDropDown(ShaderDefineInfo::XEGTAO_THREADS_AO, "Threads: GTAO Compute", {"8", "16"}, "Thread groups for compute shaders.\n16 should be fastest, but maybe 8 is better for your PC?");

         if (UserSettingsMisc::imgui_show_advanced) ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::XEGTAO_EDGEHQNORMALS, "Edge HQ Normals", "For edges, recalculate higher quality normals to reduce artifacts from smoothing prior.");

         if (UserSettingsMisc::imgui_show_advanced) ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::XEGTAO_VB, "Visibility Bitmask", "Upgrade occlusion raymarch angle results with a bitmask to better track visibility into crevices, reducing artifacts like halos.");

         if (UserSettingsMisc::imgui_show_advanced) ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::XEGTAO_VCS, "View Centered Slices", "Upgrade slice directions, spreading evenly around view vector.");

         ImGui::NewLine();
         DrawColoredSubHeader("Noise & Rate");
         {
            int denoise_prev = XeGTAO::denoise_count;
            ImGui::SliderInt("Denoise", &XeGTAO::denoise_count, 0, !ShaderDefineInfo::GetB(ShaderDefineInfo::XEGTAO_CHECKBOARD) ? 8 : 2, "%d");
            XeGTAO::denoise_count = max(XeGTAO::denoise_count, 0);
            if (ShaderDefineInfo::GetB(ShaderDefineInfo::XEGTAO_CHECKBOARD) && XeGTAO::denoise_count > 2) XeGTAO::denoise_count = 2;
            if (XeGTAO::denoise_count != denoise_prev) UserConfigSet(XeGTAO::reshadesave_denoise, XeGTAO::denoise_count);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
               ImGui::SetTooltip("After AO, do denoising passes to blur out noise while respecting edges.");
            DrawResetButton(XeGTAO::denoise_count, 3, XeGTAO::reshadesave_denoise);
         }

         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::XEGTAO_NOISE, "Noise", { "Unclamped Phases", "Static", "2 Phases", "3 Phases", "4 Phases", "5 Phases", "6 Phases", "7 Phases", "8 Phases (Better for 120 FPS?)" }, "Noise allow samples to evenly shoot out in all direction.\nInstead of staying static, allow noise to jitter so that it can perceptually mask individual grains.");
         
         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::XEGTAO_CHECKBOARD, "Rate", { "Full", "Half (Unnoticeable, especially 120 FPS?)", "Quarter (Rather unusable smearing.)" }, "Render every other pixel to save performance.");

         ImGui::NewLine();
         DrawColoredSubHeader("Half Resolution");
         
         bool is_halfres = ShaderDefineInfo::GetB(ShaderDefineInfo::XEGTAO_HALFRES);
         ImGui::PushStyleColor(ImGuiCol_Text, !is_halfres ? Color_TextPink() : Color_TextGreen());
         ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::XEGTAO_HALFRES, "Half Resolution", "Render AO at half resolution to GREATLY save performance.\n\n(Full resolution not only hits the GPU's ALU, but VRAM!\nHigh FPS will scale nearly exponentially.)");
         ImGui::PopStyleColor();
         bool is_halfres_after = ShaderDefineInfo::GetB(ShaderDefineInfo::XEGTAO_HALFRES);
         if (is_halfres != is_halfres_after) XeGTAO::HardReset();
         
         if (!is_halfres_after) ImGui::BeginDisabled();
         ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::XEGTAO_UPSAMPLE, "Joint Bilateral Upsample", "Upscale AO results while preventing leaks by using the spatial difference between half vs full res.");
         if (!is_halfres_after) ImGui::EndDisabled();

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Auxiliary Resources");
         
            ImGui::PushStyleColor(ImGuiCol_Text, XeGTAO::FoundResource::IsSizeValid() ? Color_TextGreen() : Color_TextRed());
            std::string status;
            if (XeGTAO::FoundResource::IsSizeValid()) status = std::format("Yes ({}x{})", XeGTAO::FoundResource::size.x, XeGTAO::FoundResource::size.y);
            else if (RenderTracker::res_main_color_handle > 0)  status = "No (Pending Character Rendering)";
            else status = "No";
            ImGui::TextWrapped("Ready: %s",  status.c_str());
            ImGui::PopStyleColor();

            ImGui::SameLine();

            if (ImGui::Button("Reset Resources"))
               XeGTAO::HardReset();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
               ImGui::SetTooltip("Reset XeGTAO resources to then recreate.\nShould not be needed unless you change the game's resolution or something.");
            
            int _debug_out = XeGTAO::debug_out;
            ImGui::Combo("Debug View", &_debug_out, "None\0AO\0Normals\0Depth");
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Draw various debug views that is used by AO.");
            XeGTAO::debug_out = static_cast<XeGTAO::DebugOut>(_debug_out);
         }

#if DEVELOPMENT
         ImGui::NewLine();
         DrawColoredSubHeader("DEVELOPMENT");
         ImGui::Checkbox("Debug Late", &XeGTAO::debug_late);
         ImGui::Checkbox("debug_skip_smooth", &XeGTAO::debug_skipsmooth);
         ImGui::Checkbox("Fog Dodge", &XeGTAO::is_fog_dodge);
#endif
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###SSS");
      if (DrawCollapsingHeaderEnabledColored("Characters", SSS::enabled))
      {
         DrawColoredSubHeader("Sub-Surface Scattering (SSS): Simulate glow from light scattering under skin.");

         // enabled checkbox
         if (ImGui::Checkbox("Full Resolution", &SSS::enabled))
            UserConfigSet(SSS::reshadesave_enabled, SSS::enabled);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Stop bottle neck on shadow maps alongside higher quality blurring.");
         
         ImGui::BeginDisabled(!SSS::enabled);
         if (ImGui::SliderFloat("Eye Dodge", &cb_luma_global_settings.GameSettings.SSSEyeDodge, 0.f, 1.f))
            UserConfigSet("SSSEyeDodge", cb_luma_global_settings.GameSettings.SSSEyeDodge);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Reduce for eyes to stop letting them look bloodshot.");
         DrawResetButton(cb_luma_global_settings.GameSettings.SSSEyeDodge, default_luma_global_game_settings.SSSEyeDodge, "SSSEyeDodge");
         ImGui::EndDisabled();

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::BeginDisabled(!SSS::enabled);
            ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_SSS_HQBLUR, "Quality", { "Normal", "Extra Extreme (OBSOLETE)", "Extra Extreme w/ Unrolled Weights (may hang game) (OBSOLETE)" },
               "GREATLY INCREASE sample count by adding in-between sample positions,\nsuppressing the rare cases where SSS generate strips from bright rim light.\n\n[Extra Extreme w/ Unrolled Weights]\nThis compiles the shader for speed, precomputing weights, but your game may hang trying.");
            ImGui::EndDisabled();
         }
         
         if (UserSettingsMisc::imgui_show_advanced)
         {
            if (ImGui::SliderFloat("SSS Radius", &cb_luma_global_settings.GameSettings.SSSRadius, 0.5f, 1.5f))
               UserConfigSet("SSSRadius", cb_luma_global_settings.GameSettings.SSSRadius);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Radius / reach of the effect.");
            DrawResetButton(cb_luma_global_settings.GameSettings.SSSRadius, default_luma_global_game_settings.SSSRadius, "SSSRadius");
         }

         ImGui::NewLine();
         DrawColoredSubHeader("Skin Specular: Oiliness/Shininess");

         if (ImGui::SliderFloat("PBR w/ SSS", &cb_luma_global_settings.GameSettings.SkinSpecular, 0.f, 2.f))
            UserConfigSet("SkinSpecular", cb_luma_global_settings.GameSettings.SkinSpecular);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Multiplier applies when normal Future Tone PBR.");
         DrawResetButton(cb_luma_global_settings.GameSettings.SkinSpecular, default_luma_global_game_settings.SkinSpecular, "SkinSpecular");

         if (ImGui::SliderFloat("NPR w/ SSS", &cb_luma_global_settings.GameSettings.SkinSpecularNPRWithSSS, 0.f, 2.f))
            UserConfigSet("SkinSpecularNPRWithSSS", cb_luma_global_settings.GameSettings.SkinSpecularNPRWithSSS);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Multiplier applies when Future Tone style is selected but PV forces toon shading NPR.");
         DrawResetButton(cb_luma_global_settings.GameSettings.SkinSpecularNPRWithSSS, default_luma_global_game_settings.SkinSpecularNPRWithSSS, "SkinSpecularNPRWithSSS");
         
         ImGui::NewLine();
         DrawColoredSubHeader("NPR Contour: Lines mimicking drawn art.");
         
         if (ImGui::SliderFloat("Strength", &cb_luma_global_settings.GameSettings.NPRContourStrength, 0.f, 2.f))
            UserConfigSet("NPRContourStrength", cb_luma_global_settings.GameSettings.NPRContourStrength);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Final multiplier on contour lines.");
         DrawResetButton(cb_luma_global_settings.GameSettings.NPRContourStrength, default_luma_global_game_settings.NPRContourStrength, "NPRContourStrength");

         if (ImGui::SliderFloat("Radius", &cb_luma_global_settings.GameSettings.NPRContourRadius, 0.f, 2.f))
            UserConfigSet("NPRContourRadius", cb_luma_global_settings.GameSettings.NPRContourRadius);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Edge search radius of the contour lines.");
         DrawResetButton(cb_luma_global_settings.GameSettings.NPRContourRadius, default_luma_global_game_settings.NPRContourRadius, "NPRContourRadius");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("SSS Auxiliary Resources");
            
            for (int i = 0; i < SSS::Resources::items.size(); i++)
            {
               SSS::Resources::Item* item = &SSS::Resources::items[i];
               DrawBulletTextWrapped("%d. %dx%d (%s)", i, item->size.x, item->size.y, item->size.x == 0 ? "" : (item->IsOriginalMainColor() ? "Main Color" : "X Song Pack Full Resolution Reflections"));
            }
         }

#if DEVELOPMENT
         ImGui::NewLine();
         DrawColoredSubHeader("DEVELOPMENT");
         if (ImGui::Button("SSS Preview Toggle")) PreviewShaderOutput(device_data, 0x54415551);
#endif
      }
      ImGui::PopID();
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      // grant dirty check token
      ShadowMap::Resources::is_dirty_check_token = true;
      
      ImGui::PushID("###ShadowMap");
      if (DrawCollapsingHeaderEnabledColored("Exponential Shadow Map", ShadowMap::IsEnabled()))
      {
         DrawColoredSubHeader("Blurred silhouettes from light source POV, casting soft shadows of characters.");

         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE, "Base Resolution",
            { "(Off) FutureTone: 2048x2048, MegaMix: 1024x1024", "(Low) 1024x1024", "(Recommended) 2048x2048", "(High) 4096x4096", "(Extreme) 8192x8192" },
            "The raw size of the texture to draw silhouettes.\nEven with 2048x2048, shadows casting onto the world is improved with gaussian blurring.");

         ImGui::BeginDisabled(ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE) <= 2);
         {
            ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_ESM_DEPTH_FILTERREDUCE, "Characters: Blur Reduce", { "0 (Perfect Extension Soft)", "1 (Essentially Vanilla Soft)", "2", "3 (Harder, but SSS may break)", "4", "5", "6", "7 (If not already, SSS is broken)" },
               "(The raw texture is duplicated for character rendering (i.e. SSS).)\n\nIf > 2048x2048, sample count are mathematically increased for the higher resolution, but it's nice to be frugal.\nHowever, too frugal and shadows are no longer soft as intended, making SSS break by exposed low poly models.");
         }
         ImGui::EndDisabled();
         
         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::BeginDisabled(!ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_ESM_DEPTH_NEW_SIZE));
            {
               ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_ESM_DEPTH_SIGMAINCREASE, "Characters: Blur Softness", { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10" },
                  "(The raw texture is duplicated for character rendering (i.e. SSS).)\n\nChange the gaussian kernel's sigma to control softness.\nWill need \"Blur Sample Count Reduce\" at 0 for higher/wider values.");
            }
            ImGui::EndDisabled();
         
            if (ImGui::SliderInt("World: Blur Mips", &ShadowMap::enabled_color_mips, 1, ShadowMap::Resources::color_aux_x_srvs.size()))
               UserConfigSet(ShadowMap::reshadesave_enabled_color_mips, ShadowMap::enabled_color_mips);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("(The raw texture is also duplicate for static world rendering.)\n\nOriginally, it skips down to 512x512 before a quick 4-tap box blur.\nHere, you can have an unbroken mip chain for higher quality softness.");
            DrawResetButton(ShadowMap::enabled_color_mips, ShadowMap::enabled_color_mips_def, ShadowMap::reshadesave_enabled_color_mips);

            if (ImGui::SliderInt("World: Blur Mips Skip", &ShadowMap::color_mips_skip, -1, ShadowMap::Resources::color_aux_x_srvs.size(), ShadowMap::color_mips_skip >= 0 ? "%d" : "Auto"))
               UserConfigSet(ShadowMap::reshadesave_color_mips_skip, ShadowMap::color_mips_skip);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("(The raw texture is also duplicate for static world rendering.)\n\nFor the first downsample (which is also final result), how many mips to skip?\nThis greatly improves performance later if world geometry is complex.");
            DrawResetButton(ShadowMap::color_mips_skip, ShadowMap::color_mips_skip_def, ShadowMap::reshadesave_color_mips_skip);
         }

         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_ESM_COLOR_SIGMA, "World: Blur Softness", { "-4", "-3", "-2", "-1", "0", "1", "2", "3", "4", "5" },
            "(The raw texture is also duplicate for static world rendering.)\n\nChange the gaussian kernel's sigma to control softness.");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Original Resources");

            DrawBulletTextWrapped("Characters: %dx%d", ShadowMap::Resources::depth_size_orig, ShadowMap::Resources::depth_size_orig);
            DrawBulletTextWrapped("World: %dx%d", ShadowMap::Resources::tex_size_orig, ShadowMap::Resources::tex_size_orig);

            ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::orig_depthdraw_handle ? Color_TextGreen() : Color_TextRed());
            DrawBulletTextWrapped("Depth Draw: %s", ShadowMap::Resources::orig_depthdraw_handle ? "Found" : "Not Found");
            ImGui::PopStyleColor();

            ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::orig_depthuse_handle > 0 ? Color_TextGreen() : Color_TextRed());
            DrawBulletTextWrapped("Depth Use: %s", ShadowMap::Resources::orig_depthuse_handle ? "Found" : "Not Found");
            ImGui::PopStyleColor();

            ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::orig_depthusedown_handle > 0 ? Color_TextGreen() : Color_TextRed());
            DrawBulletTextWrapped("Depth Downsample: %s", ShadowMap::Resources::orig_depthusedown_handle ? "Found" : "Not Found");
            ImGui::PopStyleColor();

            ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::orig_tex_handle > 0 ? Color_TextGreen() : Color_TextRed());
            DrawBulletTextWrapped("Color: %s", ShadowMap::Resources::orig_tex_handle ? "Found" : "Not Found");
            ImGui::PopStyleColor();

            // ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::orig_texdowna_handle > 0 ? c_green : c_red);
            // DrawBulletTextWrapped("Shadow Map Downsample A: %s", ShadowMap::Resources::orig_texdowna_handle ? "Found" : "Not Found");
            // ImGui::PopStyleColor();
            //
            // ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::orig_texdownb_handle > 0 ? c_green : c_yellow);
            // DrawBulletTextWrapped("Shadow Map Downsample B (Multiple Characters/Objects): %s", ShadowMap::Resources::orig_texdownb_handle ? "Found" : "Not Found");
            // ImGui::PopStyleColor();

            if (ImGui::Button("Forget")) ShadowMap::Resources::Reset_Handles();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Forget to then begin search again.\nShould not be needed unless you change the game's resolution or something.");

            ImGui::NewLine();
            DrawColoredSubHeader("Auxiliary Resources");

            ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::IsDepthNewReady() ? Color_TextGreen() : Color_TextYellow());
            DrawBulletTextWrapped("Character: %s", ShadowMap::Resources::IsDepthNewReady() ? "Ready" : "Not Ready");
            ImGui::PopStyleColor();

            ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::Resources::IsColorNewReady() ? Color_TextGreen() : Color_TextYellow());
            DrawBulletTextWrapped("World: %s", ShadowMap::Resources::IsColorNewReady() ? "Ready" : "Not Ready");
            ImGui::PopStyleColor();
            
            if (ImGui::Button("Reset")) ShadowMap::Resources::Reset_Resources();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Release new texture resources to recreate them.\nShould not be needed unless you change the game's resolution or something.");

            if (DEVELOPMENT)
            {
               ImGui::NewLine();
               DrawColoredSubHeader("DEVELOPMENT");

               // Tex A/B usage
               ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::state_texa_drawn_imgui ? Color_TextGreen() : Color_TextGray());
               DrawBulletTextWrapped("TexA Drawn: %s", ShadowMap::state_texa_drawn_imgui ? "Yes" : "No");
               ImGui::PopStyleColor();
               
               ImGui::PushStyleColor(ImGuiCol_Text, ShadowMap::state_texb_drawn_imgui ? Color_TextGreen() : Color_TextGray());
               DrawBulletTextWrapped("TexB Drawn: %s", ShadowMap::state_texb_drawn_imgui ? "Yes" : "No");
               ImGui::PopStyleColor();
            }
         }
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###Bloom");
      if (DrawCollapsingHeaderEnabledColored("Bloom", Bloom::enabled || ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_BLOOM_THRESHOLD)))
      {
         DrawColoredSubHeader("Light bleeding from bright colors, simulating the glow by camera lens diffraction.");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            if (ImGui::SliderFloat("Strength: Level 0", &cb_luma_global_settings.GameSettings.BloomStrengths.x, 0.f, 2.f))
               UserConfigSet("BloomStrengthsX", cb_luma_global_settings.GameSettings.BloomStrengths.x);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Tightest blur level/radius.");
            DrawResetButton(cb_luma_global_settings.GameSettings.BloomStrengths.x, default_luma_global_game_settings.BloomStrengths.x, "BloomStrengthsX");
            
            if (ImGui::SliderFloat("Strength: Level 1", &cb_luma_global_settings.GameSettings.BloomStrengths.y, 0.f, 2.f))
               UserConfigSet("BloomStrengthsY", cb_luma_global_settings.GameSettings.BloomStrengths.y);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Medium blur level/radius.");
            DrawResetButton(cb_luma_global_settings.GameSettings.BloomStrengths.y, default_luma_global_game_settings.BloomStrengths.y, "BloomStrengthsY");
            
            if (ImGui::SliderFloat("Strength: Level 2", &cb_luma_global_settings.GameSettings.BloomStrengths.z, 0.f, 2.f))
               UserConfigSet("BloomStrengthsZ", cb_luma_global_settings.GameSettings.BloomStrengths.z);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Wide blur level/radius.");
            DrawResetButton(cb_luma_global_settings.GameSettings.BloomStrengths.z, default_luma_global_game_settings.BloomStrengths.z, "BloomStrengthsZ");
            
            if (ImGui::SliderFloat("Strength: Level 3", &cb_luma_global_settings.GameSettings.BloomStrengths.w, 0.f, 2.f))
               UserConfigSet("BloomStrengthsW", cb_luma_global_settings.GameSettings.BloomStrengths.w);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Widest blur level/radius.");
            DrawResetButton(cb_luma_global_settings.GameSettings.BloomStrengths.w, default_luma_global_game_settings.BloomStrengths.w, "BloomStrengthsW");
         }
         
         if (ImGui::SliderFloat("Strength: Final", &cb_luma_global_settings.GameSettings.BloomStrength, 0.f, 2.f))
            UserConfigSet("BloomStrength", cb_luma_global_settings.GameSettings.BloomStrength);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Final multiplier.");
         DrawResetButton(cb_luma_global_settings.GameSettings.BloomStrength, default_luma_global_game_settings.BloomStrength, "BloomStrength");

         ImGui::NewLine();
         
         ImGui::PushID("###BloomThreshold");
         DrawColoredSubHeader("Threshold / High Pass Filter");
         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_BLOOM_THRESHOLD, "Mode",
            { "Vanilla (Crude)", "Slightly Neutral (Recommended)", "More Neutral (Alternative Style)" },
            "The high pass filter for bloom. How should it operate?"
            "\n"
            "\nThe original is a crude per-channel subtraction, horribly shifting hues and boosting saturation."
            "\nAn example failure is \"When First Love Ends\", shot ruining red blobs on skin."
            "\nWe can incorporate luminance to blend towards neutral.", false);
         ImGui::PopID();

         ImGui::NewLine();
         DrawColoredSubHeader("Alternative High Quality Blurring");

         if (ImGui::Checkbox("Enable", &Bloom::enabled))
         {
            UserConfigSet(Bloom::reshadesave_enabled, Bloom::enabled);
            if (!Bloom::enabled) Bloom::HardReset();
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Reduce flickering and blockiness by using high quality gaussian blurring to downsample with an unbroken chain of mipmaps."
                                                                                          "\n"
                                                                                          "\n(Though impossible to be a 100%% direct vanilla upgrade due to new weights, it's tuned to be respectful."
                                                                                          "\nThere's also slight inefficiency decoupling from Auto-Exposure downsampling.)");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            if (!Bloom::enabled) ImGui::BeginDisabled();
            {
               if (ImGui::SliderFloat("Blur Softness Initial", &Bloom::sigma, 0.1f, 1.f))
                  UserConfigSet(Bloom::reshadesave_sigma, Bloom::sigma);
               if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Initial sigma for gaussian blur, where higher means wider radius."
                                                                                                "\n"
                                                                                                "\nIncreasing will suppress tiny highlights that cause bloom flickering,"
                                                                                                "\nbut also cost a bit of performance as texture sampling count increases.");
               DrawResetButton(Bloom::sigma, Bloom::sigma_def, Bloom::reshadesave_sigma);

               if (ImGui::SliderFloat("Blur Softness Increase", &Bloom::sigma_increase, 0.f, 1.f))
                  UserConfigSet(Bloom::reshadesave_sigma_increase, Bloom::sigma_increase);
               if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Additional sigma increase per deeper mipmap level."
                                                                                                "\nToo low and blockiness will reappear.");
               DrawResetButton(Bloom::sigma_increase, Bloom::sigma_increase_def, Bloom::reshadesave_sigma_increase);

               if (ImGui::Checkbox("Combine Using Highest Mip", &Bloom::use_highest_mip))
                  UserConfigSet(Bloom::reshadesave_use_highest_mip, Bloom::use_highest_mip);
               if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Prefer highest available mipmap level for final bloom combined output."
                                                                                                "\n(There should be no difference besides worse performance if on.)");
               DrawResetButton(Bloom::use_highest_mip, Bloom::use_highest_mip_def, Bloom::reshadesave_use_highest_mip);
            }
            if (!Bloom::enabled) ImGui::EndDisabled();
         }
         
         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Auxiliary Resources");
            
            ImGui::TextWrapped("Mipmaps: %d", Bloom::Resources::nmips);
            for (int i = 0; i < Bloom::Resources::rtv_mips_y_viewports.size(); i++)
            {
               auto vp = Bloom::Resources::rtv_mips_y_viewports[i];
               if (vp.Width == 0) break; // reached end
               DrawBulletTextWrapped("%d. %dx%d", i, (uint)vp.Width, (uint)vp.Height);
            }
         }
         
#if DEVELOPMENT
         ImGui::NewLine();
         DrawColoredSubHeader("DEVELOPMENT");
         if (ImGui::Button("Preview Toggle")) PreviewShaderOutput(device_data, 0xCD83E95E);
         ImGui::Checkbox("is_vanilla_bloom_blur_rtv_hq", &Bloom::is_vanilla_bloom_blur_rtv_hq);
#endif
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      if (Camera::Jitter::only_while_paused) ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_PS4BLUR, 4);  // forced Drunken Smear for TAA
      
      ImGui::PushID("###AntiAliasing");
      if (DrawCollapsingHeaderEnabledColored("Anti-Aliasing",
         AntiAliasing::enabled > AntiAliasing::Vanilla
         || (SSAA::enabled && ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_SSAA_FILTER) > 0)
         || ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_MSAA) > 0)
         )
      {
         DrawColoredSubHeader("Post Hoc: Detect & blur edges of final color by comparing neighboring pixels.");
         
         auto curr = static_cast<int>(AntiAliasing::enabled);
         if (ImGui::Combo("Mode", &curr, "(Balanced) MLAA\0Disallow\0(Strong) DLAA (Recommended for SSAA)\0(Confident) SMAA (Recommended for Native)\0"))
         {
            UserConfigSet(AntiAliasing::reshadesave_enabled, curr);
            AntiAliasing::enabled = static_cast<AntiAliasing::Enabled>(curr);
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Options for Anti-Aliasing."
                                                                                          "\n"
                                                                                          "\n[MLAA (Morphological)]"
                                                                                          "\nThe vanilla option, blurring the least."
                                                                                          "\nThis algorithm is the OG, where edges to blur are found geometrically instead of luminance weights (FXAA)."
                                                                                          "\n"
                                                                                          "\n[DLAA (Directional Localized)]"
                                                                                          "\nOverdone/Lenient, DLAA results in a blurred look."
                                                                                          "\nDebuting in Star Wars: The Force Unleashed II, DLAA finds and blurs along the direction of edges."
                                                                                          "\nThis is about the same cost as MLAA."
                                                                                          "\n"
                                                                                          "\n[SMAA (Subpixel Morphological)]"
                                                                                          "\nSmarter, it'll blur stronger than MLAA, and won't overdo like DLAA."
                                                                                          "\nInitially seen in CryTek & Call of Duty, it has the most involved edge detection."
                                                                                          "\nThis is the most taxing option, taking in 3D depth to find edges.");

         ImGui::NewLine();
         DrawColoredSubHeader("Super Sampling (SSAA): Bruteforce higher internal resolution.");
         
         ImGui::BeginDisabled(!SSAA::enabled);
         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_SSAA_FILTER, "Filter", { "Bilinear (Vanilla, Wasteful/Crude)", "2x2 Box", "Mitchell-Netravali (4x4 Overkill?)", "1x2 Box", "2x1 Box" }, "The filter used to downsample.");
         ImGui::EndDisabled();

         if (SSAA::enabled)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGreen());
            DrawBulletTextWrapped("Enabled! (%dx%d)", RenderTracker::res_main_color_size.x,  RenderTracker::res_main_color_size.y);
            ImGui::PopStyleColor();
         } 
         else
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
            DrawBulletTextWrapped("To turn on SSAA, see \"Exact Resolution\" above.");
            ImGui::PopStyleColor();
         }
         
         ImGui::NewLine();
         DrawColoredSubHeader("Multisample (MSAA): One color sample is resolved by multiple 3D depth samples.");

         static int prev_msaa = -1;
         int curr_msaa = ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_MSAA, "Sample Count", {"Off", "2x (Recommended for SSAA)", "4x (Recommended for Native)", "8x", "16x (GPU will probably reject.)"}, "The subpixel sample count.");
         if (prev_msaa != curr_msaa) MSAA::HardReset(); // TODO: ugly UI dependency
         prev_msaa = curr_msaa;

         ImGui::NewLine();
         DrawColoredSubHeader("Temporal (TAA): Make camera jitter within subpixel to aggregate color over time.");
         
         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextYellow());
         DrawBulletTextWrapped("WIP! No motion vectors for reprojection yet. Nice screenshots though.");
         ImGui::PopStyleColor();
         
         int jitter_mode_curr = Camera::Jitter::mode;
         if (ImGui::Combo("Jitter", &jitter_mode_curr, "Off\0SMAA T2X (useless rn)\0Halton: 8 Phases (useless rn)\0Halton: 64 Phases\0"))
         {
            Camera::Jitter::mode = static_cast<Camera::Jitter::Mode>(jitter_mode_curr);
            UserConfigSet(Camera::Jitter::reshadesave_mode, jitter_mode_curr);
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Hacks camera transformation matrix calculation (projection * view * world) to add NDC offset."
                                                                                          "\n"
                                                                                          "\n[SMAA T2X]"
                                                                                          "\nFavor responsiveness with 2 phases, only half of pixel extent."
                                                                                          "\n(Kinda useless rn, since reprojection is not implemented.)"
                                                                                          "\n"
                                                                                          "\n[Halton]"
                                                                                          "\nDeterministic sequence of evenly spaced out points, full pixel extent.");
         if (ImGui::Checkbox("Only Jitter To Accumulate While Paused", &Camera::Jitter::only_while_paused))
         {
            UserConfigSet(Camera::Jitter::reshadesave_only_while_paused, Camera::Jitter::only_while_paused);
            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_PS4BLUR, Camera::Jitter::only_while_paused ? 4 : 0);
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Only jitter when the game is paused to accumulate a high quality screenshot."
                                                                                          "\nTurning this on hijacks & automates \"PS3/PS4 Frame Blending\".");
         ImGui::BeginDisabled(!Camera::Jitter::only_while_paused);
         {
            ImGui::SameLine();
            ImGui::BeginDisabled(device_data.sr_type == SR::Type::None && PS4Blur::accum_state < PS4Blur::accum_state_max);
            if (ImGui::Button("Reset Accumulation"))
            {
               PS4Blur::accum_state = 0;
               device_data.force_reset_sr = true;
            }
            ImGui::EndDisabled();
            
            ImGui::SameLine();
            if (device_data.sr_type == SR::Type::None)
            {
               ImGui::Text(std::format("({}/{} Frames)", PS4Blur::accum_state, PS4Blur::accum_state_max).c_str());
            }
            else
            {
               ImGui::Text(std::format("(Super Resolution: {})", AntiAliasing::GetEffectiveEnabled(device_data) == AntiAliasing::SR ? "On" : "Off").c_str());
            }
         }
         ImGui::EndDisabled();
         static bool has_nvngx = device_data.sr_implementations_instances[SR::Type::DLSS] != nullptr;
         if (!has_nvngx)
         {
            ImGui::BulletText("If NVIDIA:");
            ImGui::SameLine();
            if (ImGui::Button("nvngx_dlss.dll (TechPowerUp)")) OpenURL("https://www.techpowerup.com/download/nvidia-dlss-dll/");
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Download latest and put dll file next to the game's exe.");
         }
         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
            ImGui::BulletText(std::format("Raw: ({:+4f}, {:+4f})", Camera::Jitter::curr_raw.x, Camera::Jitter::curr_raw.y).c_str());
            ImGui::BulletText(std::format("NDC: ({:+6f}, {:+6f})", Camera::Jitter::curr_ndc.x, Camera::Jitter::curr_ndc.y).c_str());
            ImGui::PopStyleColor();
         }
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###DepthOfField");
      if (DrawCollapsingHeaderEnabledColored("Depth of Field", DepthOfField::enabled > DepthOfField::Vanilla))
      {
         DrawColoredSubHeader("Simulate focus of a lens, blurring objects out of the focal plane to a bokeh shape.");
         
         auto curr = static_cast<int>(DepthOfField::enabled);
         if (ImGui::Combo("Mode", &curr, "Vanilla\0Disallow\0Enhanced\0"))
         {
            UserConfigSet(DepthOfField::reshadesave_enabled, curr);
            DepthOfField::enabled = static_cast<DepthOfField::Enabled>(curr);
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Options for Depth of Field."
                                                                                          "\n"
                                                                                          "\n[Enhanced]"
                                                                                          "\nRemoved unnecessary ugly tiling optimization, added anti-bleed downsample,"
                                                                                          "\nand replaced with a more modern bokeh blur.");

         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_DOF_CURVEPROFILE, "Circle of Confusion Curve", { "Faithful", "Favor Bokeh" },
            "The out-of-focus curve profile."
            "\n"
            "\n[Faithful]"
            "\nFaithfully adhere to vanilla for compatibility, often blending unrealistically between blur vs sharp color."
            "\n"
            "\n[Favor Bokeh]"
            "\nPrioritizes bokeh, where the unrealistic blend is reduced to better reveal the actual shape.");

         ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::CUSTOM_DOF_LUMAWEIGHTS, "Luminance Weights", "Weigh color input by luminance to reduce flicker/fireflies.");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Auxiliary Resources");
            uint2 size = DepthOfField::Resources::quarter0_srv ? DepthOfField::Resources::size_quarter : DepthOfField::Resources::size_half;
            DrawBulletTextWrapped("Downsample Resolution: %dx%d", size.x, size.y);
         }
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      DuplicateWorldReflections::Resources::is_dirty_token = true; // grant dirty check token
      
      ImGui::PushID("###DuplicateWorldReflections");
      if (DrawCollapsingHeaderEnabledColored("Duplicate World Reflections", DuplicateWorldReflections::enabled))
      {
         DrawColoredSubHeader("Render the scene again at the reflection POV.");

         if (ImGui::Checkbox("Enable", &DuplicateWorldReflections::enabled))
            UserConfigSet(DuplicateWorldReflections::reshadesave_enabled, DuplicateWorldReflections::enabled);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Hijack rendering to enable settings below.\nEven if set at the original 512x256, this improves with gaussian blurring.");
         
         ImGui::SameLine();
         ImGui::Text("|");
         ImGui::SameLine();

         ImGui::BeginDisabled(!DuplicateWorldReflections::enabled);
         {
            // res
            static int2 desired_resolution = {0,0};
            desired_resolution = int2(DuplicateWorldReflections::desired_resolution.x, DuplicateWorldReflections::desired_resolution.y);

            static uint2 prev_output_resolution = { 0, 0 };
            static std::array<uint2, 4> res_presets = {};
            auto DrawTooltipForPreset = []() { if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Higher = sharper.\n(Based on render resolution.)"); };
            if (prev_output_resolution.x != RenderTracker::res_main_color_size.x || prev_output_resolution.y != RenderTracker::res_main_color_size.y)
            {
               prev_output_resolution = RenderTracker::res_main_color_size;
               uint2 res = RenderTracker::res_main_color_size;
               if (res.x > 3840) res = uint2(3840, static_cast<uint>(3840.f / res.x * res.y));
               res_presets[0] = uint2(RenderTracker::res_main_color_size.x / 8.f, RenderTracker::res_main_color_size.y / 8.f);
               res_presets[1] = uint2(RenderTracker::res_main_color_size.x / 4.f, RenderTracker::res_main_color_size.y / 4.f);
               res_presets[2] = uint2(RenderTracker::res_main_color_size.x / 2.f, RenderTracker::res_main_color_size.y / 2.f);
               res_presets[3] = uint2(RenderTracker::res_main_color_size.x, RenderTracker::res_main_color_size.y); 
            }
            bool is_changed_by_preset = false;
            ImGui::SameLine(); if (ImGui::Button("512x256")) { desired_resolution = int2(512, 256); is_changed_by_preset = true; } DrawTooltipForPreset();
            ImGui::SameLine(); if (ImGui::Button(std::format("(Low) {}x{}", res_presets[1].x, res_presets[1].y).c_str())) { desired_resolution = int2(res_presets[1].x, res_presets[1].y); is_changed_by_preset = true; } DrawTooltipForPreset();
            ImGui::SameLine(); if (ImGui::Button(std::format("(Recommended) {}x{}", res_presets[2].x, res_presets[2].y).c_str())) { desired_resolution = int2(res_presets[2].x, res_presets[2].y); is_changed_by_preset = true; } DrawTooltipForPreset();
            ImGui::SameLine(); if (ImGui::Button(std::format("(High) {}x{}", res_presets[3].x, res_presets[3].y).c_str())) { desired_resolution = int2(res_presets[3].x, res_presets[3].y); is_changed_by_preset = true; } DrawTooltipForPreset();
            
            int max_resolution = max(device_data.output_resolution.x, device_data.output_resolution.y);
            if (ImGui::SliderInt2("Resolution", &desired_resolution.x, 16, max_resolution) || is_changed_by_preset)
            {
               desired_resolution.x = max(16, desired_resolution.x);
               desired_resolution.y = max(16, desired_resolution.y);
               DuplicateWorldReflections::desired_resolution = uint2(desired_resolution.x, desired_resolution.y);
               UserConfigSet(DuplicateWorldReflections::reshadesave_desired_resolution_x, DuplicateWorldReflections::desired_resolution.x);
               UserConfigSet(DuplicateWorldReflections::reshadesave_desired_resolution_y, DuplicateWorldReflections::desired_resolution.y);
            }
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("New resolution for reflections.\n(The original is 512x256.)");

            // DuplicateWorldReflections::desired_msaa
            if (ImGui::Combo("MSAA", &DuplicateWorldReflections::desired_msaa, "Off\0002x\0004x\0008x\00016x (GPU will probably reject.)\0"))
               UserConfigSet(DuplicateWorldReflections::reshadesave_desired_msaa, DuplicateWorldReflections::desired_msaa);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Multisample Anti-Aliasing for reflections render target.");
            DrawResetButton(DuplicateWorldReflections::desired_msaa, DuplicateWorldReflections::desired_msaa_def, DuplicateWorldReflections::reshadesave_desired_msaa);
            
            if (UserSettingsMisc::imgui_show_advanced)
            {
               // mips
               if (ImGui::SliderInt("Blur Mips", &DuplicateWorldReflections::blur_mips, 1, DuplicateWorldReflections::Resources::srvs_x.size()))
                  UserConfigSet(DuplicateWorldReflections::reshadesave_blur_mips, DuplicateWorldReflections::blur_mips);
               if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("The number of mips in the chain used to blur.\n(The original is a quick 4-tap box blur at 512x256.)");
               DrawResetButton(DuplicateWorldReflections::blur_mips, DuplicateWorldReflections::blur_mips_def, DuplicateWorldReflections::reshadesave_blur_mips);

               // sigma
               ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_DWR_SIGMA, "Blur Softness", { "-4", "-3", "-2", "-1", "0", "1", "2", "3", "4", "5" },
                  "Change the gaussian kernel's sigma to control the material's roughness.");
            }
         }
         ImGui::EndDisabled();

         ImGui::NewLine();
         ImGui::PushID("###DuplicateWorldReflectionsXSongPack");
         DrawColoredSubHeader("X Song Pack: \"reflect_full\"");
         if (ImGui::Checkbox("Override", &DuplicateWorldReflections::override_full_resolution))
            UserConfigSet(DuplicateWorldReflections::reshadesave_override_full_resolution, DuplicateWorldReflections::override_full_resolution);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Allow override even for the full resolution path.\nSuperior than turning \"reflect_full\" off as there are only bad substitutes.\n(This also skips its unnoticable Depth of Field.)");
         DrawResetButton(DuplicateWorldReflections::override_full_resolution, DuplicateWorldReflections::override_full_resolution_def, DuplicateWorldReflections::reshadesave_override_full_resolution);
         {
            static bool read = false;
            static std::filesystem::path path = {};
            static bool enabled = false;
            [[unlikely]] if (!read)
            {
               read = true;
               auto hModule = Installation::DLLs::XSongPack;
               if (hModule)
               {
                  path = Installation::GetModulePath(hModule);
                  path.append("config.toml");
                  LogMessage(3, std::format("XSongPack.dll config.toml path: {}", path.string().c_str()).c_str());
                  auto config = Installation::ReadConfigToml(path);
                  if (config.contains("reflect_full"))
                  {
                     char b = config["reflect_full"][0];
                     enabled = b == '1' || b == 't';
                  }
               }
            }

            if (!path.empty())
            {
               ImGui::PushStyleColor(ImGuiCol_Text, enabled ? Color_TextGreen() : Color_TextRed());
               DrawBulletTextWrapped("reflect_full: %s", enabled ? "true" : "false");
               ImGui::PopStyleColor();
               ImGui::SameLine(); if (ImGui::Button("Open config.toml")) OpenFilePath(path.string().c_str());
            }
            else
            {
               ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
               DrawBulletTextWrapped("XSongPack.dll not enabled, or couldn't read config.toml");
               ImGui::PopStyleColor();
            }
         }
         ImGui::PopID();
         
         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Original Resources");

            for (int i = 0; i < DuplicateWorldReflections::Resources::handles.size(); i++)
            {
               DuplicateWorldReflections::Resources::HandleItem* item = &DuplicateWorldReflections::Resources::handles[i];
               ImGui::PushStyleColor(ImGuiCol_Text, item->is_verified ? Color_TextGreen() : Color_TextYellow());
               DrawBulletTextWrapped("%d: %s (%s)", i, item->is_verified ? "Yes" : "No", item->is_verified ? (!item->is_full_resolution ? "512x256" : "X Song Pack reflect_full") : "");
               ImGui::PopStyleColor();
            }
            
            if (ImGui::Button("Forget")) DuplicateWorldReflections::Resources::Reset_Handles();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Forget to then begin search again.\nShould not be needed unless you change the game's resolution or something.");

            ImGui::NewLine();
            DrawColoredSubHeader("Auxiliary Resources");
            
            ImGui::PushStyleColor(ImGuiCol_Text, DuplicateWorldReflections::Resources::IsReadyResource() ? Color_TextGreen() : Color_TextYellow());
            DrawBulletTextWrapped("New Ready: %s", DuplicateWorldReflections::Resources::IsReadyResource() ? "Yes" : "No");
            ImGui::PopStyleColor();

            ImGui::SameLine();
            if (ImGui::Button("Reset")) DuplicateWorldReflections::Resources::Reset_Resources();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Release new texture resources to recreate them.\nShould not be needed unless you change the game's resolution or something.");
         }
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###SpotLightShadows");
      if (DrawCollapsingHeaderEnabledColored("Spotlight Lighting Pass", SpotLightShadows::enabled))
      {
         DrawColoredSubHeader("A separate pass for many accurate spotlights.");

         if (ImGui::Checkbox("Full Res. Color & 2x Res. Shadow Map", &SpotLightShadows::enabled))
            UserConfigSet(SpotLightShadows::reshadesave_enabled, SpotLightShadows::enabled);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Make the spotlights lighting pass resolve to a full resolution color buffer.");

         ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
         DrawBulletTextWrapped("2 PVs using this are Meiteki Cybernetics & Gaikotsu Gakudan to Riria.");
         ImGui::PopStyleColor();
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      // PictureInPicture
      ImGui::PushID("###PictureInPicture");
      if (DrawCollapsingHeaderEnabledColored("Picture-in-Picture", PictureInPicture::enabled > 0))
      {
         DrawColoredSubHeader("Saves final color to draw it next frame on screens and whatnot.");
         
         auto curr = static_cast<int>(PictureInPicture::enabled);
         if (ImGui::Combo("Mode", &curr, "Off\0Full\0Half\0Quarter\0Eighth\0Sixteenth\0"))
         {
            UserConfigSet(PictureInPicture::reshadesave_enabled, curr);
            PictureInPicture::enabled = static_cast<PictureInPicture::Enabled>(curr);
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("The replacement texture's resolution, based on output.");
      }
      ImGui::PopID();
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###PS4Blur");
      if (DrawCollapsingHeaderEnabledColored("PS3/PS4 Frame Blending", ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_PS4BLUR)))
      {
         DrawColoredSubHeader("Previous frame blending seen in Dreamy Theater (PS3) & Future Tone (PS4).");

         if (Camera::Jitter::only_while_paused)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGreen());
            DrawBulletTextWrapped("Currently controlled by Temporal Anti-Aliasing.");
            ImGui::PopStyleColor();
         }
         else
         {
            auto d = ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_PS4BLUR, "Mode", { "Off", "On", "Horizontal Interlacing", "Drunken Smear" }, "[Horizontal Interlacing]"
                                                                                                                                                                         "\nAlternating scan lines."
                                                                                                                                                                         "\nDoesn't improve performance."
                                                                                                                                                                         "\n"
                                                                                                                                                                         "\n[Drunken Smear]"
                                                                                                                                                                         "\nMax Payne 2 dream moment."
                                                                                                                                                                         "\nCall of Duty grenade concussion ahh.");
            ImGui::BeginDisabled(!(d == 1 || d == 3));
            {
               if (ImGui::SliderFloat("Blend Ratio", &cb_luma_global_settings.GameSettings.FrameBlendRatio, 0.f, d != 3 ? 0.5f : 0.9f))
                  UserConfigSet("FrameBlendRatio", cb_luma_global_settings.GameSettings.FrameBlendRatio);
               if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("The percentage of the previous frame to blend into the current."
                                                                                                "\n"
                                                                                                "\n(This should be set by the PV, usually around 0.25-0.5,"
                                                                                                "\nbut the shader from PS4 never draws on PC to provide the intended value.)");
               DrawResetButton(cb_luma_global_settings.GameSettings.FrameBlendRatio, default_luma_global_game_settings.FrameBlendRatio, "FrameBlendRatio");
            }
            ImGui::EndDisabled();

            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
            DrawBulletTextWrapped("For 60 FPS, and doesn't affect UI like original.");
            DrawBulletTextWrapped("(This is barf inducing lol, but it's here for preservation.)");
            ImGui::PopStyleColor();
         }
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###AutoExposure");
      if (DrawCollapsingHeaderEnabledColored("Auto-Exposure", AutoExposureFix::fps_limit > 0))
      {
         DrawColoredSubHeader("Adjust exposure to the target brightness over time.");
         
         if (ImGui::SliderInt("Rate", &AutoExposureFix::fps_limit, 0, 60, AutoExposureFix::fps_limit > 0 ? "%d FPS" : "No Limit"))
         {
            UserConfigSet(AutoExposureFix::reshadesave, AutoExposureFix::fps_limit);
            AutoExposureFix::OnUserSettingsChange();
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Limit how fast Auto-Exposure compute (to it's 32px ring buffer), stopping rapid change..");
         DrawResetButton(AutoExposureFix::fps_limit, 60, AutoExposureFix::reshadesave);
      }
      ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      ImGui::PushID("###Tonemapper");
      if (DrawCollapsingHeaderEnabledColored("Tonemapper", ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_HDRTONEMAPONSDR) || !is_sdr))
      {         
         DrawColoredSubHeader("Enhanced Bezold-Brucke Hue Shift & Blowout.");

         ImGui::BeginDisabled(is_sdr && !ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_HDRTONEMAPONSDR));
         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_TONEMAP_BLOWOUTCURVE, "Tonemap Blowout Curve",{ "Stronger (Legacy)", "Enhanced Faithful" },"Replaces final brick-wall clamp with curves to smoothly blowout & hue shift color."
                                                                                                                                                                                 "\nThe biggest improvement is teal, i.e. Miku's hair."
                                                                                                                                                                                 "\n"
                                                                                                                                                                                 "\n[Stronger]"
                                                                                                                                                                                 "\nEspecially red -> pink & red -> yellow,"
                                                                                                                                                                                 "\nbright colors turn pale faster."
                                                                                                                                                                                 "\n"
                                                                                                                                                                                 "\n[Enhanced Faithful]"
                                                                                                                                                                                 "\nMore stringent to shift like original.");
         if (ImGui::SliderFloat("Expected Max", &CachedCB::expected_max, 0.001f, 2.f, "%.3f"))
            UserConfigSet(CachedCB::reshadesave_expected_max, CachedCB::expected_max);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Multiplier, reduce to cause white clipping.");
         DrawResetButton(CachedCB::expected_max, CachedCB::expected_max_def, CachedCB::reshadesave_expected_max);
         ImGui::EndDisabled();
         
         if (is_sdr) ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::CUSTOM_HDRTONEMAPONSDR, "Allow Use In SDR", "Use the new tonemap also in SDR.", false);

         ImGui::NewLine();
         DrawColoredSubHeader("YCbCr Luminance & Saturation Curve Look Up Table (LUT)");

         auto rm = MemoryHack::ptr_RenderManagerLite(); ASSERT_MSG(rm, "LUTBiasCache: RenderManagerLite is null");
         auto r = rm->render; ASSERT(r);
         auto d = r->data; ASSERT(d);
         
         if (ImGui::SliderFloat("Saturation Power", &LUTBuilderGPU::saturate_power, 0.f, 3.f))
         {
            UserConfigSet(LUTBuilderGPU::reshadesave_saturate_power, LUTBuilderGPU::saturate_power);
            LUTBuilderGPU::ForceDirty();
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Multiplier, increase to widen the saturation window/band, reducing blowout.");
         if (DrawResetButton(LUTBuilderGPU::saturate_power, LUTBuilderGPU::saturate_power_def, LUTBuilderGPU::reshadesave_saturate_power)) LUTBuilderGPU::ForceDirty();

         //ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGray());
         ImGui::BeginDisabled(is_sdr);
         if (ImGui::SliderFloat("Saturation Power HDR Stops", &LUTBuilderGPU::saturate_power_hdrstops, 0.f, 1.f))
         {
            UserConfigSet(LUTBuilderGPU::reshadesave_saturate_power_hdrstops, LUTBuilderGPU::saturate_power_hdrstops);
            LUTBuilderGPU::ForceDirty();
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Multiplier to above, automatically scaling based on HDR stops from nits sliders.");
         if (DrawResetButton(LUTBuilderGPU::saturate_power_hdrstops, LUTBuilderGPU::saturate_power_hdrstops_def, LUTBuilderGPU::reshadesave_saturate_power_hdrstops)) LUTBuilderGPU::ForceDirty();
         ImGui::EndDisabled();
            

         #if DEVELOPMENT
            ImGui::Checkbox("Bypass", &LUTBuilderGPU::bypass); ImGui::SameLine();
            if (ImGui::Button("Force Update")) LUTBuilderGPU::ForceDirty();
         #endif
         
         if (ImGui::Button("Graph of Curve (Desmos)")) OpenURL("https://www.desmos.com/calculator/u3bhz0bn62");

         if (UserSettingsMisc::imgui_show_advanced)
         {
            ImGui::NewLine();
            DrawColoredSubHeader("Debug");

            ImGui::InputInt("rndr::Render->tone_map", &r->tone_map);
            ImGui::InputFloat("rndr::Render->gamma", &r->gamma);
            ImGui::InputFloat("rndr::Render->gamma_rate", &r->gamma_rate);
            ImGui::InputFloat("rndr::Render::Data->lut_scale", &d->lut_scale);
            ImGui::InputInt("rndr::Render->saturate_power", &r->saturate_power);
            ImGui::InputFloat("rndr::Render->saturate_coeff", &r->saturate_coeff[r->saturate_select]);
            if (ImGui::Button("MMPlusMods render_manager.hpp by korenkonder")) OpenURL("https://github.com/korenkonder/MMPlusMods/blob/master/src/MMPlusModsShared/render_manager.hpp");
         }
      }
      ImGui::PopID();
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      ImGui::PushID("###Sharpening");
      if (DrawCollapsingHeaderEnabledColored("Sharpening", ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_RCAS) > 0 && !SSAA::enabled))
      {
         DrawColoredSubHeader("Robust Contrast Adaptive Sharpening (RCAS), for those wanting extra sharpness.");
         if (SSAA::enabled)
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextRed());
            DrawBulletTextWrapped("Currently doesn't support SSAA.");
            ImGui::PopStyleColor();
         }
         else
         {
            if (ImGui::SliderFloat("Strength", &cb_luma_global_settings.GameSettings.RCAS, 0.f, 1.f))
               UserConfigSet("RCAS", cb_luma_global_settings.GameSettings.RCAS);
            DrawResetButton(cb_luma_global_settings.GameSettings.RCAS, default_luma_global_game_settings.RCAS, "RCAS");
         }
      }
      ImGui::PopID();
      
      ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_RCAS, cb_luma_global_settings.GameSettings.RCAS > 0.f && !SSAA::enabled); // value -> def

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###ProgressBar");
      if (DrawCollapsingHeaderEnabledColored("Progress Bar", ShaderDefineInfo::Get(ShaderDefineInfo::CUSTOM_PROGRESSBAR) > 0))
      {
         ProgressBar::OnUI();
      }
      ImGui::PopID();
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::PushID("###UI");
      if (DrawCollapsingHeaderEnabledColored("UI", !UserSettingsMisc::is_draw_game_ui || !UserSettingsMisc::draw_game_ui_text || UserSettingsMisc::is_skip_until_ui || ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_SEPARABLEUI)))
      {
         DrawColoredSubHeader("Allow UI to draw?");
         
         int draw_game_ui_text_int = UserSettingsMisc::draw_game_ui_text;
         if (ImGui::Combo("Draw UI Text", &draw_game_ui_text_int, "Off\0On\0On (if not paused in PV)\0"))
         {
            UserConfigSet("IsUIText", draw_game_ui_text_int);
            UserSettingsMisc::draw_game_ui_text = draw_game_ui_text_int;
         }
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Skips text (at least subtitles) after scene rendering.");
         if (DrawResetButton(draw_game_ui_text_int, 1, "IsUIText"))
            UserSettingsMisc::draw_game_ui_text = draw_game_ui_text_int;

         if (ImGui::Checkbox("Draw UI", &UserSettingsMisc::is_draw_game_ui))
            UserConfigSet("IsUI", UserSettingsMisc::is_draw_game_ui);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("If off, will discard all UI sprite shaders after scene rendering.");
         DrawResetButton(UserSettingsMisc::is_draw_game_ui, true, "IsUI");

         ImGui::BeginDisabled(ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_SEPARABLEUI));
         if (ImGui::Checkbox("Skip Until UI", &UserSettingsMisc::is_skip_until_ui))
            UserConfigSet("IsSkipUntilUI", UserSettingsMisc::is_skip_until_ui);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            ImGui::SetTooltip("Skip all rendering until the first UI draw.");
         DrawResetButton(UserSettingsMisc::is_skip_until_ui, false, "IsSkipUntilUI");
         ImGui::EndDisabled();

         ImGui::NewLine();
         DrawColoredSubHeader("Draws UI on a separate texture, allowing for processing.");

         bool is_sepui = ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::CUSTOM_SEPARABLEUI, "Enable", "Draws UI on a separate texture.");

         ImGui::BeginDisabled(!is_sepui);
         if (ImGui::SliderFloat("Transparency", &cb_luma_global_settings.GameSettings.UITransparency, 0.f, 1.f))
            UserConfigSet("UITransparency", cb_luma_global_settings.GameSettings.UITransparency);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("UI transparency multiplier.\n(Idk, this feature is dumb and will prob get removed.)");
         DrawResetButton(cb_luma_global_settings.GameSettings.UITransparency, default_luma_global_game_settings.UITransparency, "UITransparency");
         ImGui::EndDisabled();
      }
      ImGui::PopID();
      if (ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_SEPARABLEUI)) UserSettingsMisc::is_skip_until_ui = false; // force off

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      // ImGui::PushID("###RenderResolution");
      // if (!RenderTracker::IsResolutionRenderEqualsOutput() && !SSAA::enabled && DrawCollapsingHeaderEnabledColored("Render Resolution Mismatch", true, false, ImVec4(0.7f, 0.5f, 0.5f, 1.f)))
      // {
      //    DrawColoredSubHeader("Though not major, the game's internal render resolution is not a perfect match.");
      //    DrawBulletTextWrapped("Render Resolution: %dx%d", RenderTracker::res_main_color_size.x, RenderTracker::res_main_color_size.y);
      //    DrawBulletTextWrapped("Output Resolution: %dx%d", static_cast<uint>(cb_luma_global_settings.SwapchainSize.x), static_cast<uint>(cb_luma_global_settings.SwapchainSize.y));
      //    DrawBulletTextWrapped("This can happen even with 16:9, it's dumb!");
      //    DrawBulletTextWrapped("Consider: "); ImGui::SameLine();
      //    if (ImGui::Button("MegaMixPlusFix by Lyall (GitHub)")) PathOrURLOpen("https://github.com/Lyall/MegaMixPlusFix/releases");
      // }
      // ImGui::PopID();

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      if (UserSettingsMisc::imgui_show_advanced) ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      if (UserSettingsMisc::imgui_show_advanced && !is_sdr && DrawCollapsingHeaderEnabledColored("Fake BT2020 (Gamut Expansion)", ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_FAKEBT2020)))
      {
         DrawColoredSubHeader("Fake saturation from gamma tomfoolery.");

         DrawBulletTextWrapped("if on, you'll want Gamma Correction \"Perceptual\" mode to control shadows.");
         
         bool def = ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::CUSTOM_FAKEBT2020, "Fake BT2020", "A gamma utilizing gamut expansion.");
         
         is_disabled = !def;
         if (is_disabled) ImGui::BeginDisabled();
         {
            if (ImGui::SliderFloat("Fake BT2020: Chrominance", &cb_luma_global_settings.GameSettings.FakeBT2020Chroma, 0.f, 1.f, "%.4f"))
               UserConfigSet("FakeBT2020Chroma", cb_luma_global_settings.GameSettings.FakeBT2020Chroma);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("A gamma utilizing gamut expansion.\nThis is the amount of chrominance/saturation boost.");
            DrawResetButton(cb_luma_global_settings.GameSettings.FakeBT2020Chroma, default_luma_global_game_settings.FakeBT2020Chroma, "FakeBT2020Chroma");

            if (ImGui::SliderFloat("Fake BT2020: Luminance", &cb_luma_global_settings.GameSettings.FakeBT2020Luma, 0.f, 1.f, "%.4f"))
               UserConfigSet("FakeBT2020Luma", cb_luma_global_settings.GameSettings.FakeBT2020Luma);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("A gamma utilizing gamut expansion.\nExpansion darkens/deepens color, and this is the amount.");
            DrawResetButton(cb_luma_global_settings.GameSettings.FakeBT2020Luma, default_luma_global_game_settings.FakeBT2020Luma, "FakeBT2020Luma");
         }
         if (is_disabled) ImGui::EndDisabled(); 
      }

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      if (UserSettingsMisc::imgui_show_advanced && !is_sdr && DrawCollapsingHeaderEnabledColored("RenoDX Color Grading", ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_COLORGRADE)))
      {
         DrawColoredSubHeader("RenoDX luminance color grading, like a user audio equalizer.");
         
         int def = ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_COLORGRADE, "Color Grading: Mode", { "Off", "Before UI", "After UI" }, "If inserted, when?");
      
         ImGui::BeginDisabled(def == 0); 
         {
            if (ImGui::SliderFloat("Color Grading: Contrast", &cb_luma_global_settings.GameSettings.CGContrast, 0.f, 2.f, "%.4f"))
               UserConfigSet("CGContrast", cb_luma_global_settings.GameSettings.CGContrast);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("RenoDX power based contrast.");
            DrawResetButton(cb_luma_global_settings.GameSettings.CGContrast, default_luma_global_game_settings.CGContrast, "CGContrast");
         
            if (ImGui::SliderFloat("Color Grading: Contrast Mid Gray", &cb_luma_global_settings.GameSettings.CGContrastMidGray, 0.f, 500.f))
               UserConfigSet("CGContrastMidGray", cb_luma_global_settings.GameSettings.CGContrastMidGray);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Contrast's mid gray value to stretch in/out luminance.");
            DrawResetButton(cb_luma_global_settings.GameSettings.CGContrastMidGray, default_luma_global_game_settings.CGContrastMidGray, "CGContrastMidGray");
         
            if (ImGui::SliderFloat("Color Grading: Highlights", &cb_luma_global_settings.GameSettings.CGHighlightsStrength, 0.f, 2.f))
               UserConfigSet("CGHighlightsStrength", cb_luma_global_settings.GameSettings.CGHighlightsStrength);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("RenoDX highlights boost/compress.");
            DrawResetButton(cb_luma_global_settings.GameSettings.CGHighlightsStrength, default_luma_global_game_settings.CGHighlightsStrength, "CGHighlightsStrength");
         
            if (ImGui::SliderFloat("Color Grading: Highlights Mid Gray", &cb_luma_global_settings.GameSettings.CGHighlightsMidGray, 0.f, 500.f))
               UserConfigSet("CGHighlightsMidGray", cb_luma_global_settings.GameSettings.CGHighlightsMidGray);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Highlights mid gray / threshold value to manipulate luminance around.");
            DrawResetButton(cb_luma_global_settings.GameSettings.CGHighlightsMidGray, default_luma_global_game_settings.CGHighlightsMidGray, "CGHighlightsMidGray");
     
            if (ImGui::SliderFloat("Color Grading: Shadows", &cb_luma_global_settings.GameSettings.CGShadowsStrength, 0.f, 2.f))
               UserConfigSet("CGShadowsStrength", cb_luma_global_settings.GameSettings.CGShadowsStrength);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("RenoDX shadows boost/compress.");
            DrawResetButton(cb_luma_global_settings.GameSettings.CGShadowsStrength, default_luma_global_game_settings.CGShadowsStrength, "CGShadowsStrength");
         
            if (ImGui::SliderFloat("Color Grading: Shadows Mid Gray", &cb_luma_global_settings.GameSettings.CGShadowsMidGray, 0.f, 500.f))
               UserConfigSet("CGShadowsMidGray", cb_luma_global_settings.GameSettings.CGShadowsMidGray);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Shadows mid gray / threshold value to manipulate luminance around.");
            DrawResetButton(cb_luma_global_settings.GameSettings.CGShadowsMidGray, default_luma_global_game_settings.CGShadowsMidGray, "CGShadowsMidGray");
         }
         ImGui::EndDisabled();

         ImGui::NewLine(); ///////////

         int cg_def_sat = ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_COLORGRADE_SATORDER, "Color Grading: Saturation Order",
            { "Off", "Before UI (In standard BT709)", "After UI (In wide BT2020)" }, nullptr);
         ImGui::BeginDisabled(cg_def_sat == 0); 
         if (ImGui::SliderFloat("Color Grading: Saturation", &cb_luma_global_settings.GameSettings.CGSaturation, 0.f, 2.f, "%.4f"))
            UserConfigSet("CGSaturation", cb_luma_global_settings.GameSettings.CGSaturation);
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Global multiplier for chrominance/saturation.");
         DrawResetButton(cb_luma_global_settings.GameSettings.CGSaturation, default_luma_global_game_settings.CGSaturation, "CGSaturation");
         ImGui::EndDisabled();
      }

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      // HDR Tonemapper Settings
      if (UserSettingsMisc::imgui_show_advanced && (!is_sdr || ShaderDefineInfo::GetB(ShaderDefineInfo::CUSTOM_HDRTONEMAPONSDR)) && ImGui::CollapsingHeader("(Debug) Tonemapper Miscellaneous"))
      {
         DrawColoredSubHeader("Controls how colors are clamped down to fit display.");

         {
            ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_TONEMAP_SCALING, "Tonemapper Scaling",
               {"Luminance (Natural / Vanilla)", "Max Channel (Unnatural Saturation Preserve?)"},
               "The pivot for the tonemapper to use and scale color.");
         }

         {
            // CUSTOM_PCC_QUALITY
            bool def = ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_PCC_QUALITY, "Per-Channel Blowout: Quality", {"Normal (Luminance Revert)", "High (UCS Blend) (NOT WORTH!)"}, "Low simply reverts luminance to maintain hue/chrominance change.\nHigh will use UCS to blend to new hue/chrominance.");
         }

         // CUSTOM_PERCHANNELLUMAEMULATE
         {
            if (ImGui::SliderFloat("Per-Channel Luminance Reduction: Strength", &cb_luma_global_settings.GameSettings.PerChannelLuminanceReductionEmulateStrength, 0.f, 1.f, "%.4f"))
               UserConfigSet("PerChannelLuminanceReductionEmulateStrength", cb_luma_global_settings.GameSettings.PerChannelLuminanceReductionEmulateStrength);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Emulate the luminance loss from LDR per-channel tonemapping on bright single channel colors.");
            DrawResetButton(cb_luma_global_settings.GameSettings.PerChannelLuminanceReductionEmulateStrength, default_luma_global_game_settings.PerChannelLuminanceReductionEmulateStrength, "PerChannelLuminanceReductionEmulateStrength");

            ShaderDefineInfo::Set(ShaderDefineInfo::CUSTOM_PERCHANNELLUMAEMULATE, cb_luma_global_settings.GameSettings.PerChannelLuminanceReductionEmulateStrength > 0);
         }

         // is_disabled = tonemap_def == 0 || scaling_def != 0;
         {
            ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_TONEMAP_CLAMP, "Tonemapper Clamp",
               {"Unclamped (Up to Display)", "Per-Channel Clamp (Blows Out / Vanilla)", "Max Channel Clamp (Unnatural Saturation Preserve?)"},
               "How should overshoots from HDR tonemap be handled.");
         }

         {
            ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_CLAMP_PEAK, "Output Clamp Peak",
               {"Unclamped (Up to Display)", "Per-Channel Clamp (Blows Out / Vanilla)", "Max Channel Clamp (Unnatural Saturation Preserve?)", "Per-Channel Rolloff Slightly Above Peak (Blows Out / Vanilla+)"},
               "Clamp of the very final output color to display.");
         }
      }

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      if (UserSettingsMisc::imgui_show_advanced && ImGui::CollapsingHeader("(Debug) Rendering Miscellaneous"))
      {
         DrawColoredSubHeader("Various debug views.");

         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_TESTBGSPRITES, "Background Sprites",
            { "Off", "Background Sprites Only", "3D Only" },
            "For testing Background Sprite layering (aka Composite Back).");

         ShaderDefineInfo::UIDropDown(ShaderDefineInfo::CUSTOM_UPGRADE_DEBUG, "Tonemap Upgrade Inputs",
            { "Off", "Raw HDR", "Neutral SDR", "Graded SDR" },
            "Unclamping for HDR output is computed by applying"
                   "\nthe delta of the color grading (luminance, chrominance, hue)."
                   "\n"
                   "\n[Off]"
                   "\nResult of applying delta onto Raw HDR."
                   "\n"
                   "\n[Raw HDR]"
                   "\nThe HDR input before any blowout & grading."
                   "\n"
                   "\n[Neutral SDR]"
                   "\nRaw HDR input tonemapped by luminance, used as the initial value."
                   "\n"
                   "\n[Graded SDR]"
                   "\nThe original SDR output, used as final value.");

         ShaderDefineInfo::UIToggleCheckmark(ShaderDefineInfo::CUSTOM_TONEMAP_IDENTIFY, "Tonemap Variant Identify",
            "At the top of the screen, draw which tonemap variant is being used this frame using the newly given ID in binary representation.");
      }

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      if (UserSettingsMisc::imgui_show_advanced && ImGui::CollapsingHeader("(Debug) Camera"))
      {
         DrawColoredSubHeader("Readouts of variables for the main camera.");

         float3 camera_pos = float3(*MemoryHack::ptr_CameraPosX(), *MemoryHack::ptr_CameraPosY(), *MemoryHack::ptr_CameraPosZ());
         ImGui::InputFloat3("World: Position", &camera_pos.x, "%.6f", ImGuiInputTextFlags_ReadOnly);
         
         float3 camera_target = float3(*MemoryHack::ptr_CameraTargetX(), *MemoryHack::ptr_CameraTargetY(), *MemoryHack::ptr_CameraTargetZ());
         ImGui::InputFloat3("World: Target", &camera_target.x, "%.6f", ImGuiInputTextFlags_ReadOnly);

         float3 camera_dir = float3(camera_target.x - camera_pos.x, camera_target.y - camera_pos.y, camera_target.z - camera_pos.z);
         float camera_dist = sqrtf(camera_dir.x * camera_dir.x + camera_dir.y * camera_dir.y + camera_dir.z * camera_dir.z);
         ImGui::InputFloat("Target Distance", &camera_dist, 0.f, 0.f, "%.6f", ImGuiInputTextFlags_ReadOnly);

         ImGui::NewLine();
         
         bool camera_lookat_mode = *MemoryHack::ptr_CameraLookAtMode() != 0;
         ImGui::Text("Look At Mode: "); ImGui::SameLine();

         ImGui::PushStyleColor(ImGuiCol_Text, !camera_lookat_mode ? Color_TextGreen() : Color_TextGray());
         ImGui::Text("Normal Euler "); ImGui::SameLine();
         ImGui::PopStyleColor();
         
         ImGui::PushStyleColor(ImGuiCol_Text, camera_lookat_mode ? Color_TextGreen() : Color_TextGray());
         ImGui::Text("Custom Up");
         ImGui::PopStyleColor();
         
         ImGui::BeginDisabled(!camera_lookat_mode);
         float3 camera_up = float3(*MemoryHack::ptr_CameraLookAtCustomUpX(), *MemoryHack::ptr_CameraLookAtCustomUpY(), *MemoryHack::ptr_CameraLookAtCustomUpZ());
         ImGui::InputFloat3("Up", &camera_up.x, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::EndDisabled();

         ImGui::NewLine();
         
         ImGui::InputFloat("Roll", MemoryHack::ptr_CameraRollDegrees(), 0.f, 0.f, "%.4f Degrees", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat("Vertical FOV", MemoryHack::ptr_CameraFovVertDegrees(), 0.f, 0.f, "%.4f Degrees", ImGuiInputTextFlags_ReadOnly);

         float2 camera_nearfar = float2(*MemoryHack::ptr_CameraNear(), *MemoryHack::ptr_CameraFar());
         ImGui::InputFloat2("World: Clip Planes", &camera_nearfar.x, "%.4f", ImGuiInputTextFlags_ReadOnly);
         float2 camera_nearfar_inv = float2(1.f / camera_nearfar.x, 1.f / camera_nearfar.y);
         ImGui::InputFloat2("World: Clip Planes Inv.", &camera_nearfar_inv.x, "%.6f", ImGuiInputTextFlags_ReadOnly);

         ImGui::NewLine();

         float4 camera_aspect_offset = float4(*MemoryHack::ptr_AspectOffsetRight(), *MemoryHack::ptr_AspectOffsetLeft(), *MemoryHack::ptr_AspectOffsetDown(), *MemoryHack::ptr_AspectOffsetUp());
         ImGui::InputFloat4("Aspect Offset (R/L/D/U)", &camera_aspect_offset.x, "%.4f", ImGuiInputTextFlags_ReadOnly);

         ImGui::NewLine();
         DrawColoredSubHeader("Readouts of matrices (left-handed) for the main camera.");

         // ImGui::NewLine();
         // ImGui::InputFloat4("View 0", &Camera::mat_view.m00, "%.6f", ImGuiInputTextFlags_ReadOnly);
         // ImGui::InputFloat4("View 1", &Camera::mat_view.m10, "%.6f", ImGuiInputTextFlags_ReadOnly);
         // ImGui::InputFloat4("View 2", &Camera::mat_view.m20, "%.6f", ImGuiInputTextFlags_ReadOnly);
         // ImGui::InputFloat4("View 3", &Camera::mat_view.m30, "%.6f", ImGuiInputTextFlags_ReadOnly);
         //
         // ImGui::NewLine();
         // ImGui::InputFloat4("Proj 0", &Camera::mat_proj.m00, "%.6f", ImGuiInputTextFlags_ReadOnly);
         // ImGui::InputFloat4("Proj 1", &Camera::mat_proj.m10, "%.6f", ImGuiInputTextFlags_ReadOnly);
         // ImGui::InputFloat4("Proj 2", &Camera::mat_proj.m20, "%.6f", ImGuiInputTextFlags_ReadOnly);
         // ImGui::InputFloat4("Proj 3", &Camera::mat_proj.m30, "%.6f", ImGuiInputTextFlags_ReadOnly);

         // ImGui::NewLine();
         ImGui::InputFloat4("ViewProj 0", &Camera::Matrix::mat_viewproj.m00, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("ViewProj 1", &Camera::Matrix::mat_viewproj.m10, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("ViewProj 2", &Camera::Matrix::mat_viewproj.m20, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("ViewProj 3", &Camera::Matrix::mat_viewproj.m30, "%.6f", ImGuiInputTextFlags_ReadOnly);

         ImGui::NewLine(); // 4x3
         ImGui::InputFloat4("World 0", &Camera::Matrix::mat_world.m00, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("World 1", &Camera::Matrix::mat_world.m10, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("World 2", &Camera::Matrix::mat_world.m20, "%.6f", ImGuiInputTextFlags_ReadOnly);

         ImGui::NewLine();
         ImGui::InputFloat4("Transform 0", &Camera::Matrix::mat_transform.m00, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("Transform 1", &Camera::Matrix::mat_transform.m10, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("Transform 2", &Camera::Matrix::mat_transform.m20, "%.6f", ImGuiInputTextFlags_ReadOnly);
         ImGui::InputFloat4("Transform 3", &Camera::Matrix::mat_transform.m30, "%.6f", ImGuiInputTextFlags_ReadOnly);
      }
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
#if INCLUDE_MMPLUSMODSSHARED
      ImGui::PushID("###RenderManager");
      if (UserSettingsMisc::imgui_show_advanced && ImGui::CollapsingHeader("(Debug) RenderManager"))
      {
         MemoryHack::KorenKonderRenderManager::ImGuiDraw();
      }
      ImGui::PopID();
#endif
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      if (UserSettingsMisc::imgui_show_advanced && ImGui::CollapsingHeader("(Debug) Info"))
      {
         DrawColoredSubHeader("Various debug values/stats.");
         
         const int ti = TonemapInfo::GetIndexOnlyIfDrawn(TonemapInfo::tonemapinfo_prev);
         
         std::string s = "Tonemap Uber Variant: " + std::to_string(ti);
         ImGui::BulletText(s.c_str());
         
         std::string s99 = "Tonemap Debug Info: " + (TonemapInfo::GetIndexOnlyIfDrawn(TonemapInfo::tonemapinfo_prev) >= 0 ? static_cast<std::string>(TonemapInfo::TonemapDebugInfo[ti]) : "N/A");
         ImGui::BulletText(s99.c_str());
         
         std::string s1 = "Drawn Final: " + std::to_string(TonemapInfo::GetDrawnFinal(TonemapInfo::tonemapinfo_prev));
         ImGui::BulletText(s1.c_str());
         
         std::string s6 = "Drawn Sprites HPBarDelta: " + std::to_string(TonemapInfo::GetDrawnHPBarDelta(TonemapInfo::tonemapinfo_prev));
         ImGui::BulletText(s6.c_str());
         
         // std::string s5 = "FMV Mode Detected: " + std::to_string(TonemapInfo::GetIsFMV(Globals::TonemapInfoBackup));
         // ImGui::BulletText(s5.c_str());
         
         std::string s4 = "Swapchain Change Count: " + std::to_string(SwapchainInfo::change_count);
         ImGui::BulletText(s4.c_str());
         
         // std::string s7 = "Auto-Exposure Fix Is Allow Draw: " + std::to_string(AutoExposureFix::);
         // ImGui::BulletText(s7.c_str());

         std::string s9 = "Auto-Exposure Fix Ring Buffer Index Override: " + std::to_string(AutoExposureFix::viewport_curr_index);
         ImGui::BulletText(s9.c_str());

         std::string s14 = "Auto-Exposure Fix Timer: " + std::to_string(AutoExposureFix::timer.remaining_sec) + " sec";
         ImGui::BulletText(s14.c_str());

         std::string s3 = "Tonemapper Peak Cached: " + std::to_string(cb_luma_global_settings.GameSettings.TonemapperPeakCached);
         ImGui::BulletText(s3.c_str());
         
         std::string s8 = "Tonemapper Max Expected Cached: " + std::to_string(cb_luma_global_settings.GameSettings.TonemapperMaxExpectedCached);
         ImGui::BulletText(s8.c_str());

         std::string s10 = "Intermediate Scaling Cached: " + std::to_string(cb_luma_global_settings.GameSettings.IntermediateScalingCached);
         ImGui::BulletText(s10.c_str());

         std::string s15 = "SeparateUIBrightness Timer: " + std::to_string(SeparateUIBrightness::transition_timer.remaining_sec) + " sec";
         ImGui::BulletText(s15.c_str());

         // std::string s11 = "OS Time ms: " + std::to_string(TimerTimestamp::ms_curr);
         // ImGui::BulletText(s11.c_str());

         std::string s12 = "SSS State: " + std::to_string(RenderTracker::sss_state_imgui);
         ImGui::BulletText(s12.c_str());

         std::string s13 = "NPR Contour Drawn: " + std::to_string(RenderTracker::IsDrawnNPRContourLastFrame());
         ImGui::BulletText(s13.c_str());
         
      }

      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

#if DEVELOPMENT
      ImGui::PushID("###Passes");
      if (UserSettingsMisc::imgui_show_advanced && ImGui::CollapsingHeader("(DEVELOPMENT) Render Passes"))
      {
         DrawColoredSubHeader("Passes executed this frame.");

         RenderTracker::Passes::ImGuiHistory();
      }
      ImGui::PopID();
#endif
      
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

#if DEVELOPMENT
      if (UserSettingsMisc::imgui_show_advanced && ImGui::CollapsingHeader("(DEVELOPMENT) LUTBuilderScan"))
      {
         // for each list scanned_lut_res
         ImGui::Text("LUT Resource Handles:");
         for (const uint64_t lut_res : LUTBuilderScan::scanned_lut_res)
         {
            if (LUTBuilderScan::prev_used_res == lut_res) ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGreen());
            ImGui::BulletText(std::to_string(lut_res).c_str());
            if (LUTBuilderScan::prev_used_res == lut_res) ImGui::PopStyleColor();
         }
      }
#endif
      
      ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////
      
      if (ImGui::Checkbox("Show Extra Settings", &UserSettingsMisc::imgui_show_advanced)) UserConfigSet("UIIsAdvanced", UserSettingsMisc::imgui_show_advanced);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Reveal settings for power users, requires more reading.");

      ImGui::SameLine();
      ImGui::Text("|");
      ImGui::SameLine();
      if (ImGui::Checkbox("Hide README", &UserSettingsMisc::imgui_readme_done)) UserConfigSet("UIIsReadmeDone", UserSettingsMisc::imgui_readme_done);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Toggle showing README.");

      ImGui::SameLine();
      ImGui::Text("|");
      ImGui::SameLine();
      if (ImGui::Checkbox("Hide ImGui Cursor", &UserSettingsMisc::imgui_hide_cursor)) UserConfigSet("UIHideCursor", UserSettingsMisc::imgui_hide_cursor);
      {
         UserConfigSet("UIHideCursor", UserSettingsMisc::imgui_hide_cursor);
         ImGuiIO& io = ImGui::GetIO();
         io.MouseDrawCursor = !UserSettingsMisc::imgui_hide_cursor;
      }
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Toggle hiding ImGui built-in cursor, though you might be left with none if the game doesn't allow the OS's.");

      if (ImGui::Button("Force Save Luma.toml")) Config::Save();
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("For the paranoid, force a write to file.");

      //ImGui::SameLine();
      //if (ImGui::Button("Open Luma.log")) OpenFilePath(Installation::Paths::log.string().c_str());
      //if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Logging to inspect errors.");

      ImGui::SameLine();
      if (ImGui::Button("Panic Reset")) ResetAllGraphicsStates(false);
      if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("If anything acts up, try this to reset all states as if the game restarted or resolution changed.");

      if (UserSettingsMisc::imgui_show_advanced)
      {
         ImGui::SameLine();
         if (ImGui::Button("Restart Game")) Installation::RestartProcess();
         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("Start a new process and terminate self.");
      }

      
      ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      if (ImGui::CollapsingHeader("Screen Recording Troubleshoot"))
      {
         DrawColoredSubHeader("Issue");
         DrawBulletTextWrapped("Default output is HDR10, accommodating both HDR and SDR use.");
         DrawBulletTextWrapped("Your OS presents it correctly, but screen recording may get confused, leading to washed out color.");

         ImGui::NewLine();
         DrawColoredSubHeader("Option 1: Force SDR Output");
         DrawBulletTextWrapped("Force SDR 8-but output.");
         static bool is_changed = false;
         if (!is_changed)
         {
            if (ImGui::Button(std::format("{} flag file: \"{}\"", !OutputHandling::HasFlag8() ? "Write" : "Delete", OutputHandling::flag_8).c_str()))
               is_changed = OutputHandling::ChangeFlag8(!OutputHandling::HasFlag8());
         }
         else
         {
            ImGui::PushStyleColor(ImGuiCol_Text, Color_TextGreen());
            DrawBulletTextWrapped(std::format("{} flag file, restart game to take effect.", !OutputHandling::HasFlag8() ? "Wrote" : "Deleted").c_str());
            ImGui::PopStyleColor();
         }

         ImGui::NewLine();
         DrawColoredSubHeader("Option 2: Configure to Record HDR");
         DrawBulletTextWrapped("OBS is my go-to for HDR10 PQ.\nSearch online for guides.");
      }

      if (ImGui::CollapsingHeader("ReShade Instructions"))
      {
         DrawColoredSubHeader("ReShade is still installable if needed.");
         ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("Open the game folder.")) OpenFilePath(Installation::Paths::exe.string().c_str());
         DrawBulletTextWrapped("Download the Full Addon Support version."); ImGui::SameLine(); if (ImGui::Button("ReShade")) OpenURL("https://reshade.me/");
         DrawBulletTextWrapped("Open the exe file as an archive (7z, WinRAR, etc.)");
         DrawBulletTextWrapped("Drag out \"ReShade64.dll\" next to the game's executable.");
      }

      if (ImGui::CollapsingHeader("Update Instructions"))
      {
         DrawColoredSubHeader("Override files.");
         DrawBulletTextWrapped("Automatic: \"Clean Update Mod\" on DivaModManager.");
         DrawBulletTextWrapped("Manual: Download, drag in, replace.");
         ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("GameBanana")) OpenURL("https://gamebanana.com/mods/644390");
      }

      if (ImGui::CollapsingHeader("Uninstall Instructions"))
      {
         DrawColoredSubHeader("Delete 1 file and 1 folder.");
         
         ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("Open the game folder.")) OpenFilePath(Installation::Paths::exe.string().c_str());
         DrawBulletTextWrapped("Delete \"dxgi.dll\"");
         DrawBulletTextWrapped("Delete \"Luma\"");
      }

#if DEVELOPMENT
      //if (ImGui::Button("Hi"))
      //{
      //   auto rm = MemoryHack::ptr_RenderManagerLite();
      //   auto r = rm->render;
      //   auto d = r->data;
      //   ExactResolution::PatchOverride::OriginalInitRenderResolutionCaller(d, cb_luma_global_settings.SwapchainSize.x, cb_luma_global_settings.SwapchainSize.y, 1280, 720, 0, 0, 0);
      //}

      ImGui::Separator();
#endif
   }

#if DEVELOPMENT
   void DrawImGuiDevSettings(DeviceData& device_data) override
   {
      ImGui::Separator();
      
      static ImVec4 color = ImVec4(0.5f, 0.5f, 0.5f, 1.f);

      // push colaspe header
      ImGui::PushStyleColor(ImGuiCol_Header, color);
      if (ImGui::CollapsingHeader("Color Test"))
      {
         ImGui::ColorEdit4("color", &color.x);
         auto s = std::format("({:.3f}, {:.3f}, {:.3f}, {:.3f})", color.x, color.y, color.z, color.w);
         ImGui::InputText("color str", &s[0], s.size() + 1, ImGuiInputTextFlags_ReadOnly);

         ImGui::NewLine();
         ImGui::PushStyleColor(ImGuiCol_Text, color);
         ImGui::BulletText("[Text Header What!]");
         ImGui::PopStyleColor();

         ImGui::PushStyleColor(ImGuiCol_Button, color);
         ImGui::Button("Cool Button");
         ImGui::PopStyleColor();

         if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("This is a cool button.");

         ImGui::PushStyleColor(ImGuiCol_Text, color);
         ImGui::BulletText("Text Very Cool");
         ImGui::PopStyleColor();
      }
      ImGui::PopStyleColor();
   }
#endif
   
   void PrintImGuiAbout() override
   {
      // ImGui::Separator(); ////////////////////////////////////////////////////////////////////////////////////

      ImGui::Text("Build Date:");
      ImGui::BulletText(__DATE__);
      ImGui::BulletText(__TIME__);
      
      ImGui::NewLine();

      ImGui::Text("Credits:");
      ImGui::BulletText("Luma: Pumbo (Filoppi)");
      ImGui::BulletText("RenoDX: clshortfuse");
      ImGui::BulletText("Mod: XgarhontX (DabVeed)");
      ImGui::BulletText("Development Help & Bug Hunter: MLGSmallSmoke35");
      ImGui::BulletText("Bug Hunter, Benchmarker, and Tester: Pikota");
      ImGui::BulletText("Bug Hunter: Pino");
      ImGui::BulletText("Testing & Suggestions: neocodex");
      ImGui::BulletText("Bug Hunter: Jorge");
      ImGui::BulletText("Bug Hunter: ch6rlez");
      ImGui::BulletText("Bug Hunter: ChugTheCreativityJuice");
      ImGui::BulletText("Bug Hunter: gin");
      ImGui::BulletText("Bug Hunter: NevaArt3");
      ImGui::BulletText("Bug Hunter: DolanNorth");
      ImGui::BulletText("Bug Hunter: Yonny Alenjadro");
      ImGui::BulletText("Bug Hunter: Avryl");
      ImGui::BulletText("Researcher: Hedgehog125");
      ImGui::BulletText("Bug Hunter: Perico Space Shipper");
      ImGui::BulletText("Bug Hunter: THE TIMEKEEPERS");

      ImGui::NewLine();
      
      ImGui::Text("Third Party Tools:");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("ReShade")) OpenURL("https://reshade.me/");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("RenoDX")) OpenURL("https://github.com/clshortfuse/renodx");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("ImGui")) OpenURL("https://github.com/ocornut/imgui");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("3Dmigoto")) OpenURL("https://github.com/bo3b/3Dmigoto");
      ImGui::BulletText("Oklab");
      ImGui::BulletText("JzAzBz");
      ImGui::BulletText("Dolby (ICtCp & PQ)");
      ImGui::BulletText("NVIDIA (DLSS)");
      ImGui::BulletText("AMD (FSR)");                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                             
      ImGui::BulletText("DICE (Exponential Tonemap)");
      ImGui::BulletText("Intel"); ImGui::SameLine(); if (ImGui::Button("PresentMon")) OpenURL("https://github.com/gametechdev/presentmon");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("RenderDoc")) OpenURL("https://renderdoc.org/");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("shadPS4")) OpenURL("https://github.com/shadps4-emu/shadps4");
      ImGui::Bullet(); ImGui::SameLine(); if (ImGui::Button("Cheat Engine")) OpenURL("https://github.com/cheat-engine/cheat-engine/");
      ImGui::BulletText("NSA"); ImGui::SameLine(); if (ImGui::Button("ghidra")) OpenURL("https://github.com/nationalsecurityagency/ghidra");
      ImGui::BulletText("Microsoft"); ImGui::SameLine(); if (ImGui::Button("Detours")) OpenURL("https://github.com/microsoft/detours");
      ImGui::BulletText("Google"); ImGui::SameLine(); if (ImGui::Button("Noto Sans")) OpenURL("https://fonts.google.com/noto");
      
      ImGui::NewLine();

      ImGui::Text("Referenced Source Code:");
      
      ImGui::PushID("###XeGTAO"); // push to not conflict buttons
      ImGui::BulletText("XeGTAO"); ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/GameTechDev/XeGTAO");
      ImGui::PopID();

      ImGui::PushID("###Barbatos XeGTAO");
      ImGui::BulletText("Barbatos XeGTAO (for JointBilateralUpsample())");  ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/BarbatosAWLS/Reshade-Shaders/blob/main/Shaders/BaBa_XeGTAO.fx");
      ImGui::PopID();

      ImGui::PushID("###Barbatos DLAA");
      ImGui::BulletText("Barbatos DLAA");  ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/BarbatosAWLS/Reshade-Shaders/blob/main/Shaders/BaBa_DLAA-T.fx");
      ImGui::PopID();

      ImGui::PushID("###KinoBokeh");
      ImGui::BulletText("KinoBokeh");  ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/keijiro/KinoBokeh");
      ImGui::PopID();

      ImGui::PushID("###Painted-DOF");
      ImGui::BulletText("Painted-DOF");  ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/ninjamica/Painted-DOF/blob/main/DOF_Paint.fx");
      ImGui::PopID();

      ImGui::PushID("###XSongPack");
      ImGui::BulletText("XSongPack.dll (memory addresses)");  ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/korenkonder/MMPlusMods/tree/master/src/XSongPack");
      ImGui::PopID();

      ImGui::PushID("###MMPlusModsShared");
      ImGui::BulletText("MMPlusModsShared (memory addresses)");  ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/korenkonder/MMPlusMods/blob/master/src/MMPlusModsShared/render_manager.hpp");
      ImGui::PopID();
      
      ImGui::PushID("###SpecialK");
      ImGui::BulletText("SpecialK (memory addresses)"); ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/SpecialKO/SpecialK/blob/6fe51ee1eca4aee26a59e227ee5402ad3b55fcc0/src/plugins/unclassified.cpp#L1264");
      ImGui::PopID();

      ImGui::PushID("###Display Commander");
      ImGui::BulletText("Display Commander"); ImGui::SameLine(); if (ImGui::Button("Open GitHub Link")) OpenURL("https://github.com/pmnoxx/display-commander");
      ImGui::PopID();
   }
};

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
   if (ul_reason_for_call == DLL_PROCESS_ATTACH)
   {
      // name
      Globals::SetGlobals(PROJECT_NAME, "Hatsune Miku: Project DIVA Mega Mix+ - Luma Mod", "https://gamebanana.com/mods/644390", 0);
      
      // fullscreen state
      prevent_fullscreen_state = true;
      force_borderless = false;

      // event: early
      OutputHandling::OnDLLMainAttachEarly(); // chooses swapchain upgrade
      Installation::OnDLLMainAttachEarly(hModule);

      // texture upgrade
      texture_format_upgrades_type = TextureFormatUpgradesType::AllowedEnabled;
      texture_upgrade_formats = {
         DXGI_FORMAT_R8G8B8A8_UNORM
      };
      texture_format_upgrades_2d_size_filters = 0 | (uint32_t)TextureFormatUpgrades2DSizeFilters::CustomAspectRatio | (uint32_t)TextureFormatUpgrades2DSizeFilters::SwapchainAspectRatio; // Custom for Scene/Render/"Inner", Swapchain for Final -> UI -> Swapchain
      texture_format_upgrades_2d_custom_aspect_ratios = { 16.f / 9.f }; // will get overriden by ExactResolution as needed
      texture_format_upgrades_2d_aspect_ratio_pixel_threshold = 32; // leeway e.g. 1920x1088 // TODO: this is now fixed

      // // samplers
      // enable_samplers_upgrade = true; // even main forward lit breaks for neg lod bias (e.g. sky)
      
      // game
      SetGame<ProjectDivaMegaMix>();
   }

   // Luma core.hpp
   CoreMain(hModule, ul_reason_for_call, lpReserved);

   // event: late
   if (ul_reason_for_call == DLL_PROCESS_ATTACH) LogMessage(3, "OnDllMainLate");
   RenderTracker::OnDLLMainAfterCore(ul_reason_for_call);
   Installation::OnDLLMainLate(hModule, ul_reason_for_call);
   Camera::OnDLLMainLate(hModule, ul_reason_for_call);
   SSAA::OnDLLMainLate(hModule, ul_reason_for_call);
   LUTBuilderGPU::OnDLLMainLate(ul_reason_for_call);
   DrawModeHandler::OnDLLMainLate(ul_reason_for_call);
   ExactResolution::OnDLLMainLate(ul_reason_for_call);
   HighFPS::OnDLLMainLate(hModule, ul_reason_for_call);
   AntiAliasing::OnDLLMainLate(hModule, ul_reason_for_call);

   return TRUE;
} 