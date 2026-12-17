#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "HMUI/ViewController.hpp"
#include "UnityEngine/Transform.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "config.hpp"
#include "core.hpp"

static TMPro::TextMeshProUGUI* g_deviceText = nullptr;
static TMPro::TextMeshProUGUI* g_latencyText = nullptr;
static TMPro::TextMeshProUGUI* g_statusText = nullptr;

static std::string DeviceLabel() {
    LU_RefreshDevice();
    if (Cfg().activeDevice.empty()) return "Bluetooth: устройство не обнаружено • общий профиль";
    return "Bluetooth: " + Cfg().activeDevice;
}

static std::string LatencyLabel() {
    char b[96];
    snprintf(b, sizeof(b), "ТЕКУЩАЯ ЗАДЕРЖКА   %.0f мс", Cfg().Current());
    return b;
}

static void RefreshLabels() {
    if (g_deviceText) g_deviceText->set_text(StringW(DeviceLabel()));
    if (g_latencyText) g_latencyText->set_text(StringW(LatencyLabel()));
}

static void SetLatency(float value) {
    Cfg().SetCurrent(value);
    LU_SaveConfig();
    LU_ApplyLatencyNow();
    RefreshLabels();
}

static void DidActivate(HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {
    (void)addedToHierarchy;
    (void)screenSystemEnabling;
    LU_RefreshDevice();

    if (!firstActivation) {
        RefreshLabels();
        return;
    }

    auto group = BSML::Lite::CreateVerticalLayoutGroup(self->get_transform());
    auto t = group->get_transform();

    BSML::Lite::CreateText(t, "LATENCY UNLOCK");
    BSML::Lite::CreateText(t, "Настройка аудиосинхронизации Beat Saber");
    g_deviceText = BSML::Lite::CreateText(t, DeviceLabel());

    BSML::Lite::CreateText(t, "ОСНОВНЫЕ НАСТРОЙКИ");
    BSML::Lite::CreateToggle(t, "Компенсация задержки", Cfg().enabled, [](bool value) {
        Cfg().enabled = value;
        LU_SaveConfig();
        if (value) LU_ApplyLatencyNow();
        if (g_statusText) g_statusText->set_text(StringW(value ? "Компенсация включена" : "Компенсация выключена"));
    });

    BSML::Lite::CreateToggle(t, "Отдельный профиль для каждого Bluetooth-устройства", Cfg().autoProfile, [](bool value) {
        Cfg().autoProfile = value;
        LU_RefreshDevice();
        LU_SaveConfig();
        LU_ApplyLatencyNow();
        RefreshLabels();
    });

    BSML::Lite::CreateText(t, "ТОЧНАЯ НАСТРОЙКА");
    g_latencyText = BSML::Lite::CreateText(t, LatencyLabel());
    BSML::Lite::CreateSliderSetting(t, "Задержка (мс)", 5.0f, Cfg().Current(), 0.0f, 800.0f,
        [](float value) { SetLatency(value); });

    auto row = BSML::Lite::CreateHorizontalLayoutGroup(t);
    auto rt = row->get_transform();
    BSML::Lite::CreateUIButton(rt, "−5 мс", []() { SetLatency(Cfg().Current() - 5.0f); });
    BSML::Lite::CreateUIButton(rt, "+5 мс", []() { SetLatency(Cfg().Current() + 5.0f); });
    BSML::Lite::CreateUIButton(rt, "Сбросить", []() { SetLatency(360.0f); });

    BSML::Lite::CreateText(t, "ИНФОРМАЦИЯ");
    BSML::Lite::CreateText(t, "Меняется только синхронизация звука с игровым временем. Громкость музыки и эффектов мод не регулирует.");
    g_statusText = BSML::Lite::CreateText(t, "Изменения сохраняются автоматически.");
}

void LU_RegisterUI() {
    BSML::Register::RegisterSettingsMenu("LatencyUnlock", DidActivate, false);
}
