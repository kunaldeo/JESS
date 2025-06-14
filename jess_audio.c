#include "jess_audio.h"

void init_audio() {
    audio_mutex = SDL_CreateMutex();
    init_fft();
    
    SDL_AudioSpec desired_spec, obtained_spec;
    desired_spec.freq = AUDIO_SAMPLE_RATE;
    desired_spec.format = AUDIO_F32;
    desired_spec.channels = AUDIO_CHANNELS;
    desired_spec.samples = 1024;  // Larger audio samples for better performance at 4K
    desired_spec.callback = audio_callback;
    desired_spec.userdata = NULL;

    audio_device = SDL_OpenAudioDevice(NULL, 1, &desired_spec, &obtained_spec, 0);
    if (audio_device == 0) {
        printf("Failed to open audio device: %s\n", SDL_GetError());
        exit(1);
    }

    SDL_PauseAudioDevice(audio_device, 0);
    printf("Audio device opened successfully\n");
}

void audio_callback(void *userdata, Uint8 *stream, int len) {
    float *audio_data = (float*)stream;
    int samples = len / sizeof(float);
    
    SDL_LockMutex(audio_mutex);
    
    for (int i = 0; i < samples && i < AUDIO_BUFFER_SIZE; i++) {
        audio_buffer[audio_write_pos] = audio_data[i];
        audio_write_pos = (audio_write_pos + 1) % AUDIO_BUFFER_SIZE;
    }
    
    SDL_UnlockMutex(audio_mutex);
}

void process_audio() {
    static int16_t data_tmp[2][512];
    
    SDL_LockMutex(audio_mutex);
    
    // Convert float audio to int16 PCM data
    for (int i = 0; i < 512; i++) {
        int idx = (audio_write_pos - 512 + i + AUDIO_BUFFER_SIZE) % AUDIO_BUFFER_SIZE;
        float sample = audio_buffer[idx];
        // Clamp to prevent overflow
        if (sample > 1.0f) sample = 1.0f;
        if (sample < -1.0f) sample = -1.0f;
        pcm_data[0][i] = (int16_t)(sample * 32767);
        pcm_data[1][i] = pcm_data[0][i]; // Mono to stereo
        fft_buffer[i] = sample;
    }
    
    memcpy(data_tmp, pcm_data, sizeof(pcm_data));
    
    SDL_UnlockMutex(audio_mutex);
    
    // Perform FFT analysis
    float fft_output[256];
    perform_fft(fft_buffer, fft_output, 512);
    
    // Convert FFT output to int16 frequency data with proper scaling
    for (int i = 0; i < 256; i++) {
        // Scale by 8 to match original amplitude
        freq_data[0][i] = (int16_t)(fft_output[i] * 32767 * 8);
        freq_data[1][i] = freq_data[0][i];
    }
    
    // Audio analysis
    lys.dt = time_last(2, OUI);
    spectre_moyen(freq_data);
    C_E_moyen(freq_data);
    C_dEdt_moyen();
    C_dEdt();
}

void init_fft() {
    // Initialize Hann window for FFT
    for (int i = 0; i < 512; i++) {
        window_func[i] = 0.5 * (1.0 - cos(2.0 * PI * i / 511.0));
    }
}

void perform_fft(float *input, float *output, int n) {
    // Apply Hann window
    float windowed[512];
    for (int i = 0; i < 512; i++) {
        windowed[i] = input[i] * window_func[i];
    }
    
    // Simple DFT for each frequency bin (not optimal but matches original better)
    for (int k = 0; k < n/2; k++) {
        float real = 0, imag = 0;
        float freq = 2.0 * PI * k / n;
        
        for (int i = 0; i < n; i++) {
            real += windowed[i] * cos(freq * i);
            imag -= windowed[i] * sin(freq * i);
        }
        
        // Magnitude with logarithmic scaling for visualization
        float mag = sqrt(real * real + imag * imag) / n;
        output[k] = mag * (1.0 + log10(1.0 + k * 10.0 / n));
    }
}

float energy(int16_t data_freq_tmp[2][256], int type_E) {
    int i, tmp;
    float energy_ = 0;
    
    // Use both channels for better energy detection with mic
    for (i = 0; i < 256; i++) {
        // Average both channels
        tmp = ((data_freq_tmp[0][i] + data_freq_tmp[1][i]) / 2) >> 8;
        energy_ += tmp * tmp;
    }
    
    // Original scaling - critical for effects
    energy_ = energy_ / 65536 / 256 * 256;
    
    // Boost for microphone input (typically quieter than music)
    energy_ *= 4.0f;
    
    lys.E = energy_;
    
    return energy_;
}

void C_E_moyen(int16_t data_freq_tmp[2][256]) {
    float N = T_AVERAGE_E;
    lys.E_moyen = (N - 1.0) / N * lys.E_moyen + 1.0 / N * energy(data_freq_tmp, 1);
}

void C_dEdt_moyen() {
    static float E_old;
    float new, N = T_AVERAGE_DEDT;
    
    new = (lys.E_moyen - E_old) / lys.dt;
    lys.dEdt_moyen = (N - 1.0) / N * lys.dEdt_moyen + 1.0 / N * new;
    E_old = lys.E_moyen;
}

void C_dEdt() {
    static float E_old;
    float new, N = T_DEDT;
    
    new = (lys.E_moyen - E_old) / lys.dt;
    lys.dEdt = (N - 1.0) / N * lys.dEdt_moyen + 1.0 / N * new;
    E_old = lys.E_moyen;
}

void spectre_moyen(int16_t data_freq_tmp[2][256]) {
    int i;
    float aux, N = T_AVERAGE_SPECTRAL;
    
    for (i = 0; i < 256; i++) {
        aux = (float)(data_freq_tmp[0][i] + data_freq_tmp[1][i]) * 0.5 / 65536;
        aux = aux * aux;
        lys.Ed_moyen[i] = (N - 1.0) / N * lys.Ed_moyen[i] + 1.0 / N * aux;
        
        if (aux / lys.Ed_moyen[i] > 9) {
            lys.dbeat[i] = OUI;
        }
    }
}

int detect_beat() {
    // Lower threshold for mic input
    if (lys.E / lys.E_moyen > (LEVEL_ONE * 0.7f)) {
        lys.beat = OUI;
    }
    return 0;
}

float time_last(int i, int reinit) {
    static Uint32 last_times[10] = {0};
    Uint32 new_time = SDL_GetTicks();
    float delta_t = (new_time - last_times[i]) / 1000.0f;
    
    if (reinit == OUI)
        last_times[i] = new_time;
    
    // Clamp delta to reasonable values
    if (delta_t > 1.0f) delta_t = 1.0f;
    if (delta_t < 0.001f) delta_t = 0.001f;
    
    return delta_t;
}