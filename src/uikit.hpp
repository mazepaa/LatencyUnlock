#pragma once
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML/Components/Backgroundable.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/RectOffset.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "TMPro/TextMeshProUGUI.hpp"
#include "TMPro/TextAlignmentOptions.hpp"
#include "config.hpp"
#include <functional>
#include <string>
#include <cstdio>

namespace LUUI {
inline constexpr const char* kAccent = "#5EEAD4";
inline constexpr const char* kMuted = "#9AA0A6";
inline constexpr const char* kWarn = "#FBBF24";

inline UnityEngine::Transform* Card(UnityEngine::Transform* parent, float width = -1.0f) {
    auto v = BSML::Lite::CreateVerticalLayoutGroup(parent);
    auto go = v->get_gameObject();
    go->AddComponent<BSML::Backgroundable*>()->ApplyBackground("round-rect-panel");
    v->set_padding(UnityEngine::RectOffset::New_ctor(5, 5, 4, 4));
    v->set_spacing(1.5f);
    if (width > 0) go->AddComponent<UnityEngine::UI::LayoutElement*>()->set_preferredWidth(width);
    return v->get_transform();
}

inline TMPro::TextMeshProUGUI* Text(UnityEngine::Transform* t, const std::string& s, bool center = true) {
    auto x = BSML::Lite::CreateText(t, s);
    if (center) x->set_alignment(TMPro::TextAlignmentOptions::Center);
    return x;
}

inline std::string Title(const char* s) {
    return std::string("<size=115%><b><color=") + kAccent + ">" + s + "</color></b></size>";
}
inline std::string Muted(const std::string& s) {
    return std::string("<size=85%><color=") + kMuted + ">" + s + "</color></size>";
}
inline std::string Big(float ms) {
    char b[200];
    snprintf(b, sizeof b, "<size=270%%><b><color=%s>%.0f</color></b></size> <size=110%%><color=%s>мс</color></size>",
             kAccent, ms, kMuted);
    return b;
}
inline std::string DeviceLine() {
    auto& c = Cfg();
    if (c.btDevice.empty()) return Muted("Bluetooth не найден, общий профиль");
    std::string s = std::string("<color=") + kAccent + ">Bluetooth:</color> " + c.btDevice;
    if (!c.autoProfile) s += Muted("  (профили выключены)");
    return s;
}
inline UnityEngine::UI::Button* Btn(UnityEngine::Transform* t, const char* label, std::function<void()> cb,
                                    float width = -1.0f, float height = -1.0f) {
    auto b = BSML::Lite::CreateUIButton(t, label, cb);
    if (width > 0 || height > 0) {
        auto go = b->get_gameObject();
        auto le = go->GetComponent<UnityEngine::UI::LayoutElement*>();
        if (!le) le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
        if (width > 0) le->set_preferredWidth(width);
        if (height > 0) le->set_preferredHeight(height);
    }
    return b;
}
}
