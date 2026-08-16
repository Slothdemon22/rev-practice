// CHALLENGE 4 - VERY HARD (STRIPPED)
// Everything from Hard + :
//   - A license/auth check that must be PATCHED (not bypassed by input)
//   - Opaque-looking conditions (multi-step validation chain)
//   - xor-obfuscated string comparison (chars XORed with key before compare)
//   - A jump table (switch on enum) — Ghidra shows as array of addresses
//   - Pointer-to-pointer output param chain (harder to follow)
//   - Three levels of function call before you reach the real check
//   - You must: understand the check, understand WHY it fails, patch the binary

// PATCHING GOAL:
//   The function check_license() returns 0 (fail) for all inputs.
//   Inside, it calls compute_hash() then compares to a hardcoded value.
//   You must patch the binary so check_license() always returns 1.
//   Two valid patch points exist — find both.
//     Option A: patch the comparison JNE -> JE  (flip branch)
//     Option B: patch the MOV EAX,0 at return to MOV EAX,1

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ---- ENUM 1: AccessLevel ----
// Ghidra: 0,1,2,3 raw. Define: ACCESS_NONE=0, ACCESS_USER=1, ACCESS_ADMIN=2, ACCESS_ROOT=3
typedef enum {
    ACCESS_NONE  = 0,
    ACCESS_USER  = 1,
    ACCESS_ADMIN = 2,
    ACCESS_ROOT  = 3
} AccessLevel;

// ---- ENUM 2: CommandType (jump table target) ----
// Ghidra shows a switch that decompiles to a jump table (array of code pointers)
// Define: CMD_STATUS=0, CMD_LIST=1, CMD_EXEC=2, CMD_EXIT=3
typedef enum {
    CMD_STATUS = 0,
    CMD_LIST   = 1,
    CMD_EXEC   = 2,
    CMD_EXIT   = 3
} CommandType;

// ---- ENUM 3: ErrorCode ----
// Ghidra: -1,-2,-3 or 0xFFFFFFFF etc. Define these negative returns.
typedef enum {
    ERR_OK        =  0,
    ERR_AUTH      = -1,
    ERR_PERM      = -2,
    ERR_INVALID   = -3
} ErrorCode;

// ---- NESTED STRUCT: Credentials ----
typedef struct {
    char     username[16]; // +0x00
    char     token[16];    // +0x10
    int      level;        // +0x20  raw AccessLevel in Ghidra
} Credentials;             // 36 bytes (padded to 40 = 0x28? check alignment)

// ---- MAIN STRUCT: Session ----
typedef struct {
    int          session_id;   // +0x00
    Credentials  creds;        // +0x04  nested
    int          cmd_count;    // +0x2C
    int          is_active;    // +0x30
    int          error_code;   // +0x34  raw ErrorCode
} Session;                     // 56 bytes

// ============================================================
// LAYER 1: Low-level hash (what Ghidra will show as confusing math)
// Real sig: unsigned int compute_hash(const char *data, int len)
// Simple additive hash with XOR — Ghidra shows this as a loop with shifts
// ============================================================
static unsigned int compute_hash(const char *data, int len) {
    unsigned int h = 0x1337BEEF;
    for (int i = 0; i < len; i++) {
        h ^= (unsigned char)data[i];
        h  = (h << 5) | (h >> 27); // rotate left 5
        h += i * 0x41;
    }
    return h;
}

// ============================================================
// LAYER 2: XOR-obfuscated string check
// Real sig: int strings_match(const char *a, const char *b, int len, char xor_key)
// Each byte of 'a' is XOR'd with xor_key before comparing to 'b'
// Ghidra shows: *(a+i) ^ key == *(b+i)
// This is a classic obfuscation — looks like encrypted comparison
// ============================================================
static int strings_match(const char *a, const char *b, int len, char xor_key) {
    for (int i = 0; i < len; i++) {
        if ((a[i] ^ xor_key) != b[i]) return 0;
    }
    return 1;
}

// Precomputed: "GHOST" XOR'd with 0x42
// G^0x42=0x05, H^0x42=0x0A, O^0x42=0x0D, S^0x42=0x11, T^0x42=0x16
static const char OBFUSCATED_USER[] = {0x05, 0x0A, 0x0D, 0x11, 0x16};

