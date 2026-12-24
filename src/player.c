#include "player.h"
#include "image.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

Player *player_create(SDL_Renderer *renderer, int start_x, int start_y) {
    Player *player = malloc(sizeof(Player));
    if (!player) return NULL;

    player->health  = 100;
    player->stamina = 100;
    player->score   = 0;
    player->x       = start_x;
    player->y       = start_y;
    player->is_alive = true;
    player->is_moving = false;
    player->facing = 1; /* Starts facing right */
    player->current_frame = 0;
    player->last_frame_time = 0;

    player->item_capacity = 10;
    player->item_count    = 0;
    player->items         = malloc(sizeof(Item) * player->item_capacity);
    
    /* Loading your exact files */
    player->idle_left  = image_load(renderer, "assets/Doctor_0.png");
    player->idle_right = image_load(renderer, "assets/Doctor_00.png");
    player->walk_1     = image_load(renderer, "assets/Doctor_0.png");
    player->walk_2     = image_load(renderer, "assets/Doctor_1.png");

    return player;
}

void player_destroy(Player *player) {
    if (!player) return;
    if (player->idle_left)  SDL_DestroyTexture(player->idle_left);
    if (player->idle_right) SDL_DestroyTexture(player->idle_right);
    if (player->walk_1)     SDL_DestroyTexture(player->walk_1);
    if (player->walk_2)     SDL_DestroyTexture(player->walk_2);
    free(player->items);
    free(player);
}

void player_draw(SDL_Renderer *renderer, Player *player) {
    if (!player) return;

    SDL_Texture *current_sprite = player->idle_right;

    if (player->is_moving) {
        Uint32 now = SDL_GetTicks();
        if (now - player->last_frame_time > 150) {
            player->current_frame = 1 - player->current_frame;
            player->last_frame_time = now;
        }
        
        if (player->current_frame == 0) {
            current_sprite = player->walk_1;
        } else {
            current_sprite = player->walk_2;
        }
    } else {
        if (player->facing == 1) {
            current_sprite = player->idle_left;
        } else {
            current_sprite = player->idle_right;
        }
    }

    if (current_sprite) {
        int box_width = 150;
        int box_height = 300;

        SDL_Rect dest;
        dest.w = box_width;
        dest.h = box_height;
        dest.x = player->x;
        dest.y = player->y;

        if (player->facing == 0 && player->is_moving) {
            SDL_RenderCopyEx(renderer, current_sprite, NULL, &dest, 0, NULL, SDL_FLIP_HORIZONTAL);
        } else {
            SDL_RenderCopy(renderer, current_sprite, NULL, &dest);
        }
    }
}



void player_add_score(Player *player, int points) {
    if (!player) return;
    player->score += points;
}



bool player_add_item(Player *player, const char *name, int amount) {
    if (!player) return false;

    /* Stack if already owned */
    for (int i = 0; i < player->item_count; i++) {
        if (strcmp(player->items[i].name, name) == 0) {
            player->items[i].amount += amount;
            return true;
        }
    }

    if (player->item_count >= player->item_capacity) {
        int new_capacity = player->item_capacity * 2;
        Item *new_items = realloc(player->items, sizeof(Item) * new_capacity);
        if (!new_items) return false;
        player->items = new_items;
        player->item_capacity = new_capacity;
    }

    Item *new_item = &player->items[player->item_count];
    strncpy(new_item->name, name, sizeof(new_item->name) - 1);
    new_item->name[sizeof(new_item->name) - 1] = '\0';
    new_item->amount = amount;
    player->item_count++;
    return true;
}

bool player_remove_item(Player *player, const char *name, int amount) {
    if (!player) return false;
    for (int i = 0; i < player->item_count; i++) {
        if (strcmp(player->items[i].name, name) == 0) {
            if (player->items[i].amount > amount) {
                player->items[i].amount -= amount;
            } else {
                for (int j = i; j < player->item_count - 1; j++)
                    player->items[j] = player->items[j + 1];
                player->item_count--;
            }
            return true;
        }
    }
    return false;
}
