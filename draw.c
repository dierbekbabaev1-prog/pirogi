#include <math.h>
#include <stdio.h>
#include "draw.h"
#include "game.h"
#include "gfx.h"
#include "sys.h"

#define GROUND 200

/* значки кнопок PSP */
enum { BTN_CROSS, BTN_CIRCLE, BTN_SQUARE, BTN_TRIANGLE };
static void button(int x, int y, int kind)
{
    static const char *const shape[4][9] = {
        { "X.......X", ".X.....X.", "..X...X..", "...X.X...", "....X....", "...X.X...", "..X...X..", ".X.....X.", "X.......X" },
        { "..XXXXX..", ".X.....X.", "X.......X", "X.......X", "X.......X", "X.......X", "X.......X", ".X.....X.", "..XXXXX.." },
        { "XXXXXXXXX", "X.......X", "X.......X", "X.......X", "X.......X", "X.......X", "X.......X", "X.......X", "XXXXXXXXX" },
        { "....X....", "...X.X...", "...X.X...", "..X...X..", "..X...X..", ".X.....X.", ".X.....X.", "X.......X", "XXXXXXXXX" },
    };
    static const unsigned color[4] = { 0x8fb4ff, 0xff7a6e, 0xf29fd0, 0x6fe0a8 };
    int i, j;
    for (j = 0; j < 9; j++)
        for (i = 0; i < 9; i++)
            if (shape[kind][j][i] == 'X') gfx_rect(x + i, y + j, 1, 1, color[kind]);
}

static void hint(int x, int y, int kind, const char *text)
{
    button(x, y + 2, kind);
    gfx_text(x + 13, y, C_CREAM, text);
}

static void frame(int x, int y, int w, int h, unsigned fill)
{
    gfx_rect(x, y, w, h, 0xf29fb3);
    gfx_rect(x + 2, y + 2, w - 4, h - 4, fill);
}

static void heart(int x, int y, unsigned c)
{
    static const char *const rows[6] = { ".XX.XX.", "XXXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..." };
    int i, j;
    for (j = 0; j < 6; j++)
        for (i = 0; i < 7; i++)
            if (rows[j][i] == 'X') gfx_rect(x - 7 + i * 2, y - 6 + j * 2, 2, 2, c);
}

static void bubble(int x, int y, const char *mark, int color)
{
    gfx_rect(x - 7, y - 15, 14, 15, 0xf4e3c1);
    gfx_rect(x - 2, y, 4, 3, 0xf4e3c1);
    gfx_text(x - 3, y - 14, color, mark);
}

static void astolfo(void)
{
    const Player *p = &game.player;
    int moving = fabsf(p->target - p->x) >= 0.5f || p->keys;
    int img, flip = 0, shift = 0, bob = 0;
    if (moving) {
        img = IMG_A_WALK_0 + ((int)(p->time * 9) % 5) * 2;
        flip = p->facing < 0;
    } else if (p->pose) {
        static const int poses[] = { 0, IMG_A_CHEER_0, IMG_A_POINT_0, IMG_A_PIE_0, IMG_A_LOVE_0, IMG_A_SHY_0 };
        img = poses[p->pose];
        if (p->pose == POSE_CHEER) bob = -(int)(fabsf(sinf(p->time * 9)) * 7);
        if (p->pose == POSE_PIE) shift = 14; /* поднос уходит вправо */
    } else {
        static const int idle[4] = { 0, 1, 0, 2 };
        img = fmodf(p->time, 3.7f) > 3.54f ? IMG_A_IDLE_4 : IMG_A_IDLE_0 + idle[(int)(p->time * 1.6f) % 4] * 2;
        bob = sinf(p->time * 2.2f) > 0.3f ? -1 : 0;
    }
    img += flip;
    gfx_img(img, (int)p->x - IMAGES[img].w / 2 + shift, 160 + bob - IMAGES[img].h);
}

static void guest(const Guest *g, int leaving)
{
    const GuestDef *d = &GUEST_DEFS[g->def];
    int moving = leaving || !g->arrived;
    int low = !leaving && g->patience < d->patience * 0.3f;
    int frame_no = 0, img, feet = GROUND + (leaving ? 4 : 0), bob, top, x = (int)g->x;
    if (moving) {
        static const int cycle[4] = { 0, 1, 2, 1 };
        frame_no = d->frames == 5 ? 1 + (int)(game.time * 8) % 4 : cycle[(int)(game.time * 7) % 4];
        bob = -(int)(fabsf(sinf(game.time * 11)) * 3);
    } else {
        if (d->frames == 3 && fmodf(game.time + d->height, 4.0f) > 3.4f) frame_no = 1;
        bob = sinf(game.time * 2 + d->height) > 0.3f ? -1 : 0;
    }
    if (low) x += (int)(game.time * 30) % 2;
    img = d->img + frame_no * 2 + (moving && g->dir < 0);
    gfx_fade(x - 16, feet - 3, 32, 5, 0x000000, 90);
    gfx_img(img, x - IMAGES[img].w / 2, feet + bob - IMAGES[img].h);

    top = feet - d->height - 4;
    if (leaving) {
        if (g->happy) heart(x, top - 6, 0xff7fa6);
        else bubble(x, top, "#", C_BORDO);
        return;
    }
    {
        float part = g->patience / d->patience;
        int w = (int)(30 * (part < 0 ? 0 : part));
        gfx_rect(x - 16, top - 2, 32, 5, 0x141017);
        gfx_rect(x - 15, top - 1, w, 3, part > 0.6f ? 0x8fd46b : part > 0.3f ? 0xffd250 : 0xff5a5a);
    }
    if (game.order == g) {
        gfx_rect(x - 12, top - 20, 24, 16, 0x6e1f35);
        gfx_rect(x - 11, top - 19, 22, 14, 0xf4e3c1);
        gfx_img(IMG_PIE_SMALL, x - 9, top - 18);
    } else if (d->vip) {
        gfx_text_mid(x, top - 15, C_GOLD, "♛");
    } else if (g->arrived) {
        bubble(x, top - 6, low ? "!" : "…", C_BORDO);
    }
}

