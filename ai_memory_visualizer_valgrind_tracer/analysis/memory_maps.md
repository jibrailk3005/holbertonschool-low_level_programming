
Stack, Heap, Pointers and Memory Management in C
1. Introduction
The purpose of this project was to understand how memory works in C by analysing four programs: stack_example.c, heap_example.c, aliasing_example.c and crash_example.c.
I focused on how variables are stored, how pointers refer to memory addresses, how dynamic memory is allocated and released, and what can happen when memory is used incorrectly.
The analysis helped me understand the difference between stack and heap memory and why managing pointers correctly is important in C.
2. Stack Example
The stack_example.c program demonstrates how function calls use stack memory through recursion.
The walk_stack() function calls itself until it reaches depth 3. Each call has its own local variables and its own marker.
At the deepest point, four walk_stack() calls are active at the same time. The first call has depth 0 and marker 0. The second call has depth 1 and marker 10. The third call has depth 2 and marker 20. The fourth call has depth 3 and marker 30.
Each function call has its own memory for its local variables.
The dump_frame() function also creates local variables, including local_int, local_buf and p_local. The pointer p_local stores the address of local_int.
The program prints the same addresses for the entry and exit calls at each depth. This happens because the earlier dump_frame() call has already returned, allowing its stack memory to be reused by a later call. They are separate function calls, not the same active variables.
Main finding: Stack memory is used for local variables and function calls. Each recursive call has its own stack frame, and its local variables stop existing when the function returns.
3. Heap Example
The heap_example.c program demonstrates dynamic memory allocation using malloc() and memory release using free().
The program creates two Person structures: Alice and Bob. Each Person has a pointer to a separately allocated name.
Each person therefore requires two allocations: one allocation for the Person structure and another allocation for the name. This means the program makes four successful allocations in total.
For Alice, the program allocates memory for her Person structure and a separate memory block for her name. The same process happens for Bob. All four allocations are stored in heap memory.
The person_new() function allocates the structure and then allocates enough memory for the name, including the null terminator.
Memory release
Bob's name is released first, followed by Bob's structure. Both allocations are properly freed.
For Alice, the program calls person_free_partial(). This function only frees the Person structure. It does not free the separately allocated name.
As a result, Alice's name remains allocated but can no longer be accessed through the freed structure. This creates a memory leak.
Main finding: Calling free() on a structure does not automatically free the memory allocated for its pointer members. Each allocation must be released separately.
4. Aliasing Example
The aliasing_example.c program demonstrates pointer aliasing and use-after-free.
The make_numbers() function dynamically allocates an array of five integers and fills it with the values 0, 11, 22, 33 and 44.
The returned address is stored in pointer a. The program then assigns:
b = a;
Both pointers now refer to the same allocated array. No second allocation is created.
Before the memory is released, both pointers can access the same values.
The program then calls:
free(a);
This releases the allocated array. However, it does not automatically update pointer b or make it safe to use.
The program subsequently reads and writes through b. These operations access memory after it has been freed, resulting in undefined behaviour.
In my execution, the program printed a value when reading b[2] and continued after the write. This does not mean the operation was safe. The result is not reliable because the memory had already been released.
Main finding: Two pointers can refer to the same memory allocation. Freeing the allocation through one pointer does not make the other pointer safe. Accessing released memory causes undefined behaviour.
5. Crash Example
The crash_example.c program demonstrates what happens when a NULL pointer is dereferenced.
The program starts with:
int n = 0;
The allocate_numbers() function checks whether n is less than or equal to zero. Since this condition is true, the function immediately returns NULL.
No integer-array memory is allocated.
The returned value is stored in nums, which is therefore a NULL pointer.
The program then attempts:
nums[0] = 42;
This tries to write to memory through a NULL pointer.
During my execution, the program terminated with a segmentation fault. It did not reach the following print statement or the free() call.
Main finding: A NULL pointer does not refer to a valid object that can be accessed. Dereferencing it causes undefined behaviour and can result in a segmentation fault.
6. AI Explanation Error and Correction
During the review of these programs, I focused on correcting explanations that could lead to misunderstandings about memory management.
One important correction concerns the free() function.
Freeing a structure does not automatically release other memory allocations referenced by its pointer members. In the heap example, freeing Alice's Person structure does not free Alice's name.
Another important correction concerns pointer aliasing. When two pointers refer to the same allocation, freeing memory through one pointer does not automatically set the other pointer to NULL.
These corrections helped me understand that pointers and the memory they refer to are two different things.
7. Overall Lessons Learned
The four programs demonstrate different aspects of memory management in C.
The stack_example program demonstrates stack memory, where each function call has its own local variables.
The heap_example program demonstrates dynamic allocation, showing that every successful allocation must be released correctly.
The aliasing_example program demonstrates shared pointers, where multiple pointers can refer to the same memory allocation.
The crash_example program demonstrates NULL pointers and why a NULL pointer must not be dereferenced.
The most important lessons I learned are:
* Stack memory is used for local variables and function calls.
* Heap memory is allocated dynamically using malloc().
* A pointer stores a memory address; it is not the allocated memory itself.
* Returning from a function does not automatically release dynamically allocated memory.
* Every successful allocation needs appropriate memory management.
* Freeing a pointer does not automatically free other allocations.
* Accessing memory after it has been freed is undefined behaviour.
* A program can continue running even when it contains memory errors.
8. Conclusion
This project helped me understand how C manages memory and why pointers require careful handling.
Before analysing these examples, I mainly understood pointers as variables that store addresses. By studying the four programs, I gained a better understanding of how those addresses relate to actual memory, how function calls use the stack, and how dynamically allocated memory remains available until it is released.
The most important lesson is that managing memory in C requires understanding both the pointer and the lifetime of the memory it refers to. A program may appear to work even when it contains memory errors, so understanding the underlying memory behaviour is essential.
