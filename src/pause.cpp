#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/Camera.hpp"
#include "UnityEngine/Vector3.hpp"
#include "UnityEngine/Quaternion.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "GlobalNamespace/PauseMenuManager.hpp"
#include "config.hpp"
#include "core.hpp"
#include <cmath>

static UnityW<UnityEngine::GameObject> g_panel;
static TMPro::TextMeshProUGUI* g_label = nullptr;
static void Refresh() {
    if (!g_label) return;
    char b[160];
    snprintf(b, sizeof b, "Latency: %.0f ms", Cfg().Current());
    g_label->set_text(StringW(b));
}
static void Nudge(float d) {
    Cfg().SetCurrent(Cfg().Current() + d);
    LU_SaveConfig(); LU_ApplyLatencyNow(); Refresh();
}
static void ShowPanel(GlobalNamespace::PauseMenuManager* mgr) {
    if (!Cfg().enabled) return;
    if (g_panel) UnityEngine::Object::Destroy(g_panel.ptr());
    g_label = nullptr;
    LU_RefreshDevice();
    auto cam = UnityEngine::Camera::get_main();
    if (!cam) return;
    auto ct = cam->get_transform();
    auto head = ct->get_position();
    auto f = ct->get_forward();
    float fx = f.x, fz = f.z, len = std::sqrt(fx * fx + fz * fz);
    if (len < 1e-4f) { fx = 0; fz = 1; len = 1; }
    fx /= len; fz /= len;
    auto& c = Cfg();
    UnityEngine::Vector3 pos{head.x + fx * c.panelForward + fz * c.panelRight,
                             head.y - c.panelDown,
                             head.z + fz * c.panelForward - fx * c.panelRight};
    auto rot = UnityEngine::Quaternion::LookRotation(UnityEngine::Vector3{fx, 0, fz}, UnityEngine::Vector3{0, 1, 0});
    auto screen = BSML::Lite::CreateFloatingScreen({70.0f, 40.0f}, pos, UnityEngine::Vector3{0, 0, 0}, 0.0f, true);
    auto st = screen->get_transform();
    st->set_position(pos); st->set_rotation(rot); st->SetParent(mgr->get_transform(), true);
    g_panel = screen->get_gameObject();
    auto layout = BSML::Lite::CreateVerticalLayoutGroup(st);
    auto t = layout->get_transform();
    g_label = BSML::Lite::CreateText(t, "Latency");
    auto row = BSML::Lite::CreateHorizontalLayoutGroup(t);
    auto rt = row->get_transform();
    BSML::Lite::CreateUIButton(rt, "-5", []() { Nudge(-5); });
    BSML::Lite::CreateUIButton(rt, "+5", []() { Nudge(5); });
    Refresh();
}
static void HidePanel() { if (g_panel) g_panel->SetActive(false); }
MAKE_HOOK_MATCH(PauseMenuManager_ShowMenu, &GlobalNamespace::PauseMenuManager::ShowMenu, void,
                GlobalNamespace::PauseMenuManager* self) {
    PauseMenuManager_ShowMenu(self); ShowPanel(self);
}
MAKE_HOOK_MATCH(PauseMenuManager_StartResumeAnimation, &GlobalNamespace::PauseMenuManager::StartResumeAnimation, void,
                GlobalNamespace::PauseMenuManager* self) {
    HidePanel(); PauseMenuManager_StartResumeAnimation(self);
}
void LU_InstallPauseHooks() {
    INSTALL_HOOK(LuLog, PauseMenuManager_ShowMenu);
    INSTALL_HOOK(LuLog, PauseMenuManager_StartResumeAnimation);
}
