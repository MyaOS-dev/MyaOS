#include <windows.h>

static void* volatile g_relocation_probe = (void*)&g_relocation_probe;

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    if (g_relocation_probe != (void*)&g_relocation_probe) return FALSE;
    (void)instance;
    (void)reason;
    (void)reserved;
    return TRUE;
}
