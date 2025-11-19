#include "pcb.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 

struct PCB* createPCB(char *pid, char *filename, int numPages, int numInstructions, int *pageTable) {
    if (pid == NULL || pageTable == NULL) {
        fprintf(stderr, "Error: Invalid parameters to createPCB.\n");
        return NULL;
    }

    // Allocate memory for PCB
    struct PCB* pcb = (struct PCB*)malloc(sizeof(struct PCB));
    if (pcb == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for PCB %s.\n", pid);
        return NULL;
    }

    // Initialize PCB members
    pcb->pid = strdup(pid); // Duplicate the PID string
    if (pcb->pid == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for PCB pid.\n");
        free(pcb);
        return NULL;
    }

    pcb->filename = strdup(filename); // Duplicate the filename
    if (pcb->filename == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for PCB filename.\n");
        free(pcb->pid);
        free(pcb);
        return NULL;
    }

    pcb->numPages = numPages;
    pcb->numInstructions = numInstructions;
    pcb->PC = 0; // Start executing from the first instruction

    // Allocate memory for the page table within PCB
    pcb->pageTable = malloc(sizeof(int) * numPages);
    if (pcb->pageTable == NULL) {
        fprintf(stderr, "Error: Memory allocation failed for PCB's page table.\n");
        free(pcb->pid);
        free(pcb);
        return NULL;
    }

    // Copy the page table data
    memcpy(pcb->pageTable, pageTable, sizeof(int) * numPages);

    pcb->next = NULL; 
    pcb->score = numInstructions; 

    return pcb;
}

