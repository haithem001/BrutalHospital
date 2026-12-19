#include "scene_patient.h"
#include "image.h"
#include "patient.h"
#include <SDL2/SDL.h>
#include <stdio.h>

SceneType patient_scene_run(Game *game) {
    if (game->scene_patient_bg) {
        image_draw_fullscreen(game->renderer, game->scene_patient_bg);
    } else {
        SDL_SetRenderDrawColor(game->renderer, 10, 10, 40, 255);
        SDL_RenderClear(game->renderer);
    }

    Patient *current_patient = queue_peek(game->patient_queue);
    SDL_Color ui_color = { 200, 200, 200, 255 };
    SDL_Color text_black = { 50, 50, 50, 255 };

    if (current_patient) {
        /* 1. Animate the patient */
        static Uint32 last_tick = 0;
        Uint32 now = SDL_GetTicks();
        if (now - last_tick > 300) {
            current_patient->current_sprite = (current_patient->current_sprite + 1) % 3;
            last_tick = now;
        }

        /* 2. Draw Patient on the Right with Black Background */
        SDL_Texture *sprite = current_patient->sprites[current_patient->current_sprite];
        if (sprite) {
            int w, h;
            SDL_QueryTexture(sprite, NULL, NULL, &w, &h);
            
            int draw_w = w - 200;
            int draw_h = h - 200;
            int draw_x = 480;
            int draw_y = 70;

            /* Draw Black Rectangle for Patient */
            SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 180); 
            SDL_Rect bg_rect = { draw_x - 20, draw_y - 20, draw_w + 40, draw_h + 40 };
            SDL_RenderFillRect(game->renderer, &bg_rect);

            /* Draw Sprite */
            SDL_Rect dest = { draw_x, draw_y, draw_w, draw_h }; 
            SDL_RenderCopy(game->renderer, sprite, NULL, &dest);
        }

        /* 3. Draw Dialogue Box (Right Side, below the patient) */
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 180); 
        SDL_Rect dialogue_bg = { 480, 410, 460, 60 };
        SDL_RenderFillRect(game->renderer, &dialogue_bg);
        
        text_draw_centered(game->renderer, game->text.ui_font, 
                           current_patient->dialogue, 710, 425, ui_color);

        /* 4. Draw Consulting Paper on the Left */
        if (game->paper_bg) {
            SDL_Rect paper_dest = { 30, 50, 400, 500 }; 
            SDL_RenderCopy(game->renderer, game->paper_bg, NULL, &paper_dest);
            
            SDL_Texture *avatar = current_patient->sprites[0];
            if (avatar) {
                int av_x = 65;  
                int av_y = 80;
                int av_size = 85;

                /* Shadow */
                SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 150); 
                SDL_Rect shadow_rect = { av_x + 4, av_y + 4, av_size + 10, av_size + 10 };
                SDL_RenderFillRect(game->renderer, &shadow_rect);

                /* White Photo Paper */
                SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255); 
                SDL_Rect photo_bg_rect = { av_x, av_y, av_size + 10, av_size + 10 };
                SDL_RenderFillRect(game->renderer, &photo_bg_rect);

                /* Avatar */
                SDL_Rect avatar_rect = { av_x + 5, av_y + 5, av_size, av_size }; 
                SDL_RenderCopy(game->renderer, avatar, NULL, &avatar_rect);
            }

            /* Patient Info on Paper */
            char name_text[64];
            snprintf(name_text, sizeof(name_text), "%s %s", current_patient->first_name, current_patient->last_name);
            text_draw(game->renderer, game->text.ui_font, name_text, 180, 85, text_black);

            if (current_patient->disease_count > 0) {
                Disease *d = &current_patient->diseases[0];
                text_draw(game->renderer, game->text.ui_font, d->name, 180, 120, text_black);

                for (int i = 0; i < d->med_count; i++) {
                    int box_x = 80 + (i * 150);
                    int box_y = 340;
                    text_draw(game->renderer, game->text.ui_font, d->needed_meds[i], box_x, box_y, text_black);
                }
            }
        }
    } else {
        text_draw_centered(game->renderer, game->text.ui_font, 
                           "No patients in queue.", 480, 300, ui_color);
    }

    text_draw_centered(game->renderer, game->text.ui_font, 
                       "Press ESC to return to cabin", 480, 10, ui_color);

    /* 5. Draw Player Inventory in the Bottom Right */
    int inv_x = 480;
    int inv_y = 500;
    int inv_w = 460;
    int inv_h = 80;

    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    
    /* Gray Shadow */
    SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 150); 
    SDL_Rect inv_shadow = { inv_x + 5, inv_y + 5, inv_w, inv_h };
    SDL_RenderFillRect(game->renderer, &inv_shadow);

    /* Black Box */
    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 220); 
    SDL_Rect inv_rect = { inv_x, inv_y, inv_w, inv_h };
    SDL_RenderFillRect(game->renderer, &inv_rect);
    
    /* Gray Border */
    SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 255);
    SDL_RenderDrawRect(game->renderer, &inv_rect);

    /* Inventory Text */
    text_draw(game->renderer, game->text.ui_font, "Inventory:", inv_x + 10, inv_y + 25, ui_color);

    if (game->player) {
        int item_x = inv_x + 120;
        for (int i = 0; i < game->player->item_count; i++) {
            char item_text[64];
            snprintf(item_text, sizeof(item_text), "%s x%d", game->player->items[i].name, game->player->items[i].amount);
            text_draw(game->renderer, game->text.ui_font, item_text, item_x, inv_y + 25, ui_color);
            item_x += 120;
        }
    }

    /* Handle Input */
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    if (keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_C]) {
        return SCENE_CABIN;
    }

    return SCENE_PATIENT;
}
