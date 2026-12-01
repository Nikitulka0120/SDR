#include "sdr_settings_panel.h"
#include "imgui.h"
#include "implot.h"

static void HelpMarker(const char *desc)
{
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
    {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(desc);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void render_settings_panel(AppSettings &settings, bool *p_open)
{
    if (!p_open || !*p_open)
        return;

    ImGui::SetNextWindowSize(ImVec2(360, 560), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Parameters & Settings", p_open))
    {
        ImGui::End();
        return;
    }

    if (ImGui::CollapsingHeader("Device & RF Frontend", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (ImGui::BeginTable("RFTable", 2, ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("RX Freq (MHz)");
            HelpMarker("Center frequency for receiver local oscillator (70 MHz - 6000 MHz)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::DragScalar("##rxfreq", ImGuiDataType_Double, &settings.rx_freq_mhz, 0.5f))
            {
                if (settings.rx_freq_mhz < 70.0) settings.rx_freq_mhz = 70.0;
                if (settings.rx_freq_mhz > 6000.0) settings.rx_freq_mhz = 6000.0;
            }

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("TX Freq (MHz)");
            HelpMarker("Center frequency for transmitter local oscillator (70 MHz - 6000 MHz)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::DragScalar("##txfreq", ImGuiDataType_Double, &settings.tx_freq_mhz, 0.5f))
            {
                if (settings.tx_freq_mhz < 70.0) settings.tx_freq_mhz = 70.0;
                if (settings.tx_freq_mhz > 6000.0) settings.tx_freq_mhz = 6000.0;
            }

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Sample Rate (MS/s)");
            HelpMarker("RF frontend sampling rate (0.5 to 61.44 MS/s)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragScalar("##samplerate", ImGuiDataType_Double, &settings.sample_rate_msps, 0.1f);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("RX Gain (dB)");
            HelpMarker("Hardware receiver analog gain (0.0 to 73.0 dB)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            float rx_gain_f = static_cast<float>(settings.rx_gain_db);
            if (ImGui::SliderFloat("##rxgain", &rx_gain_f, 0.0f, 73.0f, "%.1f dB"))
            {
                settings.rx_gain_db = rx_gain_f;
            }

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("TX Gain (dB)");
            HelpMarker("Hardware transmitter attenuation/gain (-89.0 to 0.0 dB)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            float tx_gain_f = static_cast<float>(settings.tx_gain_db);
            if (ImGui::SliderFloat("##txgain", &tx_gain_f, 0.0f, 89.0f, "%.1f dB"))
            {
                settings.tx_gain_db = tx_gain_f;
            }

            ImGui::EndTable();
        }

        if (ImGui::Button("Apply RF Settings to Device", ImVec2(-1, 0)))
        {
            settings.rf_settings_changed.store(true);
        }
    }

    if (ImGui::CollapsingHeader("Modulation & DSP", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (ImGui::BeginTable("DSPTable", 2, ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Modulation");
            HelpMarker("Modulation scheme: BPSK (1 bit/sym) or QPSK (2 bits/sym)");
            ImGui::TableSetColumnIndex(1);
            const char *mods[] = {"BPSK", "QPSK"};
            ImGui::SetNextItemWidth(-1);
            ImGui::Combo("##modcombo", &settings.mod_type_idx, mods, IM_ARRAYSIZE(mods));

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("TX Message");
            HelpMarker("Payload payload string for TX bit sequence generation");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##txmessage", settings.tx_message, sizeof(settings.tx_message));

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("TX Amplitude");
            HelpMarker("IQ symbol amplitude scaling for DAC (default 1500, max 32767)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("##txamp", &settings.tx_amplitude, 100, 16000);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Sim Delay (ms)");
            HelpMarker("Sleep interval per frame during offline file playback");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("##simdelay", &settings.sim_delay_ms, 1, 50, "%d ms");

            ImGui::EndTable();
        }
    }

    if (ImGui::CollapsingHeader("Display & ImPlot Visuals", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (ImGui::BeginTable("DisplayTable", 2, ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Points to Display");
            HelpMarker("Number of samples rendered in constellation & waveform (max 4096)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderInt("##disppts", &settings.display_points, 128, 4096);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Constellation Scale");
            HelpMarker("Axis limit for IQ scatter plot (+/- scale)");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat("##cscale", &settings.constellation_scale, 20.0f, 100.0f, 16384.0f, "%.0f");

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Waveform Scale");
            HelpMarker("Y-axis amplitude limit for time domain waveform");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::DragFloat("##wscale", &settings.waveform_scale, 20.0f, 100.0f, 16384.0f, "%.0f");

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Scatter Marker Size");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##markersz", &settings.marker_size, 1.0f, 10.0f, "%.1f px");

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted("Waveform Line Weight");
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##lineweight", &settings.line_weight, 0.5f, 5.0f, "%.1f px");

            ImGui::EndTable();
        }

        ImGui::Checkbox("Show In-Phase (I)", &settings.show_i);
        ImGui::SameLine();
        ImGui::Checkbox("Show Quadrature (Q)", &settings.show_q);

        ImGui::Checkbox("Auto-Scale Constellation", &settings.autoscale_constellation);
        ImGui::SameLine();
        ImGui::Checkbox("Auto-Scale Waveform", &settings.autoscale_waveform);
    }

    if (ImGui::CollapsingHeader("Theme & Hotkeys", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (ImGui::Checkbox("Dark Theme", &settings.dark_theme))
        {
            if (settings.dark_theme)
            {
                ImGui::StyleColorsDark();
                ImPlot::StyleColorsDark();
            }
            else
            {
                ImGui::StyleColorsLight();
                ImPlot::StyleColorsLight();
            }
        }
        ImGui::SameLine();
        HelpMarker("Toggle between dark and light UI theme");

        ImGui::Spacing();
        ImGui::TextDisabled("Hotkeys:");
        ImGui::BulletText("F1: Toggle this Settings panel");
        ImGui::BulletText("Right Click on Plot: Pan & Options");
        ImGui::BulletText("Mouse Wheel on Plot: Zoom in/out");

        ImGui::Spacing();
        if (ImGui::Button("Reset to Defaults", ImVec2(-1, 0)))
        {
            settings.resetToDefaults();
        }
    }

    ImGui::End();
}
