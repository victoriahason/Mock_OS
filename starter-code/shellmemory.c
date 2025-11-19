// shellmemory.c

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "shellmemory.h"
#include "pcb.h"
#include "scheduler.h"
#include "shell.h"
#include "interpreter.h"
#include "queue.h"

struct Frame *lru_head = NULL; // Most Recently Used
struct Frame *lru_tail = NULL; // Least Recently Used



// Shell variable storage
struct memory_struct {
    char *var;
    char *value;
};

struct memory_struct shellmemory[VARMEMSIZE];

// Process memory and frame table
char *processmemory[NUM_FRAMES][FRAME_SIZE]; // 2D array representing frames and their lines
struct Frame frameTable[NUM_FRAMES];

//This function initializes the processmemory array, setting all frames to NULL. 
//This ensures that all frames start as empty, ready to hold data when needed.

void initProcessMemory() {
    for (int i = 0; i < NUM_FRAMES; i++) {
        for (int j = 0; j < FRAME_SIZE; j++) {
            processmemory[i][j] = NULL;
        }
    }
}

//This function initializes the frameTable by setting each frame's metadata: the frame number, 
//whether it’s occupied, its owner, and its page number. 
//The LRU list is also initialized as empty (lru_head = NULL and lru_tail = NULL).

void initFrameTable() {
    for (int i = 0; i < NUM_FRAMES; i++) {
        frameTable[i].frameNumber = i;
        frameTable[i].isOccupied = 0;
        frameTable[i].ownerPCB = NULL;
        frameTable[i].pageNumber = -1;
        frameTable[i].prev = NULL;
        frameTable[i].next = NULL;
    }
    lru_head = NULL;
    lru_tail = NULL;
}

//This function searches through the frameTable and returns the index of the 
//first free frame (where isOccupied == 0). If no free frames are found, it returns -1. 
//This is useful when trying to load a page into memory.


int findFreeFrame() {
    for (int i = 0; i < NUM_FRAMES; i++) {
        if (frameTable[i].isOccupied == 0) {
            return i;
        }
    }
    return -1; // No free frame found
}

//This function is responsible for loading a page into memory. It first checks if there is a free frame 
//using findFreeFrame(). If no frame is free, it calls evictLRUFrame() to evict the least recently used frame. 
//If a free frame is found and it's a page fault, it prints a message. After that, the page is loaded into memory 
//using loadPageIntoFrame(), the PCB’s page table is updated, and the frame is moved to the head of the LRU 
//list to mark it as the most recently used.

void loadPage(struct PCB *pcb, int pageNumber, int isPageFault) {
    int frameNumber = findFreeFrame();
    if (frameNumber == -1) {
        // No free frame, need to evict
        frameNumber = evictLRUFrame(isPageFault); // isPageFault will be 1 here
    } else {
        if (isPageFault) {
            // Page fault with free frame available
            printf("Page fault!\n");
        }
    }

    // Load the required page into frameNumber
    loadPageIntoFrame(pcb->filename, pageNumber, frameNumber);

    // Update the PCB's page table
    pcb->pageTable[pageNumber] = frameNumber;

    // Update the frame table
    frameTable[frameNumber].isOccupied = 1;
    frameTable[frameNumber].ownerPCB = pcb;
    frameTable[frameNumber].pageNumber = pageNumber;

    // Move frame to the head of the LRU list
    moveFrameToHead(frameNumber);
}


void loadProgram(char *filename) {
    // Open the program file
    FILE *p = fopen(filename, "rt");
    if (p == NULL) {
        badcommandFileDoesNotExist();
        return;
    }

    int instructionCount = 0;
    char line[MAX_USER_INPUT];
    char *lines[1000]; // Temporary array to hold the lines

    // Read all lines from the file
    while (fgets(line, MAX_USER_INPUT - 1, p) != NULL) {
        lines[instructionCount] = strdup(line);
        if (lines[instructionCount] == NULL) {
            fprintf(stderr, "Error: Memory allocation failed for instruction.\n");
            // Free previously allocated memory
            for (int i = 0; i < instructionCount; i++) {
                free(lines[i]);
            }
            fclose(p);
            return;
        }
        instructionCount++;
    }

    fclose(p); // Close the file after reading

    // Calculate the number of pages
    int numPages = (instructionCount + FRAME_SIZE - 1) / FRAME_SIZE;

    // Allocate memory for the page table
    int *pageTable = malloc(sizeof(int) * numPages);
    if (pageTable == NULL) {
        fprintf(stderr, "Error: Failed to allocate memory for page table.\n");
        // Free lines
        for (int i = 0; i < instructionCount; i++) {
            free(lines[i]);
        }
        return;
    }

    // Initialize the page table entries to -1
    for (int i = 0; i < numPages; i++) {
        pageTable[i] = -1; // -1 indicates that the page is not loaded
    }

    // Create the PCB
    struct PCB *pcbnode = createPCB(filename, filename, numPages, instructionCount, pageTable);
    if (pcbnode == NULL) {
        fprintf(stderr, "Failed to create PCB for program %s.\n", filename);
        // Free lines and pageTable
        for (int i = 0; i < instructionCount; i++) {
            free(lines[i]);
        }
        free(pageTable);
        return;
    }

    // Determine how many pages to load initially (first 2 pages or all if less)
    int pagesToLoad = (numPages > 2) ? 2 : numPages;

    // Load the initial pages without printing page fault messages
    for (int pageNum = 0; pageNum < pagesToLoad; pageNum++) {
        loadPage(pcbnode, pageNum, 0);
    }

    // Add PCB to the ready queue
    add_tail(pcbnode);

    // Free temporary storage (lines array)
    for (int i = 0; i < instructionCount; i++) {
        free(lines[i]);
    }

    // The PCB now owns pageTable; do not free it here
}

