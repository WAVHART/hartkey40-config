#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/display/widgets/layer_status.h>
#include <zmk/display/widgets/output_status.h>

#include "widgets/battery_status.h"

/*
 * Elegoo 128x64 dual-color SSD1306: physical yellow band is roughly y=0..15,
 * blue is y=16..63. Keep connectivity glyphs in yellow; profile / info in blue.
 * CONFIG_ZMK_DISPLAY_INVERT draws lit glyphs on a dark background.
 */

static struct zmk_widget_output_status output_status_widget;
static struct zmk_widget_hartkey_link_status link_status_widget;
static struct zmk_widget_hartkey_battery_status battery_status_widget;
static struct zmk_widget_layer_status layer_status_widget;

static void style_transparent(lv_obj_t *obj) {
	lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSPARENT, LV_PART_MAIN);
	lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
	lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
}

lv_obj_t *zmk_display_status_screen(void) {
	lv_obj_t *screen = lv_obj_create(NULL);
	style_transparent(screen);

	/* Yellow band: host USB/BT connectivity (left) + right-half link (right). */
	zmk_widget_output_status_init(&output_status_widget, screen);
	style_transparent(zmk_widget_output_status_obj(&output_status_widget));
	lv_obj_align(zmk_widget_output_status_obj(&output_status_widget), LV_ALIGN_TOP_LEFT, 0, 0);

	zmk_widget_hartkey_link_status_init(&link_status_widget, screen);
	lv_obj_align(zmk_widget_hartkey_link_status_obj(&link_status_widget), LV_ALIGN_TOP_RIGHT, 0,
		     0);

	/* Blue band: batteries, then active layer / profile. */
	zmk_widget_hartkey_battery_status_init(&battery_status_widget, screen);
	lv_obj_align(zmk_widget_hartkey_battery_status_obj(&battery_status_widget),
		     LV_ALIGN_TOP_LEFT, 0, 18);

	zmk_widget_layer_status_init(&layer_status_widget, screen);
	style_transparent(zmk_widget_layer_status_obj(&layer_status_widget));
	lv_obj_set_style_text_font(zmk_widget_layer_status_obj(&layer_status_widget),
				   lv_theme_get_font_small(screen), LV_PART_MAIN);
	lv_obj_align(zmk_widget_layer_status_obj(&layer_status_widget), LV_ALIGN_BOTTOM_LEFT, 0, 0);

	return screen;
}
