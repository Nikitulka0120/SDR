#include <cstdint>
#include <cstdlib>
#include <complex>
#include "TX.h"

static const int16_t h[SPS] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

// Генератор битовой последовательности
void generate_bits(uint8_t *bits, size_t total_bits, const char *str, size_t str_len)
{
    if (str_len == 0) return;

    for (size_t bit_idx = 0; bit_idx < total_bits; ++bit_idx)
    {
        size_t char_idx = (bit_idx / 8) % str_len;
        int bit_pos = 7 - (bit_idx % 8);
        bits[bit_idx] = (static_cast<uint8_t>(str[char_idx]) >> bit_pos) & 1;
    }
}

// Маппер bpsk
void map_bpsk(const uint8_t *bits, std::complex<int16_t> *buffer, size_t num_symbols)
{
    for (size_t sym = 0; sym < num_symbols; sym++)
    {
        uint8_t bit = bits[sym];
        int16_t i_val = bit ? -TX_AMPLITUDE : TX_AMPLITUDE; // Real (I)
        int16_t q_val = 0;                                  // Imag (Q), в bpsk всегда 0
        buffer[sym] = std::complex<int16_t>(i_val, q_val);
    }
}

// Маппер qpsk
void map_qpsk(const uint8_t *bits, std::complex<int16_t> *buffer, size_t num_symbols)
{
    for (size_t sym = 0; sym < num_symbols; sym++)
    {
        uint8_t bit_i = bits[2 * sym];
        uint8_t bit_q = bits[2 * sym + 1];

        int16_t i_val = bit_i ? -TX_AMPLITUDE : TX_AMPLITUDE;     // Real (I)
        int16_t q_val = bit_q ? -TX_AMPLITUDE : TX_AMPLITUDE;     // Imag (Q)
        buffer[sym] = std::complex<int16_t>(i_val, q_val);
    }
}

// Первоначальная добивка нулями для апсемплинга
void upsample_zeros(const std::complex<int16_t> *in_symbols, size_t num_symbols, std::complex<int16_t> *out_buffer, size_t sps)
{
    for (size_t sym = 0; sym < num_symbols; sym++)
    {
        size_t base_idx = sym * sps; // Номер символа * количество семплов на символ

        // Сам комплексный символ
        out_buffer[base_idx] = in_symbols[sym];

        // Добивка нулями
        for (size_t k = 1; k < sps; k++)
        {
            out_buffer[base_idx + k] = std::complex<int16_t>(0, 0);
        }
    }
}

// свертка
void convolution(const std::complex<int16_t> *in_upsampled, std::complex<int16_t> *out_shaped, size_t total_samples)
{
    for (size_t n = 0; n < total_samples; n++)
    {
        int32_t acc_i = 0;
        int32_t acc_q = 0;

        for (size_t k = 0; k < SPS; k++)
        {
            if (n >= k)
            {
                size_t past_idx = n - k;
                acc_i += in_upsampled[past_idx].real() * h[k]; // Расчет real (I)
                acc_q += in_upsampled[past_idx].imag() * h[k]; // Расчет imag (Q)
            }
        }

        out_shaped[n] = std::complex<int16_t>((int16_t)acc_i, (int16_t)acc_q);
    }
}
