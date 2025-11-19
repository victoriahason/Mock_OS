#ifndef FRAMESIZE
#define FRAMESIZE 30 // Default frame store size in lines
#endif

#ifndef VARMEMSIZE
#define VARMEMSIZE 100 // Default variable store size
#endif

#define FRAME_SIZE 3
#define NUM_FRAMES (FRAMESIZE / FRAME_SIZE) 








// Declare processmemory as a 2D array of pointers to char
extern char *processmemory[NUM_FRAMES][FRAME_SIZE];

// Declare frameTable as it own struct
struct Frame {
    int frameNumber;            // Index of the frame in frameTable
    int isOccupied;             // 0: free, 1: occupied
    struct PCB *ownerPCB;       // Pointer to the PCB that owns this frame
    int pageNumber;             // Page number within the owner's program
    struct Frame *prev;         // Previous frame in the LRU list
    struct Frame *next;         // Next frame in the LRU list
};


extern struct Frame frameTable[NUM_FRAMES];
extern struct Frame *lru_head; // Most Recently Used
extern struct Frame *lru_tail; // Least Recently Used



void mem_init();
char *mem_get_value(char *var);
void mem_set_value(char *var, char *value);
void loadProgram(char *filename);
void printShellMemory();
void processs_mem_init();
void initFrameTable();
void initProcessMemory();
void handlePageFault(struct PCB *pcb);
int findFreeFrame();
void loadPage(struct PCB *pcb, int pageNumber, int isPageFault);
void loadPageIntoFrame(char *filename, int pageNumber, int frameNumber);
int evictLRUFrame(int isPageFault);
void moveFrameToHead(int frameNumber);