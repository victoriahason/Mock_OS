
#define FRAME_SIZE 3


struct PCB {
    char *pid;                    // Process ID
    char *filename;               // Filename of the program
    int *pageTable;               // Page table mapping logical pages to physical frames
    int numPages;                 // Total number of pages in the program
    int numInstructions;          // Total number of instructions in the program
    int PC;                       // Program Counter (instruction index)
    struct PCB *next;             // Pointer for the ready queue linked list
    int score;                    // For scheduling purposes
};


struct PCB* createPCB(char *pid, char *filename, int numPages, int numInstructions, int *pageTable);