#ifndef JESS_CONFIG_H
#define JESS_CONFIG_H

#include "jess_common.h"

// Configuration function prototypes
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

#endif // JESS_CONFIG_H