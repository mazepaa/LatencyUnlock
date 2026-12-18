// LatencyUnlock pages: Settings -> Mods -> LatencyUnlock and (optionally) the main-menu "Mods" list.
// Both show the same content. The content is rebuilt on every activation and on language change.
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "HMUI/ViewController.hpp"
#include "HMUI/Touchable.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/AudioClip.hpp"
#include "UnityEngine/AudioSource.hpp"
#include "UnityEngine/AudioSettings.hpp"
#include "UnityEngine/UI/HorizontalOrVerticalLayoutGroup.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "uikit.hpp"
#include "config.hpp"
#include "core.hpp"
#include <algorithm>
#include <vector>
#include <cmath>

using namespace LUUI;

static UnityW<TMPro::TextMeshProUGUI> g_big, g_dev, g_cal;

static void RefreshAll() {
    if (g_big) g_big->set_text(StringW(Big(Cfg().Current())));
    if (g_dev) g_dev->set_text(StringW(DeviceLine()));
}
static void CalStatus(const std::string& s) { if (g_cal) g_cal->set_text(StringW(s)); }

static void SetLatency(float v) {
    Cfg().SetCurrent(v);
    LU_SaveConfig();
    LU_ApplyLatencyNow();
    RefreshAll();
}
static void Nudge(float d) { SetLatency(Cfg().Current() + d); }

// ---- tap calibration ----
static constexpr int kBeats = 20;
static constexpr double kInterval = 1.0;   // 60 BPM: works for latencies up to ~750 ms
static constexpr double kLead = 4.0;       // three-beat audible countdown before the first tap
static bool g_running = false;
bool LU_IsCalibrationRunning() { return g_running; }
static double g_start = 0;
static std::vector<double> g_taps;
static UnityEngine::GameObject* g_go = nullptr;

static UnityEngine::AudioClip* MakeClick() {
    const int sr = 48000, len = sr / 10;
    ArrayW<float> data(len);
    for (int i = 0; i < len; i++) {
        float t = (float)i / sr;
        data[i] = std::sin(2.0f * 3.14159265f * 1000.0f * t) * std::exp(-t * 60.0f) * 0.8f;
    }
    auto clip = UnityEngine::AudioClip::Create("LU_click", len, 1, sr, false);
    clip->SetData(data, 0);
    return clip;
}

static void StartCalib() {
    if (g_go) { UnityEngine::Object::Destroy(g_go); g_go = nullptr; }
    g_go = UnityEngine::GameObject::New_ctor("LU_Calib");
    auto clip = MakeClick();
    double now = UnityEngine::AudioSettings::get_dspTime();
    g_start = now + kLead;
    // Audible 3-2-1 count-in. TAP input stays locked until the first regular beat.
    for (int i = 1; i <= 3; i++) {
        auto countSrc = g_go->AddComponent<UnityEngine::AudioSource*>();
        countSrc->set_playOnAwake(false);
        countSrc->set_clip(clip);
        countSrc->set_volume(0.55f);
        countSrc->PlayScheduled(now + i);
    }
    for (int i = 0; i < kBeats; i++) {
        auto src = g_go->AddComponent<UnityEngine::AudioSource*>();
        src->set_playOnAwake(false);
        src->set_clip(clip);
        src->set_volume(1.0f);
        src->PlayScheduled(g_start + i * kInterval);
    }
    g_taps.clear();
    g_running = true;
    LU_RefreshDevice();
    RefreshAll();
    CalStatus(T("Отсчёт 3–2–1, затем 20 тапов. Жми TAP в такт щелчкам.",
                "Countdown 3-2-1, then 20 taps. Press TAP in time with the clicks."));
}

static void OnTap() {
    if (!g_running) return;
    const double now = UnityEngine::AudioSettings::get_dspTime();
    if (now < g_start) {
        CalStatus(T("Подожди окончания отсчёта 3–2–1", "Wait for the 3-2-1 countdown"));
        return;
    }
    if (g_taps.size() >= kBeats) {
        CalStatus(T("Все 20 тапов собраны. Нажми «Применить».", "All 20 taps recorded. Press Apply."));
        return;
    }
    g_taps.push_back(now);
    CalStatus(std::string(T("Тапов: ", "Taps: ")) + std::to_string(g_taps.size()) + "/20" +
              (g_taps.size() == kBeats
                   ? T(". Готово — нажми «Применить».", ". Complete — press Apply.")
                   : T(". Продолжай в такт.", ". Keep tapping in time.")));
}

