// What the start freed goes back to the system (memory.c). For the loop, on its thread.
#ifndef VUI_MEMORY_H
#define VUI_MEMORY_H

// Before the loop waits `wait` ms (-1: until something comes): how long it shall wait at most.
int memory_wait(int wait);
// And after it: whether nothing came in all that time, `waited` being what `memory_wait` gave.
void memory_waited(int nothing, int waited);

#endif
