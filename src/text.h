#ifndef TEXT_H
#define TEXT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>

typedef struct {
    TTF_Font *title_font;
    TTF_Font *menu_font;
    TTF_Font *ui_font;   
} TextResources;

bool text_init(TextResources *text, const char *title_font_path, const char *menu_font_path, const char *ui_font_path);
void text_shutdown(TextResources *text);
void text_draw(SDL_Renderer *renderer, TTF_Font *font, const char *text, int x, int y, SDL_Color color);
void text_draw_centered(SDL_Renderer *renderer, TTF_Font *font, const char *text, int center_x, int y, SDL_Color color);

#endif
