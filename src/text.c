#include "text.h"

bool text_init(TextResources *text, const char *title_font_path, const char *menu_font_path, const char *ui_font_path) {
    if (TTF_Init() != 0) {
        SDL_Log("TTF_Init failed: %s", TTF_GetError());
        return false;
    }
    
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
    TTF_Quit();
}

void text_draw(SDL_Renderer *renderer, TTF_Font *font, const char *string, int x, int y, SDL_Color color) {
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

void text_draw_centered(SDL_Renderer *renderer, TTF_Font *font, const char *string, int center_x, int y, SDL_Color color) {
    if (!font || !string || !string[0]) return;
    int width = 0, height = 0;
    if (TTF_SizeUTF8(font, string, &width, &height) != 0) return;
    int x = center_x - width / 2;
    text_draw(renderer, font, string, x, y, color);
}
