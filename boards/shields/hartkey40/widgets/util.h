#pragma once

#include <lvgl.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>

#define CANVAS_SIZE 64

#define LVGL_BACKGROUND                                                                            \
	IS_ENABLED(CONFIG_ZMK_DISPLAY_INVERT) ? lv_color_black() : lv_color_white()
#define LVGL_FOREGROUND                                                                            \
	IS_ENABLED(CONFIG_ZMK_DISPLAY_INVERT) ? lv_color_white() : lv_color_black()

struct status_state {
	uint8_t battery;
	bool charging;
	struct zmk_endpoint_instance selected_endpoint;
	int active_profile_index;
	bool active_profile_connected;
	bool active_profile_bonded;
	zmk_keymap_layer_index_t layer_index;
	const char *layer_label;
};

void rotate_canvas_90_cw(lv_obj_t *canvas, lv_color_t cbuf[]);
void draw_battery(lv_obj_t *canvas, const struct status_state *state);
void init_label_dsc(lv_draw_label_dsc_t *label_dsc, lv_color_t color, const lv_font_t *font,
		    lv_text_align_t align);
void init_rect_dsc(lv_draw_rect_dsc_t *rect_dsc, lv_color_t bg_color);
