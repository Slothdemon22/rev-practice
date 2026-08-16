// CHALLENGE 1 - EASY
// What Ghidra will see:
//   - A struct that looks like loose local variables
//   - Two functions with wrong signatures (bad param types, bad return types)
//   - Your job: fix the struct definition, fix both function signatures

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// --- The struct Ghidra will confuse ---
// Ghidra will NOT show you this nicely. It will show loose locals.
// You must recognize and define this yourself.
typedef struct {
    int   id;           // offset +0x00  (4 bytes)
    int   age;          // offset +0x04  (4 bytes)
    char  name[32];     // offset +0x08  (32 bytes)
    int   score;        // offset +0x28  (4 bytes)
    int   active;       // offset +0x2C  (4 bytes)
} Player;               // total: 48 bytes (0x30)

// --- Function 1 ---
// Real sig: int  validate_player(Player *p)
// Returns 1 if valid, 0 if not
// Ghidra will likely show: void FUN_xxxx(void) or wrong param count
int validate_player(Player *p) {
    if (p->id <= 0)         return 0;
    if (p->age < 18)        return 0;
    if (p->score < 0)       return 0;
    if (strlen(p->name) == 0) return 0;
    return 1;
}

// --- Function 2 ---
// Real sig: void print_player(Player *p, int verbose)
// If verbose=1, prints all fields. If 0, prints only name+score.
// Ghidra will likely show: void FUN_xxxx(void) or param types wrong
void print_player(Player *p, int verbose) {
    if (verbose) {
        printf("[Player]\n");
        printf("  ID     : %d\n", p->id);
        printf("  Name   : %s\n", p->name);
        printf("  Age    : %d\n", p->age);
        printf("  Score  : %d\n", p->score);
        printf("  Active : %s\n", p->active ? "yes" : "no");
    } else {
        printf("%s | Score: %d\n", p->name, p->score);
    }
}

int main(void) {
    Player p;
    memset(&p, 0, sizeof(Player));

    p.id     = 7;
    p.age    = 22;
    p.score  = 850;
    p.active = 1;
    strncpy(p.name, "Ghost", sizeof(p.name) - 1);

    int ok = validate_player(&p);
    if (ok) {
        print_player(&p, 1);
    } else {
        printf("Invalid player.\n");
    }

    // Second player - invalid (age too low), tests the other branch
    Player p2;
    memset(&p2, 0, sizeof(Player));
    p2.id    = 2;
    p2.age   = 15;
    p2.score = 200;
    p2.active = 0;
    strncpy(p2.name, "Kid", sizeof(p2.name) - 1);

    int ok2 = validate_player(&p2);
    if (ok2) {
        print_player(&p2, 0);
    } else {
        printf("Invalid player.\n");
    }

    return 0;
}
