// CHALLENGE 2 - MEDIUM
// Builds on Easy and adds:
//   - Pointer arithmetic into a struct array (Ghidra shows raw offsets)
//   - Enum values used as magic constants (Ghidra shows raw ints like 0, 1, 2, 3)
//   - A nested struct
//   - Function with pointer-out param (Ghidra gets return type wrong)
//   - One function that walks an array via pointer arithmetic

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ---- ENUM: Ghidra will show raw ints (0,1,2,3). You must define this enum. ----
// Named: ItemType
// Members: ITEM_WEAPON=0, ITEM_ARMOR=1, ITEM_POTION=2, ITEM_KEY=3
typedef enum {
    ITEM_WEAPON = 0,
    ITEM_ARMOR  = 1,
    ITEM_POTION = 2,
    ITEM_KEY    = 3
} ItemType;

// ---- NESTED STRUCT: Stats is embedded inside Item ----
// Ghidra will show this as raw offsets into Item.
// You must recognize and define Stats, then apply it inside Item.
typedef struct {
    int attack;    // +0x00
    int defense;   // +0x04
    int durability;// +0x08
} Stats;           // 12 bytes

// ---- MAIN STRUCT: Item ----
// Ghidra will likely flatten all fields and show ugly pointer offsets.
// You must define this struct with the nested Stats inside it.
typedef struct {
    int      id;       // +0x00  (4 bytes)
    ItemType type;     // +0x04  (4 bytes) -- Ghidra shows raw int
    char     name[24]; // +0x08  (24 bytes)
    Stats    stats;    // +0x20  (12 bytes) nested struct
    int      value;    // +0x2C  (4 bytes)
} Item;                // total: 48 bytes (0x30)

// ---- FUNCTION 1 ----
// Real sig: int  is_weapon_or_armor(Item *it)
// Ghidra may show: void FUN_xxxx(void) or wrong param
// Uses enum comparison — Ghidra shows (type == 0) and (type == 1)
int is_weapon_or_armor(Item *it) {
    return (it->type == ITEM_WEAPON || it->type == ITEM_ARMOR);
}

// ---- FUNCTION 2 ----
// Real sig: void find_best_item(Item *arr, int count, Item **out_best)
// Ghidra will confuse the pointer-out param (Item **out_best)
// It might show it as a long or undefined * 
// This walks arr via pointer arithmetic: arr[i] == *(arr + i)
void find_best_item(Item *arr, int count, Item **out_best) {
    *out_best = NULL;
    int best_val = -1;

    for (int i = 0; i < count; i++) {
        // arr + i  ->  pointer arithmetic, Ghidra shows this as *(arr + i * 0x30)
        Item *cur = arr + i;
        if (is_weapon_or_armor(cur) && cur->value > best_val) {
            best_val  = cur->value;
            *out_best = cur;
        }
    }
}

// ---- FUNCTION 3 ----
// Real sig: void apply_potion(Item *potion, Stats *target)
// Ghidra may get both params wrong — two pointer types
// Modifies target Stats in-place (pointer out pattern without double pointer)
void apply_potion(Item *potion, Stats *target) {
    if (potion->type != ITEM_POTION) return;
    target->attack    += potion->stats.attack;
    target->defense   += potion->stats.defense;
    target->durability = 100; // restore full durability
}

int main(void) {
    // Build an array of items - Ghidra will show this as a block on the stack
    // and index into it with raw offsets. You need to recognize it's an array of Item.
    Item inventory[4];
    memset(inventory, 0, sizeof(inventory));

    // Item 0 - sword (weapon)
    inventory[0].id          = 1;
    inventory[0].type        = ITEM_WEAPON;
    inventory[0].value       = 300;
    inventory[0].stats.attack    = 45;
    inventory[0].stats.defense   = 5;
    inventory[0].stats.durability= 80;
    strncpy(inventory[0].name, "Iron Sword", 23);

    // Item 1 - shield (armor)
    inventory[1].id          = 2;
    inventory[1].type        = ITEM_ARMOR;
    inventory[1].value       = 450;
    inventory[1].stats.attack    = 0;
    inventory[1].stats.defense   = 60;
    inventory[1].stats.durability= 90;
    strncpy(inventory[1].name, "Steel Shield", 23);

    // Item 2 - potion
    inventory[2].id          = 3;
    inventory[2].type        = ITEM_POTION;
    inventory[2].value       = 50;
    inventory[2].stats.attack    = 10;
    inventory[2].stats.defense   = 0;
    inventory[2].stats.durability= 0;
    strncpy(inventory[2].name, "Attack Potion", 23);

    // Item 3 - key (not weapon/armor, should be skipped by find_best_item)
    inventory[3].id          = 4;
    inventory[3].type        = ITEM_KEY;
    inventory[3].value       = 9999; // high value but not weapon/armor
    strncpy(inventory[3].name, "Boss Key", 23);

    // Find best weapon or armor
    Item *best = NULL;
    find_best_item(inventory, 4, &best);

    if (best) {
        printf("Best item: %s (value=%d)\n", best->name, best->value);
        printf("  Attack=%d Defense=%d Durability=%d\n",
               best->stats.attack, best->stats.defense, best->stats.durability);
    }

    // Apply potion to the best item's stats
    if (best) {
        apply_potion(&inventory[2], &best->stats);
        printf("After potion:\n");
        printf("  Attack=%d Defense=%d Durability=%d\n",
               best->stats.attack, best->stats.defense, best->stats.durability);
    }

    return 0;
}
