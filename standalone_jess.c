#include <SDL2/SDL.h>
#include <SDL2/SDL_audio.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

// Constants from original JESS
#define PI 3.1416
#define RESX 640
#define RESY 300
#define RESX_D 640  /* reference resolution - EXACTLY as original */
#define RESY_D 300 

#define RESFACTX(par1) ( (int) ( (float) resx*(par1)/RESX_D ))
#define RESFACTY(par1) ( (int) ( (float) resy*(par1)/RESY_D ))
#define RESFACTXF(par1) ( (float) resx*(par1)/RESX_D )
#define RESFACTYF(par1) ( (float) resy*(par1)/RESY_D )

#define FUSEE_MAX 10
#define FUSEE_VIE 5
#define FUSEE_RAYON 210
#define FUSEE_COLOR 250

#define JESS_LINE_MAX 10   /* Original uses LINE_MAX but conflicts with system header */
#define LINE_VIE 60

#define MANAGE 0
#define NEW 1
#define REINIT 1
#define NEW_SESSION 2
#define DEDT_FACTOR 10000

#define STARS_MAX 256
#define MORPH_SPEED 0.5

#define BIG_BALL_SIZE 1024

// Audio analysis constants
#define OUI 1
#define NON 0
#define LEVEL_ONE 3
#define T_AVERAGE_SPECTRAL 100
#define T_AVERAGE_DEDT 100
#define T_DEDT 10
#define T_AVERAGE_E 130

#define AUDIO_BUFFER_SIZE 2048  // Larger buffer for 4K to prevent underruns
#define AUDIO_SAMPLE_RATE 44100
#define AUDIO_CHANNELS 1

// Global variables
SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *texture;
unsigned char *pixel;      // Current frame (screen surface) - like original
unsigned char *buffer;     // Previous frame data - like original  
int resx = RESX, resy = RESY, xres2, yres2;
int pitch;
int quit_app = 0;
int video = 8;  // 8-bit or 32-bit mode
int resolution_change = 0;
int quit_renderer = 0;

// Configuration structure
typedef struct {
    int draw_modes_enabled[7];  // 7 draw modes (0-6)
    int blur_modes_enabled[5];  // 5 blur modes (0-4)
    int last_draw_mode;
    int last_blur_mode;
    int fullscreen;
    int resolution_x;
    int resolution_y;
    int video_mode;  // 8 or 32 bit
    int psy_colors;
    int show_analyser;
} JessConfig;

// Global configuration
JessConfig config;
char config_path[1024];


// Audio variables  
SDL_AudioDeviceID audio_device;
float audio_buffer[AUDIO_BUFFER_SIZE];
int16_t pcm_data[2][512];
int16_t freq_data[2][256];
int audio_write_pos = 0;
SDL_mutex *audio_mutex;

// FFT and audio analysis
float fft_buffer[1024];
float window_func[512];

// Color palette
SDL_Color colors_used[256];

// Analysis structures
struct analyser_struct {
    float E;
    float E_moyen;
    float dEdt;
    float dEdt_moyen;
    float Ed_moyen[256];
    float dt;
    char dbeat[256];
    int reprise;
    int montee;
    int beat;
    float last_time[10];
    int conteur[100];
} lys;

struct conteur_struct {
    float angle;
    float angle2;
    float v_angle2;
    float dt;
    unsigned int blur_mode;
    int fps;
    unsigned int courbe;
    unsigned int mix_reprise;
    unsigned int last_flash;
    unsigned int draw_mode;
    unsigned int burn_mode;
    unsigned int k1;
    unsigned int k2;
    unsigned int k3;
    unsigned int general;
    int term_display;
    int fullscreen;
    int psy;
    int analyser;
    int freeze;
    int freeze_mode;
    int triplet;
} conteur;

// Deformation tables
unsigned int *table1, *table2, *table3, *table4;
unsigned char *buffer;
unsigned char dim[256], dimR[256], dimG[256], dimB[256];

// Big ball for rendering
unsigned char *big_ball;
unsigned int *big_ball_scale[BIG_BALL_SIZE];

// Function prototypes
void init_audio();
void init_video();
void init_tables();
void init_big_ball();
void cleanup();
void audio_callback(void *userdata, Uint8 *stream, int len);
void process_audio();
void render_frame();
void handle_events();
void keyboard();
void ips();
void init_fft();
void perform_fft(float *input, float *output, int n);

// Configuration protypes
void init_default_config();
void get_config_path();
void save_config();
void load_config();
int parse_config_line(char *line, char *key, int *value);
void write_section(FILE *f, const char *section);
void write_key_value(FILE *f, const char *key, int value);
void write_comment(FILE *f, const char *comment);
int get_next_enabled_draw_mode(int current);
int get_prev_enabled_draw_mode(int current);
int get_next_enabled_blur_mode(int current);
int get_prev_enabled_blur_mode(int current);
void toggle_draw_mode_enabled(int mode);
void toggle_blur_mode_enabled(int mode);
void print_config();

// Color palette functions
unsigned char courbes_palette(unsigned char i, int no_courbe);
void random_palette();

// Audio analysis functions
float energy(int16_t data_freq_tmp[2][256], int type_E);
void C_E_moyen(int16_t data_freq_tmp[2][256]);
void C_dEdt_moyen();
void C_dEdt();
void spectre_moyen(int16_t data_freq_tmp[2][256]);
int detect_beat();
float time_last(int i, int reinit);

// Drawing functions
void tracer_point_add(unsigned char *buffer, int x, int y, unsigned char color);
void droite(unsigned char *buffer, int x1, int y1, int x2, int y2, unsigned char color);
void cercle(unsigned char *buffer, int h, int k, int y, unsigned char color);
void boule(unsigned char *buffer, int x, int y, int r, unsigned char color);
void ball(unsigned char *buffer, int x, int y, int r, unsigned char color);

// Visualization effects
void courbes(unsigned char *buffer, int16_t data[2][512], unsigned char color, int type);
void l2_grilles_3d(unsigned char *buffer, int16_t data[2][512], float alpha, float beta, float gamma, int persp, int dist_cam);
void sinus_rect(unsigned char *buffer, int k);
void analyser(unsigned char *buffer);
void grille_3d(unsigned char *buffer, int16_t data[2][512], float alpha, float beta, float gamma, int persp, int dist_cam);
void burn_3d(unsigned char *buffer, int16_t data[2][512], float alpha, float beta, float gamma, int persp, int dist_cam, int mode);
void fusee(unsigned char *buffer, int new);
void super_spectral(unsigned char *buffer);
void super_spectral_balls(unsigned char *buffer);
void stars_manage(unsigned char *buffer, int new, float alpha, float beta, float gamma, int persp, int dist_cam);

// Deformation and effects
void create_tables();
void render_deformation(int defmode);
void render_blur(int blur);
void copy_and_fade(float factor);
void fade(float variable, unsigned char *dim);

// Advanced deformation functions
void rot_hyperbolic_radial(float *n_fx, float *n_fy, float d_alpha, float rad_factor, float cx, float cy);
void rot_cos_radial(float *n_fx, float *n_fy, float d_alpha, float rad_factor, float cx, float cy);
void homothetie_hyperbolic(float *n_fx, float *n_fy, float rad_factor, float cx, float cy);
void homothetie_cos_radial(float *n_fx, float *n_fy, float rad_factor, float cx, float cy);
void noize(float *n_fx, float *n_fy, float intensity);
void stars_create_state(float pos[3][STARS_MAX], int mode);

// 3D transformations
void rotation_3d(float *x, float *y, float *z, float alpha, float beta, float gamma);
void perspective(float *x, float *y, float *z, int persp, int dist_cam);

// Main visualization logic
void draw_mode(int mode);
void manage_dynamic_and_states_open();
void manage_states_close();
void on_beat(int beat);
void on_reprise();

int main(int argc, char *argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        printf("SDL Init failed: %s\n", SDL_GetError());
        return 1;
    }
    
    // Enable high-DPI support
    SDL_SetHint(SDL_HINT_VIDEO_HIGHDPI_DISABLED, "0");

    srand(343425);
    
    // Auto-detect resolution if no arguments provided
    if (argc == 1) {
        SDL_DisplayMode current;
        if (SDL_GetCurrentDisplayMode(0, &current) == 0) {
            printf("Detected display resolution: %dx%d @ %dHz\n", current.w, current.h, current.refresh_rate);
            
            // Set to native resolution if 4K or higher, otherwise use default
            if (current.w >= 3840 && current.h >= 2160) {
                resx = 3840;
                resy = 2160;
                printf("Auto-selecting 4K resolution for optimal display\n");
            } else if (current.w >= 2560 && current.h >= 1440) {
                resx = 2560;
                resy = 1440;
                printf("Auto-selecting 2K resolution for optimal display\n");
            } else if (current.w >= 1920 && current.h >= 1080) {
                resx = 1920;
                resy = 1080;
                printf("Auto-selecting Full HD resolution for optimal display\n");
            }
        }
    }

    init_video();
    init_audio();
    init_tables();
    init_big_ball();

    get_config_path();
    load_config();

    // Initialize counters and analysis
    memset(&lys, 0, sizeof(lys));
    memset(&conteur, 0, sizeof(conteur));
    
// Set initial values exactly as original jess_playback_start()
    conteur.courbe = 0;
    conteur.angle = 0;
    conteur.angle2 = 0;
    conteur.k1 = 0;
    conteur.k2 = 0;
    conteur.k3 = 10000;  // Important for burn_3d effect
    conteur.fps = 40;
    conteur.mix_reprise = 1000;
    conteur.last_flash = 1000;
    conteur.burn_mode = 2;
    conteur.draw_mode = config.last_draw_mode;  // Use saved mode
    conteur.blur_mode = config.last_blur_mode;  // Use saved mode
    conteur.v_angle2 = 1;
    conteur.general = 0;
    conteur.freeze = 0;
    conteur.freeze_mode = 0;
    conteur.psy = 0;           // Start with basic colors
    conteur.analyser = 0;
    conteur.term_display = OUI;
    
    lys.E_moyen = 0;
    lys.dEdt_moyen = 0;
    
    xres2 = resx / 2;
    yres2 = resy / 2;
    
    random_palette();

    if (video == 8) {
        memset(buffer, 0, resx * resy);
        memset(pixel, 0, resx * resy);
    } else {
        for (int i = 0; i < resx * resy * 4; i += 4) {
            buffer[i] = 0;     // R
            buffer[i+1] = 0;   // G
            buffer[i+2] = 0;   // B
            buffer[i+3] = 255; // A
            pixel[i] = 0;
            pixel[i+1] = 0;
            pixel[i+2] = 0;
            pixel[i+3] = 255;
        }
    }
    
    printf("JESS Standalone Visualization Started\n");
    printf("Resolution: %dx%d\n", resx, resy);
    printf("Controls:\n");
    printf("  H: Show help menu\n");
    printf("  I: Show current configuration\n");
    printf("  Shift+F1-F12: Enable/disable modes\n");
    printf("  Left/Right arrows: Cycle through enabled modes\n");
    print_config();  // Show initial configuration

    // Uint32 last_time = SDL_GetTicks();
    
    while (!quit_app) {
        handle_events();
        
        // Handle resolution/video mode changes
        if (quit_renderer == 1 && resolution_change == 1) {
            printf("Reinitializing for resolution/mode change...\n");
            
            // Update derived values
            xres2 = resx / 2;
            yres2 = resy / 2;
            
            // Reinitialize - init_video handles all cleanup internally
            init_video();
            
            // Only reinitialize tables (they're freed/reallocated in init_tables)
            init_tables();
            
            quit_renderer = 0;
            resolution_change = 0;
            continue;
        }
        
        process_audio();
        render_frame();
        
        // Adaptive frame timing for optimal performance
        static Uint32 last_frame_time = 0;
        Uint32 current_time = SDL_GetTicks();
        Uint32 frame_time = current_time - last_frame_time;
        
        // Target 60 FPS for smooth 4K rendering
        const Uint32 target_frame_time = 16; // ~60 FPS
        if (frame_time < target_frame_time) {
            SDL_Delay(target_frame_time - frame_time);
        }
        last_frame_time = SDL_GetTicks();
    }

    cleanup();
    SDL_Quit();
    return 0;
}

