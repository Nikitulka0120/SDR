#include "sdr_configures.h"
#include "sdr_backend.h"
#include "sdr_ui.h"
#include "app_settings.h"

#include <iostream>
#include <cstring>
#include <atomic>
#include <thread>

int main(int argc, char *argv[])
{
    /* настройка параметров SDR в зависимости
    от передаваемого аргумента */
    SDRconfig SDR_config;
    if (set_params(argc, argv, &SDR_config) != 0)
    {
        return EXIT_FAILURE;
    };

    AppSettings settings;
    settings.initFromConfig(SDR_config);

    SoapyConfig Soapy_config;
    size_t rx_mtu = 0;
    size_t tx_mtu = 0;

    if (init_sdr_backend(&SDR_config, &Soapy_config, &rx_mtu, &tx_mtu) != 0)
    {
        return EXIT_FAILURE;
    }

    std::cout << "MTU - TX: " << tx_mtu << ", RX: " << rx_mtu << std::endl;
    PlotData plot_data;

    std::atomic<bool> running{true};
    std::thread sdr_thread(run_data_transmition,
                           std::ref(SDR_config),
                           std::ref(Soapy_config),
                           rx_mtu,
                           tx_mtu,
                           std::ref(plot_data),
                           std::ref(settings),
                           std::ref(running));

    // график
    if ((strcmp(SDR_config.mode, "rx") == 0))
    {
        run_gui(plot_data, settings);
    }
    else
    {
        std::cout << "TX активен. Нажмите Enter для завершения передачи." << std::endl;
        std::cin.get();
    }

    running = false;
    if (sdr_thread.joinable())
    {
        sdr_thread.join();
    }

    shutdown_sdr_backend(&Soapy_config);
    return EXIT_SUCCESS;
}
