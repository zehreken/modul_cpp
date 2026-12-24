#include "gui/main_view.hpp"
#include "imgui.h"

MainView::MainView(AudioEngine& audio_engine) : stats_view_(audio_engine) {}

void MainView::render(
    AudioEngine& audio_engine, Scene& scene, Soundbank& soundbank
) {
    bool show_new_project_modal = false;
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("New", "Ctrl + N")) {
                show_new_project_modal = true;
                audio_devices_ = audio_engine.get_audio_devices();
            }
            if (ImGui::MenuItem("Open", "Ctrl + O")) {
            }
            if (ImGui::MenuItem("Save", "Ctrl + S")) {
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Windows")) {
            if (ImGui::MenuItem("Device", nullptr, &show_devices_view_)) {
            }
            if (ImGui::MenuItem("Scope", nullptr, &show_scope_view_)) {
            }
            if (ImGui::MenuItem("Controls", nullptr, &show_controls_view_)) {
            }
            if (ImGui::MenuItem("Mixer", nullptr, &show_mixer_view_)) {
            }
            if (ImGui::MenuItem("Metronome", nullptr, &show_metronome_view_)) {
            }
            if (ImGui::MenuItem("Renderers", nullptr, &show_render_view_)) {
            }
            if (ImGui::MenuItem("Tapes", nullptr, &show_tape_view_)) {
            }
            if (ImGui::MenuItem("Soundbank", nullptr, &show_soundbank_view_)) {
            }
            if (ImGui::MenuItem("Sequencer", nullptr, &show_sequencer_view_)) {
            }
            ImGui::EndMenu();
        }
        if (audio_engine.can_record()) {
            ImGui::Text("||Recording||");
        }
        if (audio_engine.can_play_through()) {
            ImGui::Text("||Playing through||");
        }
        if (audio_engine.can_write_disk()) {
            ImGui::Text("||Writing to disk||");
        }
        ImGui::EndMainMenuBar();
    }

    if (show_new_project_modal) {
        ImGui::OpenPopup("New Project");
    }
    if (ImGui::BeginPopupModal(
            "New Project", nullptr, ImGuiWindowFlags_AlwaysAutoResize
        )) {
        ImGui::Separator();
        render_project_popup(audio_engine);
        if (ImGui::Button("OK")) {
            audio_engine.init(project_config_);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (show_devices_view_)
        stats_view_.render(audio_engine, &show_devices_view_);
    if (show_scope_view_)
        scope_view_.render(audio_engine, &show_scope_view_);
    if (show_mixer_view_)
        mixer_view_.render(audio_engine, &show_mixer_view_);
    if (show_metronome_view_)
        metronome_view_.render(audio_engine, &show_metronome_view_);
    if (show_render_view_)
        render_view_.render(scene, &show_render_view_);
    if (show_tape_view_)
        tape_view_.render(audio_engine, &show_tape_view_);
    if (show_controls_view_)
        controls_view_.render(audio_engine, &show_controls_view_);
    if (show_soundbank_view_)
        soundbank_view_.render(audio_engine, soundbank, &show_soundbank_view_);
    if (show_sequencer_view_)
        sequencer_view_.render(audio_engine, soundbank, &show_sequencer_view_);
}

void MainView::render_project_popup(AudioEngine& audio_engine) {
    {
        const int current_playback_device_id =
            audio_engine.get_playback_device_id();
        ImGui::Text("Playback Device");
        ImGui::Text(audio_devices_.playback_devices_[current_playback_device_id]
                        .name_.c_str());
        ImGui::Text(
            "Channels: %d",
            audio_devices_.playback_devices_[current_playback_device_id]
                .channels_
        );
        ImGui::Text(
            "Format: %d",
            audio_devices_.playback_devices_[current_playback_device_id].format_
        );
        ImGui::Text(
            "Sample Rate: %d",
            audio_devices_.playback_devices_[current_playback_device_id]
                .sample_rate_
        );
    }

    ImGui::Separator();
    {
        const int current_capture_device_id =
            audio_engine.get_capture_device_id();
        ImGui::Text("Capture Device");
        ImGui::Text(audio_devices_.capture_devices_[current_capture_device_id]
                        .name_.c_str());
        ImGui::Text(
            "Channels: %d",
            audio_devices_.capture_devices_[current_capture_device_id].channels_
        );
        ImGui::Text(
            "Format: %d",
            audio_devices_.capture_devices_[current_capture_device_id].format_
        );
        ImGui::Text(
            "Sample Rate: %d",
            audio_devices_.capture_devices_[current_capture_device_id]
                .sample_rate_
        );
    }

    if (ImGui::Button("Refresh Devices")) {
        audio_devices_ = audio_engine.get_audio_devices();
    }
    if (!audio_devices_.playback_devices_.empty()) {
        const char* current_label =
            audio_devices_
                .playback_devices_[project_config_.playback_device_id_]
                .name_.c_str();

        if (ImGui::BeginCombo("Output Device", current_label)) {
            for (size_t i = 0; i < audio_devices_.playback_devices_.size();
                 ++i) {
                bool is_selected =
                    (project_config_.playback_device_id_ ==
                     static_cast<int>(i));
                if (ImGui::Selectable(
                        audio_devices_.playback_devices_[i].name_.c_str(),
                        is_selected
                    )) {
                    project_config_.playback_device_id_ = static_cast<int>(i);
                }
            }
            ImGui::EndCombo();
        }
    }

    if (!audio_devices_.capture_devices_.empty()) {
        const char* current_label =
            audio_devices_.capture_devices_[project_config_.capture_device_id_]
                .name_.c_str();

        if (ImGui::BeginCombo("Input Devices", current_label)) {
            for (size_t i = 0; i < audio_devices_.capture_devices_.size();
                 ++i) {
                bool is_selected =
                    (project_config_.capture_device_id_ == static_cast<int>(i));
                if (ImGui::Selectable(
                        audio_devices_.capture_devices_[i].name_.c_str(),
                        is_selected
                    )) {
                    project_config_.capture_device_id_ = static_cast<int>(i);
                }
            }
            ImGui::EndCombo();
        }
    }

    ImGui::Separator();
    ImGui::InputInt("BPM", &project_config_.bpm_);
    ImGui::InputInt("Bar Count", &project_config_.bar_count_);
}