#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 

#include "shellmemory.h"
#include "shell.h"
#include "pcb.h"
#include "scheduler.h"
#include "interpreter.h"


int execute_n_instructions(struct PCB *pcb, int n) {
    char instruction[101];
    int errCode;

    while (n > 0) {
        if (pcb->PC >= pcb->numInstructions) {
            // Program has finished executing all instructions
            return 1; // Indicates that the program is done and should not be added back to the queue
        }

        // Calculate page number and offset
        int pageNumber = pcb->PC / FRAME_SIZE;
        int offset = pcb->PC % FRAME_SIZE;

        if (pageNumber < 0 || pageNumber >= pcb->numPages) {
            fprintf(stderr, "Error: Invalid page number %d for PCB %s.\n", pageNumber, pcb->pid);
            return -1;
        }

        // Get the frame number from the page table
        int frameNumber = pcb->pageTable[pageNumber];
        if (frameNumber == -1) {
            return -2; // Error code indicating page not loaded
        }

        // Move the frame to the head of the LRU list
        moveFrameToHead(frameNumber);

        if (frameNumber < 0 || frameNumber >= NUM_FRAMES) {
            fprintf(stderr, "Error: Invalid frame number %d for PCB %s.\n", frameNumber, pcb->pid);
            return -1;
        }

        // Get the instruction from physical memory
        char *line = processmemory[frameNumber][offset];
        if (line == NULL) {
            // No instruction to execute; program has ended
            pcb->PC = pcb->numInstructions; // Ensure PC reflects program end
            return 1; // Indicate that the program has finished execution
        }
        strcpy(instruction, line);

        // Execute the instruction
        errCode = parseInput(instruction);

        // Increment PC and decrement n
        pcb->PC++;
        n--;
    }

    return 0; // Indicate that the program is not yet finished
}






int execute_all_instructions(struct PCB *pcb) {
    char instruction[101];
    int errCode = 0;

    while (pcb->PC < pcb->numInstructions) {
        // Calculate page number and offset
        int pageNumber = pcb->PC / FRAME_SIZE;
        int offset = pcb->PC % FRAME_SIZE;

        // Get the frame number from the page table
        int frameNumber = pcb->pageTable[pageNumber];
        if (frameNumber == -1) {
            // Handle page not loaded error (should not happen in this assignment)
            return -1; // Error code indicating page not loaded
        }

        // Get the instruction from physical memory
        char *line = processmemory[frameNumber][offset];
        strcpy(instruction, line);

        // Execute the instruction
        errCode = parseInput(instruction);

        // Increment PC
        pcb->PC++;
    }

    return errCode;
}

// scheduler.c

void terminateProgram(struct PCB *pcb) {
    if (pcb == NULL) return;

    // Update the frames owned by this PCB
    for (int i = 0; i < NUM_FRAMES; i++) {
        if (frameTable[i].ownerPCB == pcb) {
            // Reset frame ownership
            frameTable[i].ownerPCB = NULL;
            frameTable[i].pageNumber = -1;
            // Do not remove frames from LRU list
            // frame remains in LRU list
        }
    }

    // Free the PCB fields
    free(pcb->pid);
    free(pcb->filename);
    if (pcb->pageTable != NULL) {
        free(pcb->pageTable);
    }
    free(pcb);
}
