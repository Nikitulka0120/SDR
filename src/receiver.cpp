#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <complex>
#include "RX.h"

static const int16_t h[SPS] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

void matched_filter(const std::complex<int16_t> *input_signal, std::complex<int16_t> *out_signal, size_t total_samples)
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
                acc_i += input_signal[past_idx].real() * h[k]; // I
                acc_q += input_signal[past_idx].imag() * h[k]; // Q
            }
        }

        out_signal[n] = std::complex<int16_t>((int16_t)(acc_i / SPS), (int16_t)(acc_q / SPS));
    }
}

int find_packet_start(const std::complex<int16_t> *shaped_rx, size_t total_samples, int64_t threshold_power)
{
    const size_t confirm_samples = 5;
    size_t counter = 0;
    for (size_t i = 0; i < total_samples; ++i)
    {
        int64_t i_val = shaped_rx[i].real();
        int64_t q_val = shaped_rx[i].imag();
        int64_t power = i_val * i_val + q_val * q_val;
        if (power > threshold_power)
        {
            counter++;
            if (counter >= confirm_samples)
            {
                return static_cast<int>(i - confirm_samples + 1);
            }
        }
        else
        {
            counter = 0;
        }
    }
    return -1;
}

int ted(const std::complex<int16_t> *shaped_rx, size_t samples_in_pkg, int start_index, double *raw_error_out)
{
    int64_t error_accumulator = 0;
    size_t count = 0;
    int64_t power_accumulator = 0;

    int max_i = static_cast<int>(samples_in_pkg) - SPS;
    for (int i = start_index; i < max_i; i += SPS)
    {
        int mid_idx = i + SPS / 2;
        int next_idx = i + SPS;
        if (next_idx >= static_cast<int>(samples_in_pkg)) break;

        int64_t I_error = (int64_t)shaped_rx[mid_idx].real() * ((int64_t)shaped_rx[next_idx].real() - (int64_t)shaped_rx[i].real());
        int64_t Q_error = (int64_t)shaped_rx[mid_idx].imag() * ((int64_t)shaped_rx[next_idx].imag() - (int64_t)shaped_rx[i].imag());
        error_accumulator += (I_error + Q_error);
        power_accumulator += ((int64_t)shaped_rx[i].real() * shaped_rx[i].real() + (int64_t)shaped_rx[i].imag() * shaped_rx[i].imag());
        count++;
    }

    if (power_accumulator == 0 || count == 0)
    {
        if (raw_error_out) *raw_error_out = 0.0;
        return 0;
    }

    double norm_error = (double)error_accumulator / (double)power_accumulator;
    double error_in_samples = norm_error * (SPS / 2.0);

    if (raw_error_out) *raw_error_out = error_in_samples;
    return static_cast<int>(std::round(error_in_samples));
}

void error_correction(const std::complex<int16_t> *shaped_rx, std::complex<int16_t> *result_array, size_t samples_in_pkg, int start_index, int *ted_error_out, double *ted_raw_error_out)
{
    double raw_error = 0.0;
    int error = ted(shaped_rx, samples_in_pkg, start_index, &raw_error);
    if (ted_error_out) *ted_error_out = error;
    if (ted_raw_error_out) *ted_raw_error_out = raw_error;

    size_t out_idx = 0;
    int max_i = static_cast<int>(samples_in_pkg) - SPS;
    for (int i = start_index; i < max_i; i += SPS)
    {
        int target_idx = i + error;
        if (target_idx < 0) target_idx = 0;
        if (target_idx >= static_cast<int>(samples_in_pkg)) target_idx = static_cast<int>(samples_in_pkg) - 1;
        result_array[out_idx++] = shaped_rx[target_idx];
    }
}
