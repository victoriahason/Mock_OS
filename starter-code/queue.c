#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <stdbool.h>

#include "shellmemory.h"
#include "shell.h"
#include "pcb.h"
#include "scheduler.h"
#include "interpreter.h"

struct PCB *head = NULL;

bool is_empty(){
    return head == NULL;
}

void add_tail(struct PCB *pcb)
{   
    if(head == NULL){ //if the queue is empty, make the pcb the head
        head = pcb;
        pcb->next = NULL;
    }
    else{
        struct PCB *cur = head; //start at the head
        while(cur->next!=NULL) { //traverse until the last one
            cur = cur->next;
        }
        cur->next = pcb; 
        cur->next->next = NULL; //need this because, even though a pcbs default next is null, if you are re-adding something to the queue (like in round robin) it could be not null anymore
    }
}

struct PCB *queue_contains_program(char *programname)
{   
    if(head == NULL){ //if the queue is empty, make the pcb the head
        return NULL;
    }
    else{
        struct PCB *cur = head; //start at the head
        while(cur != NULL) { //traverse until the last one
            if (strcmp((cur -> pid), programname) == 0){
                return cur;
            }
            cur = cur->next;
        }
        return NULL;
    }
}

void add_head(struct PCB *pcb)
{   
    if(head == NULL){ //if the queue is empty, make the pcb the head
        head = pcb;
        pcb->next = NULL;
    }
    else{
        pcb->next = head;
        head = pcb;
    }
}

struct PCB *pop_head(){
    struct PCB *tmp = head;
    if(head!=NULL) head = head->next;
    return tmp;
}

//this function swaps a node with the one that appears next in the queue
void swap_with_next(struct PCB *target) {
    // Ensure the target and its next node are not NULL
    if (target == NULL || target->next == NULL) {
        return; // Invalid case, but we assume valid input as per your constraints
    }

    struct PCB *nextNode = target->next;
    struct PCB *nextNextNode = nextNode->next;

    // If target is head, adjust head
    if (head == target) {
        head = nextNode; // Update head to be nextNode
    } else {
        // Find the previous node
        struct PCB *prev = head;
        while (prev->next != target) {
            prev = prev->next;
        }
        // Adjust the previous node's next to point to nextNode
        prev->next = nextNode;
    }

    // Perform the swap
    target->next = nextNextNode; // Link target to the node after next
    nextNode->next = target;      // Link next node back to target
}

bool should_swap(struct PCB *node){ //checks if the length of a node is larger than the one next (node -> next)
    if (node -> next == NULL) return false;
    else return ((node -> numInstructions) > (node -> next -> numInstructions));
}


void sort_queue_small_to_large(){ //Using Bubble sort
    if(head==NULL) return ;
    //bubble sort
    struct PCB *cur = head;
    bool sorted = false;
    while(!sorted){
        sorted = true;
        while(cur->next!=NULL){ //if you need to swap, you do
            if(should_swap(cur)){
                swap_with_next(cur);
                sorted = false;
            }
            else{
                cur=cur->next;
            }
        }
    }
}

bool should_swap_score(struct PCB *node){ //checks if the length of a node is larger than the one next (node -> next)
    if (node -> next == NULL) return false;
    else return ((node -> score) > (node -> next -> score));
}

void sort_queue_score() {  // Using Bubble Sort
    if (head == NULL) return; // If the queue is empty, nothing to sort

    bool sorted = false;

    while (!sorted) {
        sorted = true;
        struct PCB *cur = head;

        while (cur->next != NULL) {  // Traverse through the list
            if (should_swap_score(cur)) {
                swap_with_next(cur);  // Swap current with the next node
                sorted = false;       // If a swap is made, sorting is not done yet
            } else {
                cur = cur->next;  // Only move forward if no swap is made
            }
        }
    }
}





void execute_aging() {
    sort_queue_score();  // Sort the ready queue by job score initially
    struct PCB *curr = pop_head();  // Get the first process from the queue

    while (curr != NULL) {  // Continue while there are PCBs in the queue
        // Execute 1 instruction for the current process (time slice = 1)
        int errorcode = execute_n_instructions(curr, 1);

        if (errorcode == 1){
            sort_queue_score();
            curr = pop_head();
        }
else{
        // Age the jobs in the queue, except the current running job
        struct PCB *temp = head;  // Start with the head of the queue
        while (temp != NULL) {  // Loop through the queue
            if (temp->score > 0) {  // Skip the current job and decrement score
                temp->score--;  // Decrement the job score by 1
            }
            temp = temp->next;  // Move to the next PCB in the queue
        }


        // Check if the current process is done
        if (errorcode == 0) {
            // Current process still has more instructions
            add_head(curr);  // Add it back to the front of the queue
        }

        // Re-sort the queue based on the updated job scores
        sort_queue_score();

        // Get the next process to run (which could be the same or a different one)
        curr = pop_head();
    }
    }
}
