#include "gui/soundbank_view.hpp"
#include "core/audio_engine.hpp"
#include "core/soundbank.hpp"
#include "imgui.h"

void SoundbankView::render(
    AudioEngine& audio_engine, Soundbank& soundbank, bool* show
) {
    ImGui::Begin("Soundbank", show);

    auto& name_to_sound = soundbank.get();
    for (auto& p : name_to_sound) {
        ImGui::PushID(p.first.c_str());
        if (ImGui::Button(">")) {
            Voice voice;
            voice.frames_ = &soundbank.get().at(p.first.c_str());
            voice.index_ = 0;
            audio_engine.sample_voice_ = voice;
        }
        ImGui::SameLine();
        ImGui::Text("Sound: %s", p.first.c_str());
        ImGui::PopID();
    }

    ImGui::End();
}