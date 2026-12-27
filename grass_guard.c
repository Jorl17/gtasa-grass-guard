/* AppRecipes.GrassGuard.asi 1.0.0: stops a crash in the grass of Proper Shaders, in GTA San Andreas 1.0 US.
 *
 * Proper Shaders has a list with one mesh for each grass model (a std::vector). Before it draws grass, it stores a pointer to
 * the list entry of each model, and adds the models that are new. When the list is full, adding moves it to other memory, and
 * the pointers stored before that are to freed memory. The first grass after loading a game can crash for this reason.
 *
 * We make room for 113 models before the first frame is drawn, so the list stays where it is. That is 4068 bytes: from 4096
 * bytes on, Proper Shaders frees memory in another way than plain operator new needs.
 *
 * AppRecipes.GrassGuard.log, next to the .asi, contains whether this worked. */

#include <windows.h>
#include "plugin_log.h"
#include <stdint.h>
#include <string.h>

#define GAME_PROCESS_CALL 0x53E981u /* in Idle: call CGame::Process */

/* Proper Shaders */
#define SHADERS "ProperShaders.asi"
#define SHADERS_BUILD 0x6B201CEFu
#define GRASS_MESHES 0x42B9F4u  /* MeshList */
#define OPERATOR_NEW 0x228A40u  /* void *__cdecl operator new(size_t) */
#define ADD_AND_MOVE 0xCEDC0u   /* the function that moves the list to a larger one */

typedef struct { uint32_t atomic, mesh[7], is_ready; } Mesh;
_Static_assert(sizeof(Mesh) == 0x24, "the size of an entry");
typedef struct { Mesh *first, *end, *room_end; } MeshList;
#define ROOM 113
_Static_assert(ROOM * sizeof(Mesh) < 4096, "larger blocks are freed in another way");

typedef void *(__cdecl *New)(size_t size);
typedef void(__cdecl *Function)(void);

static char g_log[MAX_PATH];

static void log_line(const char *format, ...) {
    va_list args;
    va_start(args, format);
    plugin_log_v(g_log, format, args);
    va_end(args);
}

static int make_room(uint8_t *module) {
    static const uint8_t START[] = {0x55, 0x8B, 0xEC, 0x51, 0x53, 0x8B, 0x5D, 0x08, 0xB8, 0x39, 0x8E, 0xE3, 0x38};
    if (!module) { log_line("Proper Shaders is not loaded: off."); return 0; }
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(module + ((const IMAGE_DOS_HEADER *)module)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != SHADERS_BUILD || memcmp(module + ADD_AND_MOVE, START, sizeof START)) {
        log_line("Proper Shaders is another build: off.");
        return 0;
    }
    MeshList *list = (MeshList *)(module + GRASS_MESHES);
    if (list->first) { log_line("Proper Shaders already has grass models: off."); return 0; }
    Mesh *room = ((New)(void *)(module + OPERATOR_NEW))(ROOM * sizeof(Mesh));
    if (!room) return 0;
    list->first = list->end = room;
    list->room_end = room + ROOM;
    log_line("1.0.0 on: room for %d grass models.", ROOM);
    return 1;
}

#ifndef GRASS_TEST
static Function g_game_process;

/* We do this in the first frame, after every plugin has loaded and before anything is drawn. */
static void game_process_hook(void) {
    static int started;
    if (!started) { started = 1; make_room((uint8_t *)GetModuleHandleA(SHADERS)); }
    g_game_process();
}

/* Replace the target of the call instruction at `at`. Return the old target, or NULL if there is no call there. */
static void *replace_call(uintptr_t at, void *target) {
    uint8_t *code = (uint8_t *)at;
    DWORD protection;
    if (code[0] != 0xE8 || !VirtualProtect(code, 5, PAGE_EXECUTE_READWRITE, &protection)) return NULL;
    int32_t *offset = (int32_t *)(code + 1);
    void *old_target = code + 5 + *offset;
    *offset = (int32_t)((uint8_t *)target - (code + 5));
    VirtualProtect(code, 5, protection, &protection);
    FlushInstructionCache(GetCurrentProcess(), code, 5);
    return old_target;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        DWORD n = GetModuleFileNameA(self, g_log, MAX_PATH);
        char *dot = strrchr(g_log, '.');
        if (!n || n >= MAX_PATH || !dot) return TRUE;
        strcpy(dot, ".log");
        g_game_process = (Function)replace_call(GAME_PROCESS_CALL, (void *)game_process_hook);
        if (!g_game_process) log_line("The call to CGame::Process is not where we expect it: off.");
    }
    return TRUE;
}
#endif
