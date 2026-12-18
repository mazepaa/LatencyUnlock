#pragma once
// Layout helpers. Every element gets an explicit size (LayoutElement), because BSML's nested layout
// groups do not compute text/card heights reliably (they overlapped before).
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML/Components/Backgroundable.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"
#include "UnityEngine/RectOffset.hpp"
#include "UnityEngine/TextAnchor.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "UnityEngine/AudioSource.hpp"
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

// Text in the current UI language.
inline const char* T(const char* ru, const char* en) { return Cfg().lang == "en" ? en : ru; }

inline void Size(UnityEngine::GameObject* go, float w, float h) {
    auto le = go->GetComponent<UnityEngine::UI::LayoutElement*>();
    if (!le) le = go->AddComponent<UnityEngine::UI::LayoutElement*>();
    if (w > 0) { le->set_preferredWidth(w); le->set_minWidth(w); }
    if (h > 0) { le->set_preferredHeight(h); le->set_minHeight(h); }
}

// A vertical column (card or plain) that tracks its own total height.
struct Col {
    UnityEngine::GameObject* go = nullptr;
    UnityEngine::Transform* t = nullptr;
    float width = -1, h = 0, padV = 0, spacing = 1.5f;
    int n = 0;
    void Add(float ch) { h += ch; if (n++) h += spacing; }
    void Finish() { Size(go, width, h + 2 * padV); }
    float Height() const { return h + 2 * padV; }
};

inline Col MakeCol(UnityEngine::Transform* parent, float width, bool card, float spacing = 1.5f) {
    auto v = BSML::Lite::CreateVerticalLayoutGroup(parent);
    v->set_childControlWidth(true);
    v->set_childControlHeight(true);
    v->set_childForceExpandWidth(true);
    v->set_childForceExpandHeight(false);
    v->set_spacing(spacing);
    Col c;
    c.go = v->get_gameObject();
    c.t = v->get_transform();
    c.width = width;
    c.spacing = spacing;
    if (card) {
        c.go->AddComponent<BSML::Backgroundable*>()->ApplyBackground("round-rect-panel");
        v->set_padding(UnityEngine::RectOffset::New_ctor(5, 5, 4, 4));
        c.padV = 4;
    }
    return c;
}

inline TMPro::TextMeshProUGUI* Text(Col& c, const std::string& s, float h, bool center = true, float fontSize = -1.0f) {
    c.Add(h);
    auto x = BSML::Lite::CreateText(c.t, s);
    if (center) x->set_alignment(TMPro::TextAlignmentOptions::Center);
    if (fontSize > 0) x->set_fontSize(fontSize);
    Size(x->get_gameObject(), -1, h);
    return x;
}

inline UnityEngine::Transform* Row(Col& c, float h, float spacing = 1.0f) {
    c.Add(h);
    auto r = BSML::Lite::CreateHorizontalLayoutGroup(c.t);
    r->set_childControlWidth(true);
    r->set_childControlHeight(true);
    r->set_childForceExpandWidth(false);
    r->set_childForceExpandHeight(false);
    r->set_spacing(spacing);
    r->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
    Size(r->get_gameObject(), -1, h);
    return r->get_transform();
}

inline UnityEngine::UI::Button* Btn(UnityEngine::Transform* row, const std::string& label, std::function<void()> cb,
                                    float width, float height = 9.0f, bool silent = false) {
    auto b = BSML::Lite::CreateUIButton(row, label, cb);
    Size(b->get_gameObject(), width, height);
    if (silent) {
        auto sources = b->GetComponentsInChildren<UnityEngine::AudioSource*>(true);
        for (auto source : sources) {
            if (source) {
                source->set_mute(true);
                source->set_volume(0.0f);
            }
        }
    }
    return b;
}

inline void Toggle(Col& c, const char* label, bool value, std::function<void(bool)> cb, float h = 8.0f) {
    c.Add(h);
    auto t = BSML::Lite::CreateToggle(c.t, label, value, cb);
    Size(t->get_gameObject(), -1, h);
}

inline std::string Title(const std::string& s) {
    return std::string("<b><color=") + kAccent + ">" + s + "</color></b>";
}
inline std::string Muted(const std::string& s) {
    return std::string("<color=") + kMuted + ">" + s + "</color>";
}
inline std::string Big(float ms) {
    char b[200];
    snprintf(b, sizeof b, "<size=240%%><b><color=%s>%.0f</color></b></size> <size=110%%><color=%s>%s</color></size>",
             kAccent, ms, kMuted, T("мс", "ms"));
    return b;
}
inline std::string DeviceLine() {
    auto& c = Cfg();
    if (c.btDevice.empty()) return Muted(T("Bluetooth не найден, общий профиль", "No Bluetooth device, shared profile"));
    std::string s = std::string("<color=") + kAccent + ">Bluetooth:</color> " + c.btDevice;
    if (!c.autoProfile) s += Muted(std::string("  ") + T("(профили выключены)", "(profiles off)"));
    return s;
}
}  // namespace LUUI
