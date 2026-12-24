#ifndef TEXT_H
#define TEXT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>

#define TEXT_MAX_CACHED_FONTS 64

typedef struct {
    char path[256];
    int size;
    TTF_Font *font;
} CachedFont;

typedef struct {
    TTF_Font *title_font;   /* 48 */
    TTF_Font *menu_font;    /* 32 */
    TTF_Font *ui_font;      /* 24 */

    char title_path[256];
    char menu_path[256];
    char ui_path[256];

    CachedFont cache[TEXT_MAX_CACHED_FONTS];
    int cache_count;
} TextResources;

bool text_init(TextResources *text,
               const char *title_font_path,
               const char *menu_font_path,
               const char *ui_font_path);
void text_shutdown(TextResources *text);

/* Get a font at a given size, opened once and cached */
TTF_Font *text_get_font(TextResources *text, const char *path, int size);

/* Old API — keep for existing scenes */
void text_draw(SDL_Renderer *renderer, TTF_Font *font,
               const char *string, int x, int y, SDL_Color color);
void text_draw_centered(SDL_Renderer *renderer, TTF_Font *font,
                        const char *string, int center_x, int y, SDL_Color color);

/* New size-aware API */
void text_draw_at(SDL_Renderer *renderer, TextResources *text,
                  const char *font_path, int size,
                  const char *string, int x, int y, SDL_Color color);
void text_draw_centered_at(SDL_Renderer *renderer, TextResources *text,
                           const char *font_path, int size,
                           const char *string, int center_x, int y,
                           SDL_Color color);

#endif
