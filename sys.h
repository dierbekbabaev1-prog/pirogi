/* Сохранение и звук */
#pragma once
#include "lines.h"

typedef struct { unsigned char left[16]; unsigned char n, last; } Bag; /* last = номер фразы + 1 */

typedef struct {
    char magic[4];
    int version, money, day, rep, sound;
    Bag bags[SET_COUNT];
} SaveData;

extern SaveData save;

void save_load(void);
void save_write(void);
void save_reset(void);

void audio_init(void);
void audio_click(void);
void audio_type(void);
void audio_joy(void);