void loadPageIntoFrame(char *filename, int pageNumber, int frameNumber) {
    FILE *file = fopen(filename, "rt");
    if (file == NULL) {
        fprintf(stderr, "Error: Cannot open file %s to load page.\n", filename);
        return;
    }

    // Seek to the start of the page
    int lineToSeek = pageNumber * FRAME_SIZE;
    char line[MAX_USER_INPUT];
    int currentLine = 0;

    // Skip lines until the desired page
    while (currentLine < lineToSeek && fgets(line, sizeof(line), file) != NULL) {
        currentLine++;
    }

    // Read lines into the frame
    for (int offset = 0; offset < FRAME_SIZE; offset++) {
        if (fgets(line, sizeof(line), file) != NULL) {
            processmemory[frameNumber][offset] = strdup(line);
        } else {
            processmemory[frameNumber][offset] = NULL;
        }
    }

    fclose(file);
}

//This function handles the eviction of the least recently used frame. 
//If there is no available frame, it selects the frame at the tail of the LRU list (the least recently used). 
//The page's content is printed (if it's a page fault), and then the victim frame's metadata is updated and cleared. 
//This ensures that memory is freed, and the frame table reflects the eviction.



int evictLRUFrame(int isPageFault) {
    if (lru_tail == NULL) {
        fprintf(stderr, "Error: No frames to evict.\n");
        exit(1);
    }

    // Identify the victim frame (least recently used)
    struct Frame *victim = lru_tail;
    int victimFrame = victim->frameNumber;

    // Remove victim frame from the LRU list
    if (victim->prev != NULL) {
        victim->prev->next = NULL;
        lru_tail = victim->prev;
    } else {
        // Only one frame in the list
        lru_head = NULL;
        lru_tail = NULL;
    }

    // If it's a page fault and a frame is being evicted, print the victim page contents
    if (isPageFault) {
        printf("Page fault! Victim page contents:\n\n");
        for (int i = 0; i < FRAME_SIZE; i++) {
            if (processmemory[victimFrame][i] != NULL) {
                printf("%s", processmemory[victimFrame][i]);
                free(processmemory[victimFrame][i]);
                processmemory[victimFrame][i] = NULL;
            }
        }
        printf("\nEnd of victim page contents.\n");
    } else {
        // Initial loading; do not print victim page contents
        for (int i = 0; i < FRAME_SIZE; i++) {
            if (processmemory[victimFrame][i] != NULL) {
                free(processmemory[victimFrame][i]);
                processmemory[victimFrame][i] = NULL;
            }
        }
    }

    // Update the victim's page table to indicate that its page is no longer in memory
    if (victim->ownerPCB != NULL && victim->pageNumber >= 0) {
        victim->ownerPCB->pageTable[victim->pageNumber] = -1;
    }

    // Reset the victim frame's metadata
    victim->isOccupied = 0;
    victim->ownerPCB = NULL;
    victim->pageNumber = -1;
    victim->prev = NULL;
    victim->next = NULL;

    return victimFrame;
}



//This function is called when a page fault occurs (when the program attempts to access a page that is not currently in memory). 
//it calculates which page is being accessed and then loads it into memory. 
//The flag isPageFault is set to 1, indicating that the page fault has occurred and messages should be printed.


void handlePageFault(struct PCB *pcb) {
    int pageNumber = pcb->PC / FRAME_SIZE;
    loadPage(pcb, pageNumber, 1); // isPageFault = 1 to print messages
}





// Shell memory functions

void mem_init(){
    int i;
    for (i = 0; i < VARMEMSIZE; i++) {		
        shellmemory[i].var   = "none";
        shellmemory[i].value = "none";
    }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) {
    int i;

    for (i = 0; i < VARMEMSIZE; i++) {
        if (strcmp(shellmemory[i].var, var_in) == 0) {
            shellmemory[i].value = strdup(value_in);
            return;
        } 
    }

    //Value does not exist, need to find a free spot.
    for (i = 0; i < VARMEMSIZE; i++) {
        if (strcmp(shellmemory[i].var, "none") == 0) {
            shellmemory[i].var   = strdup(var_in);
            shellmemory[i].value = strdup(value_in);
            return;
        } 
    }

    return;
}

//get value based on input key
char *mem_get_value(char *var_in) {
    int i;

    for (i = 0; i < VARMEMSIZE; i++) {
        if (strcmp(shellmemory[i].var, var_in) == 0){
            return strdup(shellmemory[i].value);
        } 
    }
    return NULL;
}


void moveFrameToHead(int frameNumber) {
    struct Frame *frame = &frameTable[frameNumber];

    // If frame is already at the head, no need to move
    if (lru_head == frame) {
        return;
    }

    // Remove frame from its current position
    if (frame->prev != NULL) {
        frame->prev->next = frame->next;
    }
    if (frame->next != NULL) {
        frame->next->prev = frame->prev;
    }

    // Update tail if needed
    if (lru_tail == frame) {
        lru_tail = frame->prev;
    }

    // Insert frame at the head
    frame->prev = NULL;
    frame->next = lru_head;
    if (lru_head != NULL) {
        lru_head->prev = frame;
    }
    lru_head = frame;

    // If the list was empty, set tail
    if (lru_tail == NULL) {
        lru_tail = frame;
    }
}
