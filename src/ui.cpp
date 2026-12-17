#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "HMUI/ViewController.hpp"
#include "UnityEngine/Transform.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "config.hpp"
#include "core.hpp"

static TMPro::TextMeshProUGUI* g_deviceText = nullptr;
static void DidActivate(HMUI::ViewController* self, bool firstActivation, bool addedToHierarchy, bool screenSystemEnabling) {\n    (void)addedToHierarchy; (void)screenSystemEnabling;
    LU_RefreshDevice();
    std::string device = Cfg().activeDevice.empty() ? "Bluetooth output not detected; using default profile"
                                                    : "Device: " + Cfg().activeDevice;
    if (!firstActivation) {
        if (g_deviceText) g_deviceText->set_text(StringW(device));
        return;
    }
    auto group = BSML::Lite::CreateVerticalLayoutGroup(self->get_transform());
    auto t = group->get_transform();
    g_deviceText = BSML::Lite::CreateText(t, device);
    BSML::Lite::CreateToggle(t, "Latency compensation enabled", Cfg().enabled, [](bool value) {
        Cfg().enabled = value; LU_SaveConfig(); if (value) LU_ApplyLatencyNow();
    });
    BSML::Lite::CreateToggle(t, "Separate profiles per Bluetooth device", Cfg().autoProfile, [](bool value) {
        Cfg().autoProfile = value; LU_RefreshDevice(); LU_SaveConfig(); LU_ApplyLatencyNow();
    });
    BSML::Lite::CreateSliderSetting(t, "Audio latency (ms)", 5.0f, Cfg().Current(), 0.0f, 800.0f,
        [](float value) { Cfg().SetCurrent(value); LU_SaveConfig(); LU_ApplyLatencyNow(); });
}
void LU_RegisterUI() {
    BSML::Register::RegisterSettingsMenu("LatencyUnlock", DidActivate, false);
}
