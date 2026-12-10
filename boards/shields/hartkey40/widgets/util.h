#pragma once

#include <lvgl.h>
#include <zmk/endpoints.h>

#define CANVAS_SIZE 64

/* Elegoo yellow/blue: ~16px yellow band on the physical top of the glass.
 * hartkey40_left.overlay sets com-invdir, so that physical top is the
 * HIGH end of the framebuffer (y = 64-16 .. 63), not y = 0. */
#define YELLOW_H 16
#define YELLOW_Y (64 - YELLOW_H)

#define LVGL_BACKGROUND                                                                            \
	IS_ENABLED(CONFIG_ZMK_DISPLAY_INVERT) ? lv_color_black() : lv_color_white()
#define LVGL_FOREGROUND                                                                            \
	IS_ENABLED(CONFIG_ZMK_DISPLAY_INVERT) ? lv_color_white() : lv_color_black()

struct status_state {
	uint8_t battery_left;
	uint8_t battery_right;
	bool charging_left;
	bool right_known;
	int active_profile_index;
	bool active_profile_connected;
	bool active_profile_bonded;
	struct zmk_endpoint_instance selected_endpoint;
};

void rotate_canvas_90_cw(lv_obj_t *canvas, lv_color_t cbuf[], lv_coord_t size);
void init_label_dsc(lv_draw_label_dsc_t *label_dsc, lv_color_t color, const lv_font_t *font,
		    lv_text_align_t align);
void init_rect_dsc(lv_draw_rect_dsc_t *rect_dsc, lv_color_t bg_color);
void draw_battery_bar(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h,
		      uint8_t level, bool charging);
