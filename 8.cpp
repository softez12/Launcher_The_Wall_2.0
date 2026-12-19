#pragma once
#include "updater.h"

struct UIState {
    bool checking = false;
    bool downloading = false;
    bool hasUpdate = false;
    float progress = 0.f;
    std::string status = "готов";
    std::string version = "0.0.0";
    std::string newVersion;
    UpdateInfo pending;
    std::string manifestUrl = ""; // пусто = локальный manifest.json
};

class UI {
public:
    static void Init();
    static void Shutdown();
    static void Render(UIState& s);
};