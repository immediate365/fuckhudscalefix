#include "plugin.h"

#include <filesystem>
#include <string>

using namespace plugin;

// Persists the SA-MP 0.3.DL /hudscalefix toggle across sessions.
//
// samp.dll keeps the toggle in a single byte and /hudscalefix simply flips it
// (handler at +0x682E0). Unlike /logurls or /audiomsg it is never written to
// SA-MP's config, so it resets every launch. We restore the saved state once
// samp.dll is loaded, then watch the byte and save whenever it changes.
//
// INI value: Enabled=1 means /hudscalefix is on (samp flag == 0),
//            Enabled=0 means it is off (samp flag == 1, SA-MP's default).

namespace {
    constexpr uintptr_t kHudScaleFlag = 0x151A6E;
    constexpr uintptr_t kToggleHandler = 0x682E0;

    // mov al, byte ptr ds:[samp+0x151A6E] -- used to confirm this is 0.3.DL.
    constexpr BYTE kToggleSignature[] = { 0xA0, 0x6E, 0x1A, 0x15, 0x10 };

    bool g_initialized = false;
    bool g_disabled = false;
    BYTE* g_flag = nullptr;
    BYTE g_lastFlag = 0;
    std::string g_iniPath;

    std::string GetIniPath()
    {
        HMODULE self = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(&GetIniPath), &self);

        char path[MAX_PATH] = {};
        GetModuleFileNameA(self, path, MAX_PATH);
        return std::filesystem::path(path).replace_extension(".ini").string();
    }

    bool IsSupportedSamp(uintptr_t sampBase)
    {
        // The signature embeds the absolute address, which assumes samp.dll was
        // loaded at its preferred base. Relocate the expected bytes accordingly.
        BYTE expected[sizeof(kToggleSignature)];
        memcpy(expected, kToggleSignature, sizeof(expected));
        const uint32_t absFlag = static_cast<uint32_t>(sampBase + kHudScaleFlag);
        memcpy(&expected[1], &absFlag, sizeof(absFlag));

        return memcmp(reinterpret_cast<const void*>(sampBase + kToggleHandler),
                      expected, sizeof(expected)) == 0;
    }

    void SaveState(BYTE flag)
    {
        WritePrivateProfileStringA("HudScaleFix", "Enabled", flag == 0 ? "1" : "0",
                                   g_iniPath.c_str());
    }

    void OnDrawHud()
    {
        if (g_disabled)
            return;

        if (!g_initialized)
        {
            HMODULE hSamp = GetModuleHandleA("samp.dll");
            if (!hSamp)
                return;

            uintptr_t sampBase = reinterpret_cast<uintptr_t>(hSamp);
            if (!IsSupportedSamp(sampBase))
            {
                g_disabled = true; // Unknown samp.dll version: don't touch memory.
                return;
            }

            g_iniPath = GetIniPath();
            g_flag = reinterpret_cast<BYTE*>(sampBase + kHudScaleFlag);

            // Default to enabled when no INI exists yet.
            const UINT enabled =
                GetPrivateProfileIntA("HudScaleFix", "Enabled", 1, g_iniPath.c_str());
            *g_flag = enabled ? 0 : 1;
            g_lastFlag = *g_flag;
            SaveState(g_lastFlag); // Creates the INI on first run.

            g_initialized = true;
            return;
        }

        // /hudscalefix flipped the flag: persist the new state.
        if (*g_flag != g_lastFlag)
        {
            g_lastFlag = *g_flag;
            SaveState(g_lastFlag);
        }
    }
}

class HudScaleFixPlugin
{
public:
    HudScaleFixPlugin()
    {
        Events::drawHudEvent += OnDrawHud;
    }
} hudScaleFixPlugin;
