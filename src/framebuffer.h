#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stdint.h>
#include <linux/fb.h>

extern uint8_t font8x8_basic[128][8];

struct framebuffer_info {
    uint8_t *fbp;
    uint8_t *backbuffer;
    long int screensize;
    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
};


struct framebuffer_info fb_init(const char *fb_path);
void hide_cursor();
void draw_pixel(struct framebuffer_info fb, int x, int y, uint32_t color);
void flip_buffer(struct framebuffer_info fb);
void draw_rect(struct framebuffer_info fb, int x, int y, int w, int h, uint32_t color);
void draw_circle(struct framebuffer_info fb, int x, int y, int r, uint32_t color);
void draw_text(struct framebuffer_info fb, int x, int y, const char *text, int sizemod, uint32_t color);
void draw_img(struct framebuffer_info fb, int x, int y, char *input_file, int sizemod, uint32_t color);

typedef struct {
    int center_x, center_y;
    int radius;
    int min_value;
    int max_value;
    int green_end;
    int yellow_end;
    int tick_count;
} GaugeInfo;

typedef struct _GaugeData Data;

typedef struct {
    char label[20];
    GaugeInfo gi; //GaugeInformation
    Data *dat;
} Gauge;

void draw_gauge(struct framebuffer_info fb, Gauge gg, float current_value);


typedef struct {
	char label[64];
	int x, y;
	int w, h;
	uint32_t color, text_color;
	int text_sizemod;
	int (*resolve_func)();
} Button;

void draw_button(struct framebuffer_info fb, Button btn);
#endif