static void oven(void)
{
    if (game.oven < 0) return;
    {
        int ready = game.oven_time >= COOK_TIME;
        float part = ready ? 1 : game.oven_time / COOK_TIME;
        gfx_fade(69, 155, 46, 25, 0xff8228, ready ? 60 : 110 + (int)(sinf(game.time * 9) * 40));
        gfx_img(IMG_PIE, 77, 158);
        gfx_rect(64, 132, 56, 7, 0x141017);
        gfx_rect(65, 133, (int)(54 * part), 5, ready ? 0x8fd46b : 0xffd250);
        if (ready) bubble(92, 126, "!", C_DARK);
    }
}

static void panel(int pie_cursor)
{
    char buf[64];
    int state = game_state(), i;
    const int x = 352;
    frame(346, 4, 130, 198, 0x1b1420);
    gfx_img(IMG_COIN, x, 11);
    snprintf(buf, sizeof buf, "%d ₽", save.money);
    gfx_text(x + 16, 10, C_GOLD, buf);
    snprintf(buf, sizeof buf, "День %d ★%d", save.day, save.rep);
    gfx_text(x, 24, C_CREAM, buf);
    gfx_rect(x, 40, 118, 1, 0xf29fb3);

    gfx_text(x, 44, C_PINK, "ЗАКАЗ");
    if (game.order) {
        gfx_text(x, 58, C_CREAM, RECIPES[game.recipe].name);
        snprintf(buf, sizeof buf, "%d ₽", RECIPES[game.recipe].price);
        gfx_text(x, 71, C_GOLD, buf);
        gfx_text(x, 84, C_PINK, GUEST_DEFS[game.order->def].name);
    } else if (state == ST_TAKE) {
        gfx_text(x, 58, C_CREAM, GUEST_DEFS[game.queue[0]->def].name);
        gfx_text(x, 71, C_DIM, "ждёт у окна");
    } else {
        gfx_text(x, 58, C_DIM, "Ждём гостя");
    }
    gfx_rect(x, 100, 118, 1, 0xf29fb3);

    if (state == ST_CHOOSE) {
        gfx_text(x, 103, C_PINK, "Что готовим?");
        for (i = 0; i < 4; i++) {
            if (i == pie_cursor) gfx_rect(x - 2, 117 + i * 14, 122, 13, 0xa8325a);
            gfx_text(x + 4, 117 + i * 14, C_CREAM, RECIPES[i].name);
        }
        hint(x, 174, BTN_CROSS, "Готовить");
        hint(x, 187, BTN_SQUARE, "Отказать");
        return;
    }
    switch (state) {
    case ST_TAKE:
        hint(x, 108, BTN_CROSS, "Принять");
        hint(x, 124, BTN_SQUARE, "Отказать");
        hint(x, 140, BTN_TRIANGLE, "Ещё гость");
        break;
    case ST_COOKING:
        snprintf(buf, sizeof buf, "Готовится %d%%", (int)(game.oven_time / COOK_TIME * 10) * 10);
        gfx_text(x, 108, C_CREAM, buf);
        hint(x, 124, BTN_SQUARE, "Отказать");
        break;
    case ST_SERVE:
        hint(x, 108, BTN_CROSS, "Отдать пирог");
        hint(x, 124, BTN_SQUARE, "Отказать");
        break;
    default:
        if (!game.nqueue) hint(x, 108, BTN_CROSS, "Позвать");
        else gfx_text(x, 108, C_DIM, "Гость идёт…");
        break;
    }
    gfx_text(x, 171, C_DIM, "SELECT болтать");
    gfx_text(x, 186, C_DIM, "START меню");
}

static void dialogue(void)
{
    const Dialogue *d = &game.talk;
    frame(2, 204, 476, 66, 0x1d1420);
    gfx_img(d->face, 36 - IMAGES[d->face].w / 2, 266 - IMAGES[d->face].h);
    gfx_text(72, 208, C_PINK, d->name);
    gfx_wrap(72, 223, 57, C_CREAM, d->text, (int)d->shown);
}

