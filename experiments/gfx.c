#include <gfx.h>

extern void draw_pixel(uint16_t x, uint16_t y, uint32_t color);

void gfx_draw_hline(uint16_t x, uint16_t y, uint16_t width, uint32_t color)
{
    for(uint16_t i = 0; i < width; i++){
        draw_pixel(x++, y, color);
    }
}

void gfx_draw_vline(uint16_t x, uint16_t y, uint16_t height, uint32_t color)
{
    for(uint16_t i = 0; i < height; i++){
        draw_pixel(x,y++,color);
    }
}

void gfx_draw_line(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint32_t color)
{
    int16_t dx = (int16_t)((x1 > x0) ? (x1 - x0) : (x0 - x1));
    int16_t dy = (int16_t)-((y1 > y0) ? (y1 - y0) : (y0 - y1));
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = (int16_t)(dx + dy);

    for (;;) {
        int16_t e2;

        draw_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        e2 = (int16_t)(2 * err);
        if (e2 >= dy) {
            err = (int16_t)(err + dy);
            x0 = (int16_t)(x0 + sx);
        }
        if (e2 <= dx) {
            err = (int16_t)(err + dx);
            y0 = (int16_t)(y0 + sy);
        }
    }
}

void gfx_draw_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color)
{
    if (width <= 0 || height <= 0){
        return;
    }
    gfx_draw_hline(x, y, width, color);
    if (height > 1){
        gfx_draw_hline(x, y+height-1, width, color);   
    }
    if(height > 2){
        gfx_draw_vline(x, y, height, color);
        if(width >1){
            gfx_draw_vline(x+width-1, y, height, color);
        }
    }
}

void gfx_draw_fill_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint32_t color)
{
    for(uint16_t i = 0; i < height; i++){
        gfx_draw_hline(x,y++,width,color);
    }
}

void gfx_fill_roundrect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint32_t color) {
    if (width == 0 || height == 0) return;

    uint16_t max_radius = (width < height ? width : height) / 2;
    if (radius > max_radius) radius = max_radius;

    if (radius == 0) {
        for (uint16_t row = 0; row < height; row++) {
            gfx_draw_hline(x, y + row, width, color);
        }
        return;
    }

    // 1. Draw the straight middle body (from y + radius to y + height - 1 - radius)
    // Note: Using <= includes the center rows (cy_top and cy_bottom)
    uint16_t middle_height = height - 2 * radius;
    for (uint16_t row = 0; row < middle_height; row++) {
        gfx_draw_hline(x, y + radius + row, width, color);
    }

    // 2. Draw the top and bottom rounded caps matching the exact outline boundary
    int32_t cx_left   = x + radius;
    int32_t cx_right  = x + width - 1 - radius;
    int32_t cy_top    = y + radius;
    int32_t cy_bottom = y + height - 1 - radius;

    int32_t dx = 0;
    int32_t dy = radius;
    int32_t d  = 1 - (int32_t)radius;

    while (dx <= dy) {
        // Always draw the inner octant rows (offset ±dx from center)
        // Skip dx == 0 because cy_top and cy_bottom were already drawn by the middle body
        if (dx > 0) {
            uint16_t span_dx = (cx_right + dy) - (cx_left - dy) + 1;
            gfx_draw_hline(cx_left - dy, cy_top - dx, span_dx, color);
            gfx_draw_hline(cx_left - dy, cy_bottom + dx, span_dx, color);
        }

        // Only draw the outer octant rows (offset ±dy) right before dy decrements,
        // so we use the WIDEST dx for that row (matching the outline's outer edge!)
        if (d >= 0) {
            if (dx != dy) { // Avoid double-drawing when dx == dy
                uint16_t span_dy = (cx_right + dx) - (cx_left - dx) + 1;
                gfx_draw_hline(cx_left - dx, cy_top - dy, span_dy, color);
                gfx_draw_hline(cx_left - dx, cy_bottom + dy, span_dy, color);
            }
            dy--;
            d -= 2 * dy;
        }

        dx++;
        d += 2 * dx + 1;
    }
}

