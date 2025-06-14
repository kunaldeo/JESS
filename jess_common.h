#ifndef JESS_COMMON_H
#define JESS_COMMON_H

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
};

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
};

// Global variables declarations (extern)
extern SDL_Window *window;
extern SDL_Renderer *renderer;
extern SDL_Texture *texture;
extern unsigned char *pixel;
extern unsigned char *buffer;
extern int resx, resy, xres2, yres2;
extern int pitch;
extern int quit_app;
extern int video;
extern int resolution_change;
extern int quit_renderer;

extern JessConfig config;
extern char config_path[1024];

extern SDL_AudioDeviceID audio_device;
extern float audio_buffer[AUDIO_BUFFER_SIZE];
extern int16_t pcm_data[2][512];
extern int16_t freq_data[2][256];
extern int audio_write_pos;
extern SDL_mutex *audio_mutex;

extern float fft_buffer[1024];
extern float window_func[512];

extern SDL_Color colors_used[256];

extern struct analyser_struct lys;
extern struct conteur_struct conteur;

extern unsigned int *table1, *table2, *table3, *table4;
extern unsigned char dim[256], dimR[256], dimG[256], dimB[256];

extern unsigned char *big_ball;
extern unsigned int *big_ball_scale[BIG_BALL_SIZE];

#endif // JESS_COMMON_H