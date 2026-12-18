#include "scotland2/shared/modloader.h"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-functions.hpp"
#include "GlobalNamespace/AudioTimeSyncController.hpp"
#include "GlobalNamespace/BasicUIAudioManager.hpp"
#include "config.hpp"
#include "stats.hpp"
#include "core.hpp"

#ifdef LU_UI
void LU_RegisterUI();
bool LU_IsCalibrationRunning();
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

// Moves the latency by half of the average hit offset (max 10 ms per step, max maxDriftMs from the manual value).
void LU_ApplyAutoStep(bool force) {
    auto& c = Cfg();
    auto& s = Stats();
    if (!force && (!c.autoCal || s.n < c.minCuts)) return;
    if (s.n < 10) return;
    float step = LU_SuggestedStepMs();
    float newDrift = std::clamp(c.adaptDrift + step, -c.maxDriftMs, c.maxDriftMs);
    float real = newDrift - c.adaptDrift;
    c.SetCurrent(c.Current() + real, /*manual=*/false);
    c.adaptDrift = newDrift;
    LU_SaveConfig();
    LuLog.info("auto-cal: lateness {} ms over {} cuts -> step {} ms, latency now {} ms (drift {})",
               LU_LatenessMs(), s.n, real, c.Current(), c.adaptDrift);
    LU_ResetStats();
    LU_ApplyLatencyNow();
}


// Suppress the game's standard UI button click while tap calibration is active.
// Calibration metronome/count-in use their own scheduled AudioSources and remain audible.
MAKE_HOOK_MATCH(BasicUIAudioManager_HandleButtonClickEvent,
                &GlobalNamespace::BasicUIAudioManager::HandleButtonClickEvent, void,
                GlobalNamespace::BasicUIAudioManager* self) {
#ifdef LU_UI
    if (LU_IsCalibrationRunning()) return;
#endif
    BasicUIAudioManager_HandleButtonClickEvent(self);
}

// ---- hit-timing collection ----
// Found by name at runtime, so a wrong class/method name only disables auto-calibration (see log).
static int g_devOff = -1;
MAKE_HOOK(ScoreController_HandleNoteWasCut, nullptr, void, Il2CppObject* self, Il2CppObject* nc, void* info) {
    ScoreController_HandleNoteWasCut(self, nc, info);
    if (info && g_devOff >= 0) LU_AddCut(*reinterpret_cast<float*>(reinterpret_cast<char*>(info) + g_devOff));
}
static void LU_InstallCutHook() {
    auto* m = il2cpp_utils::FindMethodUnsafe("", "ScoreController", "HandleNoteWasCut", 2);
    auto* k = il2cpp_utils::GetClassFromName("", "NoteCutInfo");
    if (!m || !k) { LuLog.warn("auto-cal: ScoreController.HandleNoteWasCut / NoteCutInfo not found, disabled"); return; }
    auto* f = il2cpp_functions::class_get_field_from_name(k, "timeDeviation");
    if (!f) { LuLog.warn("auto-cal: NoteCutInfo.timeDeviation not found, disabled"); return; }
    // NoteCutInfo is a value type: field offsets are relative to its unboxed data.
    g_devOff = (int)il2cpp_functions::field_get_offset(f);
    INSTALL_HOOK_DIRECT(LuLog, ScoreController_HandleNoteWasCut, reinterpret_cast<void*>(m->methodPointer));
    LuLog.info("auto-cal: cut hook installed (timeDeviation offset {})", g_devOff);
}

MAKE_HOOK_MATCH(AudioTimeSyncController_StartSong,
                &GlobalNamespace::AudioTimeSyncController::StartSong, void,
                GlobalNamespace::AudioTimeSyncController* self, float startTimeOffset) {
    AudioTimeSyncController_StartSong(self, startTimeOffset);
    auto& c = Cfg();
    g_ats = self;
    if (!c.enabled) return;
    LU_RefreshDevice();
    LU_ApplyAutoStep(false);   // uses the stats of the previous map
    LU_ResetStats();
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
    INSTALL_HOOK(LuLog, BasicUIAudioManager_HandleButtonClickEvent);
    LU_InstallCutHook();
#ifdef LU_UI
    LU_RegisterUI();
#endif
#ifdef LU_PAUSE
    LU_InstallPauseHooks();
#endif
    LuLog.info("LatencyUnlock loaded");
}
