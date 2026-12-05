#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>
#include <atomic>
#include <complex>

struct TxBuffers
{
    std::vector<uint8_t> tx_bits;                          // сырой буфер бит
    std::vector<std::complex<int16_t>> mod_symbols;    // выход с маппера
    std::vector<std::complex<int16_t>> upsampled_buff; // выход с нулями
    std::vector<std::complex<int16_t>> tx_buff;        // готовый буфер на отправку
};

struct PlotData
{
    static constexpr size_t MAX_POINTS = 4096;
    static constexpr size_t MAX_TED_POINTS = 512;
    float i_samples[2][MAX_POINTS]{};
    float q_samples[2][MAX_POINTS]{};
    size_t count[2]{0, 0};

    float sym_i[2][MAX_POINTS]{};
    float sym_q[2][MAX_POINTS]{};
    size_t sym_count[2]{0, 0};

    float ted_errors[2][MAX_TED_POINTS]{};
    float ted_raw_errors[2][MAX_TED_POINTS]{};
    size_t ted_count[2]{0, 0};

    std::atomic<int> ready_idx{0};
};
