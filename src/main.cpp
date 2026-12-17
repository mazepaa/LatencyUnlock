#include "scotland2/shared/modloader.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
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
static GlobalNamespace::AudioTimeSyncController* g_ats = nullptr;

static void LU_SetAudioLatency(GlobalNamespace::AudioTimeSyncController* self, float value) {
    if (!self) return;
    auto* field = il2cpp_functions::class_get_field_from_name(self->klass, "_audioLatency");
    if (field) il2cpp_functions::field_set_value(reinterpret_cast<Il2CppObject*>(self), field, &value);
}

void LU_ApplyLatencyNow() {
    if (!g_ats || !Cfg().enabled) return;
    LU_SetAudioLatency(g_ats, Cfg().Current() / 1000.0f);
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
    auto* field = il2cpp_functions::class_get_field_from_name(self->klass, "_audioLatency");
    if (field) {
        float old = 0.0f;
        il2cpp_functions::field_get_value(reinterpret_cast<Il2CppObject*>(self), field, &old);
        LuLog.info("game _audioLatency before override: {}", old);
    }
    LU_SetAudioLatency(self, ms / 1000.0f);
    LuLog.info("device='{}' latency set to {} ms", c.activeDevice, ms);
}

extern "C" __attribute__((visibility("default"))) void setup(CModInfo& info) {
    info = modInfo.to_c();
    Paper::Logger::RegisterFileContextId(MOD_ID);
    LU_LoadConfig();
}
extern "C" __attribute__((visibility("default"))) void late_load() {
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
