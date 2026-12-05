#pragma once
#include <cstdint>
#include <cstddef>
#include <complex>

#define SPS 10

void matched_filter(const std::complex<int16_t> *input_signal, std::complex<int16_t> *out_signal, size_t total_samples);
int find_packet_start(const std::complex<int16_t> *shaped_rx, size_t total_samples, int64_t threshold_power);
int ted(const std::complex<int16_t> *shaped_rx, size_t samples_in_pkg, int start_index, double *raw_error_out = nullptr);
void error_correction(const std::complex<int16_t> *shaped_rx, std::complex<int16_t> *result_array, size_t samples_in_pkg, int start_index, int *ted_error_out = nullptr, double *ted_raw_error_out = nullptr);