// ============================================================
// LAYER 3: The license check — THIS IS THE PATCH TARGET
// Real sig: int check_license(Session *s)
// Returns 1 = licensed, 0 = not licensed
//
// WHAT IT DOES:
//   1. Computes hash of session_id
//   2. Compares to hardcoded value 0xDEADC0DE
//   3. Also checks username via XOR-obfuscated comparison
//   4. Both must pass → return 1
//
// WHY IT ALWAYS FAILS:
//   compute_hash of any real session_id will never equal 0xDEADC0DE
//   (the constant is chosen so no input satisfies it)
//
// PATCH OPTION A: find the JNE after the CMP, change to JE
// PATCH OPTION B: find MOV EAX,0 at fail-return, change to MOV EAX,1
// ============================================================
int check_license(Session *s) {
    // Step 1: hash the session id
    unsigned int h = compute_hash((char*)&s->session_id, 4);

    // Step 2: compare to magic constant — PATCH POINT A is the branch here
    if (h != 0xDEADC0DE) {
        return 0;  // <-- PATCH POINT B: this return 0
    }

    // Step 3: XOR-obfuscated username check
    if (!strings_match(s->creds.username, OBFUSCATED_USER, 5, 0x42)) {
        return 0;
    }

    return 1;
}

// ============================================================
// FUNCTION: validate_session
// Real sig: int validate_session(Session *s, AccessLevel required)
// Calls check_license internally — three-layer call chain
// Ghidra shows nested calls — follow call graph to find the real check
// ============================================================
int validate_session(Session *s, AccessLevel required) {
    if (!s->is_active)               return ERR_AUTH;
    if (!check_license(s))           return ERR_AUTH;
    if (s->creds.level < (int)required) return ERR_PERM;
    return ERR_OK;
}

// ============================================================
// FUNCTION: dispatch_command
// Real sig: void dispatch_command(Session *s, CommandType cmd)
// Uses a switch — Ghidra renders as JUMP TABLE (array of addresses)
// You must map each case back to its CommandType enum value
// ============================================================
void dispatch_command(Session *s, CommandType cmd) {
    int auth;
    switch (cmd) {
        case CMD_STATUS:
            // No auth required
            printf("[STATUS] Session %d | User: %s | Level: %d | Cmds: %d\n",
                   s->session_id, s->creds.username,
                   s->creds.level, s->cmd_count);
            s->cmd_count++;
            break;

        case CMD_LIST:
            auth = validate_session(s, ACCESS_USER);
            if (auth != ERR_OK) {
                printf("[LIST] Denied (err=%d)\n", auth);
                s->error_code = auth;
            } else {
                printf("[LIST] files: config.txt  secret.bin  log.dat\n");
                s->cmd_count++;
            }
            break;

        case CMD_EXEC:
            auth = validate_session(s, ACCESS_ADMIN);
            if (auth != ERR_OK) {
                printf("[EXEC] Denied (err=%d)\n", auth);
                s->error_code = auth;
            } else {
                printf("[EXEC] Running payload...\n");
                s->cmd_count++;
            }
            break;

        case CMD_EXIT:
            printf("[EXIT] Closing session %d\n", s->session_id);
            s->is_active = 0;
            break;

        default:
            s->error_code = ERR_INVALID;
            printf("[???] Unknown command\n");
            break;
    }
}

// ============================================================
// FUNCTION: create_session
// Real sig: Session* create_session(int id, const char *user, int level)
// Returns heap-allocated Session — Ghidra shows malloc + field assignments
// Pointer-out via return value (simpler case of output param)
// ============================================================
Session* create_session(int id, const char *user, int level) {
    Session *s = malloc(sizeof(Session));
    if (!s) return NULL;
    memset(s, 0, sizeof(Session));

    s->session_id    = id;
    s->creds.level   = level;
    s->is_active     = 1;
    s->cmd_count     = 0;
    s->error_code    = ERR_OK;
    strncpy(s->creds.username, user, 15);

    // Token is just a placeholder
    strncpy(s->creds.token, "NOTOKEN", 15);

    return s;
}

int main(void) {
    // Create a regular user session — license check will FAIL
    Session *s1 = create_session(1001, "Ghost", ACCESS_USER);

    printf("=== Without patch ===\n");
    dispatch_command(s1, CMD_STATUS);
    dispatch_command(s1, CMD_LIST);   // fails: check_license returns 0
    dispatch_command(s1, CMD_EXEC);   // fails

    // Create admin session — still fails license
    Session *s2 = create_session(2002, "Admin", ACCESS_ADMIN);

    printf("\n=== Admin session (still fails license) ===\n");
    dispatch_command(s2, CMD_LIST);   // still fails
    dispatch_command(s2, CMD_EXEC);   // still fails

    printf("\n=== Your job: patch check_license() to always return 1 ===\n");
    printf("    Then CMD_LIST and CMD_EXEC should succeed.\n");

    dispatch_command(s1, CMD_EXIT);
    dispatch_command(s2, CMD_EXIT);

    free(s1);
    free(s2);
    return 0;
}
