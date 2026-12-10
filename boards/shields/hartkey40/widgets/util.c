#include <string.h>
#include <zephyr/kernel.h>
#include "util.h"

void rotate_canvas_90_cw(lv_obj_t *canvas, lv_color_t cbuf[], lv_coord_t size) {
	static lv_color_t cbuf_tmp[CANVAS_SIZE * CANVAS_SIZE];
	memcpy(cbuf_tmp, cbuf, size * size * sizeof(lv_color_t));

	lv_img_dsc_t img;
	img.data = (void *)cbuf_tmp;
	img.header.cf = LV_IMG_CF_TRUE_COLOR;
	img.header.w = size;
	img.header.h = size;

	lv_canvas_fill_bg(canvas, LVGL_BACKGROUND, LV_OPA_COVER);
	lv_canvas_transform(canvas, &img, 900, LV_IMG_ZOOM_NONE, -1, 0, size / 2, size / 2, true);
}

void init_label_dsc(lv_draw_label_dsc_t *label_dsc, lv_color_t color, const lv_font_t *font,
		    lv_text_align_t align) {
	lv_draw_label_dsc_init(label_dsc);
	label_dsc->color = color;
	label_dsc->font = font;
	label_dsc->align = align;
}

void init_rect_dsc(lv_draw_rect_dsc_t *rect_dsc, lv_color_t bg_color) {
	lv_draw_rect_dsc_init(rect_dsc);
	rect_dsc->bg_color = bg_color;
	rect_dsc->bg_opa = LV_OPA_COVER;
}

void draw_battery_bar(lv_obj_t *canvas, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h,
		      uint8_t level, bool charging) {
	lv_draw_rect_dsc_t fg;
	init_rect_dsc(&fg, LVGL_FOREGROUND);
	lv_draw_rect_dsc_t bg;
	init_rect_dsc(&bg, LVGL_BACKGROUND);

	/* Outline + fill, tip on the right. Sized for the narrow yellow strip. */
	lv_canvas_draw_rect(canvas, x, y, w - 2, h, &fg);
	lv_canvas_draw_rect(canvas, x + 1, y + 1, w - 4, h - 2, &bg);

	lv_coord_t fill_w = 0;
	if (level > 0) {
		fill_w = (lv_coord_t)((level * (w - 6) + 50) / 100);
		if (fill_w < 1) {
			fill_w = 1;
		}
	}
	if (fill_w > 0) {
		lv_canvas_draw_rect(canvas, x + 2, y + 2, fill_w, h - 4, &fg);
	}

	lv_canvas_draw_rect(canvas, x + w - 2, y + 2, 2, h - 4, &fg);

	if (charging) {
		/* Keep the charge mark inside the bar so it stays in the yellow band. */
		lv_draw_label_dsc_t label;
		init_label_dsc(&label, LVGL_FOREGROUND, &lv_font_unscii_8, LV_TEXT_ALIGN_CENTER);
		lv_canvas_draw_text(canvas, x, y + (h / 2) - 4, w - 2, &label, "+");
	}
}
