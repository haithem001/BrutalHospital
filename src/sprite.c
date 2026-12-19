#include "sprite.h"
#include <SDL2/SDL_image.h>

bool sprite_load(SpriteSheet *sheet, SDL_Renderer *renderer,
                 const char *path, int frame_width, int frame_height,
                 int frames_per_row) {
    SDL_Surface *surface = IMG_Load(path);
    if (!surface) {
        SDL_Log("sprite_load: IMG_Load failed for '%s': %s",
                path, IMG_GetError());
        return false;
    }

    sheet->texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!sheet->texture) {
        SDL_Log("sprite_load: CreateTextureFromSurface failed: %s",
                SDL_GetError());
        SDL_FreeSurface(surface);
        return false;
    }

    sheet->frame_width    = frame_width;
    sheet->frame_height   = frame_height;
    sheet->frames_per_row = frames_per_row;

    int sheet_width  = surface->w;
    int sheet_height = surface->h;

    int rows       = sheet_height / frame_height;
    int last_col   = sheet_width  / frame_width;
    if (last_col == 0) last_col = 1;
    sheet->frame_count = (rows - 1) * frames_per_row + last_col;

    SDL_FreeSurface(surface);
    return true;
}

void sprite_free(SpriteSheet *sheet) {
    if (sheet->texture) {
        SDL_DestroyTexture(sheet->texture);
        sheet->texture = NULL;
    }
}

void animation_init(Animation *anim, SpriteSheet *sheet, float fps, bool loops) {
    anim->sheet             = sheet;
    anim->current_frame     = 0;
    anim->time_accumulator  = 0.0f;
    anim->frame_duration    = (fps > 0.0f) ? (1.0f / fps) : 0.1f;
    anim->loops             = loops;
    anim->finished          = false;
}

void animation_update(Animation *anim, float delta_time) {
    if (!anim->sheet || anim->sheet->frame_count <= 0) return;
    if (anim->finished) return;

    anim->time_accumulator += delta_time;
    while (anim->time_accumulator >= anim->frame_duration) {
        anim->time_accumulator -= anim->frame_duration;
        anim->current_frame++;

        if (anim->current_frame >= anim->sheet->frame_count) {
            if (anim->loops) {
                anim->current_frame = 0;
            } else {
                anim->current_frame = anim->sheet->frame_count - 1;
                anim->finished = true;
                break;
            }
        }
    }
}

void animation_draw_centered(SDL_Renderer *renderer, const Animation *anim,
                             int center_x, int center_y) {
    if (!anim->sheet || !anim->sheet->texture) return;

    int col = anim->current_frame % anim->sheet->frames_per_row;
    int row = anim->current_frame / anim->sheet->frames_per_row;

    SDL_Rect src = {
        col * anim->sheet->frame_width,
        row * anim->sheet->frame_height,
        anim->sheet->frame_width,
        anim->sheet->frame_height
    };
    SDL_Rect dst = {
        center_x - anim->sheet->frame_width / 2,
        center_y - anim->sheet->frame_height / 2,
        anim->sheet->frame_width,
        anim->sheet->frame_height
    };
    SDL_RenderCopy(renderer, anim->sheet->texture, &src, &dst);
}
