#pragma once

#include <string>
#include <cstring>
#include <atomic>
#include "sdr_configures.h"

struct AppSettings
{
    // Device & RF
    double rx_freq_mhz = 800.0;
    double tx_freq_mhz = 750.0;
    double sample_rate_msps = 1.0;
    double rx_gain_db = 40.0;
    double tx_gain_db = 60.0;
    double bandwidth_hz = 1e6;
    std::atomic<bool> rf_settings_changed{false};

    // Modulation & DSP
    int mod_type_idx = 0; // 0 = BPSK, 1 = QPSK
    char tx_message[128] = "Hello_world!";
    int tx_amplitude = 1500;
    int sim_delay_ms = 16;

    // Display & Visuals
    int display_points = 2048;
    float constellation_scale = 2000.0f;
    float waveform_scale = 2000.0f;
    bool autoscale_constellation = false;
    bool autoscale_waveform = false;
    bool show_i = true;
    bool show_q = true;
    float marker_size = 3.5f;
    float line_weight = 1.5f;
    bool dark_theme = true;

    // UI Panels
    bool show_settings_panel = true;

    void initFromConfig(const SDRconfig &cfg)
    {
        rx_freq_mhz = cfg.rx_freq / 1e6;
        tx_freq_mhz = cfg.tx_freq / 1e6;
        sample_rate_msps = cfg.rate / 1e6;
        rx_gain_db = cfg.rx_gain;
        tx_gain_db = cfg.tx_gain;
        bandwidth_hz = cfg.band;
        mod_type_idx = (std::string(cfg.mod_type) == "qpsk") ? 1 : 0;
    }

    void resetToDefaults()
    {
        rx_freq_mhz = 800.0;
        tx_freq_mhz = 750.0;
        bandwidth_hz = 1e6;
        sample_rate_msps = 1.0;
        rx_gain_db = 40.0;
        tx_gain_db = 60.0;
        mod_type_idx = 0;
        strncpy(tx_message, "Hello_world!", sizeof(tx_message) - 1);
        tx_amplitude = 1500;
        sim_delay_ms = 16;
        display_points = 2048;
        constellation_scale = 2000.0f;
        waveform_scale = 2000.0f;
        autoscale_constellation = false;
        autoscale_waveform = false;
        show_i = true;
        show_q = true;
        marker_size = 3.5f;
        line_weight = 1.5f;
        rf_settings_changed.store(true);
    }
};
