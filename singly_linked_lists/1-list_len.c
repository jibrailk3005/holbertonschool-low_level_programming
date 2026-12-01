
#include "lists.h"

/**
 * list_len - Returns the number of elements in a linked list
 * @h: Pointer to the first node
 *
 * Return: Number of nodes
 */
size_t list_len(const list_t *h)
{
	size_t count;
	const list_t *current;

	count = 0;
	current = h;

	while (current != NULL)
	{
		count++;
		current = current->next;
	}

	return (count);
}

