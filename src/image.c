#include "image.h"
#include <SDL2/SDL_image.h>

SDL_Texture *image_load(SDL_Renderer *renderer, const char *path) {
    SDL_Surface *surface = IMG_Load(path);
    if (!surface) {
        SDL_Log("IMG_Load failed for '%s': %s", path, IMG_GetError());
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    if (!texture) {
        SDL_Log("CreateTextureFromSurface failed for '%s': %s",
                path, SDL_GetError());
    }
    return texture;
}

void image_draw_fullscreen(SDL_Renderer *renderer, SDL_Texture *texture) {
    if (!texture) return;

    int window_width = 0, window_height = 0;
    SDL_GetRendererOutputSize(renderer, &window_width, &window_height);

    SDL_Rect dest = { 0, 0, window_width, window_height };
    SDL_RenderCopy(renderer, texture, NULL, &dest);
}

void image_draw(SDL_Renderer *renderer, SDL_Texture *texture, int x, int y) {
    if (!texture) return;

    int width = 0, height = 0;
    SDL_QueryTexture(texture, NULL, NULL, &width, &height);

    SDL_Rect dest = { x, y, width, height };
    SDL_RenderCopy(renderer, texture, NULL, &dest);
}

void image_draw_centered(SDL_Renderer *renderer, SDL_Texture *texture,
                         int center_x, int center_y) {
    if (!texture) return;

    int width = 0, height = 0;
    SDL_QueryTexture(texture, NULL, NULL, &width, &height);

    SDL_Rect dest = { center_x - width / 2, center_y - height / 2, width, height };
    SDL_RenderCopy(renderer, texture, NULL, &dest);
}
