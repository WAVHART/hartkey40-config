#pragma once

#include <lvgl.h>
#include <zephyr/kernel.h>
#include "util.h"

#define PROFILE_CANVAS 48

struct zmk_widget_status {
	sys_snode_t node;
	lv_obj_t *obj;
	lv_obj_t *profile_canvas;
	lv_color_t cbuf[128 * 64];
	lv_color_t profile_buf[PROFILE_CANVAS * PROFILE_CANVAS];
	struct status_state state;
};

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent);
lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget);
