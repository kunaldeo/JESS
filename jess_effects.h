#ifndef JESS_EFFECTS_H
#define JESS_EFFECTS_H

#include "jess_common.h"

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

// Advanced deformation functions
void rot_hyperbolic_radial(float *n_fx, float *n_fy, float d_alpha, float rad_factor, float cx, float cy);
void rot_cos_radial(float *n_fx, float *n_fy, float d_alpha, float rad_factor, float cx, float cy);
void homothetie_hyperbolic(float *n_fx, float *n_fy, float rad_factor, float cx, float cy);
void homothetie_cos_radial(float *n_fx, float *n_fy, float rad_factor, float cx, float cy);
void noize(float *n_fx, float *n_fy, float intensity);
void stars_create_state(float pos[3][STARS_MAX], int mode);

// Main visualization logic
void draw_mode(int mode);
void manage_dynamic_and_states_open();
void manage_states_close();
void on_beat(int beat);
void on_reprise();

#endif // JESS_EFFECTS_H