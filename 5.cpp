#include "ui.h"
#include "updater.h"
#include "injector.h"
#include "imgui.h"
#include <random>
#include <cmath>
#include <vector>

struct Snowflake {
    float x, y, speed, drift, size;
};

static std::vector<Snowflake> g_snow;
static std::mt19937 g_rng(1337);

void UI::Init() {
    g_rng.seed((unsigned)GetTickCount64());
    for (int i = 0; i < 260; ++i) {
        Snowflake s;
        s.x = (float)(g_rng() % 1920);
        s.y = (float)(g_rng() % 1080);
        s.speed = 0.4f + (g_rng() % 100) * 0.02f;
        s.drift = ((int)(g_rng() % 200) - 100) * 0.005f;
        s.size = 1.0f + (g_rng() % 100) * 0.015f;
        g_snow.push_back(s);
    }
}

void UI::Shutdown() {}

static void DrawTree(ImDrawList* dl, ImVec2 base, float scale) {
    // ствол
    dl->AddRectFilled(
        ImVec2(base.x - 6 * scale, base.y),
        ImVec2(base.x + 6 * scale, base.y + 20 * scale),
        IM_COL32(80, 50, 30, 255));

    // три яруса
    for (int i = 0; i < 3; ++i) {
        float y = base.y - i * 22 * scale;
        float w = (40 - i * 8) * scale;
        dl->AddTriangleFilled(
            ImVec2(base.x, y - 30 * scale),
            ImVec2(base.x - w, y),
            ImVec2(base.x + w, y),
            IM_COL32(20, 120 + i * 20, 60, 255));
    }

    // игрушки
    for (int i = 0; i < 5; ++i) {
        float ox = (float)((i * 37) % 40 - 20) * scale * 0.6f;
        float oy = base.y - (10 + i * 12) * scale;
        ImU32 col = (i % 2) ? IM_COL32(255, 220, 60, 255) : IM_COL32(255, 60, 60, 255);
        dl->AddCircleFilled(ImVec2(base.x + ox, oy), 3.f * scale, col);
    }

    // звезда
    dl->AddCircleFilled(ImVec2(base.x, base.y - 115 * scale), 5 * scale,
        IM_COL32(255, 230, 80, 255));
}

