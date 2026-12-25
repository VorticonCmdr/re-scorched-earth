/* chooser.c -- the "Chooser" computer-player aim dispatcher
 * (Ghidra segment 2132).
 *
 *     BCC -c -ml -N chooser.c       (-N ON: stack-check prologue present)
 *
 * chooser_aim (2132:000f, len 0xe1, myoff 0):
 *   If the current ai_target is still alive, just re-run the method already in
 *   use.  Otherwise run shooter_aim: if it found a clear line of fire, keep the
 *   Shooter method; else, with rubber/spring walls (type 3 or 4) use Poolshark,
 *   otherwise the Spoiler.  The chosen method's aim fn (offset +8 of the AiType)
 *   is called via the shared tail at 0xd7.
 *
 * Verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/CHOOSER.OBJ CHOOSER_TEXT 2132:000f 0xe1 0x0
 *
 * WIP: body byte-exact EXCEPT one cross-jump. The first ~60 bytes match; the
 * Poolshark (wall 3/4), Spoiler and shared-tail blocks are instruction-exact.
 * SOLE residual: BC4 4.0 tail-MERGES the Poolshark branch's own aim call with
 * the final tail call -- both end `lcall es:[bx+8]; add sp,4; pop bp; retf`, so
 * BC4 makes Poolshark `les bx,g_poolshark; jmp <shared lcall>` instead of the
 * build's inline `lcall; add sp,4; pop bp; retf`. That one merge relocates the
 * tail and cascades to ~115 byte positions. Not -O-reachable (`-O-` identical),
 * not defeatable from source (the two suffixes are genuinely identical). A
 * CROSS-JUMP variant of the "1995 build optimizes less than BC4 4.0/4.5" family
 * -- see [[return-convergence-dead-jump]]. Defer to the compiler-pinning pass. */

struct aitype {
    char _pad[8];
    void (far *aim)();          /* +8 : aim function, called with (Player far*) */
};

struct player {
    char _pad0[0x18];
    int   alive;                /* +0x18 */
    char _pad1[0x74];           /* +0x1a .. +0x8d */
    struct aitype far *ai_method;   /* +0x8e : far AiType* */
    char _pad2[0x1c];           /* +0x92 .. +0xad */
    struct player far *ai_target;   /* +0xae : far Player* */
};

extern struct aitype far *g_ai_type_ptrs[];   /* 0x2e2: [1]=Shooter [2]=Poolshark [5]=Spoiler */
extern int g_wall_type;                        /* 0x5154 */
extern int g_shooter_has_clear_line;           /* 0xec88 */

chooser_aim(p)
struct player far *p;
{
    if (p->ai_target == 0 || p->ai_target->alive == 0) {
        (*g_ai_type_ptrs[1]->aim)(p);
        if (g_shooter_has_clear_line == 1) {
            p->ai_method = g_ai_type_ptrs[1];
            return;
        }
        p->ai_target = 0;
        if (g_wall_type == 3 || g_wall_type == 4) {
            p->ai_method = g_ai_type_ptrs[2];
            (*g_ai_type_ptrs[2]->aim)(p);
            return;
        }
        p->ai_target = 0;
        p->ai_method = g_ai_type_ptrs[5];
    }
    (*p->ai_method->aim)(p);
}
