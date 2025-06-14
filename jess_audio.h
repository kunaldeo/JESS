#ifndef JESS_AUDIO_H
#define JESS_AUDIO_H

#include "jess_common.h"

// Audio initialization and management
void init_audio();
void audio_callback(void *userdata, Uint8 *stream, int len);
void process_audio();

// FFT functions
void init_fft();
void perform_fft(float *input, float *output, int n);

// Audio analysis functions
float energy(int16_t data_freq_tmp[2][256], int type_E);
void C_E_moyen(int16_t data_freq_tmp[2][256]);
void C_dEdt_moyen();
void C_dEdt();
void spectre_moyen(int16_t data_freq_tmp[2][256]);
int detect_beat();
float time_last(int i, int reinit);

#endif // JESS_AUDIO_H