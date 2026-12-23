#include "gui/soundbank_view.hpp"
#include "core/soundbank.hpp"
#include "imgui.h"

void SoundbankView::render(Soundbank& soundbank, bool* show) {
    ImGui::Begin("Soundbank", show);

    auto& name_to_sound = soundbank.get();
    for (auto& p : name_to_sound) {
        if (ImGui::Button(">")) {
        }
        ImGui::SameLine();
        ImGui::Text("Sound: %s", p.first.c_str());
    }

    ImGui::End();
}