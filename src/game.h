#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <stdbool.h>
#include "text.h"
#include "player.h"
#include "patient.h"

#define TOTAL_ITEM_TYPES 13

typedef enum {
    SCENE_MENU,
    SCENE_CABIN,
    SCENE_TABLE,
    SCENE_PATIENT,
    SCENE_QUIT
} SceneType;

typedef struct {
    SDL_Window    *window;
    SDL_Renderer  *renderer;
    TextResources  text;
    
    int window_width;
    int window_height;
    float scale;
    SDL_Rect viewport;
    
    SDL_Texture   *menu_option_1;
    SDL_Texture   *menu_option_2;
    SDL_Texture   *cabin_background;
    SDL_Texture   *table_background;
    SDL_Texture   *cabin_map_desk;
    SDL_Texture   *cabin_map_consult;
    SDL_Texture   *scene_patient_bg;
	SDL_Texture *back_button;         
    SDL_Texture *back_button_pressed;  
    SDL_Texture   *paper_bg;
    SDL_Texture   *item_textures[TOTAL_ITEM_TYPES];

    Player        *player;
    PatientQueue  *patient_queue; 
    
    bool           near_table;
    bool           near_patient;
    bool           inventory_open;

    SceneType      current_scene;
    bool           running;
} Game;

void game_update_scale(Game *game);
int  game_get_mouse_x(Game *game);
int  game_get_mouse_y(Game *game);

SceneType menu_scene_run(Game *game);
SceneType cabin_scene_run(Game *game);
SceneType table_scene_run(Game *game);
SceneType patient_scene_run(Game *game);

#endif
