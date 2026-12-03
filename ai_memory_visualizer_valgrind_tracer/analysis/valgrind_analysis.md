Valgrind Analysis — AI Memory Visualizer and Valgrind Tracer
Procedure
The four supplied programs were checked individually using Valgrind with full leak checking, all leak kinds displayed, and origin tracking enabled:
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./programs/
I compared the diagnostic locations and allocation/free traces with the C source files and the stack/heap lifetimes described in Task 1's analysis/memory_maps.md. The findings below are based on the actual recorded runs, not predictions. The --track-origins=yes option helps identify the origins of uninitialized values; none were reported in these runs.
Summary
The stack_example program completed without invalid memory accesses or reported leaks. Valgrind showed 0 bytes in use at exit and an error summary of 0 errors from 0 contexts.
The heap_example program had one definitely lost allocation of 6 bytes, which was Alice's name buffer. Valgrind reported 6 bytes in one block at exit and 1 error from 1 context.
The aliasing_example program produced two invalid reads and one invalid write because it accessed memory after it had been freed. Valgrind reported 0 bytes in use at exit and 3 errors from 3 contexts.
The crash_example program attempted an invalid write through a NULL pointer and terminated with a segmentation fault (SIGSEGV). Valgrind reported 1,024 bytes in one block as still reachable and 1 error from 1 context.
Total: Five Valgrind-reported errors across the four executions. No use of uninitialized values was reported.
1. stack_example.c — Safe automatic-variable lifetimes
Observed output: Total heap usage: 1 alloc, 1 free, 1,024 bytes allocated; in use at exit: 0 bytes in 0 blocks; all heap blocks were freed; ERROR SUMMARY: 0 errors from 0 contexts.
main() calls walk_stack(0, 3). Each recursive walk_stack() invocation has its own local variables, including marker, depth, and max_depth. Each call to dump_frame() also has its own local_int, local_buf[16], and p_local.
p_local stores the address of local_int. The pointer is used while the corresponding local variable is alive. Each dump_frame() invocation returns before its local variables cease to exist, while the recursive walk_stack() calls maintain separate active stack frames until they unwind.
Classification: No detected invalid read, invalid write, uninitialized-value use, or memory leak. The one allocation/free pair in the Valgrind summary is consistent with standard-library output activity; the source contains no explicit malloc() call. A printed stack address is not itself a leak or evidence of a dangling-pointer access.
2. heap_example.c — Definitely lost memory from lost ownership
Observed output: Total heap usage: 5 allocs, 4 frees, 1,066 bytes allocated; in use at exit: 6 bytes in 1 block; definitely lost: 6 bytes in 1 block; ERROR SUMMARY: 1 error from 1 context.
Diagnostic source trace:
malloc() → person_new() (heap_example.c:21) → main() (heap_example.c:51).
Object: The separate six-byte heap allocation holding the NUL-terminated string "Alice" (five characters plus \0).
person_new() allocates a Person structure and a separate name buffer. These are two independent allocations. Freeing the structure does not automatically free the memory pointed to by its name member.
Lifetime/ownership mistake: person_free_partial(alice) releases Alice's Person structure by calling free(p), but does not first free p->name. Once the structure is released, the program loses access to the pointer referencing Alice's name. The six-byte allocation therefore becomes unreachable.
This is a definitely lost memory leak caused by lost ownership, not a use-after-free error. Bob's name and structure are freed separately and correctly.
Verification: The allocation trace leads to line 21, where the name buffer is allocated, and line 51, where Alice is created. The six-byte allocation matches "Alice" including its null terminator, not the Person structure. No invalid access or uninitialized-value warning appeared in this run.
3. aliasing_example.c — Invalid accesses through a dangling alias
Observed output: Total heap usage: 2 allocs, 2 frees, 1,044 bytes allocated; in use at exit: 0 bytes in 0 blocks; ERROR SUMMARY: 3 errors from 3 contexts.
make_numbers(5) allocates 20 bytes for five four-byte integers at line 12 and initializes the array elements.
In main(), a = make_numbers(n) receives the allocated block. Then b = a copies the same address. Both pointers therefore refer to one allocation; no second array is created.
free(a) at line 38 ends the allocation's lifetime. It does not set b to NULL. Consequently, subsequent accesses through b are invalid.
Valgrind reported three invalid memory accesses in this program. The first was an invalid read at line 42, where the program tried to read b[2] after the allocated memory had already been freed. The second was an invalid write at line 44, where it attempted to assign 1234 to b[3]. Finally, at line 45, the program tried to read b[3] again for output. All three errors happened because b was still pointing to the previously freed memory. Valgrind confirmed that these accesses were made inside the original 20-byte allocation, which had been released at line 38.
All three reports trace back to the allocation in make_numbers() at line 12 and the deallocation in main() at line 38.
These are three use-after-free accesses. Although the program printed reading b[2]=22 and wrote b[3]=1234, those outputs do not make the accesses valid. Accessing an allocation after its lifetime has ended is undefined behaviour.
There is no memory leak in this run because the allocation was freed. Correct deallocation and valid subsequent memory access are two different issues.
4. crash_example.c — NULL dereference and abnormal termination
Observed output: Invalid write of size 4 at main (crash_example.c:32); address 0x0 is not stack'd, malloc'd or recently free'd; process terminated with signal 11 (SIGSEGV); ERROR SUMMARY: 1 error from 1 context.
Object and cause: main() sets n = 0. The call to allocate_numbers(n) immediately returns NULL because the requested number of elements is not positive. Therefore, nums contains NULL after the function returns.
At line 32, nums[0] = 42 attempts to write an integer through a NULL pointer. No valid integer object exists at address 0x0. This is an invalid write caused by a NULL-pointer dereference, not a use-after-free or an uninitialized-pointer access.
Heap interpretation: Valgrind also reported 1,024 bytes in one block as still reachable, with zero bytes definitely lost.
The allocation trace points into _IO_file_doallocate, reached through the standard-library puts() call at line 27. This is a C-library output buffer, not the integer array requested by the program.
The crash interrupted normal program termination. The classification still reachable means a pointer to the allocation remained available at exit; it is not equivalent to definitely lost memory. Since n = 0, allocate_numbers() did not allocate an integer array.
The invalid write at line 32 caused the segmentation fault before the later statements could execute. The terminal also independently displayed Segmentation fault.
5. AI interpretation reviewed and corrected
Incorrect interpretation reviewed: The 1,024 bytes reported by Valgrind in crash_example represent a definite memory leak because the program did not call free(nums).
Correction: The recorded Valgrind output shows that definitely lost memory was 0 bytes, while 1,024 bytes were classified as still reachable. The allocation trace points to _IO_file_doallocate, reached through puts(), which means the allocation belongs to C-library output buffering rather than the integer array.
Since n = 0, the integer-array allocation is never performed and nums is NULL. The primary source-code defect is the invalid write at line 32.
The original interpretation incorrectly attributed a library buffer to the application's integer allocation and confused still reachable memory with definitely lost memory.
A second misconception checked against aliasing_example: An interpretation that b[2] is valid because the program printed 22 is incorrect. Valgrind explicitly reports an invalid read at line 42, involving a 20-byte allocation that had already been freed at line 38. Output that appears correct does not establish a valid memory lifetime.
6. Conclusion
The four executions demonstrate different memory-lifetime situations.
In stack_example, local variables are accessed during their valid stack lifetimes, with no detected errors. In heap_example, a separately allocated structure member becomes unreachable because its allocation is not freed before the owning structure is released. In aliasing_example, two pointers reference the same heap allocation, and subsequent accesses through one pointer occur after the allocation has been freed. Finally, in crash_example, a write through NULL occurs because the requested zero-length allocation returns NULL.
The Valgrind warning types, source locations, allocation traces, and leak classifications were compared against the supplied C source files and the Task 1 memory-map analysis.
No program changes were required for this task because the objective was to understand and document memory behaviour rather than repair the programs.

