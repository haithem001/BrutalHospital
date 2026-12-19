#include "patient.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <SDL2/SDL_image.h> 

PatientQueue *queue_create() {
    PatientQueue *queue = malloc(sizeof(PatientQueue));
    queue->head = NULL;
    queue->tail = NULL;
    queue->size = 0;
    return queue;
}

void queue_enqueue(PatientQueue *queue, Patient *patient) {
    PatientNode *new_node = malloc(sizeof(PatientNode));
    new_node->data = patient;
    new_node->next = NULL;

    if (queue->tail == NULL) {
        queue->head = new_node;
        queue->tail = new_node;
    } else {
        queue->tail->next = new_node;
        queue->tail = new_node;
    }
    queue->size++;
}

Patient *queue_dequeue(PatientQueue *queue) {
    if (queue->head == NULL) return NULL;

    PatientNode *temp = queue->head;
    Patient *patient = temp->data;
    
    queue->head = queue->head->next;
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    
    free(temp);
    queue->size--;
    return patient;
}

Patient *queue_peek(PatientQueue *queue) {
    if (queue->head == NULL) return NULL;
    return queue->head->data;
}

void queue_destroy(PatientQueue *queue) {
    if (!queue) return;
    while (queue->head != NULL) {
        PatientNode *temp = queue->head;
        queue->head = queue->head->next;
        patient_destroy(temp->data);
        free(temp);
    }
    free(queue);
}

/* --- Dynamic Patient Generation --- */

const char *first_names[] = {"John", "Sarah", "Michael", "Emma", "David", "Olivia"};
const char *last_names[] = {"Smith", "Johnson", "Williams", "Brown", "Jones", "Garcia"};
const char *disease_names[] = {"Arrhythmia", "Infection", "Fracture", "Fatigue"};
const char *dialogues[] = {
    "Doctor, my chest hurts so much...",
    "I think I caught something terrible.",
    "I fell down the stairs yesterday.",
    "I just feel so weak all the time."
};

Patient *patient_generate(SDL_Renderer *renderer) {
    Patient *p = malloc(sizeof(Patient));
    
    int rand_name = rand() % 6;
    int rand_disease = rand() % 4;
    int patient_id = rand() % 8;

    snprintf(p->first_name, sizeof(p->first_name), "%s", first_names[rand_name]);
    snprintf(p->last_name, sizeof(p->last_name), "%s", last_names[rand_name]);
    snprintf(p->dialogue, sizeof(p->dialogue), "%s", dialogues[rand_disease]);
    p->current_sprite = 0;

    char path[128];
    snprintf(path, sizeof(path), "assets/NPCS/Sprites/p%d1.png", patient_id);
    p->sprites[0] = IMG_LoadTexture(renderer, path);
    
    snprintf(path, sizeof(path), "assets/NPCS/Sprites/p%d2.png", patient_id);
    p->sprites[1] = IMG_LoadTexture(renderer, path);

    snprintf(path, sizeof(path), "assets/NPCS/Sprites/p%d3.png", patient_id);
    p->sprites[2] = IMG_LoadTexture(renderer, path);

    p->disease_count = 1;
    snprintf(p->diseases[0].name, sizeof(p->diseases[0].name), "%s", disease_names[rand_disease]);
    p->diseases[0].picture = NULL; 
    p->diseases[0].med_count = 1;
    snprintf(p->diseases[0].needed_meds[0], 32, "Pill_1");

    return p;
}

void patient_destroy(Patient *patient) {
    if (!patient) return;
    for (int i = 0; i < 3; i++) {
        if (patient->sprites[i]) SDL_DestroyTexture(patient->sprites[i]);
    }
    for (int i = 0; i < patient->disease_count; i++) {
        if (patient->diseases[i].picture) SDL_DestroyTexture(patient->diseases[i].picture);
    }
    free(patient);
}