void init_video() {
    // Clean up existing resources if reinitializing
    if (window) {
        // Free pixel buffers first before destroying SDL resources
        if (pixel) {
            free(pixel);
            pixel = NULL;
        }
        if (buffer) {
            free(buffer);
            buffer = NULL;
        }
        
        // Then destroy SDL resources
        if (texture) {
            SDL_DestroyTexture(texture);
            texture = NULL;
        }
        if (renderer) {
            SDL_DestroyRenderer(renderer);
            renderer = NULL;
        }
        SDL_DestroyWindow(window);
        window = NULL;
    }
    
    window = SDL_CreateWindow("JESS Standalone Visualization",
                             SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             resx, resy, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        printf("Window creation failed: %s\n", SDL_GetError());
        exit(1);
    }

    renderer = SDL_CreateRenderer(window, -1, 
                                 SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        printf("Renderer creation failed: %s\n", SDL_GetError());
        exit(1);
    }

    if (video == 8) {
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB24, 
                                   SDL_TEXTUREACCESS_STREAMING, resx, resy);
        pixel = (unsigned char*)calloc(resx * resy, 1);
        buffer = (unsigned char*)calloc(resx * resy, 1);
        pitch = resx;
    } else {
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, 
                                   SDL_TEXTUREACCESS_STREAMING, resx, resy);
        pixel = (unsigned char*)calloc(resx * resy * 4, 1);
        buffer = (unsigned char*)calloc(resx * resy * 4, 1);
        pitch = resx * 4;
        
        // CRITICAL: Initialize alpha to 255
        for (int i = 3; i < resx * resy * 4; i += 4) {
            pixel[i] = 255;
            buffer[i] = 255;
        }
    }
    
    if (!texture) {
        printf("Texture creation failed: %s\n", SDL_GetError());
        exit(1);
    }
    
    SDL_ShowCursor(0);
    SDL_EventState(SDL_MOUSEMOTION, SDL_IGNORE);
    
    printf("Video mode = %d*%d*%d bits\n", resx, resy, video);
    printf("Pitch: %d, xres2: %d, yres2: %d\n", pitch, xres2, yres2);
}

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

void init_fft() {
    // Initialize Hann window for FFT
    for (int i = 0; i < 512; i++) {
        window_func[i] = 0.5 * (1.0 - cos(2.0 * PI * i / 511.0));
    }
}

// Simple FFT implementation for frequency analysis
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


// Frame timing calculation (from original misc.c ips function)
void ips() {
    conteur.dt = time_last(4, NON);
    conteur.fps = (int)(1.0 / time_last(4, REINIT));
    if (conteur.term_display == OUI) {
        printf("FPS :%i\r", conteur.fps);
        fflush(stdout);
    }
}

