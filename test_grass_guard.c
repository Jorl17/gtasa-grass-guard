/* Tests grass_guard.c with the real list code of ProperShaders.asi, loaded without running it: test_grass_guard <path of the asi>.
 * Its operator new and delete need a started C library, so we send them to ours, which overwrites freed memory. */
#include <stdio.h>
#include <stdlib.h>
#define GRASS_TEST
#include "grass_guard.c"

#define OPERATOR_DELETE 0x228E50u
#define START_AGAIN 0x267C40u /* the destructor of the list */
typedef void(__stdcall *AddAndMove)(Mesh *at, const Mesh *mesh);

static int failed, news, deletes;
static size_t last_size;
static void check(int ok, const char *what) { printf("%s: %s\n", ok ? "ok" : "FAILED", what); failed += !ok; }
static void *__cdecl our_new(size_t size) { news++; return malloc(size); }
static void __cdecl our_delete(void *block, size_t size) { deletes++; last_size = size; memset(block, 0x0F, size); } /* kept, so we can look at it */
static void jump(uint8_t *at, void *target) {
    DWORD old;
    VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &old);
    at[0] = 0xE9;
    *(int32_t *)(at + 1) = (int32_t)((uint8_t *)target - (at + 5));
}

/* What Proper Shaders does before it draws grass: store a pointer for each model and add it when it is new. Return how many
 * pointers are wrong in the end. */
static int gather(uint8_t *module, int models) {
    MeshList *list = (MeshList *)(module + GRASS_MESHES);
    Mesh *stored[200];
    for (int i = 0; i < models; i++) {
        Mesh mesh = {.atomic = 1000 + i, .is_ready = 1};
        if (list->end == list->room_end) ((AddAndMove)(void *)(module + ADD_AND_MOVE))(list->end, &mesh);
        else *list->end++ = mesh;
        stored[i] = list->end - 1;
    }
    int wrong = 0;
    for (int i = 0; i < models; i++) wrong += stored[i]->atomic != 1000u + i;
    return wrong;
}

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    strcpy(g_log, "test_grass_guard.log");
    uint8_t *module = (uint8_t *)LoadLibraryExA(argv[1], NULL, DONT_RESOLVE_DLL_REFERENCES);
    check(module != NULL, "the real Proper Shaders");
    if (!module) return 1;
    MeshList *list = (MeshList *)(module + GRASS_MESHES);
    jump(module + OPERATOR_NEW, (void *)our_new);
    jump(module + OPERATOR_DELETE, (void *)our_delete);
    int wrong = gather(module, 8);
    printf("   without the add-on: %d of 8 pointers are to freed memory\n", wrong);
    check(wrong > 0, "the crash can happen without the add-on");
    ((Function)(void *)(module + START_AGAIN))();
    check(!list->first && !list->room_end, "the list is empty again");
    news = deletes = 0;
    check(make_room(module), "make room");
    Mesh *first = list->first;
    wrong = gather(module, 100);
    printf("   with the add-on: %d of 100 pointers are to freed memory\n", wrong);
    check(!wrong && list->first == first && news == 1 && !deletes, "the list does not move");
    ((Function)(void *)(module + START_AGAIN))();
    check(deletes == 1 && last_size == ROOM * sizeof(Mesh) && !list->first, "Proper Shaders frees it as its own");
    printf("%d failed\n", failed);
    return failed;
}
