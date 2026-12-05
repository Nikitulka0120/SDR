#include "sdr_backend.h"
#include "TX.h"
#include "RX.h"

#define HAS_SDR
// #define RECORD_FILES

#ifdef HAS_SDR
#include <SoapySDR/Device.h>
#include <SoapySDR/Formats.h>
#endif

#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdint>
#include <atomic>
#include <thread>
#include <algorithm>

#ifndef HAS_SDR
#define DEFAULT_SIM_MTU 1920
#endif

int init_sdr_backend(SDRconfig *SDR_config, SoapyConfig *Soapy_config, size_t *rx_mtu, size_t *tx_mtu)
{
#ifdef HAS_SDR
    // настройка аргументов SoapySDR

    if (set_soapy_args(SDR_config, Soapy_config, "uri") != 0)
    {
        return EXIT_FAILURE;
    };

    // настройка устройств rx/tx
    if (rx_tx_configure(SDR_config, Soapy_config) != 0)
    {
        return EXIT_FAILURE;
    };

    // Настройка каналов и стримов
    if (channels_configure(SDR_config, Soapy_config) != 0)
    {
        return EXIT_FAILURE;
    };

    // Получение MTU, в нашем случае - размер буферов.
    *rx_mtu = SoapySDRDevice_getStreamMTU(Soapy_config->sdr, Soapy_config->rxStream);
    *tx_mtu = SoapySDRDevice_getStreamMTU(Soapy_config->sdr, Soapy_config->txStream);
#else
    printf("Запущена отладка приемника с использованием файла с семплами.\n");
    *tx_mtu = DEFAULT_SIM_MTU;
    *rx_mtu = 2 * DEFAULT_SIM_MTU;
#endif
    return EXIT_SUCCESS;
}

