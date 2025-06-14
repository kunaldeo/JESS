#ifndef JESS_GRAPHICS_H
#define JESS_GRAPHICS_H

#include "jess_common.h"

// Color palette functions
unsigned char courbes_palette(unsigned char i, int no_courbe);
void random_palette();

// Drawing functions
void tracer_point_add(unsigned char *buffer, int x, int y, unsigned char color);
void tracer_point_add_32(unsigned char *buffer, int x, int y, unsigned char color);
void droite(unsigned char *buffer, int x1, int y1, int x2, int y2, unsigned char color);
void cercle(unsigned char *buffer, int h, int k, int y, unsigned char color);
void cercle_32(unsigned char *buffer, int h, int k, int y, unsigned char color);
void boule(unsigned char *buffer, int x, int y, int r, unsigned char color);
void ball(unsigned char *buffer, int x, int y, int r, unsigned char color);

// Big ball initialization
void init_big_ball();

// 3D transformations
void rotation_3d(float *x, float *y, float *z, float alpha, float beta, float gamma);
void perspective(float *x, float *y, float *z, int persp, int dist_cam);

#endif // JESS_GRAPHICS_H