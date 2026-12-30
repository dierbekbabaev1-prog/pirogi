/* Правила игры: гости, заказы, печь, Астольфо */
#pragma once

#define MAX_QUEUE 3
#define MAX_LEAVERS 8
#define GUESTS 8
#define COOK_TIME 4.0f

typedef struct {
    const char *name, *about;
    int height, patience, favorite, vip, frames;
    int img, face; /* первый кадр и первый портрет (спокойный, радостный, злой) */
} GuestDef;

typedef struct { const char *name, *filling; int price; } Recipe;

typedef struct {
    int used, def, arrived, announced, hurried, dir, happy;
    float x, patience;
} Guest;

enum { ST_IDLE, ST_TAKE, ST_CHOOSE, ST_COOKING, ST_SERVE };
enum { POSE_NONE, POSE_CHEER, POSE_POINT, POSE_PIE, POSE_LOVE, POSE_SHY };
enum { FACE_CALM, FACE_HAPPY, FACE_SURPRISED, FACE_QUESTION, FACE_SERIOUS, FACE_TIRED, FACE_ANGRY };

typedef struct {
    float x, target, time, pose_time;
    int facing, pose, keys;
} Player;

typedef struct {
    char text[320];
    const char *name;
    int face, length, ticked;
    float shown, rest;
} Dialogue;

typedef struct { float x, y, life; } Heart;

typedef struct {
    Guest *queue[MAX_QUEUE], *leavers[MAX_LEAVERS];
    int nqueue, nleavers;
    Guest *order;       /* гость, чей заказ принят */
    int recipe;         /* что он просил */
    int oven;           /* что в печи, -1 = пусто */
    float oven_time, spawn_timer, vip_alert, time;
    int spawned, vip_due;
    Player player;
    Dialogue talk;
    Heart hearts[16];
    char popup[24];
    float popup_x, popup_life;
} Game;

extern Game game;
extern const GuestDef GUEST_DEFS[GUESTS];
extern const Recipe RECIPES[4];

void game_reset(void);
void game_update(float dt);
int  game_state(void);
void game_action(void);
void game_cook(int recipe);
void game_refuse(void);
int  game_call(void);
void game_chat(void);
void game_say_self(int set, const char *pie, int face);
