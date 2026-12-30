#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "game.h"
#include "sys.h"

#define SPEED 80.0f
#define HOME_X 190.0f

Game game;

static const int SLOTS[MAX_QUEUE] = { 218, 266, 312 };
static Guest pool[MAX_QUEUE + MAX_LEAVERS];

const Recipe RECIPES[4] = {
    { "Уалибах",    "с сыром",               300 },
    { "Фыдджын",    "с мясом",               350 },
    { "Картофджын", "с картофелем и сыром",  300 },
    { "Кадурджын",  "с фасолью",             320 },
};

#define DEF(ID, id) IMG_G_##ID##_0, IMG_P_##ID##_CALM
const GuestDef GUEST_DEFS[GUESTS] = {
    { "Данте",    "Самый главный посетитель. Проходит без очереди и ждёт дольше всех.", 75, 75, 1, 1, 5, DEF(DANTE, dante) },
    { "Вергилий", "Немногословный. Ценит порядок и скорость.",   77, 50, 2, 0, 5, DEF(VERGIL, vergil) },
    { "Мику",     "Напевает, пока ждёт. Любит сырный пирог.",    67, 42, 0, 0, 3, DEF(MIKU, miku) },
    { "Куруми",   "Следит за временем внимательнее всех.",       67, 40, 3, 0, 3, DEF(KURUMI, kurumi) },
    { "Сэйбер",   "Благородная и очень голодная.",               66, 45, 1, 0, 3, DEF(SABER, saber) },
    { "Рем",      "Терпеливая и заботливая.",                    65, 46, 2, 0, 3, DEF(REM, rem) },
    { "Рам",      "Строгий критик. Ждать не любит.",             65, 34, 0, 0, 3, DEF(RAM, ram) },
    { "Джотаро",  "Суровый и краткий.",                          73, 44, 3, 0, 3, DEF(JOTARO, jotaro) },
};

/* ---------- реплики: мешок без повторов ---------- */
static const char *next_line(int set)
{
    const LineSet *ls = &LINE_SETS[set];
    Bag *bag = &save.bags[set];
    int i, pick;
    for (i = 0; i < bag->n && bag->n <= 16; i++)
        if (bag->left[i] >= ls->count) bag->n = 0;
    if (bag->n == 0 || bag->n > 16) {
        bag->n = (unsigned char)ls->count;
        for (i = 0; i < ls->count; i++) bag->left[i] = (unsigned char)i;
        for (i = ls->count - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            unsigned char t = bag->left[i];
            bag->left[i] = bag->left[j];
            bag->left[j] = t;
        }
        /* новый круг не начинается с только что сказанной фразы */
        if (ls->count > 1 && bag->left[bag->n - 1] + 1 == bag->last) {
            unsigned char t = bag->left[bag->n - 1];
            bag->left[bag->n - 1] = bag->left[0];
            bag->left[0] = t;
        }
    }
    pick = bag->left[--bag->n];
    bag->last = (unsigned char)(pick + 1);
    return ls->text[pick];
}

static void say(const char *name, int face, const char *text, const char *pie)
{
    Dialogue *d = &game.talk;
    const char *mark = strstr(text, "{pie}");
    if (mark)
        snprintf(d->text, sizeof d->text, "%.*s%s%s", (int)(mark - text), text, pie ? pie : "", mark + 5);
    else
        snprintf(d->text, sizeof d->text, "%s", text);
    d->name = name;
    d->face = face;
    d->length = 0;
    for (mark = d->text; *mark; mark++)
        if ((*mark & 0xC0) != 0x80) d->length++;
    d->shown = 0;
    d->rest = 0;
    d->ticked = 0;
}

void game_say_self(int set, const char *pie, int face)
{
    say("Астольфо", IMG_P_ASTOLFO_CALM + face, next_line(set), pie);
}

static void say_guest(const Guest *g, int event, int mood, const char *pie)
{
    const GuestDef *d = &GUEST_DEFS[g->def];
    say(d->name, d->face + mood, next_line(g->def * EV_COUNT + event), pie);
}
enum { MOOD_CALM, MOOD_HAPPY, MOOD_ANGRY };

/* ---------- Астольфо ---------- */
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

static void act(int pose, float seconds)
{
    game.player.target = game.player.x;
    game.player.pose = pose;
    game.player.pose_time = seconds;
}

static void walk_to(float x)
{
    game.player.pose = POSE_NONE;
    game.player.target = clampf(x, 150, 236);
}

static void hearts(void)
{
    int i;
    for (i = 0; i < 16; i++) {
        game.hearts[i].x = game.player.x + (float)(rand() % 60 - 30);
        game.hearts[i].y = 62.0f + (float)(rand() % 30);
        game.hearts[i].life = i < 7 ? 1.2f : 0;
    }
}

