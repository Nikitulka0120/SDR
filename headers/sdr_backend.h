#pragma once

#include "sdr_configures.h"
#include "plot_data.h"
#include "app_settings.h"
#include <cstddef>
#include <atomic>

int init_sdr_backend(SDRconfig *SDR_config, SoapyConfig *Soapy_config, size_t *rx_mtu, size_t *tx_mtu);

void run_data_transmition(SDRconfig &SDR_config,
                          SoapyConfig &Soapy_config,
                          size_t rx_mtu,
                          size_t tx_mtu,
                          PlotData &plot_data,
                          AppSettings &settings,
                          std::atomic<bool> &running);

void shutdown_sdr_backend(SoapyConfig *Soapy_config);
