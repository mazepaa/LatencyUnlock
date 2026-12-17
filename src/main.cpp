#include "scotland2/shared/modloader.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "GlobalNamespace/AudioTimeSyncController.hpp"
#include "config.hpp"
#include "core.hpp"

#ifdef LU_UI
void LU_RegisterUI();
#endif
#ifdef LU_PAUSE
void LU_InstallPauseHooks();
#endif

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};
static UnityW<GlobalNamespace::AudioTimeSyncController> g_ats;

void LU_ApplyLatencyNow() {
    if (!g_ats || !Cfg().enabled) return;
    (void)il2cpp_utils::SetFieldValue(g_ats.ptr(), "_audioLatency", Cfg().Current() / 1000.0f);
    LuLog.info("live latency apply requested: {} ms", Cfg().Current());
}

MAKE_HOOK_MATCH(AudioTimeSyncController_StartSong,
                &GlobalNamespace::AudioTimeSyncController::StartSong, void,
                GlobalNamespace::AudioTimeSyncController* self, float startTimeOffset) {
    AudioTimeSyncController_StartSong(self, startTimeOffset);
    auto& c = Cfg();
    g_ats = self;
    if (!c.enabled) return;
    LU_RefreshDevice();
    float ms = c.Current();
    auto old = il2cpp_utils::GetFieldValue<float>(self, "_audioLatency");
    if (old.has_value()) LuLog.info("game _audioLatency before override: {}", old.value());
    (void)il2cpp_utils::SetFieldValue(self, "_audioLatency", ms / 1000.0f);
    LuLog.info("device='{}' latency set to {} ms", c.activeDevice, ms);
}

MOD_EXPORT_FUNC void setup(CModInfo& info) {
    info = modInfo.to_c();
    Paper::Logger::RegisterFileContextId(MOD_ID);
    LU_LoadConfig();
}
MOD_EXPORT_FUNC void late_load() {
    il2cpp_functions::Init();
    INSTALL_HOOK(LuLog, AudioTimeSyncController_StartSong);
#ifdef LU_UI
    LU_RegisterUI();
#endif
#ifdef LU_PAUSE
    LU_InstallPauseHooks();
#endif
    LuLog.info("LatencyUnlock loaded");
}