void gfx_draw_roundrect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t radius, uint32_t color) {
    if (width == 0 || height == 0) return;

    uint16_t max_radius = (width < height ? width : height) / 2;
    if (radius > max_radius) radius = max_radius;

    // 1. Draw the 4 straight edges
    uint16_t h_len = width - 2 * radius;
    uint16_t v_len = height - 2 * radius;

    if (h_len > 0) {
        gfx_draw_hline(x + radius, y, h_len, color);              // Top edge
        gfx_draw_hline(x + radius, y + height - 1, h_len, color); // Bottom edge
    }
    if (v_len > 0) {
        gfx_draw_vline(x, y + radius, v_len, color);              // Left edge
        gfx_draw_vline(x + width - 1, y + radius, v_len, color);  // Right edge
    }

    if (radius == 0) return;

    // 2. Draw the 4 rounded corners using the exact same stepping math
    int32_t cx_left   = x + radius;
    int32_t cx_right  = x + width - 1 - radius;
    int32_t cy_top    = y + radius;
    int32_t cy_bottom = y + height - 1 - radius;

    int32_t dx = 0;
    int32_t dy = radius;
    int32_t d  = 1 - (int32_t)radius;

    while (dx <= dy) {
        // Top-left
        draw_pixel(cx_left - dx, cy_top - dy, color);
        draw_pixel(cx_left - dy, cy_top - dx, color);
        // Top-right
        draw_pixel(cx_right + dx, cy_top - dy, color);
        draw_pixel(cx_right + dy, cy_top - dx, color);
        // Bottom-left
        draw_pixel(cx_left - dx, cy_bottom + dy, color);
        draw_pixel(cx_left - dy, cy_bottom + dx, color);
        // Bottom-right
        draw_pixel(cx_right + dx, cy_bottom + dy, color);
        draw_pixel(cx_right + dy, cy_bottom + dx, color);

        if (d >= 0) {
            dy--;
            d -= 2 * dy;
        }
        dx++;
        d += 2 * dx + 1;
    }
}

void gfx_fill_circle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color) {
    if (radius == 0) {
        draw_pixel(cx, cy, color);
        return;
    }

    // 1. Draw the central horizontal diameter (y = cy)
    gfx_draw_hline(cx - radius, cy, 2 * radius + 1, color);

    // 2. Draw the upper and lower symmetrical scanlines
    int32_t dx = 0;
    int32_t dy = radius;
    int32_t d  = 1 - (int32_t)radius;

    while (dx <= dy) {
        // Draw inner octant scanlines (offset ±dx from cy)
        // Skip dx == 0 because the center diameter was already drawn above
        if (dx > 0) {
            uint16_t span_dx = 2 * dy + 1;
            gfx_draw_hline(cx - dy, cy - dx, span_dx, color);
            gfx_draw_hline(cx - dy, cy + dx, span_dx, color);
        }

        // Draw outer octant scanlines (offset ±dy from cy) right before dy decrements,
        // capturing the widest dx so the boundary matches gfx_draw_circle 1-to-1
        if (d >= 0) {
            if (dx != dy) { // Avoid double-drawing when dx == dy
                uint16_t span_dy = 2 * dx + 1;
                gfx_draw_hline(cx - dx, cy - dy, span_dy, color);
                gfx_draw_hline(cx - dx, cy + dy, span_dy, color);
            }
            dy--;
            d -= 2 * dy;
        }

        dx++;
        d += 2 * dx + 1;
    }
}

void gfx_draw_circle(uint16_t cx, uint16_t cy, uint16_t radius, uint32_t color) {
    if (radius == 0) {
        draw_pixel(cx, cy, color);
        return;
    }

    int32_t dx = 0;
    int32_t dy = radius;
    int32_t d  = 1 - (int32_t)radius;

    while (dx <= dy) {
        // Plot all 8 symmetrical octant points
        draw_pixel(cx - dx, cy - dy, color);
        draw_pixel(cx + dx, cy - dy, color);
        draw_pixel(cx - dx, cy + dy, color);
        draw_pixel(cx + dx, cy + dy, color);

        draw_pixel(cx - dy, cy - dx, color);
        draw_pixel(cx + dy, cy - dx, color);
        draw_pixel(cx - dy, cy + dx, color);
        draw_pixel(cx + dy, cy + dx, color);

        if (d >= 0) {
            dy--;
            d -= 2 * dy;
        }
        dx++;
        d += 2 * dx + 1;
    }
}


