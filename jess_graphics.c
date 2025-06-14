#include "jess_graphics.h"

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