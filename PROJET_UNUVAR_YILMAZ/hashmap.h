#ifndef HASHMAP_H
#define HASHMAP_H

#include <stdlib.h>

#define TABLE_SIZE 128
#define TOMBSTONE ((void*) -1)


typedef struct hashentry {
    char* key;     // Clé (chaîne de caractères)
    void* value;   // Valeur associée (pointeur générique)
} HashEntry;

//table de hachage
typedef struct hashmap {
    int size;          // Taille actuelle de la table (nombre d'éléments)
    HashEntry* table;  // Tableau d'entrées
} HashMap;

// Fonction de hachage simple
unsigned long simple_hash(const char* str);

// Crée et initialise une nouvelle table de hachage
HashMap* hashmap_create();

// Insère une paire clé-valeur dans la table de hachage
int hashmap_insert(HashMap* map, const char* key, void* value);

// Récupère la valeur associée à une clé
void* hashmap_get(HashMap* map, const char* key);

// Supprime une entrée de la table de hachage
int hashmap_remove(HashMap* map, const char* key);

// Libération de la table de hachage
void hashmap_destroy(HashMap* map);

#endif // HASHMAP_H