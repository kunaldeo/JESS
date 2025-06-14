#ifndef JESS_RENDER_H
#define JESS_RENDER_H

#include "jess_common.h"

// Video and rendering
void init_video();
void render_frame();

// Table and buffer management
void init_tables();
void init_big_ball();
void create_tables();

// Deformation and effects
void render_deformation(int defmode);
void render_blur(int blur);
void copy_and_fade(float factor);
void fade(float variable, unsigned char *dim);

// Cleanup
void cleanup();

#endif // JESS_RENDER_H