static void FinishCalib() {
    if (!g_running) { CalStatus(T("Сначала нажми «Старт»", "Press Start first")); return; }
    g_running = false;
    std::vector<double> offs;
    for (double t : g_taps) {
        double rel = t - g_start;
        if (rel < 2 * kInterval - 0.3) continue;      // skip the first two beats (warm-up)
        double o = std::fmod(rel, kInterval);
        if (o > kInterval - 0.25) o -= kInterval;      // slightly early taps wrap to negative
        offs.push_back(o);
    }
    if (offs.size() < 4) {
        CalStatus(std::string("<color=") + kWarn + ">" + T("Мало тапов, повтори тест", "Too few taps, run the test again") + "</color>");
        return;
    }
    std::sort(offs.begin(), offs.end());
    double med = offs[offs.size() / 2];
    float est = std::clamp((float)(med * 1000.0) + Cfg().tapBiasMs, 0.0f, 800.0f);
    SetLatency(est);
    char b[240];
    snprintf(b, sizeof b, "<color=%s>%s</color> %.0f %s%s", kAccent, T("Готово:", "Done:"), est, T("мс", "ms"),
             Cfg().UsingProfile() ? T(" (сохранено для этих наушников)", " (saved for these headphones)") : "");
    CalStatus(b);
    LuLog.info("calibration: median offset {} ms -> {} ms", med * 1000.0, est);
}

// ---- page ----
struct Page {
    UnityW<UnityEngine::GameObject> root;
    UnityEngine::Transform* host = nullptr;
};

static void Rebuild(Page* pg);

static void SetLang(Page* pg, const char* lang) {
    if (Cfg().lang == lang) return;
    Cfg().lang = lang;
    LU_SaveConfig();
    Rebuild(pg);
}

static std::string LangLabel(const char* name, bool active) {
    return active ? std::string("<b><color=") + kAccent + ">" + name + "</color></b>" : std::string(name);
}

