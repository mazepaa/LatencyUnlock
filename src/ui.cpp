// LatencyUnlock settings page: Settings -> Mods -> LatencyUnlock
// Sections: Main (on/off, profiles, auto-calibration), Delay (number, buttons), Tap calibration.
#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "HMUI/ViewController.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/AudioClip.hpp"
#include "UnityEngine/AudioSource.hpp"
#include "UnityEngine/AudioSettings.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "uikit.hpp"
#include "config.hpp"
#include "core.hpp"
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

static constexpr int kBeats = 12;
static constexpr double kInterval = 1.0;
static constexpr double kLead = 1.5;
static bool g_running = false;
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
    CalStatus("Слушай щелчки и жми <b>TAP</b> в такт (12 штук)");
}

static void OnTap() {
    if (!g_running) return;
    g_taps.push_back(UnityEngine::AudioSettings::get_dspTime());
    CalStatus("Тапов: <b>" + std::to_string(g_taps.size()) + "</b>. Потом жми «Применить»");
}

static void FinishCalib() {
    if (!g_running) { CalStatus("Сначала нажми «Старт»"); return; }
    g_running = false;
    std::vector<double> offs;
    for (double t : g_taps) {
        double rel = t - g_start;
        if (rel < 2 * kInterval - 0.3) continue;
        double o = std::fmod(rel, kInterval);
        if (o > kInterval - 0.25) o -= kInterval;
        offs.push_back(o);
    }
    if (offs.size() < 4) {
        CalStatus(std::string("<color=") + kWarn + ">Мало тапов (" + std::to_string(offs.size()) + "), повтори тест</color>");
        return;
    }
    std::sort(offs.begin(), offs.end());
    double med = offs[offs.size() / 2];
    float est = std::clamp((float)(med * 1000.0) + Cfg().tapBiasMs, 0.0f, 800.0f);
    SetLatency(est);
    char b[200];
    snprintf(b, sizeof b, "<color=%s>Готово:</color> %.0f мс%s", kAccent, est,
             Cfg().UsingProfile() ? " (сохранено для этих наушников)" : "");
    CalStatus(b);
    LuLog.info("calibration: median offset {} ms -> {} ms", med * 1000.0, est);
}

static void Hint(UnityEngine::Transform* t, const char* s) { Text(t, Muted(s)); }

static void BuildPage(UnityEngine::Transform* parent) {
#ifdef LU_SCROLL
    auto host = BSML::Lite::CreateScrollableSettingsContainer(parent)->get_transform();
#else
    auto host = parent;
#endif
    auto root = BSML::Lite::CreateVerticalLayoutGroup(host);
    root->set_spacing(2.5f);
    auto rt = root->get_transform();

    Text(rt, "<size=160%><b>LatencyUnlock</b></size>");
    Text(rt, Muted("Компенсация задержки звука Bluetooth-наушников в Beat Saber"));

    auto main = Card(rt, 100);
    Text(main, Title("ОСНОВНОЕ"));
    BSML::Lite::CreateToggle(main, "Включить мод", Cfg().enabled, [](bool v) {
        Cfg().enabled = v; LU_SaveConfig(); if (v) LU_ApplyLatencyNow();
    });
    Hint(main, "Выключено: звук работает как в обычной игре.");
    BSML::Lite::CreateToggle(main, "Своя задержка для каждых наушников", Cfg().autoProfile, [](bool v) {
        Cfg().autoProfile = v; LU_RefreshDevice(); LU_SaveConfig(); LU_ApplyLatencyNow(); RefreshAll();
    });
    Hint(main, "Мод узнаёт подключённые Bluetooth-наушники и помнит задержку для каждых.");
    BSML::Lite::CreateToggle(main, "Авто-подстройка по ходу игры", Cfg().autoCal, [](bool v) {
        Cfg().autoCal = v; LU_SaveConfig();
    });
    Hint(main, "По твоим попаданиям мод чуть корректирует задержку перед следующей картой.");

    auto delay = Card(rt, 100);
    Text(delay, Title("ЗАДЕРЖКА ЗВУКА"));
    g_big = Text(delay, Big(Cfg().Current()));
    g_dev = Text(delay, DeviceLine());
    auto row = BSML::Lite::CreateHorizontalLayoutGroup(delay);
    row->set_spacing(1.0f);
    auto br = row->get_transform();
    Btn(br, "-10", []() { Nudge(-10); }, 14);
    Btn(br, "-5", []() { Nudge(-5); }, 14);
    Btn(br, "-1", []() { Nudge(-1); }, 14);
    Btn(br, "+1", []() { Nudge(1); }, 14);
    Btn(br, "+5", []() { Nudge(5); }, 14);
    Btn(br, "+10", []() { Nudge(10); }, 14);
    auto row2 = BSML::Lite::CreateHorizontalLayoutGroup(delay);
    row2->set_spacing(1.0f);
    auto br2 = row2->get_transform();
    Btn(br2, "-50", []() { Nudge(-50); }, 22);
    Btn(br2, "Сбросить (360)", []() { SetLatency(360.0f); }, 38);
    Btn(br2, "+50", []() { Nudge(50); }, 22);
    Hint(delay, "Звук слышен позже, чем нужно: увеличь. Раньше: уменьши. Максимум 800 мс.");

    auto cal = Card(rt, 100);
    Text(cal, Title("КАЛИБРОВКА ТАПАМИ"));
    Hint(cal, "Жми TAP в такт щелчкам, мод сам вычислит задержку и сохранит её.");
    auto crow = BSML::Lite::CreateHorizontalLayoutGroup(cal);
    crow->set_spacing(1.0f);
    auto cr = crow->get_transform();
    Btn(cr, "Старт", []() { StartCalib(); }, 24);
    Btn(cr, "TAP", []() { OnTap(); }, 30, 12);
    Btn(cr, "Применить", []() { FinishCalib(); }, 30);
    g_cal = Text(cal, Muted("Нажми «Старт»"));
}

static void DidActivateSettings(HMUI::ViewController* self, bool firstActivation, bool, bool) {
    LU_RefreshDevice();
    if (firstActivation) BuildPage(self->get_transform());
    RefreshAll();
}

void LU_RegisterUI() {
    BSML::Register::RegisterSettingsMenu("LatencyUnlock", DidActivateSettings, false);
}