void UI::Render(UIState& s) {
    // анимация снега
    for (auto& f : g_snow) {
        f.y += f.speed;
        f.x += f.drift + sinf(f.y * 0.01f) * 0.3f;
        if (f.y > 1080) {
            f.y = -10;
            f.x = (float)(g_rng() % 1920);
        }
        if (f.x < -10) f.x = 1930;
        if (f.x > 1930) f.x = -10;
    }

    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);
    ImGui::Begin("bg", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoBackground);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 sz = ImGui::GetIO().DisplaySize;
    float t = (float)ImGui::GetTime();

    // фон
    dl->AddRectFilledMultiColor(ImVec2(0, 0), sz,
        IM_COL32(8, 18, 38, 255), IM_COL32(4, 10, 26, 255),
        IM_COL32(2, 6, 18, 255), IM_COL32(6, 14, 28, 255));

    // снег
    for (auto& f : g_snow) {
        dl->AddCircleFilled(ImVec2(f.x, f.y), f.size + 1.f, IM_COL32(255, 255, 255, 30));
        dl->AddCircleFilled(ImVec2(f.x, f.y), f.size, IM_COL32(255, 255, 255, 210));
    }

    // гирлянда сверху
    for (int i = 0; i < 46; ++i) {
        float x = sz.x * (i / 46.f);
        float y = 26 + sinf(i * 0.7f + t * 2.f) * 8.f;
        ImU32 col = (i % 3 == 0) ? IM_COL32(255, 60, 60, 255)
                  : (i % 3 == 1) ? IM_COL32(60, 255, 140, 255)
                                 : IM_COL32(255, 210, 60, 255);
        dl->AddCircleFilled(ImVec2(x, y), 8.f, IM_COL32(255, 255, 255, 25));
        dl->AddCircleFilled(ImVec2(x, y), 4.5f, col);
    }

    // ёлка слева
    DrawTree(dl, ImVec2(90, sz.y - 40), 1.4f);

    // снеговик справа
    ImVec2 sc(sz.x - 110, sz.y - 60);
    dl->AddCircleFilled(ImVec2(sc.x, sc.y), 28, IM_COL32(240, 245, 255, 255));
    dl->AddCircleFilled(ImVec2(sc.x, sc.y - 42), 20, IM_COL32(240, 245, 255, 255));
    dl->AddCircleFilled(ImVec2(sc.x, sc.y - 72), 14, IM_COL32(240, 245, 255, 255));
    dl->AddCircleFilled(ImVec2(sc.x - 5, sc.y - 76), 2, IM_COL32(0, 0, 0, 255));
    dl->AddCircleFilled(ImVec2(sc.x + 5, sc.y - 76), 2, IM_COL32(0, 0, 0, 255));
    dl->AddTriangleFilled(ImVec2(sc.x, sc.y - 68),
                          ImVec2(sc.x - 4, sc.y - 63),
                          ImVec2(sc.x + 4, sc.y - 63),
                          IM_COL32(255, 140, 0, 255));

    // панель
    ImVec2 panel(560, 400);
    ImVec2 pos((sz.x - panel.x) / 2, (sz.y - panel.y) / 2);
    dl->AddRectFilled(pos, ImVec2(pos.x + panel.x, pos.y + panel.y),
        IM_COL32(12, 22, 42, 240), 18.f);
    dl->AddRect(pos, ImVec2(pos.x + panel.x, pos.y + panel.y),
        IM_COL32(220, 60, 60, 255), 18.f, 0, 2.f);

    // заголовок с мерцанием
    float glow = 0.85f + 0.15f * sinf(t * 3.f);
    ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 28));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0.88f * glow, 0.4f * glow, 1));
    ImGui::Text("NY LAUNCHER");
    ImGui::PopStyleColor();

    ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 66));
    ImGui::Text("версия: %s", s.version.c_str());

    if (s.hasUpdate) {
        ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 92));
        ImGui::TextColored(ImVec4(0.45f, 1, 0.45f, 1),
            "доступно: %s", s.newVersion.c_str());
    }

    ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 140));
    ImGui::Text("статус: %s", s.status.c_str());

    if (s.downloading) {
        ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 178));
        ImGui::ProgressBar(s.progress, ImVec2(panel.x - 80, 22));
    }

    ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 240));
    if (ImGui::Button("проверить обновления", ImVec2(230, 44))) {
        s.status = "проверка...";
        UpdateInfo info;
        if (Updater::CheckForUpdate(s.manifestUrl, info)) {
            s.hasUpdate = true;
            s.newVersion = info.version;
            s.pending = info;
            s.status = "доступно обновление " + info.version;
        } else {
            s.hasUpdate = false;
            s.status = "актуальная версия";
        }
    }

    ImGui::SetCursorPos(ImVec2(pos.x + 290, pos.y + 240));
    if (ImGui::Button("скачать и установить", ImVec2(230, 44)) && s.hasUpdate) {
        s.downloading = true;
        s.status = "загрузка...";
        s.progress = 0.f;
        std::string dest = Updater::GetExeDir() + "\\cheat.dll";
        bool ok = Updater::DownloadAndVerify(s.pending, dest,
            [&](size_t cur, size_t total) {
                if (total > 0) s.progress = (float)cur / (float)total;
            });
        s.downloading = false;
        s.status = ok ? "готово. cheat.dll обновлён" : "ошибка загрузки";
    }

    ImGui::SetCursorPos(ImVec2(pos.x + 40, pos.y + 305));
    if (ImGui::Button("инжект в cs2", ImVec2(230, 48))) {
        DWORD pid = Injector::FindProcess(L"cs2.exe");
        if (!pid) {
            s.status = "cs2 не запущена";
        } else {
            std::string dir = Updater::GetExeDir();
            std::wstring dll(dir.begin(), dir.end());
            dll += L"\\cheat.dll";
            if (Injector::InjectDll(pid, dll))
                s.status = "инжектнуто в cs2";
            else
                s.status = "ошибка инжекта";
        }
    }

    ImGui::SetCursorPos(ImVec2(pos.x + 290, pos.y + 305));
    if (ImGui::Button("выход", ImVec2(230, 48)))
        PostQuitMessage(0);

    ImGui::End();
}