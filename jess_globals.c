#include "jess_common.h"

// Global variables definitions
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
struct analyser_struct lys;
struct conteur_struct conteur;

// Deformation tables
unsigned int *table1, *table2, *table3, *table4;
unsigned char dim[256], dimR[256], dimG[256], dimB[256];

// Big ball for rendering
unsigned char *big_ball;
unsigned int *big_ball_scale[BIG_BALL_SIZE];