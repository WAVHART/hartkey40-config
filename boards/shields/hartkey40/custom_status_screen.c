#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/display/widgets/layer_status.h>
#include <zmk/display/widgets/output_status.h>

#include "widgets/battery_status.h"

static struct zmk_widget_output_status output_status_widget;
static struct zmk_widget_layer_status layer_status_widget;
static struct zmk_widget_hartkey_battery_status battery_status_widget;

lv_obj_t *zmk_display_status_screen(void) {
	lv_obj_t *screen = lv_obj_create(NULL);

	/* Host USB / BT profile — same as stock, top-left. */
	zmk_widget_output_status_init(&output_status_widget, screen);
	lv_obj_align(zmk_widget_output_status_obj(&output_status_widget), LV_ALIGN_TOP_LEFT, 0, 0);

	/* Left + right batteries and right-half link — top-right. */
	zmk_widget_hartkey_battery_status_init(&battery_status_widget, screen);
	lv_obj_align(zmk_widget_hartkey_battery_status_obj(&battery_status_widget),
		     LV_ALIGN_TOP_RIGHT, 0, 0);

	/* Active layer — bottom-left, small font like stock. */
	zmk_widget_layer_status_init(&layer_status_widget, screen);
	lv_obj_set_style_text_font(zmk_widget_layer_status_obj(&layer_status_widget),
				   lv_theme_get_font_small(screen), LV_PART_MAIN);
	lv_obj_align(zmk_widget_layer_status_obj(&layer_status_widget), LV_ALIGN_BOTTOM_LEFT, 0, 0);

	return screen;
}