static void update_player(float dt)
{
    Player *p = &game.player;
    float diff;
    p->time += dt;
    if (p->pose && (p->pose_time -= dt) <= 0) p->pose = POSE_NONE;
    if (p->keys) {
        p->pose = POSE_NONE;
        p->x = p->target = clampf(p->x + p->keys * SPEED * dt, 150, 236);
        p->facing = p->keys;
    }
    diff = p->target - p->x;
    if (fabsf(diff) >= 0.5f) {
        float step = SPEED * dt;
        p->facing = diff > 0 ? 1 : -1;
        p->x += clampf(diff, -step, step);
    }
}

/* ---------- гости ---------- */
static void drop_oven(void)
{
    game.oven = -1;
    game.oven_time = 0;
    if (game.player.pose == POSE_PIE) game.player.pose = POSE_NONE;
}

static int ready_front(void) { return game.nqueue && game.queue[0]->arrived; }

static void leave(int index, int happy)
{
    Guest *g = game.queue[index];
    int i;
    for (i = index; i < game.nqueue - 1; i++) game.queue[i] = game.queue[i + 1];
    game.nqueue--;
    if (game.order == g) { game.order = NULL; drop_oven(); }
    g->happy = happy;
    say_guest(g, happy ? EV_HAPPY : EV_ANGRY, happy ? MOOD_HAPPY : MOOD_ANGRY, NULL);
    if (game.nleavers < MAX_LEAVERS) game.leavers[game.nleavers++] = g;
    else g->used = 0;
}

int game_call(void)
{
    int present[GUESTS] = { 0 }, free_defs[GUESTS], n = 0, i, def, at;
    Guest *g = NULL;
    if (game.nqueue >= MAX_QUEUE) return 0;
    for (i = 0; i < game.nqueue; i++) present[game.queue[i]->def] = 1;
    for (i = 0; i < game.nleavers; i++) present[game.leavers[i]->def] = 1;
    for (i = 0; i < GUESTS; i++)
        if (!present[i]) free_defs[n++] = i;
    for (i = 0; i < MAX_QUEUE + MAX_LEAVERS; i++)
        if (!pool[i].used) { g = &pool[i]; break; }
    if (!n || !g) return 0;
    if (game.spawned == 2) game.vip_due = 1; /* Данте точно приходит третьим */
    def = (game.vip_due && !present[0]) ? 0 : free_defs[rand() % n];
    game.spawned++;
    memset(g, 0, sizeof *g);
    g->used = 1;
    g->def = def;
    g->x = 420;
    g->dir = -1;
    g->patience = (float)GUEST_DEFS[def].patience;
    at = game.nqueue;
    if (GUEST_DEFS[def].vip) {
        /* без очереди, но уже принятый заказ не перебивает */
        game.vip_due = 0;
        at = (game.order && game.order == game.queue[0] && game.nqueue) ? 1 : 0;
        game.vip_alert = 3.5f;
        audio_joy();
    }
    for (i = game.nqueue; i > at; i--) game.queue[i] = game.queue[i - 1];
    game.queue[at] = g;
    game.nqueue++;
    return 1;
}

static void update_guests(float dt)
{
    int i;
    Guest *front;
    if ((game.spawn_timer -= dt) <= 0) {
        game_call();
        game.spawn_timer = 7.0f + (float)(rand() % 40) / 10.0f;
    }
    for (i = 0; i < game.nqueue; i++) {
        Guest *g = game.queue[i];
        const GuestDef *d = &GUEST_DEFS[g->def];
        float diff = SLOTS[i] - g->x;
        if (fabsf(diff) > 0.5f) {
            float step = SPEED * dt;
            g->dir = diff > 0 ? 1 : -1;
            g->x += clampf(diff, -step, step);
        } else {
            g->x = (float)SLOTS[i];
            g->arrived = 1;
        }
        if (!g->arrived) continue;
        /* пока заказ принят и пока гость не первый, терпение уходит вдвое медленнее */
        g->patience -= (i == 0 && game.order != g) ? dt : dt / 2;
        if (g->patience <= 0) { leave(i, 0); i--; }
        else if (i == 0 && !g->hurried && g->patience < d->patience * 0.3f) {
            g->hurried = 1;
            say_guest(g, EV_HURRY, MOOD_ANGRY, NULL);
        }
    }
    front = game.nqueue ? game.queue[0] : NULL;
    if (front && front->arrived) {
        if (!front->announced && game.talk.rest > 1.2f) {
            front->announced = 1;
            say_guest(front, EV_ARRIVE, MOOD_CALM, NULL);
        } else if (game.talk.rest > 8.0f) {
            say_guest(front, EV_WAIT, MOOD_CALM, NULL);
        }
    }
    for (i = 0; i < game.nleavers; i++) {
        Guest *g = game.leavers[i];
        g->dir = -1;
        g->x -= SPEED * dt;
        if (g->x < -40) {
            g->used = 0;
            game.leavers[i--] = game.leavers[--game.nleavers];
        }
    }
}

