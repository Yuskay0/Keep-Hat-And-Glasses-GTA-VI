#include "gta6_hook.hpp"
#include <intrin.h>
#include <atomic>

namespace {

struct Config {
    bool enabled = true;
    bool keep_hat = true;
    bool keep_glasses = true;
    bool allow_removal_in_cutscenes = true;
    bool debug_log = false;
};

HMODULE g_self = nullptr;
std::wstring g_dir;
Config g_cfg;
gta6::Logger g_log;
gta6::GameImage g_img;
gta6::HookManager g_hooks;
std::atomic<bool> g_stopping{false};
std::atomic<int> g_logCount{0};
HANDLE g_thread = nullptr;

using KnockPropFn = void(*)(void* mgr, const void* pedRef, void* a3, void* a4, void* a5);

KnockPropFn g_origKnockD520 = nullptr;
KnockPropFn g_origKnockProp1 = nullptr;
KnockPropFn g_origKnockProp2 = nullptr;
KnockPropFn g_origKnockProp3 = nullptr;
KnockPropFn g_origKnockProp4 = nullptr;

uintptr_t CallerRva(void* retAddr) {
    auto a = reinterpret_cast<uintptr_t>(retAddr);
    if (a >= g_img.base && a < g_img.base + g_img.size) return a - g_img.base;
    return a;
}

struct PedInfo {
    uint32_t poolHandle = 0;
    const void* ped = nullptr;
    uint32_t pedId = 0;
    bool isPlayer = false;
};

PedInfo InspectPedRef(const void* pedRef) {
    PedInfo info{};
    if (!pedRef) return info;
    __try {
        info.poolHandle = *reinterpret_cast<const uint32_t*>(
            reinterpret_cast<const uint8_t*>(pedRef) + 0x08);
        info.ped = gta6::ResolvePedFromPoolHandle(g_img.base, info.poolHandle);
        if (info.ped) {
            info.pedId = *reinterpret_cast<const uint32_t*>(
                reinterpret_cast<const uint8_t*>(info.ped) + 0x9C);
            info.isPlayer = gta6::IsPlayerById(g_img.base, info.pedId);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return info;
}

bool HandleKnock(const char* name, bool blockEnabled, const void* pedRef, void* retAddr) {
    PedInfo pi = InspectPedRef(pedRef);
    bool cut = gta6::IsCutscenePlaying(g_img.base);
    bool shouldBlock = g_cfg.enabled && blockEnabled && pi.isPlayer &&
                       (!g_cfg.allow_removal_in_cutscenes || !cut);
    if (g_cfg.debug_log && (pi.isPlayer || g_logCount.load() < 80)) {
        g_logCount.fetch_add(1);
        g_log.Printf("%s caller=+0x%llX handle=0x%X ped=0x%llX id=0x%X isPlayer=%d cut=%d -> %s",
            name,
            static_cast<unsigned long long>(CallerRva(retAddr)),
            pi.poolHandle,
            static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(pi.ped)),
            pi.pedId, pi.isPlayer ? 1 : 0, cut ? 1 : 0,
            shouldBlock ? "BLOCKED" : "PASS");
    }
    return shouldBlock;
}

void DetourKnockD520(void* mgr, const void* pedRef, void* a3, void* a4, void* a5) {
    if (HandleKnock("KnockD520", g_cfg.keep_hat || g_cfg.keep_glasses, pedRef, _ReturnAddress())) return;
    g_origKnockD520(mgr, pedRef, a3, a4, a5);
}

void DetourKnockProp1(void* mgr, const void* pedRef, void* a3, void* a4, void* a5) {
    if (HandleKnock("Knock1", g_cfg.keep_hat, pedRef, _ReturnAddress())) return;
    g_origKnockProp1(mgr, pedRef, a3, a4, a5);
}

void DetourKnockProp2(void* mgr, const void* pedRef, void* a3, void* a4, void* a5) {
    if (HandleKnock("Knock2", g_cfg.keep_glasses, pedRef, _ReturnAddress())) return;
    g_origKnockProp2(mgr, pedRef, a3, a4, a5);
}

void DetourKnockProp3(void* mgr, const void* pedRef, void* a3, void* a4, void* a5) {
    if (HandleKnock("Knock3", g_cfg.keep_hat || g_cfg.keep_glasses, pedRef, _ReturnAddress())) return;
    g_origKnockProp3(mgr, pedRef, a3, a4, a5);
}

void DetourKnockProp4(void* mgr, const void* pedRef, void* a3, void* a4, void* a5) {
    if (HandleKnock("Knock4", g_cfg.keep_hat || g_cfg.keep_glasses, pedRef, _ReturnAddress())) return;
    g_origKnockProp4(mgr, pedRef, a3, a4, a5);
}

void LoadConfig() {
    gta6::SimpleToml toml;
    std::wstring cfgPath = g_dir + L"\\keep_hat_glasses.toml";
    if (toml.Load(cfgPath)) {
        g_cfg.enabled = toml.GetBool("enabled", true);
        g_cfg.keep_hat = toml.GetBool("keep_hat", true);
        g_cfg.keep_glasses = toml.GetBool("keep_glasses", true);
        g_cfg.allow_removal_in_cutscenes = toml.GetBool("allow_removal_in_cutscenes", true);
        g_cfg.debug_log = toml.GetBool("debug_log", false);
    }
}

DWORD WINAPI InitThread(LPVOID) {
    LoadConfig();
    g_log.Open(g_dir + L"\\keep_hat_glasses.log", g_cfg.debug_log);
    g_log.Printf("Keep Hat & Glasses v1.0.0 loaded (enabled=%d, keep_hat=%d, keep_glasses=%d, cutscenes_ok=%d, debug=%d)",
        g_cfg.enabled, g_cfg.keep_hat, g_cfg.keep_glasses,
        g_cfg.allow_removal_in_cutscenes, g_cfg.debug_log);

    if (!g_cfg.enabled) return 0;

    bool found = false;
    for (int i = 0; i < 360 && !g_stopping.load(); ++i) {
        if (gta6::FindGameImage(g_img)) { found = true; break; }
        Sleep(250);
    }
    if (!found) {
        g_log.Printf("ERROR: GTA 6 build 1.0.2.1 image not found");
        return 0;
    }

    g_log.Printf("found game image %s at 0x%llX", g_img.name, static_cast<unsigned long long>(g_img.base));
    if (!g_hooks.Init(g_img.base, g_img.size)) {
        g_log.Printf("ERROR: trampoline slab alloc failed");
        return 0;
    }

    static const uint8_t kPrologueD520[19] = {
        0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,
        0x48,0x81,0xEC,0x08,0x01,0x00,0x00
    };
    static const uint8_t kPrologueKnock123[19] = {
        0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,
        0x48,0x81,0xEC,0xF8,0x00,0x00,0x00
    };
    static const uint8_t kPrologueKnock4[19] = {
        0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,
        0x48,0x81,0xEC,0x88,0x01,0x00,0x00
    };

    int ok = 0;
    if (g_hooks.Install(g_img.base + gta6::rva::kKnockPropD520, kPrologueD520, sizeof(kPrologueD520), 12,
                        reinterpret_cast<void*>(&DetourKnockD520), &g_origKnockD520, &g_log, "KnockD520")) ++ok;
    if (g_hooks.Install(g_img.base + gta6::rva::kKnockProp1, kPrologueKnock123, sizeof(kPrologueKnock123), 12,
                        reinterpret_cast<void*>(&DetourKnockProp1), &g_origKnockProp1, &g_log, "Knock1")) ++ok;
    if (g_hooks.Install(g_img.base + gta6::rva::kKnockProp2, kPrologueKnock123, sizeof(kPrologueKnock123), 12,
                        reinterpret_cast<void*>(&DetourKnockProp2), &g_origKnockProp2, &g_log, "Knock2")) ++ok;
    if (g_hooks.Install(g_img.base + gta6::rva::kKnockProp3, kPrologueKnock123, sizeof(kPrologueKnock123), 12,
                        reinterpret_cast<void*>(&DetourKnockProp3), &g_origKnockProp3, &g_log, "Knock3")) ++ok;
    if (g_hooks.Install(g_img.base + gta6::rva::kKnockProp4, kPrologueKnock4, sizeof(kPrologueKnock4), 12,
                        reinterpret_cast<void*>(&DetourKnockProp4), &g_origKnockProp4, &g_log, "Knock4")) ++ok;

    g_log.Printf("ready (%d/5 hooks active)", ok);
    return 0;
}

} // namespace

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = hModule;
        g_dir = gta6::GetModuleDirectory(hModule);
        DisableThreadLibraryCalls(hModule);
        g_thread = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_stopping.store(true);
        if (g_thread) {
            WaitForSingleObject(g_thread, 1500);
            CloseHandle(g_thread);
            g_thread = nullptr;
        }
        g_hooks.UninstallAll();
        g_log.Close();
    }
    return TRUE;
}
