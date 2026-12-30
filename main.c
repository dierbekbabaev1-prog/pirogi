/* PIROGI.EXE — «Пироги от Астольфо», версия для PSP (C + SDL2) */
#include <SDL.h>
#include <stdlib.h>
#include <time.h>
#include "draw.h"
#include "game.h"
#include "gfx.h"
#include "sys.h"

enum { SC_TITLE, SC_GAME, SC_PAUSE, SC_SETTINGS, SC_GALLERY };
enum { IN_NONE, IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT, IN_CROSS, IN_CIRCLE, IN_SQUARE, IN_TRIANGLE, IN_START, IN_SELECT };

static int screen = SC_TITLE, back_to = SC_TITLE, cursor = 0, title_cursor = 0;
static int pie_cursor = 0, gallery_cursor = 0, confirm_reset = 0, running = 1;

static void open_screen(int next)
{
    screen = next;
    cursor = 0;
    confirm_reset = 0;
    game.player.keys = 0;
}

static void open_gallery(int from)
{
    back_to = from;
    gallery_cursor = 0;
    open_screen(SC_GALLERY);
}

static int move(int value, int in, int count)
{
    if (in == IN_UP) return (value + count - 1) % count;
    if (in == IN_DOWN) return (value + 1) % count;
    return value;
}

static void toggle_sound(void) { save.sound = !save.sound; save_write(); }

static void reset_all(void)
{
    if (!confirm_reset) { confirm_reset = 1; return; }
    save_reset();
    save_write();
    game_reset();
    confirm_reset = 0;
}

static void press(int in)
{
    if (in == IN_NONE) return;
    audio_click();
    switch (screen) {
    case SC_TITLE:
        title_cursor = move(title_cursor, in, 4);
        if (in != IN_CROSS && in != IN_START) break;
        if (title_cursor == 0) { game_reset(); pie_cursor = 0; open_screen(SC_GAME); }
        else if (title_cursor == 1) open_screen(SC_SETTINGS);
        else if (title_cursor == 2) open_gallery(SC_TITLE);
        else running = 0;
        break;

    case SC_GAME:
        if (game_state() == ST_CHOOSE) pie_cursor = move(pie_cursor, in, 4);
        if (in == IN_CROSS) {
            if (game_state() == ST_CHOOSE) game_cook(pie_cursor);
            else game_action();
        }
        else if (in == IN_SQUARE) game_refuse();
        else if (in == IN_TRIANGLE) {
            if (game_call()) game_say_self(HERO_CALL, NULL, FACE_HAPPY);
            else game_say_self(HERO_FULL, NULL, FACE_SURPRISED);
        }
        else if (in == IN_SELECT) game_chat();
        else if (in == IN_START) { save_write(); open_screen(SC_PAUSE); }
        break;

    case SC_PAUSE:
        cursor = move(cursor, in, 5);
        if (in != IN_UP && in != IN_DOWN) confirm_reset = confirm_reset && in == IN_CROSS;
        else confirm_reset = 0;
        if (in == IN_CIRCLE || in == IN_START) open_screen(SC_GAME);
        else if (in == IN_CROSS) {
            if (cursor == 0) open_screen(SC_GAME);
            else if (cursor == 1) toggle_sound();
            else if (cursor == 2) open_gallery(SC_PAUSE);
            else if (cursor == 3) reset_all();
            else open_screen(SC_TITLE);
        }
        break;

    case SC_SETTINGS:
        cursor = move(cursor, in, 3);
        if (in == IN_UP || in == IN_DOWN) confirm_reset = 0;
        if (in == IN_CIRCLE || (in == IN_CROSS && cursor == 2)) open_screen(SC_TITLE);
        else if (in == IN_CROSS && cursor == 0) toggle_sound();
        else if (in == IN_CROSS && cursor == 1) reset_all();
        break;

    case SC_GALLERY:
        gallery_cursor = move(gallery_cursor, in, GUESTS + 1);
        if (in == IN_CIRCLE) open_screen(back_to);
        break;
    }
}

