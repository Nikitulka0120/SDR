#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include "RX.h"


static const int16_t h[SPS] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

void matched_filter(const int16_t *input_signal, int16_t *out_signal, size_t total_samples)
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
                acc_i += input_signal[2 * past_idx] * h[k];     // I
                acc_q += input_signal[2 * past_idx + 1] * h[k]; // Q
            }
        }

        out_signal[2 * n] = (int16_t)acc_i/SPS;
        out_signal[2 * n + 1] = (int16_t)acc_q/SPS;
    }
}

int64_t find_packet_start(const int16_t *shaped_rx, size_t total_samples, int64_t threshold_power)
{
    const size_t confirm_samples = 5;
    size_t counter = 0;
    for (size_t i = 0; i < total_samples; ++i)
    {
        int64_t i_val = shaped_rx[2 * i];
        int64_t q_val = shaped_rx[2 * i + 1];
        int64_t power = i_val * i_val + q_val * q_val;
        if (power > threshold_power)
        {
            counter++;
            if (counter >= confirm_samples)
            {
                return i - confirm_samples + 1;
            }
        }
        else
        {
            counter = 0;
        }
    }
    return -1;
}