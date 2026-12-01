#include <stdio.h>
#include "lists.h"

/**
 * print_list - Prints all elements of a linked list
 * @h: Pointer to the first node
 *
 * Return: Number of nodes
 */
size_t print_list(const list_t *h)
{
    size_t count;
    const list_t *current;

    count = 0;
    current = h;

    while (current != NULL)
    {
        if (current->str == NULL)
        {
            printf("[0] (nil)\n");
        }
        else
        {
            printf("[%u] %s\n", current->len, current->str);
        }

        count++;
        current = current->next;
    }

    return (count);
}
