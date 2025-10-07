#include "memory.h"
#include <stdio.h>
#include <string.h>

#ifndef _POSIX_C_SOURCE
char *strdup(const char *s);  // Declare strdup manually if needed
#endif

int main() {
    MemoryHandler* handler = memory_init(1024); // Crée un segment libre [0,1024]

    // Crée des segments occupés pour réduire l'espace libre
    create_segment(handler, "A", 0, 100);   // DS[0–99]
    create_segment(handler, "B", 200, 300); // DS[200–499]
    create_segment(handler, "C", 800, 100); // DS[800–899]

    // On libère "B" pour créer un trou [200, 300]
    remove_segment(handler, "B");

    printf("First Fit (taille 50) -> adresse = %d\n", find_free_address_strategy(handler, 50, 0));
    printf("Best Fit  (taille 50) -> adresse = %d\n", find_free_address_strategy(handler, 50, 1));
    printf("Worst Fit (taille 50) -> adresse = %d\n", find_free_address_strategy(handler, 50, 2));

    return 0;
}
