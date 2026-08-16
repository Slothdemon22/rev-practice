# Reverse Engineering Practice — Challenge Sheet
## 4 Levels | Ghidra + GDB

> Tools: Ghidra, GDB/pwndbg, objdump, readelf, hexedit/Binja (for patching)
> Do NOT look at the source files until you have answered every question.

---

---

# LEVEL 1 — EASY  `easy_challenge`
**Symbols: YES (not stripped)**
**Goal: Structs + Function Signatures + Return Values**

---

## What to do first
1. Load `easy_challenge` in Ghidra. Let auto-analysis finish.
2. Open the Symbol Table (Window → Symbol Table). Find `main`, `validate_player`, `print_player`.
3. Double-click into each function and read the decompiler output.

---

## Task A — Define the Struct

Ghidra will show `main` with a pile of `local_` variables and direct memory writes like:
```
*(int*)(local_buf + 0) = 7;
*(int*)(local_buf + 4) = 22;
```

**Questions to answer before you do anything:**

1. How many bytes apart are the fields being written to? (look at the offsets)
2. Can you group them? Which offsets belong together?
3. What C type fits each field? (int? char[]? pointer?)

**What you must do in Ghidra:**
- Open Data Type Manager → New Structure
- Name the struct: `Player`
- Add fields in order:

| Field Name | Type     | Size | Offset |
|------------|----------|------|--------|
| id         | int      | 4    | 0x00   |
| age        | int      | 4    | 0x04   |
| name       | char[32] | 32   | 0x08   |
| score      | int      | 4    | 0x28   |
| active     | int      | 4    | 0x2C   |

- Apply the struct to the local variable in `main` (right-click → Retype Variable → Player)
- **Verify:** does the decompiler now show `p.id`, `p.age` etc. instead of raw offsets?

**Question:** What is the total size of `Player` in bytes?

---

## Task B — Fix Function 1: `validate_player`

Open `validate_player` in the decompiler.

**Questions:**
1. How many parameters does Ghidra assign it? What type?
2. What does the function actually return? (look at `return` statement — is it 0 or 1?)
3. What C type should the parameter really be?

**What you must do:**
- Right-click the function name → Edit Function Signature
- Set: `int validate_player(Player *p)`
- After applying: does the decompiler now show `p->id`, `p->score` etc.?

**Question:** List every condition that makes this function return 0. There are 4 checks.

---

## Task C — Fix Function 2: `print_player`

Open `print_player`.

**Questions:**
1. How many parameters does it have?
2. What is the second parameter used for? (look at the if/else)
3. What type is it?

**What you must do:**
- Fix signature to: `void print_player(Player *p, int verbose)`
- Apply `Player *` type to the first param

**Question:** What happens when `verbose` is 0? What fields does it print?

---

## Verification Question
After all fixes, go back to `main`. You should see two `Player` structs created and both functions called.
- What is `p.score` for the first player?
- Why does the second player print "Invalid player." instead of calling `print_player`?

---

---

# LEVEL 2 — MEDIUM  `medium_challenge`
**Symbols: YES (not stripped)**
**Goal: Struct + Functions + Nested Struct + Enum + Pointer Arithmetic**

---

## Task A — Define the Enum

In `is_weapon_or_armor`, Ghidra will show comparisons like:
```c
if (param->field_0x04 == 0 || param->field_0x04 == 1)
```

