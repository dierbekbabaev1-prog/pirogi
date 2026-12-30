/* Вывод картинок, прямоугольников и текста */
#pragma once
#include <SDL.h>
#include "assets.h"

#define SCREEN_W 480
#define SCREEN_H 272

enum { C_CREAM, C_PINK, C_BORDO, C_GOLD, C_DARK, C_DIM };

extern SDL_Renderer *ren;

int  gfx_init(void);
void gfx_img(int id, int x, int y);
void gfx_rect(int x, int y, int w, int h, unsigned rgb);
void gfx_fade(int x, int y, int w, int h, unsigned rgb, int alpha);
void gfx_text(int x, int y, int color, const char *s);
void gfx_text_mid(int cx, int y, int color, const char *s);
/* перенос по словам; shown — сколько букв уже напечатано */
void gfx_wrap(int x, int y, int cols, int color, const char *s, int shown);
int  gfx_len(const char *s);
