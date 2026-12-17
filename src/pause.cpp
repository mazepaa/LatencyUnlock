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
#include "uikit.hpp"
#include "config.hpp"
#include "stats.hpp"
#include "core.hpp"
#include <cmath>

static UnityW<UnityEngine::GameObject> g_panel;
static TMPro::TextMeshProUGUI* g_t1 = nullptr;
static TMPro::TextMeshProUGUI* g_t2 = nullptr;

static std::string Line1() { return LUUI::Big(Cfg().Current()); }
static std::string Line2() {
    auto& s = Stats();
    if (s.n < 10) return LUUI::Muted("Статистика: мало ударов");
    float late = LU_LatenessMs();
    char b[260];
    snprintf(b, sizeof b, "Ударов: <b>%d</b>, в среднем <b>%s</b> на <b>%.0f</b> мс\nСовет: <color=%s><b>%+.0f мс</b></color>",
             s.n, late >= 0 ? "позже нот" : "раньше нот", std::abs(late), LUUI::kAccent, LU_SuggestedStepMs());
    return b;
}
static void Refresh() {
    if (g_t1) g_t1->set_text(StringW(Line1()));
    if (g_t2) g_t2->set_text(StringW(Line2()));
}
static void Nudge(float d) {
    Cfg().SetCurrent(Cfg().Current() + d);
    LU_SaveConfig(); LU_ApplyLatencyNow(); Refresh();
}
static void ShowPanel(GlobalNamespace::PauseMenuManager* mgr) {
    if (!Cfg().enabled) return;
    if (g_panel) UnityEngine::Object::Destroy(g_panel.ptr());
    g_t1 = g_t2 = nullptr;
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

    auto t = LUUI::Card(st);
    LUUI::Text(t, LUUI::Title("LATENCYUNLOCK"));
    g_t1 = LUUI::Text(t, Line1());
    LUUI::Text(t, LUUI::DeviceLine());
    g_t2 = LUUI::Text(t, Line2());
    auto row = BSML::Lite::CreateHorizontalLayoutGroup(t);
    row->set_spacing(1.0f);
    auto rt = row->get_transform();
    LUUI::Btn(rt, "-5", []() { Nudge(-5); }, 14);
    LUUI::Btn(rt, "+5", []() { Nudge(5); }, 14);
    LUUI::Btn(rt, "Применить совет", []() { LU_ApplyAutoStep(true); Refresh(); }, 32);
    BSML::Lite::CreateToggle(t, "Авто-калибровка между картами", Cfg().autoCal,
                             [](bool v) { Cfg().autoCal = v; LU_SaveConfig(); });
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