**Questions:**
1. What is field `+0x04`? (hint: it's being compared to small integers — 0,1,2,3)
2. What do those values mean? (look at how different items use them in main)

**What you must do in Ghidra:**
- Data Type Manager → New Enum → name it `ItemType`
- Add values:

| Name        | Value |
|-------------|-------|
| ITEM_WEAPON | 0     |
| ITEM_ARMOR  | 1     |
| ITEM_POTION | 2     |
| ITEM_KEY    | 3     |

- Apply `ItemType` to field `+0x04` of your Item struct

---

## Task B — Define the Nested Struct

Look at fields at offsets `+0x20`, `+0x24`, `+0x28` inside Item. They are being accessed individually.

**Questions:**
1. What types fit at +0x20, +0x24, +0x28? (ints? look at how they're used in printf)
2. Are they logically related? (hint: they're all combat statistics)

**What you must do:**
- Create a new struct named `Stats`:

| Field      | Type | Offset |
|------------|------|--------|
| attack     | int  | 0x00   |
| defense    | int  | 0x04   |
| durability | int  | 0x08   |

- Inside `Item` struct, at offset `+0x20`, set the type to `Stats` (not 3 separate ints)

---

## Task C — Define the Full Item Struct

| Field  | Type     | Offset |
|--------|----------|--------|
| id     | int      | 0x00   |
| type   | ItemType | 0x04   |
| name   | char[24] | 0x08   |
| stats  | Stats    | 0x20   |
| value  | int      | 0x2C   |

**Question:** What is the total size of `Item`?

---

## Task D — Fix Function Signatures

Fix all three functions:

| Function          | Correct Signature                                          |
|-------------------|------------------------------------------------------------|
| `is_weapon_or_armor` | `int is_weapon_or_armor(Item *it)`                    |
| `find_best_item`  | `void find_best_item(Item *arr, int count, Item **out_best)` |
| `apply_potion`    | `void apply_potion(Item *potion, Stats *target)`           |

**Hard question for `find_best_item`:**
- What is the third parameter `Item **out_best`? (it's a pointer TO a pointer)
- Why is it `**` and not just `*`?
- After the function runs, where does the result go?

---

## Task E — Pointer Arithmetic in `find_best_item`

Ghidra will show something like:
```c
cur = arr + iVar1 * 0x30;
```

**Questions:**
1. Why is it multiplied by `0x30`? (hex 0x30 = decimal 48 — what is 48?)
2. What does `arr + i` mean in C for a struct array?
3. What would the offset be if `Item` were 64 bytes instead?

---

## Task F — Verify

After all fixes, answer:
1. Which item wins the `find_best_item` call, and why not the Boss Key (value=9999)?
2. What does `apply_potion` change in the winner's stats?

---

---

# LEVEL 3 — HARD  `hard_challenge`  *(STRIPPED)*
**Symbols: NO — all names are FUN_xxxxxxxx**
**Goal: Everything from Medium + bitmask flags + function pointer + two enums**

---

## Before you start
Run: `readelf -s hard_challenge` — what do you see?
Run: `file hard_challenge` — does it say stripped?

There are NO symbol names. You must name everything yourself.

---

## Step 1 — Find main

In Ghidra: look at the entry function. It calls `__libc_start_main`. The first argument is a pointer — that is `main`. Rename it.

---

## Step 2 — Map the call graph

From `main`, list every function it calls directly. You should find roughly 4-5 FUN_xxx. 
Name them tentatively (main_func_1, main_func_2 etc.) then read them one by one.

---

## Task A — Define Both Enums

**Enum 1:** A field at `+0x04` in a struct is compared to 0, 1, and 2. Three different code paths result.
- Name: `EntityType`
- Values: `ENTITY_NPC=0`, `ENTITY_ENEMY=1`, `ENTITY_BOSS=2`

**Enum 2:** A field (probably `+0x20`) is used ONLY with `&` and `|` operators (bitwise), never `==`.
This means it's a **bitmask / flags field**, not an enum you compare directly.
- Name: `StatusFlag`
- Values: `FLAG_ALIVE=0x1`, `FLAG_POISONED=0x2`, `FLAG_STUNNED=0x4`, `FLAG_HIDDEN=0x8`

**Question:** What does `flags & FLAG_ALIVE` mean vs `flags == FLAG_ALIVE`? Why does it matter?

---

## Task B — Define Nested Struct + Main Struct

Nested struct `Config` lives at offset `+0x24` inside the main struct. It has 3 fields:

| Field       | Type  | Offset within Config |
|-------------|-------|----------------------|
| max_hp      | int   | 0x00                 |
| regen_rate  | float | 0x04                 |
| aggro_range | int   | 0x08                 |

**Note:** one field is `float`, not `int`. How can you tell from Ghidra?
(Hint: look for floating point instructions — `MOVSS`, `COMISS`, or casts like `(float)`)

Main struct `Entity`:

| Field   | Type       | Offset |
|---------|------------|--------|
| id      | int        | 0x00   |
| type    | EntityType | 0x04   |
| name    | char[20]   | 0x08   |
| hp      | int        | 0x1C   |
| flags   | int        | 0x20   |
| config  | Config     | 0x24   |
| action  | ???        | 0x30   |

**Question:** What type is `action` at offset `+0x30`?
(Hint: look at how it's used — is it passed to a function? Is it CALLED like `(*ptr)(arg)`?)

---

## Task C — Recognize the Function Pointer

In `tick_entity` (or whatever you named it), Ghidra will show something like:
```c
(*(code *)(entity + 0x30))(entity)
```

This means: take the value at offset `+0x30`, treat it as a function pointer, call it with `entity` as argument.

**Questions:**
1. What is the signature of this function pointer? (what args does it take, what does it return?)
2. How many different functions can be stored there? (look at what's assigned in main)
3. What name would you give this type? Rename the field to `action`.

---

## Task D — Fix Function Signatures

| Your FUN_xxx Name     | Correct Signature                                             |
|-----------------------|---------------------------------------------------------------|
| set_flags function    | `void set_entity_flags(Entity *e, int add_flags, int remove_flags)` |
| check active function | `int is_entity_active(Entity *e)`                             |
| tick function         | `void tick_entity(Entity *e)`                                 |
| find by id function   | `Entity* find_entity_by_id(Entity *arr, int count, int target_id)` |

**Hard question:** `set_entity_flags` uses two bitwise operations on `e->flags`. 
What are they? What does each one do?
- `e->flags |= add_flags`  → ?
- `e->flags &= ~remove_flags` → ?

---

## Task E — Pointer Arithmetic (harder now)

`find_entity_by_id` walks the array. Ghidra shows:
```c
*(arr + i * 0x38)
```

**Questions:**
1. What is 0x38 in decimal? Does that match the size of Entity?
2. Compute by hand: if `arr` is at address `0x1000`, what address is the second Entity (`i=1`)?
3. What address is the third Entity (`i=2`)?

---

## Verification

After all fixes, answer:
1. On TICK 1, why does the boss NOT print anything?
2. After `set_entity_flags(&world[2], 0, FLAG_HIDDEN)` — what changes in the boss's flags field?
3. Why does the NPC's hp increase each tick but the enemy's decreases?

---

---

# LEVEL 4 — VERY HARD  `vhard_challenge`  *(STRIPPED)*
**Symbols: NO**
**Goal: Everything from Hard + XOR obfuscation + jump table + 3 enums + PATCHING**

---

## Phase 1 — Reconnaissance

```bash
file vhard_challenge
checksec vhard_challenge       # or: readelf -l vhard_challenge | grep GNU_STACK
strings vhard_challenge        # any interesting strings?
objdump -d vhard_challenge | less
```

**Questions from strings output:**
1. What readable strings do you see? (`[STATUS]`, `[LIST]`, `[EXEC]` — what do these suggest?)
2. Do you see any flag-like strings or hardcoded tokens?

---

## Phase 2 — Find and Name main

Same as Hard. Find `__libc_start_main` → first arg is `main`. Rename it.

---

## Task A — Define 3 Enums

**Enum 1 — AccessLevel** (used in a comparison against a struct field)
```
ACCESS_NONE=0, ACCESS_USER=1, ACCESS_ADMIN=2, ACCESS_ROOT=3
```

**Enum 2 — CommandType** (used in a switch statement → becomes jump table)
```
CMD_STATUS=0, CMD_LIST=1, CMD_EXEC=2, CMD_EXIT=3
```
In Ghidra a switch on this will look like:
```c
if (cmd > 3) goto default;
goto *(table + cmd * 8);   // jump table!
```
You must figure out what each index does (0→status, 1→list, 2→exec, 3→exit) by reading each case.

**Enum 3 — ErrorCode** (returned as negative ints)
```
ERR_OK=0, ERR_AUTH=-1, ERR_PERM=-2, ERR_INVALID=-3
```

---

## Task B — Define Structs

**Struct: Credentials** (nested inside Session)

| Field    | Type     | Size | Offset |
|----------|----------|------|--------|
| username | char[16] | 16   | 0x00   |
| token    | char[16] | 16   | 0x10   |
| level    | int      | 4    | 0x20   |

**Struct: Session**

| Field      | Type        | Size | Offset |
|------------|-------------|------|--------|
| session_id | int         | 4    | 0x00   |
| creds      | Credentials | 40   | 0x04   |
| cmd_count  | int         | 4    | 0x2C   |
| is_active  | int         | 4    | 0x30   |
| error_code | int         | 4    | 0x34   |

---

## Task C — Fix All Function Signatures

| Stripped Name         | Correct Signature                                              |
|-----------------------|----------------------------------------------------------------|
| hash function         | `unsigned int compute_hash(const char *data, int len)`         |
| string compare        | `int strings_match(const char *a, const char *b, int len, char xor_key)` |
| license check         | `int check_license(Session *s)`                               |
| session validate      | `int validate_session(Session *s, AccessLevel required)`       |
| command dispatch      | `void dispatch_command(Session *s, CommandType cmd)`           |
| session create        | `Session* create_session(int id, const char *user, int level)` |

---

## Task D — Understand the XOR Obfuscation

In `strings_match` (or whatever you named it), Ghidra shows:
```c
if ((*(a + i) ^ xor_key) != *(b + i)) return 0;
```

**Questions:**
1. What does XOR-ing each byte of `a` with `xor_key` before comparison mean?
2. If the stored (obfuscated) bytes are `{0x05, 0x0A, 0x0D, 0x11, 0x16}` and `xor_key = 0x42`, what is the real username?
   (Compute by hand: `0x05 ^ 0x42 = ?`, `0x0A ^ 0x42 = ?` etc. — convert to ASCII)
3. Why would a developer do this instead of storing the string plainly?

---

## Task E — Understand check_license (THE KEY FUNCTION)

Trace the call chain: `dispatch_command` → `validate_session` → `check_license` → `compute_hash`

**Questions:**
1. What value does `compute_hash` need to return for `check_license` to succeed?
2. Can ANY real input produce that value? (the answer is no — it's 0xDEADC0DE and never collides)
3. So what always happens when you call `CMD_LIST` or `CMD_EXEC`?

---

## Task F — THE PATCH (Main Goal)

You must patch `vhard_challenge` so `check_license()` always returns 1.

### Find the patch location:

In GDB:
```bash
gdb ./vhard_challenge
(gdb) info functions         # won't help much — stripped
(gdb) disas main             # also won't work — stripped
```

Instead, use Ghidra to find `check_license` → note its address → set a breakpoint:
```bash
(gdb) break *0xADDRESS
(gdb) run
```

In the disassembly of `check_license`, find:
```asm
CMP  eax, 0xDEADC0DE
JNE  <fail_label>         ; <-- PATCH POINT A: change JNE (0x75) to JE (0x74)
...
<fail_label>:
MOV  eax, 0x0             ; <-- PATCH POINT B: change 0 to 1
RET
```

### Patch Option A — Flip the branch:
```bash
# Find the offset of the JNE byte
objdump -d vhard_challenge | grep -A5 "dead"
# Use hexedit or python to change byte at that offset from 0x75 to 0x74
```

### Patch Option B — Change the return value:
```bash
# Find MOV eax,0 near the return
# Change the immediate operand from 0x00 to 0x01
```

### Using Python to patch:
```python
with open('vhard_challenge', 'rb') as f:
    data = bytearray(f.read())

# Replace the byte at the found offset
data[OFFSET] = 0x74   # JE instead of JNE  (option A)
# OR
data[OFFSET] = 0x01   # return 1 instead of 0 (option B)

with open('vhard_challenge_patched', 'wb') as f:
    f.write(data)
```

```bash
chmod +x vhard_challenge_patched
./vhard_challenge_patched
# CMD_LIST and CMD_EXEC should now succeed
```

---

## Verification

After patching:
1. Does `[LIST]` now show files instead of "Denied"?
2. Does `[EXEC]` now say "Running payload..."?
3. Which patch option did you use, and why does it work?

---

---

# Answer Key (DO NOT OPEN UNTIL DONE)

The source files are in:
- `easy/src/easy.c`
- `medium/src/medium.c`
- `hard/src/hard.c`
- `vhard/src/vhard.c`

Struct sizes:
- Player  = 48 bytes (0x30)
- Item    = 48 bytes (0x30)
- Stats   = 12 bytes (0x0C)
- Config  = 12 bytes (0x0C)
- Entity  = 56 bytes (0x38)
- Credentials = 40 bytes (0x28)
- Session = 56 bytes (0x38)

XOR answer: `{0x05,0x0A,0x0D,0x11,0x16}` XOR `0x42` = `G H O S T`

Patch byte (Option A): find `75 XX` after `CMP eax, 0xDEADC0DE` → change `75` to `74`