static int from_pad(int button)
{
    switch (button) {
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return IN_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return IN_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return IN_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return IN_RIGHT;
    case SDL_CONTROLLER_BUTTON_A: return IN_CROSS;
    case SDL_CONTROLLER_BUTTON_B: return IN_CIRCLE;
    case SDL_CONTROLLER_BUTTON_X: return IN_SQUARE;
    case SDL_CONTROLLER_BUTTON_Y: return IN_TRIANGLE;
    case SDL_CONTROLLER_BUTTON_START: return IN_START;
    case SDL_CONTROLLER_BUTTON_BACK: return IN_SELECT;
    default: return IN_NONE;
    }
}

/* клавиатура нужна только для запуска на компьютере */
static int from_key(int key)
{
    switch (key) {
    case SDLK_UP: return IN_UP;
    case SDLK_DOWN: return IN_DOWN;
    case SDLK_z: return IN_CROSS;
    case SDLK_x: return IN_CIRCLE;
    case SDLK_a: return IN_SQUARE;
    case SDLK_s: return IN_TRIANGLE;
    case SDLK_SPACE: return IN_START;
    case SDLK_v: return IN_SELECT;
    default: return IN_NONE;
    }
}

/* L и R: пройтись за прилавком, пока кнопка нажата */
static void walk(int button, int down)
{
    int dir = button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER ? -1 : 1;
    if (button != SDL_CONTROLLER_BUTTON_LEFTSHOULDER && button != SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) return;
    if (screen != SC_GAME) return;
    if (down) game.player.keys = dir;
    else {
        game.player.keys = 0;
        game.player.target = game.player.x;
    }
}

static void render(float time)
{
    static const char *pause_items[5] = { "Продолжить", "", "Галерея", "", "Главное меню" };
    static const char *settings_items[3] = { "", "", "Назад" };
    const char *sound = save.sound ? "Звук: вкл" : "Звук: выкл";
    const char *reset = confirm_reset ? "Точно сбросить?" : "Сбросить сохранение";

    SDL_SetRenderDrawColor(ren, 20, 16, 23, 255);
    SDL_RenderClear(ren);
    switch (screen) {
    case SC_TITLE: draw_title(title_cursor, time); break;
    case SC_GAME: draw_game(pie_cursor); break;
    case SC_PAUSE:
        pause_items[1] = sound;
        pause_items[3] = reset;
        draw_game(pie_cursor);
        draw_menu("ПАУЗА", pause_items, 5, cursor);
        break;
    case SC_SETTINGS:
        settings_items[0] = sound;
        settings_items[1] = reset;
        draw_title(title_cursor, time);
        draw_menu("НАСТРОЙКИ", settings_items, 3, cursor);
        break;
    case SC_GALLERY: draw_gallery(gallery_cursor); break;
    }
    SDL_RenderPresent(ren);
}

int main(int argc, char *argv[])
{
    Uint32 last;
    float time_total = 0;
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    if (!gfx_init()) { SDL_Quit(); return 1; }
    if (SDL_NumJoysticks() > 0 && SDL_IsGameController(0)) SDL_GameControllerOpen(0);
    audio_init();
    srand((unsigned)time(NULL));
    save_load();
    game_reset();

    last = SDL_GetTicks();
    while (running) {
        SDL_Event e;
        Uint32 now, spent;
        float dt;

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_CONTROLLERBUTTONDOWN) { walk(e.cbutton.button, 1); press(from_pad(e.cbutton.button)); }
            else if (e.type == SDL_CONTROLLERBUTTONUP) walk(e.cbutton.button, 0);
            else if (e.type == SDL_KEYDOWN && !e.key.repeat) press(from_key(e.key.keysym.sym));
        }

        now = SDL_GetTicks();
        dt = (float)(now - last) / 1000.0f;
        if (dt > 0.05f) dt = 0.05f;
        last = now;
        time_total += dt;
        if (screen == SC_GAME) game_update(dt);
        render(time_total);

        spent = SDL_GetTicks() - now;
        if (spent < 15) SDL_Delay(16 - spent);
    }

    save_write();
    SDL_Quit();
    return 0;
}
