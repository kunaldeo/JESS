#include "jess_config.h"

#ifdef _WIN32
#include <direct.h>
#define mkdir _mkdir
#endif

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