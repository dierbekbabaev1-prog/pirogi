#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "sys.h"
#include <stddef.h>

#define SAVE_FILE "pirogi.sav" /* лежит рядом с EBOOT.PBP */
#define RATE 44100

SaveData save;
static SDL_AudioDeviceID audio;

void save_reset(void)
{
    memset(&save, 0, sizeof save);
    memcpy(save.magic, "PIRG", 4);
    save.version = 1;
    save.money = 500;
    save.day = 1;
    save.rep = 50;
    save.sound = 1;
}

void save_load(void)
{
    SaveData in;
    FILE *f = fopen(SAVE_FILE, "rb");
    save_reset();
    if (!f) return;
    if (fread(&in, 1, sizeof in, f) == sizeof in && !memcmp(in.magic, "PIRG", 4) && in.version == 1)
        save = in;
    fclose(f);
}

void save_write(void)
{
    FILE *f = fopen(SAVE_FILE, "wb");
    if (!f) return;
    fwrite(&save, 1, sizeof save, f);
    fclose(f);
}

void audio_init(void)
{
    SDL_AudioSpec want;
    memset(&want, 0, sizeof want);
    want.freq = RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;
    audio = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (audio) SDL_PauseAudioDevice(audio, 0);
}

/* Прямоугольная волна: «8-битный» писк без звуковых файлов */
static void beep(int freq, int ms, int volume)
{
    static short buf[RATE / 5 * 2];
    int i, count = RATE * ms / 1000;
    if (!audio || !save.sound) return;
    if (count > RATE / 5) count = RATE / 5;
    for (i = 0; i < count; i++) {
        int v = ((i * freq * 2 / RATE) & 1) ? volume : -volume;
        v = v * (count - i) / count;
        buf[i * 2] = buf[i * 2 + 1] = (short)v;
    }
    SDL_QueueAudio(audio, buf, (Uint32)(count * 4));
}

void audio_click(void) { if (audio) SDL_ClearQueuedAudio(audio); beep(440, 70, 2500); }
void audio_type(void)  { if (audio && SDL_GetQueuedAudioSize(audio) < 2000) beep(700, 20, 900); }
void audio_joy(void)   { beep(523, 90, 2500); beep(659, 90, 2500); beep(784, 140, 2500); }
