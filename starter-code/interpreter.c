//#define DEBUG 1

#ifdef DEBUG
#define debug(...) fprintf(stderr, __VA_ARGS__)
#else
#define debug(...)
// NDEBUG disables asserts
#define NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h> 
#include <ctype.h> // tolower, isdigit
#include <dirent.h> // scandir
#include <unistd.h> // chdir
#include <sys/stat.h> // mkdir
// for extra challenge:
#include <sys/types.h> // pid_t
#include <sys/wait.h> // waitpid

#include "shellmemory.h"
#include "shell.h"
#include "pcb.h"
#include "interpreter.h"
#include "scheduler.h"
#include "queue.h"


#define MAX_ARGS_SIZE 7
#define MAX_PROGRAMS 3


int badcommand() {
    printf("Unknown Command\n");
    return 1;
}

int badcommandTooLong() {
    printf("Bad command: Too many tokens\n");
    return 2;
}

// For run command only
int badcommandFileDoesNotExist() {
    printf("Bad command: File not found\n");
    return 3;
}

int badcommandMkdir() {
    printf("Bad command: my_mkdir\n");
    return 4;
}

int badcommandCd() {
    printf("Bad command: my_cd\n");
    return 5;
}

int help();
int quit();
int set(char *var, char *value[], int value_size);
int print(char *var);
int echo(char *tok);
int ls();
int my_mkdir(char *name);
int touch(char *path);
int cd(char *path);
int run(char *script);
int exec(char *programs[], char *policy, int numprograms, bool background, bool mt);

// Interpret commands and their arguments
int interpreter(char *command_args[], int args_size) {
    int i;

    // these bits of debug output were very helpful for debugging
    // the changes we made to the parser!
    debug("#args: %d\n", args_size);
#ifdef DEBUG
    for (size_t i = 0; i < args_size; ++i) {
        debug("  %ld: %s\n", i, command_args[i]);
    }
#endif

    if (args_size < 1) { 
        // this is only even possible because the spec says we shouldn't
        // just ignore blank lines. In a real implementation,
        // we would ignore them. (see parseInput in shell.c)
        return badcommandCd();
    }
    if (args_size > MAX_ARGS_SIZE) { // this is totally possible though
        return badcommandTooLong();
    }

    for (i = 0; i < args_size; i++) { // terminate args at newlines
        command_args[i][strcspn(command_args[i], "\r\n")] = 0;
    }

    if (strcmp(command_args[0], "help") == 0){
        //help
        if (args_size != 1) return badcommand();
        return help();
    
    } else if (strcmp(command_args[0], "quit") == 0) {
        //quit
        if (args_size != 1) return badcommand();
        return quit();

    } else if (strcmp(command_args[0], "set") == 0) {
        //set
        if (args_size < 3) return badcommand();
        if (args_size > 7) return badcommand();	
        return set(command_args[1], &command_args[2], args_size-2);
    
    } else if (strcmp(command_args[0], "print") == 0) {
        if (args_size != 2) return badcommand();
        return print(command_args[1]);

    } else if (strcmp(command_args[0], "echo") == 0) {
        if (args_size != 2) return badcommand();
        return echo(command_args[1]);

    } else if (strcmp(command_args[0], "my_ls") == 0) {
        if (args_size != 1) return badcommand();
        return ls();

    } else if (strcmp(command_args[0], "my_mkdir") == 0) {
        if (args_size != 2) return badcommand();
        return my_mkdir(command_args[1]);

    } else if (strcmp(command_args[0], "my_touch") == 0) {
        if (args_size != 2) return badcommand();
        return touch(command_args[1]);

    } else if (strcmp(command_args[0], "my_cd") == 0) {
        if (args_size != 2) return badcommand();
        return cd(command_args[1]);

    } else if (strcmp(command_args[0], "run") == 0) {
        if (args_size != 2) return badcommand();
        return run(command_args[1]);

    } else if (strcmp(command_args[0], "exec") == 0) {
        if (strcmp(command_args[args_size-1], "#") == 0 ){ // if # is the last thing 
            if (args_size == 4) return exec(&command_args[1], command_args[2], 1, true, false);
            else if (args_size == 5) return exec(&command_args[1], command_args[3], 2, true, false);
            else if (args_size == 6) return exec(&command_args[1], command_args[4], 3, true, false);
            else return badcommand();
        } else {
            //here, & is used in the same way as in set, to provide the address for the first component in the array of processes to run
            if (args_size == 3) return exec(&command_args[1], command_args[2], 1, false, false);
            else if (args_size == 4) return exec(&command_args[1], command_args[3], 2, false, false);
            else if (args_size == 5) return exec(&command_args[1], command_args[4], 3, false, false);
            else return badcommand(); 
        }
    }

    else return badcommand();
}