void run_data_transmition(SDRconfig &SDR_config,
                          SoapyConfig &Soapy_config,
                          size_t rx_mtu,
                          size_t tx_mtu,
                          PlotData &plot_data,
                          AppSettings &settings,
                          std::atomic<bool> &running)
{
    size_t total_samples = tx_mtu;            // Столько комплексных сэмплов отдаем в ЦАП
    size_t num_symbols = total_samples / SPS; // Число полезных символов
    size_t num_bits = num_symbols;            // Количество битов (по умолчанию размер для bpsk)
    if (strcmp(SDR_config.mod_type, "qpsk") == 0)
    {
        num_bits = num_symbols * 2; // Для qpsk требуется в 2 раза больше бит
    }

    TxBuffers tx;
    tx.tx_bits.resize(num_bits);
    tx.mod_symbols.resize(num_symbols);
    tx.upsampled_buff.resize(total_samples);
    tx.tx_buff.resize(total_samples);

    std::vector<std::complex<int16_t>> rx_buffer(rx_mtu);               // Буфер приема
    std::vector<std::complex<int16_t>> shaped_rx_buffer(rx_mtu);        // Буфер после свертки на приеме
    std::vector<std::complex<int16_t>> time_synced_buff(total_samples / SPS);

#ifdef HAS_SDR
    SoapySDRDevice_activateStream(Soapy_config.sdr, Soapy_config.rxStream, 0, 0, 0);
    SoapySDRDevice_activateStream(Soapy_config.sdr, Soapy_config.txStream, 0, 0, 0);
#endif
    std::cout << "Start test..." << std::endl;
    const long timeoutUs = 400000; // arbitrarily chosen (взяли из srsRAN)

    long long last_time = 0;

    // Открытие файла если режим sdr == rx
    FILE *file = nullptr;
#ifdef RECORD_FILES
    FILE *shaped_file = nullptr;
#endif
#ifdef HAS_SDR
#ifdef RECORD_FILES
    if (strcmp(SDR_config.mode, "rx") == 0)
    {
        const char *filename_Rx = "pluto1.pcm";
        file = fopen(filename_Rx, "wb");
        if (!file)
        {
            std::cerr << "Не удалось открыть файл pluto1.pcm для записи" << std::endl;
            stop_streaming_and_clear(&Soapy_config);
            return;
        }
        const char *shaped_filename = "filtred_rx.pcm";
        shaped_file = fopen(shaped_filename, "wb");
        if (!shaped_file)
        {
            std::cerr << "Не удалось открыть файл filtred_rx.pcm для записи" << std::endl;
            stop_streaming_and_clear(&Soapy_config);
            return;
        }
    }
#endif
#else
    const char *sim_filename = "pluto1.pcm";
    file = fopen(sim_filename, "rb");
    if (file == NULL)
    {
        printf("Ошибка: не удалось открыть файл с записанными сэмплами: %s\n", sim_filename);
        return;
    }
#ifdef RECORD_FILES
    const char *shaped_filename = "filtred_rx.pcm";
    shaped_file = fopen(shaped_filename, "wb");
    if (!shaped_file)
    {
        std::cerr << "Не удалось открыть файл filtred_rx.pcm для записи" << std::endl;
        fclose(file);
        return;
    }
#endif
#endif
    /* Количество прочитанных буфферов, для "Прореживания"
    передачи буферов */
    size_t buffers_read = 0;
    int64_t power_thresh = 0;
    std::vector<float> ted_history;
    std::vector<float> ted_raw_history;
    ted_history.reserve(PlotData::MAX_TED_POINTS);
    ted_raw_history.reserve(PlotData::MAX_TED_POINTS);
    // Основной цикл, tx читает и передает, rx читает и пишет в файл
    while (running)
    {
#ifdef HAS_SDR
        if (settings.rf_settings_changed.exchange(false))
        {
            if (Soapy_config.sdr)
            {
                SoapySDRDevice_setFrequency(Soapy_config.sdr, SOAPY_SDR_RX, 0, settings.rx_freq_mhz * 1e6, nullptr);
                SoapySDRDevice_setFrequency(Soapy_config.sdr, SOAPY_SDR_TX, 0, settings.tx_freq_mhz * 1e6, nullptr);
                SoapySDRDevice_setGain(Soapy_config.sdr, SOAPY_SDR_RX, 0, settings.rx_gain_db);
                SoapySDRDevice_setGain(Soapy_config.sdr, SOAPY_SDR_TX, 0, settings.tx_gain_db);
                SoapySDRDevice_setBandwidth(Soapy_config.sdr, SOAPY_SDR_RX, 0, settings.bandwidth_hz);
                SoapySDRDevice_setBandwidth(Soapy_config.sdr, SOAPY_SDR_TX, 0, settings.bandwidth_hz);
            }
        }
#endif
        const char *string_to_tx = settings.tx_message;
        const size_t string_size = strlen(string_to_tx);

        int sr = 0;
        int flags = 0;
        long long timeNs = 0;

#ifdef HAS_SDR
        void *rx_buffs[] = {rx_buffer.data()};

        sr = SoapySDRDevice_readStream(Soapy_config.sdr, Soapy_config.rxStream,
                                       rx_buffs, rx_mtu, &flags, &timeNs, timeoutUs);
        if (sr < 0)
        {
            continue;
        }

        if (buffers_read % 100 == 0)
        {
            std::cout << "Buffer: " << buffers_read
                      << " - Samples: " << sr
                      << ", Flags: " << flags
                      << ", Time: " << timeNs
                      << ", TimeDiff: " << (timeNs - last_time)
                      << '\n';
        }
#ifdef RECORD_FILES
        // Пишем в файл ТОЛЬКО принятые RX-сэмплы на rx
        if ((strcmp(SDR_config.mode, "rx") == 0) && file != nullptr)
        {
            fwrite(rx_buffer.data(), sizeof(std::complex<int16_t>), static_cast<size_t>(sr), file);
        }
#endif
#else
        // Чтение из записанного файла
        size_t samples_read = fread(rx_buffer.data(), sizeof(std::complex<int16_t>), rx_mtu, file);

        if (samples_read == 0)
        {
            if (feof(file))
            {
                fseek(file, 0, SEEK_SET);
                samples_read = fread(rx_buffer.data(), sizeof(std::complex<int16_t>), rx_mtu, file);
                if (samples_read == 0)
                    break;
            }
            else
            {
                printf("Ошибка чтения файла сэмплов\n");
                break;
            }
        }
        sr = (int)samples_read;
        timeNs = last_time + 1000000;
        std::this_thread::sleep_for(std::chrono::milliseconds(settings.sim_delay_ms > 0 ? settings.sim_delay_ms : 1));
#endif
        last_time = timeNs;
        buffers_read++;

        if (strcmp(SDR_config.mode, "rx") == 0 && sr > 0)
        {
            int start_idx = find_packet_start(rx_buffer.data(), (size_t)sr, power_thresh);

            matched_filter(rx_buffer.data(), shaped_rx_buffer.data(), (size_t)sr);

#ifdef RECORD_FILES
            if (shaped_file != NULL && sr > 0)
            {
                fwrite(shaped_rx_buffer.data(), sizeof(std::complex<int16_t>), (size_t)sr, shaped_file);
            }
#endif

            int write_idx = 1 - plot_data.ready_idx.load(std::memory_order_acquire);
            size_t max_req = static_cast<size_t>(settings.display_points > 0 ? settings.display_points : PlotData::MAX_POINTS);
            size_t points_to_plot = std::min({static_cast<size_t>(sr), PlotData::MAX_POINTS, max_req});
            plot_data.count[write_idx] = points_to_plot;

            for (size_t k = 0; k < points_to_plot; ++k)
            {
                plot_data.i_samples[write_idx][k] = static_cast<float>(rx_buffer[k].real());     // I
                plot_data.q_samples[write_idx][k] = static_cast<float>(rx_buffer[k].imag());     // Q
            }

            size_t samples_in_pkg = total_samples;
            if (start_idx >= 0)
            {
                int ted_err = 0;
                double ted_raw_err = 0.0;
                error_correction(shaped_rx_buffer.data(), time_synced_buff.data(), samples_in_pkg, start_idx, &ted_err, &ted_raw_err);

                if (ted_history.size() >= PlotData::MAX_TED_POINTS)
                {
                    ted_history.erase(ted_history.begin());
                    ted_raw_history.erase(ted_raw_history.begin());
                }
                ted_history.push_back(static_cast<float>(ted_err));
                ted_raw_history.push_back(static_cast<float>(ted_raw_err));

                size_t num_symbols = total_samples / SPS; // количество символов в пакете
                size_t sym_pts = std::min(num_symbols, PlotData::MAX_POINTS);
                plot_data.sym_count[write_idx] = sym_pts;
                for (size_t k = 0; k < sym_pts; ++k)
                {
                    plot_data.sym_i[write_idx][k] = static_cast<float>(time_synced_buff[k].real());
                    plot_data.sym_q[write_idx][k] = static_cast<float>(time_synced_buff[k].imag());
                }
            }
            else
            {
                plot_data.sym_count[write_idx] = 0;
            }

            plot_data.ted_count[write_idx] = ted_history.size();
            for (size_t k = 0; k < ted_history.size(); ++k)
            {
                plot_data.ted_errors[write_idx][k] = ted_history[k];
                plot_data.ted_raw_errors[write_idx][k] = ted_raw_history[k];
            }

            plot_data.ready_idx.store(write_idx, std::memory_order_release);
        }

#ifdef HAS_SDR
        if (strcmp(SDR_config.mode, "tx") == 0)
        {
            if (buffers_read % 10 == 0)
            {
                // Время передачи: на 4 мс в будущее (период отправки 10 буферов = 19.2 мс при 1 MSPS)
                long long tx_time = timeNs + (4LL * 1000 * 1000);

                bool use_qpsk = (settings.mod_type_idx == 1) || (strcmp(SDR_config.mod_type, "qpsk") == 0);
                size_t eff_bits = use_qpsk ? (num_symbols * 2) : num_symbols;
                if (tx.tx_bits.size() < eff_bits)
                    tx.tx_bits.resize(eff_bits);

                // Генерируем массив случайных бит
                generate_bits(tx.tx_bits.data(), eff_bits, string_to_tx, string_size);

                // Модулируем биты в комплексные сэмплы (BPSK или QPSK)
                if (use_qpsk)
                {
                    map_qpsk(tx.tx_bits.data(), tx.mod_symbols.data(), num_symbols);
                }
                else
                {
                    map_bpsk(tx.tx_bits.data(), tx.mod_symbols.data(), num_symbols);
                }

                // Добиваем нулями
                upsample_zeros(tx.mod_symbols.data(), num_symbols, tx.upsampled_buff.data(), SPS);

                // Свертка
                convolution(tx.upsampled_buff.data(), tx.tx_buff.data(), total_samples);

                flags = SOAPY_SDR_HAS_TIME;
                void *tx_buffs[] = {tx.tx_buff.data()};

                // Отправка
                int st = SoapySDRDevice_writeStream(Soapy_config.sdr, Soapy_config.txStream,
                                                    (const void *const *)tx_buffs,
                                                    total_samples, &flags, tx_time, timeoutUs);
                if (static_cast<size_t>(st) != total_samples)
                {
                    std::cerr << "TX Failed: " << st << std::endl;
                }
            }
        }
#endif
    }
    if (file)
    {
        fclose(file);
    }
#ifdef RECORD_FILES
    if (shaped_file)
    {
        fclose(shaped_file);
    }
#endif
}

void shutdown_sdr_backend(SoapyConfig *Soapy_config)
{
#ifdef HAS_SDR
    // Основной цикл, tx читает и передает, rx читает и пишет в файл
    stop_streaming_and_clear(Soapy_config);
#else
    (void)Soapy_config;
#endif
}
