#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

/* 简单 RGB 结构 */
typedef struct {
    unsigned char r, g, b;
} Color;

/* 在 image 上绘制文字 */
void draw_text(
    unsigned char *image,
    int img_w, int img_h,
    int x, int y,
    const char *text,
    Color color,
    const char *font_path,
    float font_size
) {
    /* 读取字体文件 */
    FILE *fp = fopen(font_path, "rb");
    if (!fp) {
        fprintf(stderr, "Failed to open font: %s\n", font_path);
        return;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    unsigned char *font_buffer = malloc(size);
    fread(font_buffer, 1, size, fp);
    fclose(fp);

    stbtt_fontinfo font;
    stbtt_InitFont(&font, font_buffer, 0);

    float scale = stbtt_ScaleForPixelHeight(&font, font_size);

    int ascent, descent, line_gap;
    stbtt_GetFontVMetrics(&font, &ascent, &descent, &line_gap);
    float line_height = (ascent - descent + line_gap) * scale;

    int pen_x = x;
    int pen_y = y + (int)(ascent * scale);

    const char *line_start = text;
    for (const char *p = text; ; p++) {
        if (*p == '\n' || *p == '\0') {
            /* 处理一行 */
            int len = p - line_start;
            char *line = malloc(len + 1);
            memcpy(line, line_start, len);
            line[len] = 0;

            /* 绘制这一行 */
            int lx = pen_x;
            for (char *c = line; *c; c++) {
                int ax, lsb;
                stbtt_GetCodepointHMetrics(&font, *c, &ax, &lsb);

                int x0, y0, x1, y1;
                int w, h;
                unsigned char *bitmap;
                bitmap = stbtt_GetCodepointBitmap(&font, 0, scale, *c, &w, &h, 0, 0);
                stbtt_GetCodepointBitmapBox(&font, *c, scale, scale, &x0, &y0, &x1, &y1);

                for (int j = 0; j < h; j++) {
                    for (int i = 0; i < w; i++) {
                        int img_x = lx + x0 + i;
                        int img_y = pen_y + y0 + j;
                        if (img_x < 0 || img_x >= img_w || img_y < 0 || img_y >= img_h)
                            continue;
                        unsigned char alpha = bitmap[j * w + i];
                        int idx = (img_y * img_w + img_x) * 3;
                        image[idx + 0] = (image[idx + 0] * (255 - alpha) + color.r * alpha) / 255;
                        image[idx + 1] = (image[idx + 1] * (255 - alpha) + color.g * alpha) / 255;
                        image[idx + 2] = (image[idx + 2] * (255 - alpha) + color.b * alpha) / 255;
                    }
                }

                stbtt_FreeBitmap(bitmap, NULL);
                lx += (int)(ax * scale);
            }

            free(line);

            if (*p == '\0') break;

            /* 换行 */
            pen_y += (int)line_height;
            line_start = p + 1;
        }
    }

    free(font_buffer);
}

int main(void) {
    /* ===== 参数区 ===== */
    int width  = 3840;
    int height = 2160;

    Color bg_color   = {34, 139, 34};   // 背景色
    Color text_color = {   0,   0,   0 };   // 文字颜色

    int text_x = 50;
    int text_y = 50;

    const char *text = "Imagine there's no heaven \n\
It's easy if you try \n\
No hell below us \n\
Above us, only sky \n\
\n\
Imagine all the people \n\
Livin' for today \n\
Ah \n\
\n\
Imagine there's no countries \n\
It isn't hard to do \n\
Nothing to kill or die for \n\
And no religion, too \n\
\n\
Imagine all the people \n\
Livin' life in peace \n\
You \n\
\n\
You may say I'm a dreamer \n\
But I'm not the only one \n\
I hope someday you'll join us \n\
And the world will be as one \n\
\n\
Imagine no possessions \n\
I wonder if you can \n\
No need for greed or hunger \n\
A brotherhood of man \n\
\n\
Imagine all the people \n\
Sharing all the world \n\
You \n\
\n\
You may say I'm a dreamer \n\
But I'm not the only one \n\
I hope someday you'll join us \n\
And the world will live as one"; 
    const char *font = "font.ttf";

    /* ===== 创建图片 ===== */
    unsigned char *image = malloc(width * height * 3);

    /* 填充背景 */
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = (y * width + x) * 3;
            image[idx + 0] = bg_color.r;
            image[idx + 1] = bg_color.g;
            image[idx + 2] = bg_color.b;
        }
    }

    /* 绘制文字 */
    draw_text(
        image, width, height,
        text_x, text_y,
        text,
        text_color,
        font,
        56.0f
    );

    /* 输出 PNG */
    stbi_write_png("output.png", width, height, 3, image, width * 3);

    free(image);
    return 0;
}

