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
    using LUUI::T;
    auto& s = Stats();
    if (s.n < 10) return LUUI::Muted(T("Статистика: мало ударов", "Stats: not enough hits yet"));
    float late = LU_LatenessMs();
    char b[300];
    snprintf(b, sizeof b, "%s <b>%d</b>, %s <b>%s</b> %s <b>%.0f</b> %s\n%s <color=%s><b>%+.0f %s</b></color>",
             T("Ударов:", "Hits:"), s.n, T("в среднем", "on average"),
             late >= 0 ? T("позже нот", "late") : T("раньше нот", "early"), T("на", "by"), std::abs(late), T("мс", "ms"),
             T("Совет:", "Suggestion:"), LUUI::kAccent, LU_SuggestedStepMs(), T("мс", "ms"));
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
    auto screen = BSML::Lite::CreateFloatingScreen({76.0f, 74.0f}, pos, UnityEngine::Vector3{0, 0, 0}, 0.0f, true);
    auto st = screen->get_transform();
    st->set_position(pos); st->set_rotation(rot); st->SetParent(mgr->get_transform(), true);
    g_panel = screen->get_gameObject();

    using LUUI::T;
    auto col = LUUI::MakeCol(st, 66, true);
    LUUI::Text(col, LUUI::Title("LATENCYUNLOCK"), 6, true, 3.6f);
    g_t1 = LUUI::Text(col, Line1(), 14);
    LUUI::Text(col, LUUI::DeviceLine(), 5, true, 3.0f);
    g_t2 = LUUI::Text(col, Line2(), 11, true, 3.0f);
    auto rt = LUUI::Row(col, 9);
    LUUI::Btn(rt, "-5", []() { Nudge(-5); }, 14);
    LUUI::Btn(rt, "+5", []() { Nudge(5); }, 14);
    LUUI::Btn(rt, T("Применить совет", "Apply suggestion"), []() { LU_ApplyAutoStep(true); Refresh(); }, 32);
    LUUI::Toggle(col, T("Авто-подстройка между картами", "Auto-adjust between maps"), Cfg().autoCal,
                 [](bool v) { Cfg().autoCal = v; LU_SaveConfig(); });
    col.Finish();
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
