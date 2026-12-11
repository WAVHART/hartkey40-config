#include <stdio.h>
#include <string.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
#include <zmk/split/central.h>
#endif

#include "battery_status.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

struct battery_state {
	uint8_t left;
	uint8_t right;
	bool left_charging;
	bool right_connected;
};

static void draw(lv_obj_t *cont, struct battery_state state) {
	lv_obj_t *left = lv_obj_get_child(cont, 0);
	lv_obj_t *right = lv_obj_get_child(cont, 1);
	lv_obj_t *link = lv_obj_get_child(cont, 2);

	char text[12] = {};

	if (state.left_charging) {
		snprintf(text, sizeof(text), "L " LV_SYMBOL_CHARGE "%u%%", state.left);
	} else {
		snprintf(text, sizeof(text), "L %u%%", state.left);
	}
	lv_label_set_text(left, text);

	if (state.right_connected) {
		snprintf(text, sizeof(text), "R %u%%", state.right);
		lv_label_set_text(right, text);
		lv_label_set_text(link, LV_SYMBOL_WIFI " " LV_SYMBOL_OK);
	} else {
		lv_label_set_text(right, "R --");
		lv_label_set_text(link, LV_SYMBOL_WIFI " " LV_SYMBOL_CLOSE);
	}
}

static void update_cb(struct battery_state state) {
	struct zmk_widget_hartkey_battery_status *widget;
	SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { draw(widget->obj, state); }
}

static struct battery_state state_from_events(void) {
	struct battery_state state = {
		.left = zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
		.left_charging = zmk_usb_is_powered(),
#endif
		.right = 0,
		.right_connected = false,
	};

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
	uint8_t level = 0;
	if (zmk_split_central_get_peripheral_battery_level(0, &level) == 0 && level > 0) {
		state.right = level;
		state.right_connected = true;
	}
#endif
	return state;
}

/* ---- left / central battery ---- */

struct left_battery_event_state {
	uint8_t level;
	bool charging;
};

static void left_battery_update_cb(struct left_battery_event_state left) {
	struct battery_state state = state_from_events();
	state.left = left.level;
	state.left_charging = left.charging;
	update_cb(state);
}

static struct left_battery_event_state left_battery_get_state(const zmk_event_t *eh) {
	const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
	return (struct left_battery_event_state){
		.level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
		.charging = zmk_usb_is_powered(),
#endif
	};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_left_battery, struct left_battery_event_state,
			    left_battery_update_cb, left_battery_get_state)
ZMK_SUBSCRIPTION(widget_left_battery, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_left_battery, zmk_usb_conn_state_changed);
#endif

#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
/* ---- right / peripheral battery (+ link inferred from SoC reports) ---- */

struct right_battery_event_state {
	uint8_t level;
	bool connected;
};

static void right_battery_update_cb(struct right_battery_event_state right) {
	struct battery_state state = state_from_events();
	/* Disconnect path reports level 0; treat that as unlinked. */
	state.right = right.level;
	state.right_connected = right.connected;
	update_cb(state);
}

static struct right_battery_event_state right_battery_get_state(const zmk_event_t *eh) {
	const struct zmk_peripheral_battery_state_changed *ev =
		as_zmk_peripheral_battery_state_changed(eh);
	uint8_t level = 0;
	bool connected = false;

	if (ev != NULL && ev->source == 0) {
		level = ev->state_of_charge;
		connected = level > 0;
	} else if (zmk_split_central_get_peripheral_battery_level(0, &level) == 0) {
		connected = level > 0;
	}

	return (struct right_battery_event_state){.level = level, .connected = connected};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_right_battery, struct right_battery_event_state,
			    right_battery_update_cb, right_battery_get_state)
ZMK_SUBSCRIPTION(widget_right_battery, zmk_peripheral_battery_state_changed);
#endif

int zmk_widget_hartkey_battery_status_init(struct zmk_widget_hartkey_battery_status *widget,
					   lv_obj_t *parent) {
	widget->obj = lv_obj_create(parent);
	lv_obj_set_size(widget->obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

	lv_obj_t *left = lv_label_create(widget->obj);
	lv_obj_align(left, LV_ALIGN_TOP_LEFT, 0, 0);

	lv_obj_t *right = lv_label_create(widget->obj);
	lv_obj_align(right, LV_ALIGN_TOP_LEFT, 0, 16);

	lv_obj_t *link = lv_label_create(widget->obj);
	lv_obj_align(link, LV_ALIGN_TOP_LEFT, 0, 32);

	sys_slist_append(&widgets, &widget->node);

	widget_left_battery_init();
#if IS_ENABLED(CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING)
	widget_right_battery_init();
#endif

	draw(widget->obj, state_from_events());
	return 0;
}

lv_obj_t *
zmk_widget_hartkey_battery_status_obj(struct zmk_widget_hartkey_battery_status *widget) {
	return widget->obj;
}
