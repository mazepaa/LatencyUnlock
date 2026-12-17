#pragma once
#include <string>
#include <map>
#include <cstdio>
#include <algorithm>
#include <vector>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#include "paper2_scotland2/shared/logger.hpp"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/document.h"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/writer.h"
#include "beatsaber-hook/shared/rapidjson/include/rapidjson/stringbuffer.h"
#include "device.hpp"

static constexpr auto LuLog = Paper::ConstLoggerContext(MOD_ID);
static constexpr const char* kCfgPath = "/sdcard/ModData/com.beatgames.beatsaber/Configs/LatencyUnlock.json";

struct LUConfig {
    bool enabled = true;
    std::string lang = "ru";      // UI language: "ru" or "en"
    bool autoProfile = true;
    bool autoCal = true;          // auto-correct latency from hit timing (applied before the next map)
    int minCuts = 80;             // cuts needed before auto-correction acts
    float maxDriftMs = 60.0f;     // auto-correction never strays further than this from the manual value
    float adaptDrift = 0.0f;      // how far auto-correction has moved the value so far
    float adaptiveSign = 1.0f;    // flip to -1 if auto-correction drifts the wrong way
    float panelRight = 2.0f, panelForward = 2.0f, panelDown = 0.2f;
    float latencyMs = 360.0f;
    float tapBiasMs = 30.0f;
    std::map<std::string, float> profiles;
    std::string btDevice;
    std::string activeDevice;
    bool UsingProfile() const { return autoProfile && !activeDevice.empty(); }
    float Current() const {
        if (UsingProfile()) {
            auto it = profiles.find(activeDevice);
            if (it != profiles.end()) return it->second;
        }
        return latencyMs;
    }
    // manual = true for anything the user did (slider, buttons, calibration): resets auto drift
    void SetCurrent(float v, bool manual = true) {
        v = std::clamp(v, 0.0f, 800.0f);
        if (UsingProfile()) profiles[activeDevice] = v; else latencyMs = v;
        if (manual) adaptDrift = 0.0f;
    }
};
inline LUConfig& Cfg() { static LUConfig c; return c; }

inline void LU_SaveConfig() {
    auto& c = Cfg();
    rapidjson::Document d; d.SetObject();
    auto& a = d.GetAllocator();
    d.AddMember("enabled", c.enabled, a);
    d.AddMember("lang", rapidjson::Value(c.lang.c_str(), a), a);
    d.AddMember("autoProfile", c.autoProfile, a);
    d.AddMember("autoCal", c.autoCal, a);
    d.AddMember("minCuts", c.minCuts, a);
    d.AddMember("maxDriftMs", c.maxDriftMs, a);
    d.AddMember("adaptDrift", c.adaptDrift, a);
    d.AddMember("adaptiveSign", c.adaptiveSign, a);
    d.AddMember("panelRight", c.panelRight, a);
    d.AddMember("panelForward", c.panelForward, a);
    d.AddMember("panelDown", c.panelDown, a);
    d.AddMember("latencyMs", c.latencyMs, a);
    d.AddMember("tapBiasMs", c.tapBiasMs, a);
    rapidjson::Value p(rapidjson::kObjectType);
    for (const auto& [k, v] : c.profiles) {
        rapidjson::Value key(k.c_str(), a);
        rapidjson::Value value; value.SetFloat(v);
        p.AddMember(key, value, a);
    }
    d.AddMember("profiles", p, a);
    rapidjson::StringBuffer sb;
    rapidjson::Writer<rapidjson::StringBuffer> w(sb);
    d.Accept(w);
    mkdir("/sdcard/ModData", 0775);
    mkdir("/sdcard/ModData/com.beatgames.beatsaber", 0775);
    mkdir("/sdcard/ModData/com.beatgames.beatsaber/Configs", 0775);
    const std::string tmp = std::string(kCfgPath) + ".tmp";
    if (FILE* f = fopen(tmp.c_str(), "w")) {
        bool ok = fputs(sb.GetString(), f) >= 0 && fflush(f) == 0;
        if (ok) fsync(fileno(f));
        if (fclose(f) == 0 && ok) rename(tmp.c_str(), kCfgPath);
        else unlink(tmp.c_str());
    }
}
inline void LU_LoadConfig() {
    auto& c = Cfg();
    FILE* f = fopen(kCfgPath, "r");
    if (!f) { LU_SaveConfig(); return; }
    std::string s; char buf[1024]; size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
    fclose(f);
    rapidjson::Document d; d.Parse(s.c_str());
    if (d.HasParseError() || !d.IsObject()) { LU_SaveConfig(); return; }
    auto b = [&](const char* k, bool& o) { if (d.HasMember(k) && d[k].IsBool()) o = d[k].GetBool(); };
    auto fl = [&](const char* k, float& o) { if (d.HasMember(k) && d[k].IsNumber()) o = d[k].GetFloat(); };
    if (d.HasMember("lang") && d["lang"].IsString()) c.lang = (std::string(d["lang"].GetString()) == "en") ? "en" : "ru";
    b("enabled", c.enabled); b("autoProfile", c.autoProfile); b("autoCal", c.autoCal);
    { float mc = (float)c.minCuts; fl("minCuts", mc); c.minCuts = std::clamp((int)mc, 10, 2000); }
    fl("maxDriftMs", c.maxDriftMs); fl("adaptDrift", c.adaptDrift); fl("adaptiveSign", c.adaptiveSign);
    fl("panelRight", c.panelRight); fl("panelForward", c.panelForward); fl("panelDown", c.panelDown);
    fl("latencyMs", c.latencyMs); fl("tapBiasMs", c.tapBiasMs);
    c.latencyMs = std::clamp(c.latencyMs, 0.0f, 800.0f);
    c.tapBiasMs = std::clamp(c.tapBiasMs, -200.0f, 200.0f);
    c.maxDriftMs = std::clamp(c.maxDriftMs, 0.0f, 200.0f);
    if (d.HasMember("profiles") && d["profiles"].IsObject())
        for (auto& m : d["profiles"].GetObject())
            if (m.value.IsNumber()) c.profiles[m.name.GetString()] = std::clamp(m.value.GetFloat(), 0.0f, 800.0f);
}
inline void LU_RefreshDevice() {
    auto& c = Cfg();
    c.btDevice = LU_DetectBtDevice();
    c.activeDevice = c.autoProfile ? c.btDevice : std::string();
}
