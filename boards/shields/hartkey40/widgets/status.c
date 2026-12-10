#include <stdio.h>
#include <string.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
#include <zmk/split/central.h>
#endif

#include "status.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct battery_status_state {
	uint8_t level;
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
	bool usb_present;
#endif
};

struct output_status_state {
	struct zmk_endpoint_instance selected_endpoint;
	int active_profile_index;
	bool active_profile_connected;
	bool active_profile_bonded;
};

/*
 * Native panel is 128x64. With com-invdir, the Elegoo yellow band (physical
 * top of the glass) is framebuffer y = YELLOW_Y .. 63.
 *
 * Mounted portrait with yellow on the LEFT:
 *   - yellow band -> visual left margin -> both batteries
 *   - blue area   -> visual right block -> profile only
 *
 * Along the yellow strip after mount: native x=127 is visual top, x=0 bottom.
 */
static void draw_yellow_batteries(lv_obj_t *canvas, const struct status_state *state) {
	lv_draw_rect_dsc_t bg;
	init_rect_dsc(&bg, LVGL_BACKGROUND);
	lv_canvas_draw_rect(canvas, 0, YELLOW_Y, 128, YELLOW_H, &bg);

	const lv_coord_t bar_h = YELLOW_H - 4;
	const lv_coord_t bar_y = YELLOW_Y + 2;
	const lv_coord_t bar_w = 52;

	/* Central / left half near visual top of the yellow strip (high native x). */
	draw_battery_bar(canvas, 72, bar_y, bar_w, bar_h, state->battery_left,
			 state->charging_left);

	/* Peripheral / right half near visual bottom (low native x). */
	uint8_t right_level = state->right_known ? state->battery_right : 0;
	draw_battery_bar(canvas, 4, bar_y, bar_w, bar_h, right_level, false);
}

static void draw_profile(struct zmk_widget_status *widget, lv_obj_t *canvas) {
	const struct status_state *state = &widget->state;
	lv_obj_t *scratch = widget->scratch;

	lv_draw_rect_dsc_t bg;
	init_rect_dsc(&bg, LVGL_BACKGROUND);
	lv_canvas_draw_rect(scratch, 0, 0, PROFILE_CANVAS, PROFILE_CANVAS, &bg);

	lv_draw_label_dsc_t label;
	init_label_dsc(&label, LVGL_FOREGROUND, &lv_font_montserrat_28, LV_TEXT_ALIGN_CENTER);

	char text[4] = {};
	snprintf(text, sizeof(text), "P%d", state->active_profile_index + 1);
	lv_canvas_draw_text(scratch, 0, 8, PROFILE_CANVAS, &label, text);

	/* Rotate so profile reads upright when yellow band is on the left. */
	rotate_canvas_90_cw(scratch, widget->profile_buf, PROFILE_CANVAS);

	lv_img_dsc_t img;
	img.data = (void *)widget->profile_buf;
	img.header.cf = LV_IMG_CF_TRUE_COLOR;
	img.header.w = PROFILE_CANVAS;
	img.header.h = PROFILE_CANVAS;

	/* Blue region is y = 0 .. YELLOW_Y-1 with com-invdir. */
	const lv_coord_t dest_x = (128 - PROFILE_CANVAS) / 2;
	const lv_coord_t dest_y = (YELLOW_Y - PROFILE_CANVAS) / 2;
	lv_canvas_draw_img(canvas, dest_x, dest_y, &img, NULL);
}

static void redraw(struct zmk_widget_status *widget) {
	lv_obj_t *canvas = lv_obj_get_child(widget->obj, 0);

	lv_draw_rect_dsc_t bg;
	init_rect_dsc(&bg, LVGL_BACKGROUND);
	lv_canvas_draw_rect(canvas, 0, 0, 128, 64, &bg);

	draw_yellow_batteries(canvas, &widget->state);
	draw_profile(widget, canvas);
}

static void set_battery_status(struct zmk_widget_status *widget,
			       struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
	widget->state.charging_left = state.usb_present;
#endif
	widget->state.battery_left = state.level;
	redraw(widget);
}