void render_frame() {
    static int16_t data_tmp[2][512];
    
    if (conteur.freeze == 0) {
        // 1. Copy audio data
        SDL_LockMutex(audio_mutex);
        memcpy(data_tmp, pcm_data, sizeof(pcm_data));
        SDL_UnlockMutex(audio_mutex);
        
        // 2. Frame timing - CRITICAL for smooth animation
        ips();
        
        // 3. Dynamic state management
        manage_dynamic_and_states_open();
        
        // 4. CRITICAL: The rendering pipeline order from original renderer.c
        // First apply deformation to buffer->pixel
        render_deformation(conteur.blur_mode);
        
        // Then apply blur effect
        render_blur(0);  // Always 0 as per original
        
        // Draw new content on top
        draw_mode(conteur.draw_mode);
        
        // Finally copy pixel->buffer with fading
        copy_and_fade(DEDT_FACTOR * lys.dEdt_moyen);
        
        // 5. Optional analyzer overlay
        if (conteur.analyser == 1) {
            analyser(pixel);
        }
        
        // 6. State cleanup
        manage_states_close();
    }
    
    // Display update
    void *pixels;
    int tex_pitch;
    SDL_LockTexture(texture, NULL, &pixels, &tex_pitch);
    
    if (video == 8) {
        // 8-bit: Convert indexed color to RGB
        unsigned char *rgb_pixels = (unsigned char*)pixels;
        for (int y = 0; y < resy; y++) {
            for (int x = 0; x < resx; x++) {
                unsigned char color_index = pixel[y * resx + x];
                int tex_offset = y * tex_pitch + x * 3;
                rgb_pixels[tex_offset + 0] = colors_used[color_index].r;
                rgb_pixels[tex_offset + 1] = colors_used[color_index].g;
                rgb_pixels[tex_offset + 2] = colors_used[color_index].b;
            }
        }
    } else {
        // 32-bit: Direct copy
        unsigned char *rgba_pixels = (unsigned char*)pixels;
        for (int y = 0; y < resy; y++) {
            memcpy(rgba_pixels + y * tex_pitch, pixel + y * pitch, resx * 4);
        }
    }
    
    SDL_UnlockTexture(texture);
    
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

void handle_events() {
    keyboard();
}

// Complete keyboard handler from original misc.c
void keyboard() {
    SDL_Event event;
    
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                quit_app = 1;
                break;
                
            case SDL_KEYDOWN:
                // Check for Shift/Ctrl modifiers
                SDL_Keymod mod = SDL_GetModState();
                int shift_pressed = (mod & KMOD_SHIFT) != 0;
                int ctrl_pressed = (mod & KMOD_CTRL) != 0;
                
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                    case SDLK_SPACE:
                        printf("Full Screen mode toggled\n");
                        conteur.fullscreen = 1 - conteur.fullscreen;
                        SDL_SetWindowFullscreen(window, conteur.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                        save_config();  // Save fullscreen state
                        break;
                        
                    // Resolution changes
                    case SDLK_c:
                        printf("Resolution key 320*180\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 320; resy = 180;
                        break;
                    case SDLK_v:
                        printf("Resolution key 512*200\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 512; resy = 200;
                        break;
                    case SDLK_b:
                        printf("Resolution key 640*480\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 640; resy = 480;
                        break;
                    case SDLK_n:
                        printf("Resolution key 800*400\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 800; resy = 400;
                        break;
                    case SDLK_COMMA:
                        printf("Resolution key 1024x768\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 1024; resy = 768;
                        break;
                    case SDLK_PERIOD:
                        printf("Resolution key 1920x1080 (Full HD)\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 1920; resy = 1080;
                        break;
                    case SDLK_SLASH:
                        printf("Resolution key 2560x1440 (2K QHD)\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 2560; resy = 1440;
                        break;
                    case SDLK_SEMICOLON:
                        printf("Resolution key 3840x2160 (4K UHD)\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        resx = 3840; resy = 2160;
                        break;
                        
                    // Video mode toggle
                    case SDLK_o:
                        printf("Toggle 32/8bits mode\n");
                        quit_renderer = 1;
                        resolution_change = 1;
                        video = (video == 8) ? 32 : 8;
                        break;
                        
                    // Control modes
                    case SDLK_d:
                        printf("Freeze Image\n");
                        conteur.freeze = 1 - conteur.freeze;
                        break;
                    case SDLK_f:
                        printf("Freeze mode\n");
                        conteur.freeze_mode = 1 - conteur.freeze_mode;
                        break;
                    case SDLK_p:
                        printf("Random palette\n");
                        random_palette();
                        break;
                    case SDLK_e:
                        printf("Enable/disable new colors\n");
                        conteur.psy = 1 - conteur.psy;
                        save_config();
                        break;
                    case SDLK_a:
                        printf("Enable/disable Energie analyser\n");
                        conteur.analyser = 1 - conteur.analyser;
                        save_config();
                        break;
                        
                    // Blur modes F1-F5
                    case SDLK_F1:
                        if (shift_pressed) {
                            toggle_blur_mode_enabled(0);
                        } else if (config.blur_modes_enabled[0]) {
                            printf("Blur mode 0\n");
                            conteur.blur_mode = 0;
                            save_config();
                        }
                        break;
                    case SDLK_F2:
                        if (shift_pressed) {
                            toggle_blur_mode_enabled(1);
                        } else if (config.blur_modes_enabled[1]) {
                            printf("Blur mode 1\n");
                            conteur.blur_mode = 1;
                            save_config();
                        }
                        break;
                    case SDLK_F3:
                        if (shift_pressed) {
                            toggle_blur_mode_enabled(2);
                        } else if (config.blur_modes_enabled[2]) {
                            printf("Blur mode 2\n");
                            conteur.blur_mode = 2;
                            save_config();
                        }
                        break;
                    case SDLK_F4:
                        if (shift_pressed) {
                            toggle_blur_mode_enabled(3);
                        } else if (config.blur_modes_enabled[3]) {
                            printf("Blur mode 3\n");
                            conteur.blur_mode = 3;
                            save_config();
                        }
                        break;
                    case SDLK_F5:
                        if (shift_pressed) {
                            toggle_blur_mode_enabled(4);
                        } else if (config.blur_modes_enabled[4]) {
                            printf("Blur mode 4\n");
                            conteur.blur_mode = 4;
                            save_config();
                        }
                        break;
                        
                    // Draw modes F6-F12
                    case SDLK_F6:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(6);
                        } else if (config.draw_modes_enabled[6]) {
                            printf("Draw mode 6\n");
                            conteur.draw_mode = 6;
                            save_config();
                        }
                        break;
                    case SDLK_F7:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(5);
                        } else if (config.draw_modes_enabled[5]) {
                            printf("Draw mode 5\n");
                            conteur.draw_mode = 5;
                            save_config();
                        }
                        break;
                    case SDLK_F8:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(4);
                        } else if (config.draw_modes_enabled[4]) {
                            printf("Draw mode 4\n");
                            conteur.draw_mode = 4;
                            save_config();
                        }
                        break;
                    case SDLK_F9:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(0);
                        } else if (config.draw_modes_enabled[0]) {
                            printf("Draw mode 0\n");
                            conteur.draw_mode = 0;
                            save_config();
                        }
                        break;
                    case SDLK_F10:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(1);
                        } else if (config.draw_modes_enabled[1]) {
                            printf("Draw mode 1\n");
                            conteur.draw_mode = 1;
                            save_config();
                        }
                        break;
                    case SDLK_F11:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(2);
                        } else if (config.draw_modes_enabled[2]) {
                            printf("Draw mode 2\n");
                            conteur.draw_mode = 2;
                            save_config();
                        }
                        break;
                    case SDLK_F12:
                        if (shift_pressed) {
                            toggle_draw_mode_enabled(3);
                        } else if (config.draw_modes_enabled[3]) {
                            printf("Draw mode 3\n");
                            conteur.draw_mode = 3;
                            save_config();
                        }
                        break;
                        
                    // Navigation keys for cycling through enabled modes
                    case SDLK_LEFT:
                        if (ctrl_pressed) {
                            // Cycle through blur modes
                            conteur.blur_mode = get_prev_enabled_blur_mode(conteur.blur_mode);
                            printf("Blur mode %d\n", conteur.blur_mode);
                            save_config();
                        } else {
                            // Cycle through draw modes
                            conteur.draw_mode = get_prev_enabled_draw_mode(conteur.draw_mode);
                            printf("Draw mode %d\n", conteur.draw_mode);
                            save_config();
                        }
                        break;
                        
                    case SDLK_RIGHT:
                        if (ctrl_pressed) {
                            // Cycle through blur modes
                            conteur.blur_mode = get_next_enabled_blur_mode(conteur.blur_mode);
                            printf("Blur mode %d\n", conteur.blur_mode);
                            save_config();
                        } else {
                            // Cycle through draw modes
                            conteur.draw_mode = get_next_enabled_draw_mode(conteur.draw_mode);
                            printf("Draw mode %d\n", conteur.draw_mode);
                            save_config();
                        }
                        break;
                        
                    case SDLK_u:
                        printf("Color mode : %i\n", conteur.triplet);
                        break;
                        
                    case SDLK_h:
                        // Help menu
                        printf("\n=== JESS Help ===\n");
                        printf("Q: Quit\n");
                        printf("SPACE/ESC: Toggle fullscreen\n");
                        printf("F1-F5: Select blur mode\n");
                        printf("Shift+F1-F5: Toggle blur mode enable/disable\n");
                        printf("F6-F12: Select draw mode\n");
                        printf("Shift+F6-F12: Toggle draw mode enable/disable\n");
                        printf("Left/Right: Cycle through enabled draw modes\n");
                        printf("Ctrl+Left/Right: Cycle through enabled blur modes\n");
                        printf("P: Random palette\n");
                        printf("E: Toggle psychedelic colors\n");
                        printf("A: Toggle analyzer display\n");
                        printf("D: Freeze image\n");
                        printf("F: Freeze mode\n");
                        printf("I: Show current configuration\n");
                        printf("===============\n");
                        break;
                        
                    case SDLK_i:
                        print_config();
                        break;
                        
                    case SDLK_q:
                        quit_app = 1;
                        break;
                }
                break;
        }
    }
}

// Color palette implementation
unsigned char courbes_palette(unsigned char i, int no_courbe) {
    static const float __magic = 2.0 * PI / 256;
    switch(no_courbe) {
        case 0:
            return (i * i * i) >> 16;
        case 1:
            return (i * i) >> 8;
        case 2:
            return i;
        case 3:
            return (unsigned char)(128 * fabs(sin(__magic * i)));
        case 4:
            return 0;
    }
    return 0;
}

void random_palette() {
    int i, j, k, l;
    
    again_mister:
    i = (conteur.psy == 1) ? 5 : 3;
    j = rand() % i;
    k = rand() % i;
    l = rand() % i;
    
    conteur.triplet = j + 10 * k + 100 * l;
    
    if ((j == k) || (j == l) || (l == k))
        goto again_mister;
    
    for (i = 0; i < 256; i++) {
        colors_used[i].r = courbes_palette(i, j);
        colors_used[i].g = courbes_palette(i, k);
        colors_used[i].b = courbes_palette(i, l);
    }
    
    printf("Switch to color mode %i\n", j + 10 * k + 100 * l);
}

// Audio analysis functions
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


// VISUAL FIX 4: Correct time_last implementation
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


// Drawing functions
#define MAX255(a) ((a <= 255) * a + (!(a <= 255)) * 255)

void tracer_point_add(unsigned char *buffer, int x, int y, unsigned char color) {
    if (x >= xres2 || x <= -xres2 || y >= yres2 || y <= -yres2)
        return;
    
    // CRITICAL: Original uses inverted Y coordinate system (mathematical coordinates)
    // Y=0 is at bottom, positive Y goes up: screen_y = (-y + yres2)
    unsigned char *point = buffer + (-y + yres2) * resx + x + xres2;
    int calcul = (int)(color) + (int)(*point);
    *point = MAX255(calcul);
}

void tracer_point_add_32(unsigned char *buffer, int x, int y, unsigned char color) {
    if (x >= xres2 || x <= -xres2 || y >= yres2 || y <= -yres2)
        return;
    
    // CRITICAL: 32-bit mode uses pitch (bytes per row), not resx
    // pitch = resx * 4 for RGBA pixels
    unsigned char *point = buffer + (-y + yres2) * pitch + ((x + xres2) << 2);
    int calcul = (int)(color) + (int)(*point);
    *point = MAX255(calcul);
    point++;
    calcul = (int)(color) + (int)(*point);
    *point = MAX255(calcul);
    point++;
    calcul = (int)(color) + (int)(*point);
    *point = MAX255(calcul);
    // Skip alpha channel
}

void droite(unsigned char *buffer, int x1, int y1, int x2, int y2, unsigned char color) {
    int lx = abs(x1 - x2);
    int ly = abs(y1 - y2);
    int dx = (x1 > x2) ? -1 : 1;
    int dy = (y1 > y2) ? -1 : 1;
    int i, j, k;
    
    if (video == 8) {
        if (lx > ly) {
            for (i = x1, j = y1, k = 0; i != x2; i += dx, k += ly) {
                if (k >= lx) {
                    k -= lx;
                    j += dy;
                }
                tracer_point_add(buffer, i, j, color);
            }
        } else {
            for (i = y1, j = x1, k = 0; i != y2; i += dy, k += lx) {
                if (k >= ly) {
                    k -= ly;
                    j += dx;
                }
                tracer_point_add(buffer, j, i, color);
            }
        }
    } else {
        if (lx > ly) {
            for (i = x1, j = y1, k = 0; i != x2; i += dx, k += ly) {
                if (k >= lx) {
                    k -= lx;
                    j += dy;
                }
                tracer_point_add_32(buffer, i, j, color);
            }
        } else {
            for (i = y1, j = x1, k = 0; i != y2; i += dy, k += lx) {
                if (k >= ly) {
                    k -= ly;
                    j += dx;
                }
                tracer_point_add_32(buffer, j, i, color);
            }
        }
    }
}

void cercle(unsigned char *buffer, int h, int k, int y, unsigned char color) {
    int x = -1, d = 3 - 2 * y;
    
    while (x <= y) {
        if (d < 0) {
            d += 4 * x + 6;
            x++;
        } else {
            d += 4 * (x - y) + 10;
            x++;
            y--;
        }
        tracer_point_add(buffer, h + x, y + k, color);
        tracer_point_add(buffer, h + y, x + k, color);
        tracer_point_add(buffer, h - y, x + k, color);
        tracer_point_add(buffer, h - x, y + k, color);
        tracer_point_add(buffer, h - x, -y + k, color);
        tracer_point_add(buffer, h - y, -x + k, color);
        tracer_point_add(buffer, h + y, -x + k, color);
        tracer_point_add(buffer, h + x, -y + k, color);
    }
}

void cercle_32(unsigned char *buffer, int h, int k, int y, unsigned char color) {
    int x = -1, d = 3 - 2 * y;
    
    while (x <= y) {
        if (d < 0) {
            d += 2 * x + 6;
            x++;
        } else {
            d += 4 * (x - y) + 10;
            x++;
            y--;
        }
        tracer_point_add_32(buffer, h + x, y + k, color);
        tracer_point_add_32(buffer, h + y, x + k, color);
        tracer_point_add_32(buffer, h - y, x + k, color);
        tracer_point_add_32(buffer, h - x, y + k, color);
        tracer_point_add_32(buffer, h - x, -y + k, color);
        tracer_point_add_32(buffer, h - y, -x + k, color);
        tracer_point_add_32(buffer, h + y, -x + k, color);
        tracer_point_add_32(buffer, h + x, -y + k, color);
    }
}

void boule(unsigned char *buffer, int x, int y, int r, unsigned char color) {
    int i, j;
    if (video == 8) {
        for (i = r; i >= 0; i--) {
            j = color - color * ((float)i) / r;
            cercle(buffer, x, y, i, (j * j) >> 8);
        }
    } else {
        for (i = 0; i < r; i++) {
            j = color - color * ((float)i) / r;
            cercle_32(buffer, x, y, i, (j * j) >> 8);
        }
    }
}

// 3D transformation functions (original JESS implementation)
void rotation_3d(float *x, float *y, float *z, float alpha, float beta, float gamma) {
    float nx, ny;
    float cosga = cos(gamma), singa = sin(gamma), cosal = cos(alpha), sinal = sin(alpha);
    
    nx = cosga * *x - singa * *y;
    ny = cosal * (singa * *x + cosga * *y) - sinal * *z;
    *z = sinal * (singa * *x + cosga * *y) + cosal * *z;
    
    *x = nx;
    *y = ny;
}

void perspective(float *x, float *y, float *z, int persp, int dist_cam) {
    float foc_cam = 100, aux;
    aux = (foc_cam + persp) / (dist_cam + persp - *z);
    *x = *x * aux;
    *y = *y * aux;
}

// Color calculation function from original
unsigned char couleur(int16_t x) {
    float xf = (float)x, resx2f = (float)resx / 2;
    return (unsigned char)((float)-(xf - resx2f) * (xf + resx2f) * 150 / (resx2f * resx2f));
}

// Main visualization functions
void courbes(unsigned char *buffer, int16_t data[2][512], unsigned char color, int type) {
    int j, i, x1, y1, x2 = 0, y2 = 0;
    int r;
    
    #define RAYON 100
    
    switch (type) {
        case 0:
            // EXACTLY as original - use couleur() function, not color parameter
            for (i = 0; i < resx - 1 && i < 511; i++) {
                j = i - 256;
                droite(buffer, j, data[0][i] / (256) + resy / 6, j + 1,
                      data[0][i + 1] / (256) + resy / 6, couleur(j));
                droite(buffer, j, data[1][i] / (256) - resy / 6, j + 1,
                      data[1][i + 1] / (256) - resy / 6, couleur(j));
            }
            break;
        case 1:
            r = data[0][255] >> 8;
            x2 = (RAYON + r) * cos(255 * 2 * PI / 256);
            y2 = (RAYON + r) * sin(255 * 2 * PI / 256);
            for (i = 0; i < 256; i++) {
                r = data[0][i] >> 8;
                x1 = (RAYON + r) * cos(i * 2 * PI / 256);
                y1 = (RAYON + r) * sin(i * 2 * PI / 256);
                droite(buffer, x1, y1, x2, y2, 100);
                x2 = x1;
                y2 = y1;
            }
            break;
        default:
            break;
    }
}

void grille_3d(unsigned char *buffer, int16_t data[2][512], float alpha, float beta, float gamma, int persp, int dist_cam) {
    float x, y, z, xres2f = (float)(resx >> 1), yres2f = (float)(resy >> 1);
    int16_t ax = 0, ay = 0, ix, iy, i, j, nb_x = 32, nb_y = 32;
    unsigned char color;
    
    for (i = 0; i < nb_x; i++) {
        for (j = 0; j < nb_y; j++) {
            x = RESFACTXF((i - ((float)nb_x) / 2) * 10);
            y = RESFACTYF((j - ((float)nb_y) / 2) * 10);
            
            if (j >= 16) {
                z = RESFACTXF((float)(data[0][i + nb_x * (j - 16)]) / 256);
                color = data[0][i + nb_x * (j - 16)] / 512 + 100;
            } else {
                z = RESFACTXF((float)(data[1][i + nb_x * j]) / 256);
                color = (data[1][i + nb_x * j]) / 512 + 100;
            }
            
            rotation_3d(&x, &y, &z, alpha, beta, gamma);
            perspective(&x, &y, &z, persp, dist_cam);
            
            if (x >= xres2f) { x = xres2f - 1; color = 0; }
            if (x <= -xres2f) { x = -xres2f + 1; color = 0; }
            if (y >= yres2f) { y = yres2f - 1; color = 0; }
            if (y <= -yres2f) { y = -yres2f + 1; color = 0; }
            
            ix = (int)x;
            iy = (int)y;
            
            if (j != 0)
                droite(buffer, ix, iy, ax, ay, color);
            
            ax = ix;
            ay = iy;
        }
    }
}

void burn_3d(unsigned char *buffer, int16_t data[2][512], float alpha, float beta, float gamma, int persp, int dist_cam, int mode) {
    float x, y, z, xres2f = (float)(resx >> 1), yres2f = (float)(resy >> 1);
    int16_t ix, iy, i, j, nb_x = 12, nb_y = 12, color, taille;
    float temp1, temp2, temp3, temp3b, temp4, temp4b, temp5, temp6, temp7, temp8, temp9;
    
    switch(mode) {
        case 0: // Galaxy with spiral controlled by alpha
            temp1 = 2 * PI / nb_x * cos(alpha);
            temp2 = 2 * PI / nb_y;
            for (i = 0; i < nb_x; i++) {
                temp3 = (float)((int)(i * i));
                for (j = 0; j < nb_y; j++) {
                    x = RESFACTXF((float)25 * (i + 1) * cos(temp3 * temp1 + temp2 * j));
                    y = RESFACTYF((float)25 * (i + 1) * sin(temp3 * temp1 + temp2 * j));
                    z = RESFACTXF(40 * cos(5 * alpha));
                    rotation_3d(&x, &y, &z, alpha, beta, gamma);
                    perspective(&x, &y, &z, persp, dist_cam);
                    if (!(x >= xres2f || x <= -xres2f || y >= yres2f || y <= -yres2f)) {
                        ix = (int)x;
                        iy = (int)y;
                        color = ((int)(float)(100 + 0.4 * z));
                        if (color < 0) color = 0;
                        taille = color / 8;
                        boule(buffer, ix, iy, taille, color);
                    }
                }
            }
            break;
            
        case 1: // Opening effect
            temp1 = PI / (nb_x * nb_x * nb_x) * fabs(lys.dEdt_moyen * 5000);
            temp6 = 2 * PI / nb_y;
            for (i = 0; i < nb_x; i++) {
                temp3 = (float)(i * i * i);
                temp4 = sin((i + 1) * PI / nb_x);
                temp5 = 5 * alpha * 2 * PI / nb_x * i;
                temp3b = temp3 * temp1;
                temp4b = temp4 * temp1;
                
                for (j = 0; j < nb_y; j++) {
                    x = RESFACTXF((float)50 * (temp3b + temp4 * cos(temp5 + temp6 * j)));
                    y = RESFACTYF((float)50 * (temp4b + temp4 * sin(temp5 + temp6 * j)));
                    z = RESFACTXF((float)100 * cos((float)i / nb_x * PI) * (1 + lys.dEdt_moyen * 1000));
                    rotation_3d(&x, &y, &z, alpha, beta, gamma);
                    perspective(&x, &y, &z, persp, dist_cam);
                    if (!(x >= xres2f || x <= -xres2f || y >= yres2f || y <= -yres2f)) {
                        ix = (int)x;
                        iy = (int)y;
                        color = ((int)(float)(100 + 0.4 * z));
                        if (color < 0) color = 0;
                        taille = color / 8;
                        boule(buffer, ix, iy, taille, color);
                    }
                }
            }
            break;
            
        case 2: // Egg shape
            temp5 = 2 * PI / (5 * nb_x);
            temp6 = 2 * PI / nb_y;
            for (i = 0; i < nb_x; i++) {
                temp1 = sin((i + 1) * PI / nb_x);
                temp2 = temp5 * -i;
                
                for (j = 0; j < nb_y; j++) {
                    x = RESFACTXF((float)130 * temp1 * cos(temp2 + j * temp6));
                    y = RESFACTYF((float)130 * temp1 * sin(temp2 + j * temp6));
                    z = -RESFACTXF(130 * cos((float)i / nb_x * PI) * lys.dEdt_moyen * 1000);
                    rotation_3d(&x, &y, &z, alpha, beta, gamma);
                    perspective(&x, &y, &z, persp, dist_cam);
                    if (!(x >= xres2f || x <= -xres2f || y >= yres2f || y <= -yres2f)) {
                        ix = (int)x;
                        iy = (int)y;
                        color = ((int)(float)(100 + 0.4 * z));
                        if (color < 0) color = 0;
                        taille = color / 8;
                        boule(buffer, ix, iy, taille, color);
                    }
                }
            }
            break;
            
        case 3: // Strange deforming shape
            temp5 = 25;
            temp6 = ((float)(-2)) * PI / (10 * nb_x);
            temp8 = (float)(2) * PI / nb_y;
            temp9 = 10 * alpha;
            for (i = 0; i < nb_x; i++) {
                temp5 += 25;
                temp7 = -i * temp6;
                for (j = 0; j < nb_y; j++) {
                    x = RESFACTXF((float)temp5 * cos(temp7 + temp8 * j));
                    y = RESFACTYF((float)temp5 * sin(temp7 + temp8 * j));
                    z = RESFACTXF(60 * (cos(temp8 * j + temp9) + cos(-temp7)));
                    rotation_3d(&x, &y, &z, alpha, beta, gamma);
                    perspective(&x, &y, &z, persp, dist_cam);
                    if (!(x >= xres2f || x <= -xres2f || y >= yres2f || y <= -yres2f)) {
                        ix = (int)x;
                        iy = (int)y;
                        color = ((int)(float)(100 + 0.4 * z));
                        if (color < 0) color = 0;
                        taille = color / 8;
                        boule(buffer, ix, iy, taille, color);
                    }
                }
            }
            break;
    }
}

void fusee(unsigned char *buffer, int new) {
    int i;
    static int xi[FUSEE_MAX], yi[FUSEE_MAX];
    static float life[FUSEE_MAX];
    float factor;
    
    if (new == NEW) {
        i = 0;
        while (life[i] > 0) {
            i++;
            if (i == FUSEE_MAX + 1)
                goto quit;
        }
        xi[i] = rand() % resx - xres2;
        yi[i] = -rand() % yres2;
        life[i] = FUSEE_VIE;
    } else {
        for (i = 0; i < FUSEE_MAX; i++) {
            if (life[i] > 0) {
                factor = life[i] / FUSEE_VIE;
                int x = xi[i] * factor;
                int y = yi[i] * factor;
                life[i]--;
                boule(buffer, x, y, (int)FUSEE_RAYON * factor, FUSEE_COLOR);
            }
        }
    }
    quit:;
}

// Advanced deformation functions (from original distorsion.c)
void rot_hyperbolic_radial(float *n_fx, float *n_fy, float d_alpha, float rad_factor, float cx, float cy) {
    float r2, dx = *n_fx - cx, dy = *n_fy - cy, cosal, sinal;
    
    r2 = (dx) * (dx) + (dy) * (dy);
    d_alpha *= 1 / (1 + r2 * rad_factor);
    
    cosal = cos(d_alpha);
    sinal = sin(d_alpha);
    
    *n_fx = cx + dx * cosal - dy * sinal;
    *n_fy = cy + dx * sinal + dy * cosal;
}

void rot_cos_radial(float *n_fx, float *n_fy, float d_alpha, float rad_factor, float cx, float cy) {
    float r, dx = *n_fx - cx, dy = *n_fy - cy, cosal, sinal;
    r = sqrt(dx * dx + dy * dy);
    
    d_alpha = d_alpha * cos(r * rad_factor);
    
    cosal = cos(d_alpha);
    sinal = sin(d_alpha);
    
    *n_fx = cx + dx * cosal - dy * sinal;
    *n_fy = cy + dx * sinal + dy * cosal;
}

void homothetie_hyperbolic(float *n_fx, float *n_fy, float rad_factor, float cx, float cy) {
    float r, dx = *n_fx - cx, dy = *n_fy - cy;
    r = sqrt(dx * dx + dy * dy);
    
    *n_fx = cx + dx / (1 + rad_factor * r);
    *n_fy = cy + dy / (1 + rad_factor * r);
}

void homothetie_cos_radial(float *n_fx, float *n_fy, float rad_factor, float cx, float cy) {
    float r, cosrad, dx = *n_fx - cx, dy = *n_fy - cy;
    r = sqrt(dx * dx + dy * dy);
    
    cosrad = cos(r * rad_factor);
    
    *n_fx = cx + dx * cosrad;
    *n_fy = cy + dy * cosrad;
}

void noize(float *n_fx, float *n_fy, float intensity) {
    *n_fx += 2 * ((float)rand() / RAND_MAX - 0.5) * intensity;
    *n_fy += 2 * ((float)rand() / RAND_MAX - 0.5) * intensity - 5;
}

// L2 Grilles 3D (Twin grids visualization)
void l2_grilles_3d(unsigned char *buffer, int16_t data[2][512], 
                   float alpha, float beta, float gamma, int persp, int dist_cam) {
    float x, y, z, xres4 = (float)(resx >> 2);
    float fyres2 = yres2;
    int16_t ax = 0, ay = 0, ix, iy, i, j, nb_x = 16, nb_y = 16;
    int tx[16][16], ty[16][16];
    unsigned char color[16][16];
    
    for (i = 0; i < nb_x; i++) {
        x = RESFACTXF((i - ((float)nb_x / 2)) * 15);
        for (j = 0; j < nb_y; j++) {
            y = RESFACTYF((j - ((float)nb_y / 2)) * 15);
            
            // Use fabs() for floating point absolute value
            z = fabs(RESFACTXF((float)(data[1][i + nb_x * j]) / 256));
            color[i][j] = data[1][i + nb_x * j] / 512 + 100;
            
            rotation_3d(&x, &y, &z, alpha, beta, gamma);
            perspective(&x, &y, &z, persp, dist_cam);
            
            ix = (int)x;
            iy = (int)y;
            
            tx[i][j] = ix;
            ty[i][j] = iy;
            
            if (j != 0) {
                droite(buffer, ix - xres4, iy, ax - xres4, ay, color[i][j]);
                droite(buffer, ix + xres4, iy, ax + xres4, ay, color[i][j]);
            }
            
            ax = ix;
            ay = iy;
        }
    }
}


// Super Spectral Balls (from original draw.c)
void super_spectral_balls(unsigned char *buffer) {
    int i, j;
    static float life[256][JESS_LINE_MAX];
    static float x[256][JESS_LINE_MAX], y[256][JESS_LINE_MAX];
    static float vx[256][JESS_LINE_MAX], vy[256][JESS_LINE_MAX];
    
    float dt = conteur.dt;
    
    for (i = 0; i < 256; i++) {
        if (lys.dbeat[i] == NEW) {
            lys.dbeat[i] = MANAGE;
            j = 0;
            while (life[i][j] > 0) {
                j++;
                if (j == JESS_LINE_MAX + 1)
                    goto quit;
            }
            
            life[i][j] = LINE_VIE;
            vx[i][j] = RESFACTXF(0.025 * ((float)i - 128.0) * 32 + 0 * (1 - (float)rand() / RAND_MAX));
            vy[i][j] = RESFACTYF((10 + i) * i * lys.Ed_moyen[i] * 5000 * ((float)j + 1) / 4);
            x[i][j] = RESFACTXF(2 * (i - 128)) + ((float)j * (i - 128)) / 2;
            y[i][j] = 0 * RESFACTXF(yres2 / 2 - (float)((i - 128) * (i - 128)) / 256) - 20 * j;
        }
        
        quit:
        for (j = 0; j < JESS_LINE_MAX; j++) {
            if (life[i][j] > 0) {
                vy[i][j] += -0.5 * dt * 1024;
                x[i][j] += vx[i][j] * dt;
                y[i][j] += vy[i][j] * dt;
                
                boule(buffer, (int)x[i][j], (int)y[i][j], 5, 250 * (LINE_VIE - life[i][j]) / LINE_VIE);
                
                if ((y[i][j] < resy) && (y[i][j] > -resy)) {
                    if (i > 128)
                        droite(buffer, xres2, (int)y[i][j] / 32, (int)x[i][j], (int)y[i][j], 50 * (LINE_VIE - life[i][j]) / LINE_VIE);
                    else
                        droite(buffer, -xres2, (int)y[i][j] / 32, (int)x[i][j], (int)y[i][j], 50 * (LINE_VIE - life[i][j]) / LINE_VIE);
                }
                life[i][j]--;
            }
        }
    }
}

// Super Spectral (rotating spectral effects)
void super_spectral(unsigned char *buffer) {
    int i, j;
    static float life[256][JESS_LINE_MAX];
    static float x[256][JESS_LINE_MAX], y[256][JESS_LINE_MAX];
    static float vx[256][JESS_LINE_MAX], vy[256][JESS_LINE_MAX];
    static float theta[256][JESS_LINE_MAX], omega[256][JESS_LINE_MAX];
    float nx, ny;
    float taille, dt = conteur.dt;
    
    for (i = 0; i < 256; i++) {
        if (lys.dbeat[i] == NEW) {
            lys.dbeat[i] = MANAGE;
            j = 0;
            while (life[i][j] > 0) {
                j++;
                if (j == JESS_LINE_MAX + 1)
                    goto quit;
            }
            
            life[i][j] = LINE_VIE;
            vx[i][j] = 0 * RESFACTXF(0.025 * ((float)i - 128.0) * 32 + (float)rand() / RAND_MAX * 60);
            vy[i][j] = 0 * RESFACTYF(64 + (float)rand() / RAND_MAX * 64);
            x[i][j] = RESFACTXF(2 * (i - 128)) + ((float)j * (i - 128)) / 2;
            y[i][j] = 0 * RESFACTXF(yres2 / 2 - (float)((i - 128) * (i - 128)) / 256) - 20 * j + 60;
            theta[i][j] = 0;
            omega[i][j] = (10 + i) * i * lys.Ed_moyen[i] * 32;
        }
        
        quit:
        for (j = 0; j < JESS_LINE_MAX; j++) {
            if (life[i][j] > 0) {
                theta[i][j] += omega[i][j] * dt;
                vy[i][j] += -0.5 * dt * 1024 * 0;
                x[i][j] += vx[i][j] * dt;
                y[i][j] += vy[i][j] * dt;
                taille = RESFACTXF(70) * (0 + 2 * (LINE_VIE - life[i][j])) / LINE_VIE * (j + 1) / 6;
                nx = taille * sin(theta[i][j]);
                ny = taille * cos(theta[i][j]);
                
                droite(buffer, (int)x[i][j] + nx, (int)y[i][j] + ny, (int)x[i][j], (int)y[i][j], 50 * (LINE_VIE - life[i][j]) / LINE_VIE);
                
                if (video == 8)
                    cercle(buffer, (int)x[i][j] + nx, (int)y[i][j] + ny, 3 * j, 150 * (LINE_VIE - life[i][j]) / LINE_VIE);
                else
                    cercle_32(buffer, (int)x[i][j] + nx, (int)y[i][j] + ny, 3 * j, 150 * (LINE_VIE - life[i][j]) / LINE_VIE);
                
                life[i][j]--;
            }
        }
    }
}

// Stars management system
void stars_create_state(float pos[3][STARS_MAX], int mode) {
    int i, j, sq = sqrt(STARS_MAX);
    float fsq = (float)sq;
    
    switch (mode) {
        case 0:
            for (i = 0; i < STARS_MAX; i++)
                for (j = 0; j < 3; j++)
                    pos[j][i] = 0;
            break;
        case 1:
            for (i = 0; i < STARS_MAX; i++)
                for (j = 0; j < 3; j++)
                    pos[j][i] = ((float)rand() / RAND_MAX - 0.5);
            break;
        case 2:
            for (j = 0; j < sq; j++)
                for (i = 0; i < sq; i++) {
                    pos[0][i + j * sq] = (i - fsq / 2) * 2 / fsq;
                    pos[1][i + j * sq] = (j - fsq / 2) * 2 / fsq;
                    pos[2][i + j * sq] = 0;
                }
            break;
        case 3:
            for (j = 0; j < sq; j++)
                for (i = 0; i < sq; i++) {
                    pos[0][i + j * sq] = sin((i + 1) * PI / fsq);
                    pos[1][i + j * sq] = sin(-i * 2 * PI / (10 * fsq) + j * 2 * PI / fsq);
                    pos[2][i + j * sq] = cos(j * 2 * PI / fsq);
                }
            break;
    }
}

void stars_manage(unsigned char *buffer, int new, float alpha, float beta, float gamma, int persp, int dist_cam) {
    static float pos[2][3][STARS_MAX], morpheur;
    static int select;
    float x[STARS_MAX], y[STARS_MAX], z[STARS_MAX], xres2f = (float)(resx >> 1), yres2f = (float)(resy >> 1);
    float x_t, y_t, z_t;
    float mult;
    int ix, iy, i, color, taille;
    
    if (new == NEW_SESSION) {
        morpheur = 0;
        select = 1;
        stars_create_state(pos[0], 0);
        stars_create_state(pos[1], 1);
        printf("NEW SESSION\\n");
    } else if (new == NEW) {
        mult = 1;
        if ((rand() % 3) == 0)
            mult = 4;
        
        for (i = 0; i < STARS_MAX; i++) {
            pos[select][0][i] = mult * x[i];
            pos[select][1][i] = mult * y[i];
            pos[select][2][i] = mult * z[i];
        }
        select = 1 - select;
        stars_create_state(pos[select], rand() % 2 + 1);
        printf("NEW\\n");
    } else {
        morpheur += (2 * (float)select - 1) * MORPH_SPEED * conteur.dt;
        
        if (morpheur > 1)
            morpheur = 1;
        else if (morpheur < 0)
            morpheur = 0;
        
        for (i = 0; i < STARS_MAX; i++) {
            x[i] = (pos[1][0][i] * morpheur + (1 - morpheur) * pos[0][0][i]);
            y[i] = (pos[1][1][i] * morpheur + (1 - morpheur) * pos[0][1][i]);
            z[i] = (pos[1][2][i] * morpheur + (1 - morpheur) * pos[0][2][i]);
            
            x_t = 250 * x[i];
            y_t = 250 * y[i];
            z_t = 250 * z[i];
            
            rotation_3d(&x_t, &y_t, &z_t, alpha, beta, gamma);
            perspective(&x_t, &y_t, &z_t, persp, dist_cam);
            
            if ((int)x_t >= xres2f || (int)x_t <= -xres2f || (int)y_t >= yres2f || (int)y_t <= -yres2f || z_t > 2 * dist_cam)
                goto non;
            
            ix = (int)x_t;
            iy = (int)y_t;
            
            color = ((int)(float)(100 + 0.4 * z_t));
            if (color < 0)
                color = 0;
            taille = color / 8;
            
            droite(buffer, ix, iy, xres2 / 2, -yres2, color / 8);
            boule(buffer, ix, iy, taille, color);
            
            non:;
        }
    }
}

// Sinus rect pattern generator
void sinus_rect(unsigned char *buffer, int k) {
    float fk = k;
    ball(buffer, RESFACTXF(250 * cos(fk / 25)), RESFACTYF(100 * sin(2 * fk / 25)), RESFACTX(100), 200);
    ball(buffer, RESFACTXF(-250 * cos(fk / 25)), RESFACTYF(100 * sin(2 * fk / 25)), RESFACTX(100), 200);
}

// Analyser overlay
void analyser(unsigned char *buffer) {
    int i;
    
    droite(buffer, -xres2, 0, -xres2 + 10, 0, 30);
    
    for (i = -xres2; i < -xres2 + 5; i++) {
        droite(buffer, i, 0, i, (int)(lys.E_moyen * 2000), 250);
        droite(buffer, i + 5, 0, i + 5, (int)(lys.dEdt_moyen * 25000), 230);
        droite(buffer, i + 10, 0, i + 10, (int)(lys.dEdt * 25000), 200);
    }
}

void draw_mode(int mode) {
    // Clear dbeat flags after processing
    for (int i = 0; i < 256; i++) {
        if (lys.dbeat[i] == NEW) {
            // Process in super_spectral functions
        }
    }
    
    switch (lys.montee) {
        case NON: // quiet audio
            if (conteur.courbe <= 255 - 35)
                conteur.courbe += 32;
                
            switch(mode) {
                case 0:
                    courbes(pixel, pcm_data, conteur.courbe, 0);
                    break;
                case 1:
                    l2_grilles_3d(pixel, pcm_data, conteur.angle2 / 200, 0, 
                                 conteur.angle2 / 30, 200, 130);
                    break;
                case 2:
                    burn_3d(pixel, pcm_data, conteur.angle2 / 400, 0, 
                           conteur.angle2 / 60, 200, 130, conteur.burn_mode);
                    break;
                case 3:
                    if (conteur.k3 > 700)
                        burn_3d(pixel, pcm_data, conteur.angle / 200, 0, 
                               conteur.angle / 30, 200, 130, conteur.burn_mode);
                    break;
                case 4:
                    super_spectral_balls(pixel);
                    courbes(pixel, pcm_data, conteur.courbe, 1);
                    break;
                case 5:
                    stars_manage(pixel, MANAGE, conteur.angle2 / 400, 0, 
                                conteur.angle2 / 60, 200, 130);
                    break;
                case 6:
                    super_spectral(pixel);
                    break;
            }
            break;
            
        case OUI: // moderate audio
            conteur.courbe = 0;
            switch(mode) {
                case 0:
                    grille_3d(pixel, pcm_data, conteur.angle / 200, 0, 
                             conteur.angle / 30, 100, -lys.E_moyen * 20 + 130);
                    break;
                case 1:
                    l2_grilles_3d(pixel, pcm_data, conteur.angle2 / 200, 0, 
                                 conteur.angle2 / 30, 200, -lys.E_moyen * 20 + 130);
                    break;
                case 2:
                    burn_3d(pixel, pcm_data, conteur.angle2 / 400, 0, 
                           conteur.angle2 / 60, 200, 130, conteur.burn_mode);
                    break;
                case 3:
                    if (conteur.k3 > 700)
                        burn_3d(pixel, pcm_data, conteur.angle / 200, 0, 
                               conteur.angle / 30, 200, 130, conteur.burn_mode);
                    break;
                case 4:
                    super_spectral_balls(pixel);
                    courbes(pixel, pcm_data, conteur.courbe, 1);
                    break;
                case 5:
                    stars_manage(pixel, MANAGE, conteur.angle2 / 400, 0, 
                                conteur.angle2 / 60, 200, 130);
                    break;
                case 6:
                    super_spectral(pixel);
                    break;
            }
            break;
    }
    
    // Always increment k3 and check for burn_3d overlay
    conteur.k3 += 10;
    if (conteur.k3 < 300) {
        burn_3d(pixel, pcm_data, conteur.angle2 / 200, 0, 
               conteur.angle2 / 200, 200, -50 + 3 * conteur.k3, conteur.burn_mode);
    }
    
    // Always manage fusees
    fusee(pixel, MANAGE);
    
    // Process beat and reprise
    on_beat(lys.beat);
    on_reprise();
    
    // Clear dbeat flags after processing
    for (int i = 0; i < 256; i++) {
        lys.dbeat[i] = MANAGE;
    }
}

void manage_dynamic_and_states_open() {
    conteur.general++;
    conteur.k2++;
    conteur.last_flash++;
    
    conteur.angle += conteur.dt * 50;
    conteur.v_angle2 = 0.97 * conteur.v_angle2;
    conteur.angle2 += conteur.v_angle2 * conteur.dt;
    
    detect_beat();
    
    if (lys.dEdt_moyen > 0)
        lys.montee = OUI;
    
    if ((lys.montee == OUI) && (lys.beat == OUI))
        lys.reprise = OUI;
}

void manage_states_close() {
    lys.beat = NON;
    lys.montee = NON;
    lys.reprise = NON;
}

void on_beat(int beat) {
    if (lys.beat == OUI) {
        fusee(pixel, NEW);
        conteur.k1 += 4;
        conteur.v_angle2 += (rand() % 2 - 0.5) * 16 * 32;
        
        if (conteur.draw_mode == 3)
            conteur.k3 = 0;
            
        if (conteur.draw_mode == 5)
            stars_manage(pixel, NEW, conteur.angle2 / 400, 0, conteur.angle2 / 60, 200, 130);
    }
}

void on_reprise() {
    if (lys.reprise == OUI) {
        if (conteur.last_flash > 5 * conteur.fps) {
            if (conteur.draw_mode == 5)
                stars_manage(pixel, NEW_SESSION, conteur.angle2 / 400, 0, 
                            conteur.angle2 / 60, 200, 130);
                
            // Flash effect - proper implementation for both modes
            if (video == 8) {
                memset(pixel, 250, resx * resy);
            } else {
                // 32-bit: Set RGB to 250, keep alpha at 255
                unsigned char *pix = pixel;
                for (unsigned int j = 0; j < resy * resx; j++) {
                    *(pix++) = 250; // R
                    *(pix++) = 250; // G  
                    *(pix++) = 250; // B
                    *(pix++) = 255; // A - CRITICAL: keep opaque
                }
            }
                
            if (conteur.freeze_mode == NON) {
                // Get random enabled modes only
                int enabled_draw_modes[7];
                int enabled_blur_modes[5];
                int num_draw = 0, num_blur = 0;
                
                // Collect enabled modes
                for (int i = 0; i < 7; i++) {
                    if (config.draw_modes_enabled[i]) {
                        enabled_draw_modes[num_draw++] = i;
                    }
                }
                for (int i = 0; i < 5; i++) {
                    if (config.blur_modes_enabled[i]) {
                        enabled_blur_modes[num_blur++] = i;
                    }
                }
                
                // Random selection from enabled modes only
                if (num_draw > 0) {
                    conteur.draw_mode = enabled_draw_modes[rand() % num_draw];
                }
                if (num_blur > 0) {
                    conteur.blur_mode = enabled_blur_modes[rand() % num_blur];
                }
                
                conteur.burn_mode = rand() % 4;
                
                // Special handling for draw mode 2
                if (conteur.draw_mode == 2)
                    conteur.blur_mode = 0;
                    
                random_palette();
                save_config();  // Save the new random state
            }
            conteur.last_flash = 0;
        } else {
            if ((conteur.freeze_mode == 0) && (conteur.mix_reprise > 5) && 
                (conteur.draw_mode != 2)) {
                // Get random enabled blur mode
                int enabled_blur_modes[5];
                int num_blur = 0;
                
                for (int i = 0; i < 5; i++) {
                    if (config.blur_modes_enabled[i]) {
                        enabled_blur_modes[num_blur++] = i;
                    }
                }
                
                if (num_blur > 0) {
                    conteur.blur_mode = enabled_blur_modes[rand() % num_blur];
                }
            }
        }
        
        // Increment mix_reprise counter
        conteur.mix_reprise++;
    }
}

// Deformation and effects functions
void init_tables() {
    table1 = malloc(resx * resy * sizeof(int));
    table2 = malloc(resx * resy * sizeof(int));
    table3 = malloc(resx * resy * sizeof(int));
    table4 = malloc(resx * resy * sizeof(int));
    
    create_tables();
}

void create_tables() {
    int i, j, k, x, y;
    float n_fx, n_fy;
    
    for (k = 1; k < 5; k++) {
        printf("Computing table number %i\n", k);
        for (i = 0; i < resy; i++) {
            for (j = 0; j < resx; j++) {
                n_fx = (float)j - xres2;
                n_fy = (float)i - yres2;
                
                switch(k) {
                    case 1:
                        rot_hyperbolic_radial(&n_fx, &n_fy, -PI / 5, 0.001, 0, RESFACTY(50));
                        rot_hyperbolic_radial(&n_fx, &n_fy, PI / 2, 0.004, RESFACTX(200), RESFACTY(-30));
                        rot_hyperbolic_radial(&n_fx, &n_fy, PI / 5, 0.001, RESFACTX(-150), RESFACTY(-30));
                        rot_hyperbolic_radial(&n_fx, &n_fy, PI / 30, 0.0001, 0, 0);
                        break;
                    case 2:
                        rot_cos_radial(&n_fx, &n_fy, 2 * PI / 75, 0.01, 0, 0);
                        break;
                    case 3:
                        homothetie_hyperbolic(&n_fx, &n_fy, 0.0005, 0, 0);
                        break;
                    case 4:
                        noize(&n_fx, &n_fy, 0 * 5.0);  // Original has 0*5.0, so no noise
                        break;
                }
                
                x = (int)(n_fx + xres2);
                y = (int)(n_fy + yres2);
                
                if (x < 0 || x >= resx || y < 0 || y >= resy) {
                    x = 0;
                    y = 0;
                }
                
                // Store as index into buffer array
                switch(k) {
                    case 1:
                        table1[i * resx + j] = y * resx + x;  // Fixed order
                        break;
                    case 2:
                        table2[i * resx + j] = y * resx + x;
                        break;
                    case 3:
                        table3[i * resx + j] = y * resx + x;
                        break;
                    case 4:
                        table4[i * resx + j] = y * resx + x;
                        break;
                }
            }
        }
    }
}

void render_deformation(int defmode) {
    unsigned int *tab1, i;
    unsigned char *pix = pixel, *aux;
    
    if (video == 8) {
        // 8-bit mode is correct
        unsigned char *bmax = pixel + resx * resy;
        switch(defmode) {
            case 0:
                memcpy(pixel, buffer, resx * resy);
                break;
            case 1:
                tab1 = table1;
                for (pix = pixel; pix < bmax; pix++)
                    *pix = *(buffer + *(tab1++));
                break;
            case 2:
                tab1 = table2;
                for (pix = pixel; pix < bmax; pix++)
                    *pix = *(buffer + *(tab1++));
                break;
            case 3:
                tab1 = table3;
                for (pix = pixel; pix < bmax; pix++)
                    *pix = *(buffer + *(tab1++));
                break;
            case 4:
                tab1 = table4;
                for (pix = pixel; pix < bmax; pix++)
                    *pix = *(buffer + *(tab1++));
                break;
        }
    } else {
        // 32-bit mode - FIXED
        switch(defmode) {
            case 0:
                memcpy(pixel, buffer, pitch * resy);
                return;
            case 1:
                tab1 = table1;
                break;
            case 2:
                tab1 = table2;
                break;
            case 3:
                tab1 = table3;
                break;
            case 4:
                tab1 = table4;
                break;
        }
        
        // CRITICAL: Use table lookup correctly for RGBA
        for (i = 0; i < resy * resx; i++) {
            aux = buffer + (*(tab1++) << 2);  // Multiply by 4 for RGBA
            pix[0] = aux[0];  // R
            pix[1] = aux[1];  // G
            pix[2] = aux[2];  // B
            pix[3] = aux[3];  // A - preserve alpha
            pix += 4;
        }
    }
}

void render_blur(int blur) {
    unsigned char *pix = pixel;
    unsigned char *bmax;
    unsigned int pitch_4;
    
    if (pixel == NULL) return;
    
    if (video == 8) {
        // 8-bit mode - process each pixel
        bmax = pixel + resx * (resy - 1);
        for (pix = pixel; pix < bmax - 1; pix++) {
            // Average with right and bottom neighbors
            int sum = (*pix >> 2) + (*(pix + 1) >> 2) + 
                     (*(pix + resx) >> 2) + (*(pix + resx + 1) >> 2);
            *pix = (unsigned char)sum;
        }
    } else {
        // 32-bit mode - process RGB channels only
        pitch_4 = pitch + 4;
        bmax = pixel + pitch * (resy - 1);
        for (pix = pixel; pix < bmax - 4; ) {
            // Red channel
            int sum = (*pix >> 2) + (*(pix + 4) >> 2) + 
                     (*(pix + pitch) >> 2) + (*(pix + pitch_4) >> 2);
            *pix = (unsigned char)sum;
            pix++;
            
            // Green channel
            sum = (*pix >> 2) + (*(pix + 4) >> 2) + 
                 (*(pix + pitch) >> 2) + (*(pix + pitch_4) >> 2);
            *pix = (unsigned char)sum;
            pix++;
            
            // Blue channel
            sum = (*pix >> 2) + (*(pix + 4) >> 2) + 
                 (*(pix + pitch) >> 2) + (*(pix + pitch_4) >> 2);
            *pix = (unsigned char)sum;
            pix++;
            
            // Skip alpha channel
            pix++;
        }
    }
}
void copy_and_fade(float factor) {
    unsigned char *pix = pixel;
    unsigned char *buf = buffer;
    
    if (video == 8) {
        fade(factor, dim);
        for (int j = 0; j < resy * resx; j++) {
            *(buf++) = dim[*(pix++)];
        }
    } else {
        // 32-bit mode with phase-shifted fading
        fade(cos(0.125 * factor) * factor * 2, dimR);
        fade(cos(0.25 * factor) * factor * 2, dimG);
        fade(cos(0.5 * factor) * factor * 2, dimB);
        
        for (int j = 0; j < resy * resx; j++) {
            *(buf++) = dimR[*(pix++)];  // R
            *(buf++) = dimG[*(pix++)];  // G
            *(buf++) = dimB[*(pix++)];  // B
            *(buf++) = *(pix++);         // A - preserve original alpha
        }
    }
}


void fade(float variable, unsigned char *dim) {
    float aux = 1 - exp(-fabs(variable));
    if (aux > 1) aux = 1;
    if (aux < 0) aux = 0;
    
    // Adjust fade factor for mic input (less aggressive fading)
    aux *= 0.8f;  // Slower fade for better trails
    
    for (int j = 0; j < 256; j++) {
        int aux2 = (int)((float)j * 0.245f * aux);
        if (aux2 > 255) aux2 = 255;
        dim[j] = (unsigned char)aux2;
    }
}

void init_big_ball() {
    int i, j;
    float x, y, r, angle;
    
    big_ball = (unsigned char *)calloc(BIG_BALL_SIZE * BIG_BALL_SIZE, 1);
    
    for (i = 0; i < BIG_BALL_SIZE; i++) {
        big_ball_scale[i] = (unsigned int *)malloc((i + 1) * sizeof(int));
        for (j = 0; j <= i; j++) {  // Changed to <= to include last element
            big_ball_scale[i][j] = (int)floor((float)j * BIG_BALL_SIZE / (i + 1));
        }
    }
    
    // Create the big ball texture - use proper circle algorithm
    int center = BIG_BALL_SIZE / 2;
    for (i = 0; i < BIG_BALL_SIZE / 2; i++) {
        // Draw complete circles for each radius
        int num_points = 6 * i + 1;  // More points for larger circles
        if (num_points < 100) num_points = 100;
        
        for (j = 0; j < num_points; j++) {
            angle = (float)j * 2.0f * PI / num_points;
            x = center + i * cos(angle);
            y = center + i * sin(angle);
            
            if (x >= 0 && x < BIG_BALL_SIZE && y >= 0 && y < BIG_BALL_SIZE) {
                int k = 255 - 255 * ((float)i / (BIG_BALL_SIZE / 2));
                int val = 3 * ((k * k) >> 9);
                if (val > 255) val = 255;
                
                int idx = (int)y * BIG_BALL_SIZE + (int)x;
                if (big_ball[idx] < val) {
                    big_ball[idx] = val;
                }
            }
        }
    }
    
    // Fill the center
    big_ball[center * BIG_BALL_SIZE + center] = 255;
}

void ball(unsigned char *buffer, int x, int y, int r, unsigned char color) {
    int i, j, k, d = 2 * r;
    unsigned int *pt;
    int colorc;
    float fcolor = (float)color;
    
    int a, b, c, e, f, g, h, l;
    
    // Bounds check
    if (r <= 0) return;
    if (d >= BIG_BALL_SIZE) {
        d = BIG_BALL_SIZE - 1;
        r = d / 2;
    }
    
    pt = big_ball_scale[d];
    
    if (video == 8) {
        for (j = -r + 1; j <= 0; j++) {
            if (j + r - 1 < 0) continue;  // Bounds check
            k = pt[j + r - 1] * BIG_BALL_SIZE;
            a = j + y;
            b = j + x;
            c = -j + x;
            e = -j + y;
            for (i = -r + 1; i <= j; i++) {
                if (i + r - 1 < 0) continue;  // Bounds check
                f = i + x;
                g = -i + x;
                h = i + y;
                l = -i + y;
                
                int idx = k + pt[i + r - 1];
                if (idx >= 0 && idx < BIG_BALL_SIZE * BIG_BALL_SIZE) {
                    colorc = (int)(fcolor * big_ball[idx] / 256);
                    
                    tracer_point_add(buffer, f, a, colorc);
                    tracer_point_add(buffer, g, a, colorc);
                    tracer_point_add(buffer, f, e, colorc);
                    tracer_point_add(buffer, g, e, colorc);
                    tracer_point_add(buffer, b, h, colorc);
                    tracer_point_add(buffer, b, l, colorc);
                    tracer_point_add(buffer, c, h, colorc);
                    tracer_point_add(buffer, c, l, colorc);
                }
            }
        }
    } else {
        // Same logic for 32-bit mode
        for (j = -r + 1; j <= 0; j++) {
            if (j + r - 1 < 0) continue;
            k = pt[j + r - 1] * BIG_BALL_SIZE;
            a = j + y;
            b = j + x;
            c = -j + x;
            e = -j + y;
            for (i = -r + 1; i <= j; i++) {
                if (i + r - 1 < 0) continue;
                f = i + x;
                g = -i + x;
                h = i + y;
                l = -i + y;
                
                int idx = k + pt[i + r - 1];
                if (idx >= 0 && idx < BIG_BALL_SIZE * BIG_BALL_SIZE) {
                    colorc = (int)(fcolor * big_ball[idx] / 256);
                    
                    tracer_point_add_32(buffer, f, a, colorc);
                    tracer_point_add_32(buffer, g, a, colorc);
                    tracer_point_add_32(buffer, f, e, colorc);
                    tracer_point_add_32(buffer, g, e, colorc);
                    tracer_point_add_32(buffer, b, h, colorc);
                    tracer_point_add_32(buffer, b, l, colorc);
                    tracer_point_add_32(buffer, c, h, colorc);
                    tracer_point_add_32(buffer, c, l, colorc);
                }
            }
        }
    }
}

void cleanup() {
    if (audio_device) {
        SDL_CloseAudioDevice(audio_device);
    }
    if (audio_mutex) {
        SDL_DestroyMutex(audio_mutex);
    }

     save_config();
    
    free(pixel);
    free(buffer);
    free(table1);
    free(table2);
    free(table3);
    free(table4);
    free(big_ball);
    
    for (int i = 0; i < BIG_BALL_SIZE; i++) {
        free(big_ball_scale[i]);
    }
    
    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
}

// Initialize default configuration
void init_default_config() {
    // Enable all modes by default
    for (int i = 0; i < 7; i++) {
        config.draw_modes_enabled[i] = 1;
    }
    for (int i = 0; i < 5; i++) {
        config.blur_modes_enabled[i] = 1;
    }
    
    // Set defaults from current values
    config.last_draw_mode = 5;  // Default draw mode
    config.last_blur_mode = 3;  // Default blur mode
    config.fullscreen = 0;
    config.resolution_x = RESX;
    config.resolution_y = RESY;
    config.video_mode = 8;
    config.psy_colors = 0;
    config.show_analyser = 0;
}

// Get config directory path (cross-platform)
void get_config_path() {
    const char *home = getenv("HOME");
    if (!home) {
        home = getenv("USERPROFILE");  // Windows fallback
    }
    
    if (home) {
        snprintf(config_path, sizeof(config_path), "%s/.jess", home);
        
        // Create directory if it doesn't exist
        #ifdef _WIN32
        _mkdir(config_path);
        #else
        mkdir(config_path, 0755);
        #endif
        
        // Append filename - use .ini extension for text format
        strcat(config_path, "/config.ini");
    } else {
        strcpy(config_path, "jess_config.ini");
    }
}

// Helper to write a section header
void write_section(FILE *f, const char *section) {
    fprintf(f, "\n[%s]\n", section);
}

// Helper to write a key-value pair
void write_key_value(FILE *f, const char *key, int value) {
    fprintf(f, "%s = %d\n", key, value);
}

// Helper to write a comment
void write_comment(FILE *f, const char *comment) {
    fprintf(f, "# %s\n", comment);
}

// Save configuration to text file
void save_config() {
    FILE *f = fopen(config_path, "w");
    if (f) {
        // Save current state
        config.last_draw_mode = conteur.draw_mode;
        config.last_blur_mode = conteur.blur_mode;
        config.fullscreen = conteur.fullscreen;
        config.resolution_x = resx;
        config.resolution_y = resy;
        config.video_mode = video;
        config.psy_colors = conteur.psy;
        config.show_analyser = conteur.analyser;
        
        // Write header
        fprintf(f, "# JESS Visualization Configuration File\n");
        fprintf(f, "# This file can be edited manually\n");
        fprintf(f, "# Set values to 1 to enable, 0 to disable\n");
        
        // Write draw modes section
        write_section(f, "DrawModes");
        write_comment(f, "0=Oscilloscope, 1=Twin Grids, 2=Burn3D, 3=Burn3D Delayed");
        write_comment(f, "4=Spectral Balls, 5=Stars Morph, 6=Super Spectral");
        write_key_value(f, "mode0_oscilloscope", config.draw_modes_enabled[0]);
        write_key_value(f, "mode1_twin_grids", config.draw_modes_enabled[1]);
        write_key_value(f, "mode2_burn3d", config.draw_modes_enabled[2]);
        write_key_value(f, "mode3_burn3d_delayed", config.draw_modes_enabled[3]);
        write_key_value(f, "mode4_spectral_balls", config.draw_modes_enabled[4]);
        write_key_value(f, "mode5_stars_morph", config.draw_modes_enabled[5]);
        write_key_value(f, "mode6_super_spectral", config.draw_modes_enabled[6]);
        
        // Write blur modes section
        write_section(f, "BlurModes");
        write_comment(f, "0=None, 1=Hyperbolic, 2=Cosine, 3=Hyperbolic Zoom, 4=Noise");
        write_key_value(f, "blur0_none", config.blur_modes_enabled[0]);
        write_key_value(f, "blur1_hyperbolic", config.blur_modes_enabled[1]);
        write_key_value(f, "blur2_cosine", config.blur_modes_enabled[2]);
        write_key_value(f, "blur3_hyperbolic_zoom", config.blur_modes_enabled[3]);
        write_key_value(f, "blur4_noise", config.blur_modes_enabled[4]);
        
        // Write settings section
        write_section(f, "Settings");
        write_key_value(f, "last_draw_mode", config.last_draw_mode);
        write_key_value(f, "last_blur_mode", config.last_blur_mode);
        write_key_value(f, "fullscreen", config.fullscreen);
        write_key_value(f, "resolution_x", config.resolution_x);
        write_key_value(f, "resolution_y", config.resolution_y);
        write_key_value(f, "video_mode", config.video_mode);
        write_key_value(f, "psychedelic_colors", config.psy_colors);
        write_key_value(f, "show_analyser", config.show_analyser);
        
        fclose(f);
        printf("Configuration saved to %s\n", config_path);
    } else {
        printf("Failed to save configuration to %s\n", config_path);
    }
}

// Parse a line from config file
int parse_config_line(char *line, char *key, int *value) {
    // Skip empty lines and comments
    if (line[0] == '\0' || line[0] == '#' || line[0] == '[')
        return 0;
    
    // Parse key = value
    char *equals = strchr(line, '=');
    if (!equals)
        return 0;
    
    // Extract key (trim spaces)
    *equals = '\0';
    char *key_start = line;
    char *key_end = equals - 1;
    while (*key_start == ' ' || *key_start == '\t') key_start++;
    while (key_end > key_start && (*key_end == ' ' || *key_end == '\t')) key_end--;
    *(key_end + 1) = '\0';
    strcpy(key, key_start);
    
    // Extract value (trim spaces)
    char *val_start = equals + 1;
    while (*val_start == ' ' || *val_start == '\t') val_start++;
    *value = atoi(val_start);
    
    return 1;
}

// Load configuration from text file
void load_config() {
    FILE *f = fopen(config_path, "r");
    if (f) {
        char line[256];
        char key[128];
        int value;
        
        // Initialize with defaults first
        init_default_config();
        
        while (fgets(line, sizeof(line), f)) {
            // Remove newline
            line[strcspn(line, "\r\n")] = '\0';
            
            if (parse_config_line(line, key, &value)) {
                // Parse draw modes
                if (strcmp(key, "mode0_oscilloscope") == 0)
                    config.draw_modes_enabled[0] = value;
                else if (strcmp(key, "mode1_twin_grids") == 0)
                    config.draw_modes_enabled[1] = value;
                else if (strcmp(key, "mode2_burn3d") == 0)
                    config.draw_modes_enabled[2] = value;
                else if (strcmp(key, "mode3_burn3d_delayed") == 0)
                    config.draw_modes_enabled[3] = value;
                else if (strcmp(key, "mode4_spectral_balls") == 0)
                    config.draw_modes_enabled[4] = value;
                else if (strcmp(key, "mode5_stars_morph") == 0)
                    config.draw_modes_enabled[5] = value;
                else if (strcmp(key, "mode6_super_spectral") == 0)
                    config.draw_modes_enabled[6] = value;
                
                // Parse blur modes
                else if (strcmp(key, "blur0_none") == 0)
                    config.blur_modes_enabled[0] = value;
                else if (strcmp(key, "blur1_hyperbolic") == 0)
                    config.blur_modes_enabled[1] = value;
                else if (strcmp(key, "blur2_cosine") == 0)
                    config.blur_modes_enabled[2] = value;
                else if (strcmp(key, "blur3_hyperbolic_zoom") == 0)
                    config.blur_modes_enabled[3] = value;
                else if (strcmp(key, "blur4_noise") == 0)
                    config.blur_modes_enabled[4] = value;
                
                // Parse settings
                else if (strcmp(key, "last_draw_mode") == 0)
                    config.last_draw_mode = value;
                else if (strcmp(key, "last_blur_mode") == 0)
                    config.last_blur_mode = value;
                else if (strcmp(key, "fullscreen") == 0)
                    config.fullscreen = value;
                else if (strcmp(key, "resolution_x") == 0)
                    config.resolution_x = value;
                else if (strcmp(key, "resolution_y") == 0)
                    config.resolution_y = value;
                else if (strcmp(key, "video_mode") == 0)
                    config.video_mode = value;
                else if (strcmp(key, "psychedelic_colors") == 0)
                    config.psy_colors = value;
                else if (strcmp(key, "show_analyser") == 0)
                    config.show_analyser = value;
            }
        }
        
        fclose(f);
        
        // Apply loaded settings
        conteur.draw_mode = config.last_draw_mode;
        conteur.blur_mode = config.last_blur_mode;
        conteur.fullscreen = config.fullscreen;
        resx = config.resolution_x;
        resy = config.resolution_y;
        video = config.video_mode;
        conteur.psy = config.psy_colors;
        conteur.analyser = config.show_analyser;
        
        printf("Configuration loaded from %s\n", config_path);
        
        // Validate loaded modes are enabled
        if (!config.draw_modes_enabled[conteur.draw_mode]) {
            conteur.draw_mode = get_next_enabled_draw_mode(conteur.draw_mode);
        }
        if (!config.blur_modes_enabled[conteur.blur_mode]) {
            conteur.blur_mode = get_next_enabled_blur_mode(conteur.blur_mode);
        }
    } else {
        printf("No configuration file found, creating default at %s\n", config_path);
        init_default_config();
        save_config();  // Create default config file
    }
}

// Get next enabled draw mode
int get_next_enabled_draw_mode(int current) {
    int start = current;
    do {
        current = (current + 1) % 7;
        if (config.draw_modes_enabled[current]) {
            return current;
        }
    } while (current != start);
    
    // If no modes enabled, enable current and return it
    config.draw_modes_enabled[start] = 1;
    return start;
}

// Get previous enabled draw mode
int get_prev_enabled_draw_mode(int current) {
    int start = current;
    do {
        current = (current + 6) % 7;  // +6 is same as -1 mod 7
        if (config.draw_modes_enabled[current]) {
            return current;
        }
    } while (current != start);
    
    // If no modes enabled, enable current and return it
    config.draw_modes_enabled[start] = 1;
    return start;
}

// Get next enabled blur mode
int get_next_enabled_blur_mode(int current) {
    int start = current;
    do {
        current = (current + 1) % 5;
        if (config.blur_modes_enabled[current]) {
            return current;
        }
    } while (current != start);
    
    // If no modes enabled, enable current and return it
    config.blur_modes_enabled[start] = 1;
    return start;
}

// Get previous enabled blur mode
int get_prev_enabled_blur_mode(int current) {
    int start = current;
    do {
        current = (current + 4) % 5;  // +4 is same as -1 mod 5
        if (config.blur_modes_enabled[current]) {
            return current;
        }
    } while (current != start);
    
    // If no modes enabled, enable current and return it
    config.blur_modes_enabled[start] = 1;
    return start;
}

// Toggle draw mode enabled state
void toggle_draw_mode_enabled(int mode) {
    if (mode >= 0 && mode < 7) {
        config.draw_modes_enabled[mode] = !config.draw_modes_enabled[mode];
        printf("Draw mode %d %s\n", mode, config.draw_modes_enabled[mode] ? "enabled" : "disabled");
        
        // If current mode was disabled, switch to next enabled
        if (!config.draw_modes_enabled[conteur.draw_mode]) {
            conteur.draw_mode = get_next_enabled_draw_mode(conteur.draw_mode);
            printf("Switched to draw mode %d\n", conteur.draw_mode);
        }
        
        save_config();
    }
}

// Toggle blur mode enabled state
void toggle_blur_mode_enabled(int mode) {
    if (mode >= 0 && mode < 5) {
        config.blur_modes_enabled[mode] = !config.blur_modes_enabled[mode];
        printf("Blur mode %d %s\n", mode, config.blur_modes_enabled[mode] ? "enabled" : "disabled");
        
        // If current mode was disabled, switch to next enabled
        if (!config.blur_modes_enabled[conteur.blur_mode]) {
            conteur.blur_mode = get_next_enabled_blur_mode(conteur.blur_mode);
            printf("Switched to blur mode %d\n", conteur.blur_mode);
        }
        
        save_config();
    }
}

// Print current configuration
void print_config() {
    printf("\n=== JESS Configuration ===\n");
    printf("Draw modes enabled: ");
    for (int i = 0; i < 7; i++) {
        printf("%d:%s ", i, config.draw_modes_enabled[i] ? "ON" : "OFF");
    }
    printf("\nBlur modes enabled: ");
    for (int i = 0; i < 5; i++) {
        printf("%d:%s ", i, config.blur_modes_enabled[i] ? "ON" : "OFF");
    }
    printf("\nCurrent draw mode: %d\n", conteur.draw_mode);
    printf("Current blur mode: %d\n", conteur.blur_mode);
    printf("Resolution: %dx%d\n", resx, resy);
    printf("Video mode: %d-bit\n", video);
    printf("=======================\n\n");
}