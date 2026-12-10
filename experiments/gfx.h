#ifndef __GFX_LIB_H__
#define __GFX_LIB_H__

#include <stdint.h>
#include <fonts.h>

void gfx_draw_hline(uint16_t x, uint16_t y, uint16_t width, uint32_t color);
void gfx_draw_vline(uint16_t x, uint16_t y, uint16_t height, uint32_t color);
void gfx_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint32_t color);
void gfx_draw_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color);
void gfx_draw_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color);
void gfx_draw_circle(uint16_t x0, uint16_t y0, uint16_t r, uint32_t color);
void gfx_fill_circle(uint16_t x0, uint16_t y0, uint16_t r, uint32_t color);
void gfx_draw_roundrect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint32_t color);
void gfx_fill_roundrect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint32_t color);
void gfx_draw_string(uint16_t x, uint16_t y, char* string, uint32_t fg_color, uint32_t bg_color, const font_t * f);

#endif