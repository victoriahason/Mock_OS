#include <stdbool.h>

bool is_empty();
void add_tail(struct PCB *pcb);
void add_head(struct PCB *pcb);
struct PCB *queue_contains_program(char *programname);
void sort_queue_small_to_large();
struct PCB *pop_head();
bool should_swap(struct PCB *node);
bool should_swap_score(struct PCB *node);
void sort_queue_score();
void execute_aging();

// to add: pop shortest job length, etc 
