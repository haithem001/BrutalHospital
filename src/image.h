#ifndef IMAGE_H
#define IMAGE_H

#include <SDL2/SDL.h>
#include <stdbool.h>

/* Load an image from a file and return a texture, or NULL on error. */
SDL_Texture *image_load(SDL_Renderer *renderer, const char *path);

/* Draw a texture scaled to fill the entire renderer surface. */
void image_draw_fullscreen(SDL_Renderer *renderer, SDL_Texture *texture);

/* Draw a texture at (x, y) at its native size. */
void image_draw(SDL_Renderer *renderer, SDL_Texture *texture, int x, int y);

/* Draw a texture centered at (center_x, center_y) at its native size. */
void image_draw_centered(SDL_Renderer *renderer, SDL_Texture *texture,
                         int center_x, int center_y);

#endif
