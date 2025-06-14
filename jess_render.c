#include "jess_render.h"
#include "jess_input.h"
#include "jess_effects.h"
#include "jess_config.h"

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

// Deformation and effects functions
void init_tables() {
    table1 = malloc(resx * resy * sizeof(int));
    table2 = malloc(resx * resy * sizeof(int));
    table3 = malloc(resx * resy * sizeof(int));
    table4 = malloc(resx * resy * sizeof(int));
    
    create_tables();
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