static void Rebuild(Page* pg) {
    if (!pg->host) return;
#ifdef LU_SCROLL
    // The scroll content transform is owned by the ViewController. Never destroy it:
    // doing so leaves the controller with a dead host after a language switch/reopen.
    for (int i = pg->host->get_childCount() - 1; i >= 0; --i) {
        auto child = pg->host->GetChild(i);
        if (child) UnityEngine::Object::Destroy(child->get_gameObject());
    }
#else
    if (pg->root) UnityEngine::Object::Destroy(pg->root.ptr());
#endif
    LU_RefreshDevice();

    const float W = 100.0f;
    Col root;
#ifdef LU_SCROLL
    // Use the ScrollView's own content layout instead of nesting a second layout group.
    // The nested group could cause the scroll content to report only the viewport height.
    root.go = pg->host->get_gameObject();
    root.t = pg->host;
    root.width = W;
    root.spacing = 2.5f;
    auto scrollLayout = root.go->GetComponent<UnityEngine::UI::HorizontalOrVerticalLayoutGroup*>();
    if (scrollLayout) {
        scrollLayout->set_childControlWidth(true);
        scrollLayout->set_childControlHeight(true);
        scrollLayout->set_childForceExpandWidth(true);
        scrollLayout->set_childForceExpandHeight(false);
        scrollLayout->set_spacing(2.5f);
    }
#else
    root = MakeCol(pg->host, W, false, 2.5f);
#endif

    Text(root, "<b>LatencyUnlock</b>", 9, true, 7.0f);
    Text(root, Muted(T("Компенсация задержки звука Bluetooth-наушников", "Bluetooth headphone audio latency compensation")), 5, true, 3.0f);

    // --- Language ---
    {
        auto c = MakeCol(root.t, W, true);
        Text(c, Title(T("ЯЗЫК", "LANGUAGE")), 6, true, 3.6f);
        auto r = Row(c, 9);
        Btn(r, LangLabel("Русский", Cfg().lang == "ru"), [pg]() { SetLang(pg, "ru"); }, 30);
        Btn(r, LangLabel("English", Cfg().lang == "en"), [pg]() { SetLang(pg, "en"); }, 30);
        c.Finish();
        root.Add(c.Height());
    }

    // --- General ---
    {
        auto c = MakeCol(root.t, W, true);
        Text(c, Title(T("ОСНОВНОЕ", "GENERAL")), 6, true, 3.6f);
        Toggle(c, T("Включить мод", "Enable mod"), Cfg().enabled, [](bool v) {
            Cfg().enabled = v; LU_SaveConfig(); if (v) LU_ApplyLatencyNow();
        });
        Text(c, Muted(T("Выключено: звук работает как в обычной игре.", "Off: audio works as in the stock game.")), 8, true, 2.8f);
        Toggle(c, T("Своя задержка для каждых наушников", "Separate delay per headphones"), Cfg().autoProfile, [](bool v) {
            Cfg().autoProfile = v; LU_RefreshDevice(); LU_SaveConfig(); LU_ApplyLatencyNow(); RefreshAll();
        });
        Text(c, Muted(T("Мод запоминает задержку для каждых Bluetooth-наушников.", "The mod remembers the delay for each Bluetooth device.")), 8, true, 2.8f);
        Toggle(c, T("Авто-подстройка по ходу игры", "Auto-adjust while playing"), Cfg().autoCal, [](bool v) {
            Cfg().autoCal = v; LU_SaveConfig();
        });
        Text(c, Muted(T("Мод чуть корректирует задержку по твоим попаданиям.", "The mod nudges the delay based on your hits.")), 8, true, 2.8f);
        c.Finish();
        root.Add(c.Height());
    }

    // --- Delay ---
    {
        auto c = MakeCol(root.t, W, true);
        Text(c, Title(T("ЗАДЕРЖКА ЗВУКА", "AUDIO DELAY")), 6, true, 3.6f);
        g_big = Text(c, Big(Cfg().Current()), 14);
        g_dev = Text(c, DeviceLine(), 5, true, 3.0f);
        auto r1 = Row(c, 9);
        Btn(r1, "-10", []() { Nudge(-10); }, 14);
        Btn(r1, "-5", []() { Nudge(-5); }, 14);
        Btn(r1, "-1", []() { Nudge(-1); }, 14);
        Btn(r1, "+1", []() { Nudge(1); }, 14);
        Btn(r1, "+5", []() { Nudge(5); }, 14);
        Btn(r1, "+10", []() { Nudge(10); }, 14);
        auto r2 = Row(c, 9);
        Btn(r2, "-50", []() { Nudge(-50); }, 22);
        Btn(r2, T("Сбросить", "Reset"), []() { SetLatency(0.0f); }, 38);
        Btn(r2, "+50", []() { Nudge(50); }, 22);
        Text(c, Muted(T("Звук запаздывает: увеличь. Опережает: уменьши. Максимум 800 мс.",
                        "Audio is late: increase. Audio is early: decrease. Max 800 ms.")), 8, true, 2.8f);
        c.Finish();
        root.Add(c.Height());
    }

    // --- Calibration ---
    {
        auto c = MakeCol(root.t, W, true);
        Text(c, Title(T("КАЛИБРОВКА ТАПАМИ", "TAP CALIBRATION")), 6, true, 3.6f);
        Text(c, Muted(T("Жми TAP в такт щелчкам, мод сам найдёт задержку и сохранит её.",
                        "Press TAP in time with the clicks; the mod finds the delay and saves it.")), 8, true, 2.8f);
        auto r = Row(c, 11);
        Btn(r, T("Старт", "Start"), []() { StartCalib(); }, 24);
        Btn(r, "TAP", []() { OnTap(); }, 30, 11);
        Btn(r, T("Применить", "Apply"), []() { FinishCalib(); }, 30);
        g_cal = Text(c, Muted(T("Нажми «Старт»", "Press Start")), 6, true, 3.0f);
        c.Finish();
        root.Add(c.Height());
    }

    root.Finish();
#ifdef LU_SCROLL
    // root.go is the ScrollView content object, not an owned page root.
    pg->root = nullptr;
#else
    pg->root = root.go;
#endif
}

template <int Id>
static void DidActivate(HMUI::ViewController* self, bool firstActivation, bool, bool) {
    static Page pg;
    if (firstActivation || !pg.host) {
// Match working Quest mods: the ViewController must be Touchable for
        // the scroll container to receive controller/laser input.
        if (!self->get_gameObject()->GetComponent<HMUI::Touchable*>()) {
            self->get_gameObject()->AddComponent<HMUI::Touchable*>();
        }
#ifdef LU_SCROLL
        auto scrollContainer = BSML::Lite::CreateScrollableSettingsContainer(self->get_transform());
        pg.host = scrollContainer->get_transform();
#else
        pg.host = self->get_transform();
#endif
    }
    Rebuild(&pg);
}

#ifdef LU_MAINMENU
// Same four-argument registration used by TrickSaber Lite for its Mods entry.
static void RegisterMain() {
    BSML::Register::RegisterMainMenuViewControllerMethod(
        "LatencyUnlock", "LatencyUnlock", "Bluetooth audio latency", DidActivate<1>
    );
}
#endif

void LU_RegisterUI() {
    BSML::Register::RegisterSettingsMenu("LatencyUnlock", DidActivate<0>, false);
#ifdef LU_MAINMENU
    RegisterMain();
#endif
}
