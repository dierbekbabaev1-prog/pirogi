/* Отрисовка экранов */
#pragma once

void draw_game(int pie_cursor);
void draw_title(int cursor, float time);
void draw_menu(const char *title, const char *const *items, int count, int cursor);
void draw_gallery(int cursor);