/* ---------- заказы ---------- */
int game_state(void)
{
    if (!ready_front()) return ST_IDLE;
    if (game.order != game.queue[0]) return ST_TAKE;
    if (game.oven < 0) return ST_CHOOSE;
    return game.oven_time >= COOK_TIME ? ST_SERVE : ST_COOKING;
}

static void take(void)
{
    Guest *g = game.queue[0];
    const GuestDef *d = &GUEST_DEFS[g->def];
    game.order = g;
    game.recipe = rand() % 2 ? d->favorite : rand() % 4;
    g->announced = 1;
    g->patience = clampf(g->patience + d->patience * 0.3f, 0, (float)d->patience);
    act(POSE_POINT, 1.5f);
    say_guest(g, EV_ORDER, MOOD_HAPPY, RECIPES[game.recipe].name);
}

static void serve(void)
{
    Guest *g = game.queue[0];
    if (game.oven != game.recipe) {
        drop_oven();
        g->patience = g->patience - 5 < 6 ? 6 : g->patience - 5;
        act(POSE_SHY, 2);
        say_guest(g, EV_WRONG, MOOD_ANGRY, RECIPES[game.recipe].name);
        return;
    }
    save.money += RECIPES[game.recipe].price;
    snprintf(game.popup, sizeof game.popup, "+%d ₽", RECIPES[game.recipe].price);
    game.popup_x = g->x;
    game.popup_life = 1.8f;
    hearts();
    leave(0, 1);
    act(POSE_CHEER, 1.6f);
    audio_joy();
    save_write();
}

void game_cook(int recipe)
{
    if (game_state() != ST_CHOOSE) return;
    game.oven = recipe;
    game.oven_time = 0;
    walk_to(154); /* поближе к печи */
    game_say_self(HERO_COOK, RECIPES[recipe].name, FACE_SERIOUS);
}

void game_action(void)
{
    switch (game_state()) {
    case ST_TAKE: take(); break;
    case ST_SERVE: serve(); break;
    case ST_IDLE:
        if (game.nqueue) break;
        if (game_call()) game_say_self(HERO_CALL, NULL, FACE_HAPPY);
        break;
    default: break;
    }
}

void game_refuse(void)
{
    if (!ready_front()) return;
    act(POSE_SHY, 1.8f);
    leave(0, 0);
}

void game_chat(void)
{
    static const int faces[] = { FACE_HAPPY, FACE_CALM, FACE_QUESTION, FACE_SERIOUS };
    act(POSE_LOVE, 2);
    game_say_self(SET_CHAT, NULL, faces[rand() % 4]);
}

void game_reset(void)
{
    memset(&game, 0, sizeof game);
    memset(pool, 0, sizeof pool);
    game.oven = -1;
    game.spawn_timer = 1.5f;
    game.player.x = game.player.target = HOME_X;
    game.player.facing = 1;
    game_say_self(HERO_OPEN, NULL, FACE_HAPPY);
}

void game_update(float dt)
{
    Dialogue *d = &game.talk;
    Player *p = &game.player;
    int i;
    game.time += dt;
    if (d->shown < d->length) {
        d->shown += dt * 36.0f;
        if ((int)d->shown / 3 != d->ticked) { d->ticked = (int)d->shown / 3; audio_type(); }
    } else {
        d->rest += dt;
    }
    update_guests(dt);
    update_player(dt);
    if (game.oven >= 0 && game.oven_time < COOK_TIME) {
        game.oven_time += dt;
        if (game.oven_time >= COOK_TIME) {
            audio_joy();
            game_say_self(HERO_READY, RECIPES[game.oven].name, FACE_HAPPY);
        }
    }
    /* готовый пирог Астольфо несёт к окну и держит до выдачи */
    if (game.oven >= 0 && game.oven_time >= COOK_TIME && !p->pose && !p->keys && fabsf(p->target - p->x) < 0.5f) {
        if (fabsf(p->x - HOME_X) > 0.5f) walk_to(HOME_X);
        else act(POSE_PIE, 9999);
    }
    for (i = 0; i < 16; i++)
        if (game.hearts[i].life > 0) { game.hearts[i].life -= dt; game.hearts[i].y -= 28 * dt; }
    if (game.popup_life > 0) game.popup_life -= dt;
    if (game.vip_alert > 0) game.vip_alert -= dt;
}
