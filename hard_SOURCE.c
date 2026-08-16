// CHALLENGE 3 - HARD  (STRIPPED)
// Everything from medium + :
//   - Binary will be stripped (no symbol names at all)
//   - More complex pointer arithmetic (pointer into middle of struct)
//   - Two enums (Ghidra shows raw ints everywhere)
//   - A function that takes a callback (function pointer field in struct)
//   - Deeper nesting: Config inside Entity
//   - A flags field (bitfield-style int checked with & masks)
//   - You must reconstruct ALL names, types, structs, enums from scratch

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ---- ENUM 1: EntityType ----
// Ghidra shows 0,1,2 raw. You define: ENTITY_NPC=0, ENTITY_ENEMY=1, ENTITY_BOSS=2
typedef enum {
    ENTITY_NPC   = 0,
    ENTITY_ENEMY = 1,
    ENTITY_BOSS  = 2
} EntityType;

// ---- ENUM 2: StatusFlag (used as bitmask) ----
// Ghidra shows 0x1, 0x2, 0x4, 0x8 raw
// You define: FLAG_ALIVE=0x1, FLAG_POISONED=0x2, FLAG_STUNNED=0x4, FLAG_HIDDEN=0x8
typedef enum {
    FLAG_ALIVE    = 0x1,
    FLAG_POISONED = 0x2,
    FLAG_STUNNED  = 0x4,
    FLAG_HIDDEN   = 0x8
} StatusFlag;

// ---- NESTED STRUCT: Config ----
// Embedded inside Entity. Ghidra shows raw offsets into Entity.
// You define: max_hp, regen_rate, aggro_range
typedef struct {
    int   max_hp;      // +0x00
    float regen_rate;  // +0x04
    int   aggro_range; // +0x08
} Config;              // 12 bytes

// ---- MAIN STRUCT: Entity ----
// Fully stripped - all you see is FUN_xxx and offsets.
// Contains a function pointer — Ghidra shows it as a field of type 'code *' or 'undefined8'
// You must name it and figure out its signature from call sites.
typedef struct Entity Entity; // forward decl for function pointer

typedef void (*ActionFn)(Entity *self); // function pointer type

struct Entity {
    int        id;       // +0x00
    EntityType type;     // +0x04  raw int in Ghidra
    char       name[20]; // +0x08
    int        hp;       // +0x1C
    int        flags;    // +0x20  bitmask, Ghidra shows raw ints with & checks
    Config     config;   // +0x24  nested struct (12 bytes)
    ActionFn   action;   // +0x30  function pointer — Ghidra shows 'code *'
};                       // total: 56 bytes (0x38)

// ---- Forward declarations ----
void npc_action(Entity *self);
void enemy_action(Entity *self);
void boss_action(Entity *self);

// ---- FUNCTION 1 ----
// Real sig: void set_entity_flags(Entity *e, int add_flags, int remove_flags)
// Ghidra strips name. You must figure out: 3 params, what each does.
// Uses bitwise OR to set, bitwise AND+NOT to clear.
// Beginners mistake: Ghidra may show this as taking 2 params (merges int args)
void set_entity_flags(Entity *e, int add_flags, int remove_flags) {
    e->flags |=  add_flags;
    e->flags &= ~remove_flags;
}

// ---- FUNCTION 2 ----
// Real sig: int  is_entity_active(Entity *e)
// Returns 1 only if ALIVE and NOT stunned and NOT hidden
// Ghidra shows: (e->flags & 1) && !(e->flags & 4) && !(e->flags & 8)
// You must map those magic numbers to enum names
int is_entity_active(Entity *e) {
    if (!(e->flags & FLAG_ALIVE))   return 0;
    if (  e->flags & FLAG_STUNNED)  return 0;
    if (  e->flags & FLAG_HIDDEN)   return 0;
    return 1;
}