static void battery_status_update_cb(struct battery_status_state state) {
	struct zmk_widget_status *widget;
	SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
	const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
	return (struct battery_status_state){
		.level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
		.usb_present = zmk_usb_is_powered(),
#endif
	};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
			    battery_status_update_cb, battery_status_get_state)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
struct peripheral_battery_state {
	uint8_t level;
	bool known;
};

static void peripheral_battery_update_cb(struct peripheral_battery_state state) {
	struct zmk_widget_status *widget;
	SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) {
		widget->state.battery_right = state.level;
		widget->state.right_known = state.known;
		redraw(widget);
	}
}

static struct peripheral_battery_state peripheral_battery_get_state(const zmk_event_t *eh) {
	const struct zmk_peripheral_battery_state_changed *ev =
		as_zmk_peripheral_battery_state_changed(eh);
	uint8_t level = 0;
	bool known = false;

	if (ev != NULL) {
		if (ev->source == 0) {
			level = ev->state_of_charge;
			known = true;
		} else if (zmk_split_central_get_peripheral_battery_level(0, &level) == 0) {
			known = true;
		}
	} else if (zmk_split_central_get_peripheral_battery_level(0, &level) == 0) {
		known = true;
	}

	return (struct peripheral_battery_state){.level = level, .known = known};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_battery, struct peripheral_battery_state,
			    peripheral_battery_update_cb, peripheral_battery_get_state)
ZMK_SUBSCRIPTION(widget_peripheral_battery, zmk_peripheral_battery_state_changed);
#endif

static void set_output_status(struct zmk_widget_status *widget,
			      const struct output_status_state *state) {
	widget->state.selected_endpoint = state->selected_endpoint;
	widget->state.active_profile_index = state->active_profile_index;
	widget->state.active_profile_connected = state->active_profile_connected;
	widget->state.active_profile_bonded = state->active_profile_bonded;
	redraw(widget);
}

static void output_status_update_cb(struct output_status_state state) {
	struct zmk_widget_status *widget;
	SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_output_status(widget, &state); }
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh) {
	return (struct output_status_state){
		.selected_endpoint = zmk_endpoints_selected(),
		.active_profile_index = zmk_ble_active_profile_index(),
		.active_profile_connected = zmk_ble_active_profile_is_connected(),
		.active_profile_bonded = !zmk_ble_active_profile_is_open(),
	};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
			    output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);
#endif
#if defined(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);
#endif

int zmk_widget_status_init(struct zmk_widget_status *widget, lv_obj_t *parent) {
	widget->obj = lv_obj_create(parent);
	lv_obj_set_size(widget->obj, 128, 64);

	lv_obj_t *main = lv_canvas_create(widget->obj);
	lv_obj_align(main, LV_ALIGN_TOP_LEFT, 0, 0);
	lv_canvas_set_buffer(main, widget->cbuf, 128, 64, LV_IMG_CF_TRUE_COLOR);

	/* Hidden scratch canvas used only to rotate the profile glyph. */
	widget->scratch = lv_canvas_create(widget->obj);
	lv_obj_add_flag(widget->scratch, LV_OBJ_FLAG_HIDDEN);
	lv_canvas_set_buffer(widget->scratch, widget->profile_buf, PROFILE_CANVAS, PROFILE_CANVAS,
			     LV_IMG_CF_TRUE_COLOR);

	widget->state.right_known = false;
	widget->state.battery_right = 0;

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
	uint8_t level = 0;
	if (zmk_split_central_get_peripheral_battery_level(0, &level) == 0) {
		widget->state.battery_right = level;
		widget->state.right_known = true;
	}
#endif

	sys_slist_append(&widgets, &widget->node);
	widget_battery_status_init();
	widget_output_status_init();
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
	widget_peripheral_battery_init();
#endif

	redraw(widget);
	return 0;
}

lv_obj_t *zmk_widget_status_obj(struct zmk_widget_status *widget) { return widget->obj; }
