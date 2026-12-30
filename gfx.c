#include <stddef.h>
#include "gfx.h"

extern const unsigned char pirogi_data[]; /* data/data.bin внутри программы */

SDL_Renderer *ren;
static SDL_Texture *tex[IMG_COUNT];

int gfx_init(void)
{
    SDL_Window *win = SDL_CreateWindow("PIROGI.EXE", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                       SCREEN_W, SCREEN_H, 0);
    int i;
    if (!win) return 0;
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) return 0;
    for (i = 0; i < IMG_COUNT; i++) {
        tex[i] = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, IMAGES[i].w, IMAGES[i].h);
        if (!tex[i]) return 0;
        SDL_UpdateTexture(tex[i], NULL, pirogi_data + IMAGES[i].offset, IMAGES[i].w * 4);
        SDL_SetTextureBlendMode(tex[i], SDL_BLENDMODE_BLEND);
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    return 1;
}

void gfx_img(int id, int x, int y)
{
    SDL_Rect dst = { x, y, IMAGES[id].w, IMAGES[id].h };
    SDL_RenderCopy(ren, tex[id], NULL, &dst);
}

void gfx_fade(int x, int y, int w, int h, unsigned rgb, int alpha)
{
    SDL_Rect r = { x, y, w, h };
    SDL_SetRenderDrawColor(ren, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, (Uint8)alpha);
    SDL_RenderFillRect(ren, &r);
}

void gfx_rect(int x, int y, int w, int h, unsigned rgb) { gfx_fade(x, y, w, h, rgb, 255); }

/* следующий символ UTF-8 */
static unsigned next_code(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p++;
    int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (extra) c &= 0x3F >> extra;
    while (extra-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    *s = (const char *)p;
    return c;
}

int gfx_len(const char *s)
{
    int n = 0;
    while (*s) { next_code(&s); n++; }
    return n;
}

static void glyph(int x, int y, int color, unsigned code)
{
    int i;
    for (i = 0; i < FONT_GLYPHS; i++) {
        if (FONT_CODES[i] == code) {
            SDL_Rect src = { (i % 16) * FONT_W, (i / 16) * FONT_H, FONT_W, FONT_H };
            SDL_Rect dst = { x, y, FONT_W, FONT_H };
            SDL_RenderCopy(ren, tex[IMG_FONT_CREAM + color], &src, &dst);
            return;
        }
    }
}

void gfx_text(int x, int y, int color, const char *s)
{
    while (*s) { glyph(x, y, color, next_code(&s)); x += FONT_W; }
}

void gfx_text_mid(int cx, int y, int color, const char *s) { gfx_text(cx - gfx_len(s) * FONT_W / 2, y, color, s); }

void gfx_wrap(int x, int y, int cols, int color, const char *s, int shown)
{
    int col = 0;
    while (*s && shown > 0) {
        const char *word = s;
        int len = 0;
        while (*word && *word != ' ') { next_code(&word); len++; }
        if (col && col + len > cols) { col = 0; y += FONT_H; }
        while (s < word && shown > 0) { glyph(x + col * FONT_W, y, color, next_code(&s)); col++; shown--; }
        if (*s == ' ' && shown > 0) { s++; col++; shown--; }
    }
}