static uint32_t fetchbits_unsigned(const uint8_t *p, uint32_t index, uint32_t required)
{
    uint32_t val;
    uint8_t *s = (uint8_t *)&p[index>>3];

    #ifdef UNALIGNED_IS_SAFE
        val = *(uint32_t *)s; // read 4 bytes - unaligned is ok
        val = __builtin_bswap32(val); // change to big-endian order
    #else
        val = s[0] << 24;
        val |= (s[1] << 16);
        val |= (s[2] << 8);
        val |= s[3];
    #endif
        val <<= (index & 7); // shift out used bits
        if (32 - (index & 7) < required) { // need to get more bits
            val |= (s[4] >> (8 - (index & 7))); 
            }
        val >>= (32-required); // right align the bits
        return val;
}

static uint32_t fetchbits_signed(const uint8_t *p, uint32_t index, uint32_t required)
{
	uint32_t val = fetchbits_unsigned(p, index, required);
	if (val & (1 << (required - 1))) {
		return (int32_t)val - (1 << required);
	}
	return (int32_t)val;
}

static int get_pos(int i, const font_t *fonts_index)
{
    return fetchbits_unsigned(fonts_index->index, i * fonts_index->bits_index, fonts_index->bits_index);
}

static int glyph_advance(int c, const font_t *f)
{
    const uint8_t *d = f->data + get_pos(c - f->index1_first, f);
    uint32_t off = 3;
    int width = fetchbits_unsigned(d, off, f->bits_width);
    off += f->bits_width + f->bits_height;
    int xoffset = (int32_t)fetchbits_signed(d, off, f->bits_xoffset);
    off += f->bits_xoffset + f->bits_yoffset;
    int delta = fetchbits_unsigned(d, off, f->bits_delta);
    return (xoffset + width > delta) ? xoffset + width : delta;
}

uint8_t fb_write_char(int x, int y, char c, uint32_t fg_color, uint32_t bg_color, const font_t *font )
{
    //const font_t *font = &RobotoMono_16;
    if (c > font->index1_last || c < font->index1_first ){
        c = '?';
    }

    uint32_t bitoffset = 3;
    uint32_t pos = get_pos(c - font->index1_first, font);
    //width
    uint8_t width = fetchbits_unsigned(font->data+pos, bitoffset, font->bits_width);
    bitoffset += font->bits_width;

    //height
    uint8_t height = fetchbits_unsigned(font->data+pos, bitoffset, font->bits_height);
    bitoffset += font->bits_height;

    //xoffset
    int8_t xoffset = fetchbits_signed(font->data+pos, bitoffset, font->bits_xoffset);
    bitoffset += font->bits_xoffset;

    //yoffset
    int8_t yoffset = fetchbits_signed(font->data+pos, bitoffset, font->bits_yoffset);
    bitoffset += font->bits_yoffset;

    //delta
    uint8_t delta = fetchbits_unsigned(font->data+pos, bitoffset, font->bits_delta);
    bitoffset += font->bits_delta;

    //printf("char %c is, Width %d, height %d, xoffset %d, yoffset %d, delta %d, data :  %b\n", c, width, height, xoffset, yoffset, delta); 

    y = y + font->cap_height - height - yoffset;
    while(height)
    {
        uint8_t format_flag = fetchbits_unsigned(font->data+pos, bitoffset, 1);
        bitoffset += 1;
        uint32_t count = 1;
        if (format_flag){
            count = fetchbits_unsigned(font->data+pos, bitoffset, 3) + 2;
            bitoffset += 3;
        }

        // Rows can be wider than 32 px in large fonts, so read pixels one bit at a time.
        uint32_t row_start = bitoffset;
        bitoffset += width;
        for(; count && height; --count){
            for(int i=0; i < width; i++){
                draw_pixel(x+xoffset+i, y, fetchbits_unsigned(font->data+pos, row_start + i, 1) ? fg_color : bg_color);
            }
            y++;
            height--;
        }
    }
    return delta;
}

void gfx_draw_string(uint16_t x, uint16_t y, char* string, uint32_t fg_color, uint32_t bg_color, const font_t * f)
{
    while(*string){
        x += fb_write_char(x, y, *string, fg_color, bg_color, f)-1;
        string++;
    }
}
