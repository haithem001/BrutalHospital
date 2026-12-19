#define _POSIX_C_SOURCE 200809L
#include "game.h"
#include "scene_menu.h"
#include "image.h"
#include "patient.h"
#include "player.h"
#include <SDL2/SDL_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void game_update_scale(Game *game) {
    SDL_GetWindowSize(game->window, &game->window_width, &game->window_height);
    
    float scale_x = (float)game->window_width / 960.0f;
    float scale_y = (float)game->window_height / 600.0f;
    
    game->scale = (scale_x < scale_y) ? scale_x : scale_y;
    
    game->viewport.w = (int)(960.0f * game->scale);
    game->viewport.h = (int)(600.0f * game->scale);
    game->viewport.x = (game->window_width - game->viewport.w) / 2;
    game->viewport.y = (game->window_height - game->viewport.h) / 2;

    SDL_RenderSetViewport(game->renderer, &game->viewport);
}

int game_get_mouse_x(Game *game) {
    int mx, my;
    SDL_GetMouseState(&mx, &my);
    float real_x = (float)(mx - game->viewport.x) / game->scale;
    return (int)real_x;
}

int game_get_mouse_y(Game *game) {
    int mx, my;
    SDL_GetMouseState(&mx, &my);
    float real_y = (float)(my - game->viewport.y) / game->scale;
    return (int)real_y;
}

static bool game_init(Game *game) {
    srand(time(NULL));
    
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }

    game->window = SDL_CreateWindow("Medical Horror",
                                    SDL_WINDOWPOS_CENTERED,
                                    SDL_WINDOWPOS_CENTERED,
                                    960, 600, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!game->window) {
        fprintf(stderr, "CreateWindow failed: %s\n", SDL_GetError());
        return false;
    }

    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED);
    if (!game->renderer) {
        fprintf(stderr, "CreateRenderer failed: %s\n", SDL_GetError());
        return false;
    }

    game_update_scale(game);

    const char *title_font = "assets/fonts/TerminusTTF-4.46.0.ttf";
    const char *menu_font = "assets/fonts/TerminusTTF-4.46.0.ttf";
    const char *ui_font = "assets/fonts/yoster.ttf";

    if (!text_init(&game->text, title_font, menu_font, ui_font)) {
        fprintf(stderr, "text_init failed\n");
        return false;
    }
    
    if (IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG) == 0) {
        fprintf(stderr, "IMG_Init failed: %s\n", IMG_GetError());
        return false;
    }
    
    game->paper_bg = image_load(game->renderer, "assets/Examination.png");
    game->menu_option_1 = image_load(game->renderer, "assets/Logo_0.png");
    game->menu_option_2 = image_load(game->renderer, "assets/Logo_1.png");
    game->cabin_background = image_load(game->renderer, "assets/CabinMap.png");
    game->table_background = image_load(game->renderer, "assets/table_bg.png");
    game->cabin_map_desk = image_load(game->renderer, "assets/CabinMapDesk.png");
    game->cabin_map_consult = image_load(game->renderer, "assets/CabinMapConsult.png");
    game->scene_patient_bg = image_load(game->renderer, "assets/ScenePatient_bg.png");

    game->item_textures[0]  = image_load(game->renderer, "assets/meds/Cigarette.png");
    game->item_textures[1]  = image_load(game->renderer, "assets/meds/inject_1.png");
    game->item_textures[2]  = image_load(game->renderer, "assets/meds/inject_5.png");
    game->item_textures[3]  = image_load(game->renderer, "assets/meds/inject_2.png");
    game->item_textures[4]  = image_load(game->renderer, "assets/meds/inject_3.png");
    game->item_textures[5]  = image_load(game->renderer, "assets/meds/inject_4.png");
    game->item_textures[6]  = image_load(game->renderer, "assets/meds/pill_1.png");
    game->item_textures[7]  = image_load(game->renderer, "assets/meds/pill_2.png");
    game->item_textures[8]  = image_load(game->renderer, "assets/meds/pill_3.png");
    game->item_textures[9]  = image_load(game->renderer, "assets/meds/pill_4.png");
    game->item_textures[10] = image_load(game->renderer, "assets/meds/pill_5.png");
    game->item_textures[11] = image_load(game->renderer, "assets/meds/potion_1.png");
    game->item_textures[12] = image_load(game->renderer, "assets/meds/stitch.png");
    
    game->patient_queue = queue_create();
    
    for (int i = 0; i < 3; i++) {
        Patient *new_patient = patient_generate(game->renderer);
        if (new_patient) {
            queue_enqueue(game->patient_queue, new_patient);
        }
    }

    game->player = player_create(game->renderer, 400, 250);
    if (!game->player) {
        fprintf(stderr, "Failed to create player!\n");
        return false;
    }
    
    game->current_scene = SCENE_MENU;
    game->running = true;
    return true;
}

static void game_shutdown(Game *game) {
    if (game->player) player_destroy(game->player);
    if (game->cabin_background) SDL_DestroyTexture(game->cabin_background);
    if (game->table_background) SDL_DestroyTexture(game->table_background);
    if (game->cabin_map_desk) SDL_DestroyTexture(game->cabin_map_desk);
    if (game->cabin_map_consult) SDL_DestroyTexture(game->cabin_map_consult);
    if (game->scene_patient_bg) SDL_DestroyTexture(game->scene_patient_bg);
    if (game->menu_option_1) SDL_DestroyTexture(game->menu_option_1);
    if (game->menu_option_2) SDL_DestroyTexture(game->menu_option_2);
    if (game->paper_bg) SDL_DestroyTexture(game->paper_bg);
    
    if (game->patient_queue) queue_destroy(game->patient_queue);
    
    for (int i = 0; i < TOTAL_ITEM_TYPES; i++) {
        if (game->item_textures[i]) SDL_DestroyTexture(game->item_textures[i]);
    }
    
    text_shutdown(&game->text);
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
}

int main(void) {
    setenv("SDL_VIDEODRIVER", "x11", 1);

    Game game = {0};
    if (!game_init(&game)) {
        game_shutdown(&game);
        return 1;
    }

    Uint32 frame_start;
    int frame_time;

    while (game.running) {
        frame_start = SDL_GetTicks();

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) game.running = false;
            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                game_update_scale(&game);
            }
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_F11) {
                Uint32 flags = SDL_GetWindowFlags(game.window);
                if (flags & SDL_WINDOW_FULLSCREEN_DESKTOP) {
                    SDL_SetWindowFullscreen(game.window, 0);
                } else {
                    SDL_SetWindowFullscreen(game.window, SDL_WINDOW_FULLSCREEN_DESKTOP);
                }
                game_update_scale(&game);
            }
        }

        SDL_SetRenderDrawColor(game.renderer, 0, 0, 0, 255);
        SDL_RenderClear(game.renderer);

        SceneType next;
        switch (game.current_scene) {
            case SCENE_MENU:    next = menu_scene_run(&game);    break;
            case SCENE_CABIN:   next = cabin_scene_run(&game);   break;
            case SCENE_TABLE:   next = table_scene_run(&game);   break;
            case SCENE_PATIENT: next = patient_scene_run(&game); break;
            default:            next = SCENE_QUIT;               break;
        }

        if (next == SCENE_QUIT) game.running = false;
        else game.current_scene = next;

        SDL_RenderPresent(game.renderer);

        frame_time = SDL_GetTicks() - frame_start;
        if (frame_time < 16) {
            SDL_Delay(16 - frame_time);
        }
    }

    game_shutdown(&game);
    return 0;
}
