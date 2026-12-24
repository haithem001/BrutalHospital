#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct {
    char name[32];
    int amount;
} Item;

typedef struct {
    int health;
    int stamina;
    int score;
    
    Item *items;
    int item_count;
    int item_capacity;
    
    SDL_Texture *idle_left;
    SDL_Texture *idle_right;
    SDL_Texture *walk_1;
    SDL_Texture *walk_2;
    
    int x;
    int y;
    bool is_alive;
    bool is_moving;
    int facing; /* 0 = left 1 = right */

    int current_frame;
    Uint32 last_frame_time;
} Player;

Player *player_create(SDL_Renderer *renderer, int start_x, int start_y);
void    player_destroy(Player *player);
void    player_draw(SDL_Renderer *renderer, Player *player);
void    player_take_damage(Player *player, int damage);
void    player_add_score(Player *player, int points);
bool    player_add_item(Player *player, const char *name, int amount);
bool player_remove_item(Player *player, const char *name, int amount);

#endif