int help() {

    // note the literal tab characters here for alignment
    char help_string[] = "COMMAND			DESCRIPTION\n \
help			Displays all the commands\n \
quit			Exits / terminates the shell with “Bye!”\n \
set VAR STRING		Assigns a value to shell memory\n \
print VAR		Displays the STRING assigned to VAR\n \
run SCRIPT.TXT		Executes the file SCRIPT.TXT\n ";
    printf("%s\n", help_string);
    return 0;
}

int quit() {
    printf("Bye!\n");
    exit(0);
}

int set(char *var, char *value[], int value_size) {
    // precondition: value_size in [1,5]
    char buffer[MAX_USER_INPUT];
    char *space = " ";

    strcpy(buffer, value[0]);
    for (size_t i = 1; i < value_size; i++) {
        strcat(buffer, space);
        strcat(buffer, value[i]);
    }

    mem_set_value(var, buffer);

    return 0;
}

int print(char *var) {
    char *value = mem_get_value(var);
    if (value) {
        printf("%s\n", value); 
        free(value);
    } else {
        printf("Variable does not exist\n");
    }
    return 0;
}

int echo(char *tok) {
    int must_free = 0;
    // is it a var?
    if (tok[0] == '$') {
        tok++; // advance pointer, so that tok is now the stuff after '$'
        tok = mem_get_value(tok);
        if (tok == NULL) {
            tok = ""; // must use empty string, can't pass NULL to printf
        } else {
            must_free = 1;
        }
    }

    printf("%s\n", tok);

    // memory management technically optional for this assignment
    if (must_free) free(tok);

    return 0;
}

int ls_filter(const struct dirent *d) {
    if (d->d_name[0] == '.') return 0;
    return 1;
}

int ls_compare_char(char a, char b) {
    // if both are digits, compare them
    if (isdigit(a) && isdigit(b)) {
        return a - b;
    }
    // if only a is a digit, then b isn't, so a wins.
    if (isdigit(a)) {
        return -1;
    }
 
    // lowercase both letters so we can compare their alphabetic position.
    char lower_a = tolower(a), lower_b = tolower(b);
    if (lower_a == lower_b) {
        return a - b;
    }

    // Otherwise, compare their alphabetic position by comparing
    // them at a known case.
    return lower_a - lower_b;
}

int ls_compare_str(const char *a, const char *b) {
    while (*a != '\0') {
        int d = ls_compare_char(*a, *b);
        if (d != 0) return d;
        a++, b++;
    }
    return ls_compare_char(*a, *b);
}

int ls_compare(const struct dirent **a, const struct dirent **b) {
    return ls_compare_str((*a)->d_name, (*b)->d_name);
}

int ls() {
    struct dirent **namelist;
    int n;

    n = scandir(".", &namelist, NULL, ls_compare);
    if (n == -1) {
        // something is catastrophically wrong, just give up.
        perror("my_ls couldn't scan the directory");
        return 0;
    }

    for (size_t i = 0; i < n; ++i) {
        printf("%s\n", namelist[i]->d_name);
        free(namelist[i]);
    }
    free(namelist);

    return 0;
}

int str_isalphanum(char *name) {
    for (char c = *name; c != '\0'; c = *++name) {
        if (!(isdigit(c) || isalpha(c))) return 0;
    }
    return 1;
}

