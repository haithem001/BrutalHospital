#include "text.h"
#include <stdio.h>
#include <string.h>

static void cache_add(TextResources *text, const char *path, int size, TTF_Font *font) {
    if (text->cache_count >= TEXT_MAX_CACHED_FONTS) return;
    CachedFont *c = &text->cache[text->cache_count++];
    strncpy(c->path, path, 255);
    c->path[255] = '\0';
    c->size = size;
    c->font = font;
}

bool text_init(TextResources *text,
               const char *title_font_path,
               const char *menu_font_path,
               const char *ui_font_path) {
    if (TTF_Init() != 0) {
        SDL_Log("TTF_Init failed: %s", TTF_GetError());
        return false;
    }

    strncpy(text->title_path, title_font_path, 255); text->title_path[255] = '\0';
    strncpy(text->menu_path,  menu_font_path,  255); text->menu_path[255]  = '\0';
    strncpy(text->ui_path,    ui_font_path,    255); text->ui_path[255]    = '\0';

    text->cache_count = 0;

    text->title_font = TTF_OpenFont(title_font_path, 48);
    text->menu_font  = TTF_OpenFont(menu_font_path, 32);
    text->ui_font    = TTF_OpenFont(ui_font_path, 24);

    if (!text->title_font || !text->menu_font || !text->ui_font) {
        SDL_Log("TTF_OpenFont failed: %s", TTF_GetError());
        return false;
    }
    return true;
}

void text_shutdown(TextResources *text) {
    if (text->title_font) { TTF_CloseFont(text->title_font); text->title_font = NULL; }
    if (text->menu_font)  { TTF_CloseFont(text->menu_font);  text->menu_font  = NULL; }
    if (text->ui_font)    { TTF_CloseFont(text->ui_font);    text->ui_font    = NULL; }

    for (int i = 0; i < text->cache_count; i++) {
        if (text->cache[i].font) TTF_CloseFont(text->cache[i].font);
    }
    text->cache_count = 0;

    TTF_Quit();
}

TTF_Font *text_get_font(TextResources *text, const char *path, int size) {
    if (!text || !path || size <= 0) return NULL;

    /* Reuse the three pre-opened fonts when size matches */
    if (size == 48 && strcmp(path, text->title_path) == 0) return text->title_font;
    if (size == 32 && strcmp(path, text->menu_path)  == 0) return text->menu_font;
    if (size == 24 && strcmp(path, text->ui_path)    == 0) return text->ui_font;

    for (int i = 0; i < text->cache_count; i++) {
        if (text->cache[i].size == size &&
            strcmp(text->cache[i].path, path) == 0) {
            return text->cache[i].font;
        }
    }

    TTF_Font *font = TTF_OpenFont(path, size);
    if (!font) {
        SDL_Log("TTF_OpenFont(%s, %d) failed: %s", path, size, TTF_GetError());
        return NULL;
    }
    cache_add(text, path, size, font);
    return font;
}

void text_draw(SDL_Renderer *renderer, TTF_Font *font,
               const char *string, int x, int y, SDL_Color color) {
    if (!font || !string || !string[0]) return;
    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, string, color);
    if (!surface) return;
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    if (!texture) return;
    SDL_Rect dest = { x, y, 0, 0 };
    SDL_QueryTexture(texture, NULL, NULL, &dest.w, &dest.h);
    SDL_RenderCopy(renderer, texture, NULL, &dest);
    SDL_DestroyTexture(texture);
}

void text_draw_centered(SDL_Renderer *renderer, TTF_Font *font,
                        const char *string, int center_x, int y, SDL_Color color) {
    if (!font || !string || !string[0]) return;
    int width = 0, height = 0;
    if (TTF_SizeUTF8(font, string, &width, &height) != 0) return;
    int x = center_x - width / 2;
    text_draw(renderer, font, string, x, y, color);
}

void text_draw_at(SDL_Renderer *renderer, TextResources *text,
                  const char *font_path, int size,
                  const char *string, int x, int y, SDL_Color color) {
    TTF_Font *font = text_get_font(text, font_path, size);
    text_draw(renderer, font, string, x, y, color);
}

void text_draw_centered_at(SDL_Renderer *renderer, TextResources *text,
                           const char *font_path, int size,
                           const char *string, int center_x, int y,
                           SDL_Color color) {
    TTF_Font *font = text_get_font(text, font_path, size);
    text_draw_centered(renderer, font, string, center_x, y, color);
}
