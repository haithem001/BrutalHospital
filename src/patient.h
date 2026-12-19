#ifndef PATIENT_H
#define PATIENT_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

typedef struct {
    char name[64];
    SDL_Texture *picture;
    char needed_meds[3][32];
    int med_count;
} Disease;

typedef struct {
    char first_name[32];
    char last_name[32];
    Disease diseases[3];
    int disease_count;
    
    SDL_Texture *sprites[3];
    int current_sprite;
    
    char dialogue[256];
} Patient;

typedef struct PatientNode {
    Patient *data;
    struct PatientNode *next;
} PatientNode;

typedef struct {
    PatientNode *head;
    PatientNode *tail;
    int size;
} PatientQueue;

PatientQueue *queue_create();
void queue_enqueue(PatientQueue *queue, Patient *patient);
Patient *queue_dequeue(PatientQueue *queue);
Patient *queue_peek(PatientQueue *queue);
void queue_destroy(PatientQueue *queue);

Patient *patient_generate(SDL_Renderer *renderer);
void patient_destroy(Patient *patient);

#endif
