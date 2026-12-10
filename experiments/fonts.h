#ifndef __FONTS_H__
#define __FONTS_H__

enum font_size{
    size_8 = 0,
    size_9 = 1,
    size_10 = 2,
    size_11 = 3,
    size_12 = 4,
    size_13 = 5,
    size_14 = 6,
    size_16 = 7,
    size_18 = 8,
    size_20 = 9,
    size_24 = 10,
    size_28 = 11,
    size_32 = 12,
    size_40 = 13,
    size_48 = 14,
    size_60 = 15,
    size_72 = 16,
    size_96 = 17
};

typedef struct{
	const unsigned char *index;
	const unsigned char *unicode;
	const unsigned char *data;
	unsigned char version;
	unsigned char reserved;
	unsigned char index1_first;
	unsigned char index1_last;
	unsigned char index2_first;
	unsigned char index2_last;
	unsigned char bits_index;
	unsigned char bits_width;
	unsigned char bits_height;
	unsigned char bits_xoffset;
	unsigned char bits_yoffset;
	unsigned char bits_delta;
	unsigned char line_space;
	unsigned char cap_height;
}font_t;

#endif