#include "gui/stats_view.hpp"
#include "core/audio_engine.hpp"
#include "imgui.h"

StatsView::StatsView(AudioEngine& audio_engine)
    : audio_devices_(audio_engine.get_audio_devices()) {}

void StatsView::render(AudioEngine& audio_engine, bool* show) {
    ImGui::Begin("Project Stats", show);

    {
        const int playback_device_id = audio_engine.get_playback_device_id();
        ImGui::Text("Playback Device: %d", playback_device_id);
        ImGui::Text(
            audio_devices_.playback_devices_[playback_device_id].name_.c_str()
        );
        ImGui::Text(
            "Channels: %d",
            audio_devices_.playback_devices_[playback_device_id].channels_
        );
        ImGui::Text(
            "Format: %d",
            audio_devices_.playback_devices_[playback_device_id].format_
        );
        ImGui::Text(
            "Sample Rate: %d",
            audio_devices_.playback_devices_[playback_device_id].sample_rate_
        );
    }

    ImGui::Separator();

    {
        const int capture_device_id = audio_engine.get_capture_device_id();
        ImGui::Text("Capture Device: %d", capture_device_id);
        ImGui::Text(
            audio_devices_.capture_devices_[capture_device_id].name_.c_str()
        );
        ImGui::Text(
            "Channels: %d",
            audio_devices_.capture_devices_[capture_device_id].channels_
        );
        ImGui::Text(
            "Format: %d",
            audio_devices_.capture_devices_[capture_device_id].format_
        );
        ImGui::Text(
            "Sample Rate: %d",
            audio_devices_.capture_devices_[capture_device_id].sample_rate_
        );
    }

    ImGui::Separator();

    ImGui::Text("BPM: %d", audio_engine.get_bpm());
    ImGui::Text("Bar Count: %d", audio_engine.get_bar_count());

    ImGui::End();
}