void draw_game(int pie_cursor)
{
    int i;
    gfx_img(IMG_BACK, 0, 0);
    gfx_img(IMG_VIP_SMALL, 286, 62);
    astolfo();
    gfx_img(IMG_FRONT, 0, 0);
    /* гирлянда */
    for (i = 0; i <= 11; i++)
        gfx_rect(52 + i * 25, 61 + (i % 2) * 2, 3, 4,
                 sinf(game.time * 2.5f + i * 1.7f) > -0.4f ? (i % 2 ? 0xf29fb3 : 0xffd58a) : 0x6a4a3a);
    oven();
    for (i = game.nqueue - 1; i >= 0; i--) guest(game.queue[i], 0);
    for (i = 0; i < game.nleavers; i++) guest(game.leavers[i], 1);
    for (i = 0; i < 16; i++)
        if (game.hearts[i].life > 0) heart((int)game.hearts[i].x, (int)game.hearts[i].y, 0xff7fa6);
    if (game.popup_life > 0) {
        int y = 100 + (int)(game.popup_life * 14);
        gfx_rect((int)game.popup_x - 28, y - 2, 56, 17, 0x141017);
        gfx_text_mid((int)game.popup_x, y, C_GOLD, game.popup);
    }
    panel(pie_cursor);
    if (game.vip_alert > 0) {
        gfx_img(IMG_VIP, 6, 4);
        gfx_rect(2, 132, 108, 30, 0x141017);
        gfx_text_mid(56, 134, C_GOLD, "Самый главный");
        gfx_text_mid(56, 147, C_GOLD, "посетитель!");
    }
    dialogue();
}

void draw_title(int cursor, float time)
{
    /* кнопки, нарисованные на картинке меню */
    static const SDL_Rect buttons[4] = { { 345, 77, 128, 34 }, { 345, 117, 128, 29 }, { 345, 150, 128, 29 }, { 345, 183, 128, 29 } };
    SDL_Rect r = buttons[cursor];
    unsigned c = fmodf(time, 0.8f) < 0.5f ? 0xffd250 : 0xf4e3c1;
    gfx_img(IMG_MENU, 0, 0);
    gfx_fade(r.x, r.y, r.w, r.h, 0xf29fb3, 60);
    gfx_rect(r.x, r.y, r.w, 2, c);
    gfx_rect(r.x, r.y + r.h - 2, r.w, 2, c);
    gfx_rect(r.x, r.y, 2, r.h, c);
    gfx_rect(r.x + r.w - 2, r.y, 2, r.h, c);
}

void draw_menu(const char *title, const char *const *items, int count, int cursor)
{
    int i, h = 62 + count * 20, y = (SCREEN_H - h) / 2;
    gfx_fade(0, 0, SCREEN_W, SCREEN_H, 0x0a060c, 185);
    frame(110, y, 260, h, 0x3d241d);
    gfx_text_mid(240, y + 9, C_PINK, title);
    for (i = 0; i < count; i++) {
        if (i == cursor) gfx_rect(122, y + 28 + i * 20, 236, 18, 0xa8325a);
        gfx_text_mid(240, y + 31 + i * 20, C_CREAM, items[i]);
    }
    hint(150, y + h - 20, BTN_CROSS, "выбрать");
    hint(260, y + h - 20, BTN_CIRCLE, "назад");
}

void draw_gallery(int cursor)
{
    char buf[96];
    int i, face;
    gfx_rect(0, 0, SCREEN_W, SCREEN_H, 0x1d1420);
    gfx_text_mid(240, 6, C_PINK, "ГАЛЕРЕЯ");
    for (i = 0; i <= GUESTS; i++) {
        if (i == cursor) gfx_rect(8, 26 + i * 24, 104, 20, 0xa8325a);
        gfx_text(14, 30 + i * 24, i == 1 ? C_GOLD : C_CREAM, i ? GUEST_DEFS[i - 1].name : "Астольфо");
    }
    frame(122, 26, 350, 216, 0x2a1c2c);
    face = cursor ? GUEST_DEFS[cursor - 1].face + 1 : IMG_P_ASTOLFO_HAPPY;
    gfx_img(face, 170 - IMAGES[face].w / 2, 100 - IMAGES[face].h);
    gfx_text(208, 56, C_PINK, cursor ? GUEST_DEFS[cursor - 1].name : "Астольфо");
    gfx_wrap(136, 116, 30, C_CREAM, cursor ? GUEST_DEFS[cursor - 1].about : "Хозяин ларька.", 999);
    if (cursor) {
        snprintf(buf, sizeof buf, "Любимый пирог: %s.", RECIPES[GUEST_DEFS[cursor - 1].favorite].name);
        gfx_wrap(136, 180, 30, C_GOLD, buf, 999);
    }
    if (cursor == 1) gfx_img(IMG_VIP, 360, 40);
    hint(140, 250, BTN_CIRCLE, "назад");
}