// ---- FUNCTION 3 ----
// Real sig: void tick_entity(Entity *e)
// Applies poison damage, regen, then calls action function pointer if active
// Ghidra will show the function pointer call as: (*(e + 0x30))(e)
// — this is the hardest part: recognizing a function pointer call
void tick_entity(Entity *e) {
    // Poison drains 5 hp
    if (e->flags & FLAG_POISONED) {
        e->hp -= 5;
        if (e->hp <= 0) {
            e->flags &= ~FLAG_ALIVE;
            e->hp = 0;
        }
    }

    // Regen (only for non-enemies with positive regen)
    if (e->type == ENTITY_NPC && e->config.regen_rate > 0.0f) {
        e->hp += (int)e->config.regen_rate;
        if (e->hp > e->config.max_hp)
            e->hp = e->config.max_hp;
    }

    // Call function pointer — key: Ghidra shows (*(code*)(e->field_0x30))(e)
    if (is_entity_active(e) && e->action != NULL) {
        e->action(e);
    }
}

// ---- FUNCTION 4 ----
// Real sig: Entity* find_entity_by_id(Entity *arr, int count, int target_id)
// Pointer arithmetic on array — Ghidra shows *(arr + i * 0x38)
// Returns pointer into the middle of the array
Entity* find_entity_by_id(Entity *arr, int count, int target_id) {
    for (int i = 0; i < count; i++) {
        if ((arr + i)->id == target_id) {
            return arr + i;
        }
    }
    return NULL;
}

// ---- Action callbacks (function pointer targets) ----
// Ghidra shows these as standalone FUN_xxx that take one pointer param
void npc_action(Entity *self) {
    printf("[NPC]   %s says: Hello traveler! (hp=%d)\n", self->name, self->hp);
}

void enemy_action(Entity *self) {
    printf("[ENEMY] %s attacks! (hp=%d)\n", self->name, self->hp);
}

void boss_action(Entity *self) {
    printf("[BOSS]  %s uses ultimate! (hp=%d)\n", self->name, self->hp);
    // Boss heals itself when it acts
    self->hp += 20;
    if (self->hp > self->config.max_hp)
        self->hp = self->config.max_hp;
}

int main(void) {
    Entity world[3];
    memset(world, 0, sizeof(world));

    // Entity 0: NPC - alive, regenerates
    world[0].id              = 10;
    world[0].type            = ENTITY_NPC;
    world[0].hp              = 80;
    world[0].flags           = FLAG_ALIVE;
    world[0].config.max_hp   = 100;
    world[0].config.regen_rate = 5.0f;
    world[0].config.aggro_range = 0;
    world[0].action          = npc_action;
    strncpy(world[0].name, "Merchant", 19);

    // Entity 1: Enemy - alive and poisoned
    world[1].id              = 20;
    world[1].type            = ENTITY_ENEMY;
    world[1].hp              = 60;
    world[1].flags           = FLAG_ALIVE | FLAG_POISONED;
    world[1].config.max_hp   = 60;
    world[1].config.regen_rate = 0.0f;
    world[1].config.aggro_range = 15;
    world[1].action          = enemy_action;
    strncpy(world[1].name, "Goblin", 19);

    // Entity 2: Boss - alive and hidden
    world[2].id              = 30;
    world[2].type            = ENTITY_BOSS;
    world[2].hp              = 500;
    world[2].flags           = FLAG_ALIVE | FLAG_HIDDEN;
    world[2].config.max_hp   = 500;
    world[2].config.regen_rate = 0.0f;
    world[2].config.aggro_range = 50;
    world[2].action          = boss_action;
    strncpy(world[2].name, "Shadow King", 19);

    printf("=== TICK 1 ===\n");
    for (int i = 0; i < 3; i++) {
        tick_entity(&world[i]);
    }

    // Reveal the boss (remove FLAG_HIDDEN)
    set_entity_flags(&world[2], 0, FLAG_HIDDEN);
    printf("\n=== TICK 2 (boss revealed) ===\n");
    for (int i = 0; i < 3; i++) {
        tick_entity(&world[i]);
    }

    // Find entity by id
    Entity *found = find_entity_by_id(world, 3, 20);
    if (found) {
        printf("\nFound entity id=20: %s hp=%d\n", found->name, found->hp);
    }

    return 0;
}
