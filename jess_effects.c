#include "jess_effects.h"
#include "jess_graphics.h"
#include "jess_audio.h"
#include "jess_config.h"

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