int my_mkdir(char *name) {
    int must_free = 0;

    debug("my_mkdir: ->%s<-\n", name);

    if (name[0] == '$') {
        ++name;
        // lookup name
        name = mem_get_value(name);
        debug("  lookup: %s\n", name ? name : "(NULL)");
        if (name) {
            // name exists, should free whatever we got
            must_free = 1;
        }
    }
    if (!name || !str_isalphanum(name)) {
        // either name doesn't exist, or isn't valid, error.
        if (must_free) free(name);
        return badcommandMkdir();
    }
    // at this point name is definitely OK

    // 0777 means "777 in octal," aka 511. This value means
    // "give the new folder all permissions that we can."
    int result = mkdir(name, 0777);

    if (result) {
        perror("Something went wrong in my_mkdir");
    }

    if (must_free) free(name);
    return 0;
}

int touch(char *path) {
    // we're told we can assume this.
    assert(str_isalphanum(path));
    // if things go wrong, just ignore it
    FILE *f = fopen(path, "a");
    fclose(f);
    return 0;
}

int cd(char *path) {
    // we're told we can assume this.
    assert(str_isalphanum(path));

    int result = chdir(path);
    if (result) {
        return badcommandCd();
    }
    return 0;
}

int run(char *script){
    //call exec with one script, FCFS policy, and one program!
    char *programs[1];
    programs[0] = script; // Assign the script to the first (and only) element in the array
    exec(programs, "RR", 1, false, false);
}


void execute_fcfs() {
    struct PCB *curr = pop_head();  // Initialize curr by popping the head of the queue

    while (curr != NULL) {  // Continue while there are PCBs in the queue
        execute_all_instructions(curr);  // Execute the instructions for the current PCB
        curr = pop_head();  // Pop the next PCB from the queue
    }
}

void execute_rr(int n){
    struct PCB *curr = pop_head();  // Initialize curr by popping the head of the queue
    
    while (curr != NULL) {  // Continue while there are PCBs in the queue
        int errorcode = execute_n_instructions(curr, n);
        if (errorcode == 0) {
            add_tail(curr); //this means that you are not done that block, so you need to add it back to the tail
      } else if (errorcode == 1) {
            // Process finished execution
            terminateProgram(curr);
      } else if (errorcode == -2) {
            // Page fault occurred
            handlePageFault(curr);
            add_tail(curr); // Add process to back of ready queue

      } else {
            // Other errors
            fprintf(stderr, "Error executing program %s\n", curr->pid);
            terminateProgram(curr);
        }

        curr = pop_head();  // Pop the next PCB from the queue
    }
}


int exec(char *programs[], char *policy, int numprograms, bool background, bool mt) {
    int startpos = 0;
    int endpos;
    int error;
    int programindex = 0;
    struct PCB* stdinnode = NULL;
    
    //reminder for later: add error management (ex: not enough memory)
    size_t i;

    initProcessMemory();
    initFrameTable();

    //load all the programs into memory consecutively, and store them into the pcb queue
    for (i=1; i < numprograms+1; i++) {
        
        //check first if a program with that name already exists
        struct PCB* sameprogram = queue_contains_program(programs[programindex]);
        if (sameprogram != NULL){
            struct PCB* pcbnode = createPCB(programs[programindex],programs[programindex], sameprogram -> numPages , sameprogram -> numInstructions, sameprogram -> pageTable);
            add_tail(pcbnode); //add the pcb to the end of the pcb queue
            programindex ++;
            continue;
        }

        loadProgram(programs[programindex]); //load creates a pcb and adds it to the ready queue
        programindex ++;
    }

    if (strcmp(policy, "SJF") == 0) {
        sort_queue_small_to_large();
        if (stdinnode != NULL) add_head(stdinnode); //if we are running with #, we need to put stdin node first priority
        execute_fcfs();
    }
    else if (strcmp(policy, "RR") == 0) {
        if (stdinnode != NULL) add_head(stdinnode); //if we are running with #, we need to put stdin node first priority
        execute_rr(2);
    }
    else if (strcmp(policy, "AGING") == 0) {
        if (stdinnode != NULL) add_head(stdinnode);
        execute_aging();
    }
    else if (strcmp(policy, "RR30") == 0) {
        if (stdinnode != NULL) add_head(stdinnode);
        execute_rr(30);
    }
    else { 
        if (stdinnode != NULL) add_head(stdinnode); //if we are running with #, we need to put stdin node first priority
        execute_fcfs();
    }


    return 0;
}




