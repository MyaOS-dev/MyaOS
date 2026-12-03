#include <windows.h>

static volatile LONG g_attached;
static void* volatile g_relocation_probe = (void*)&g_attached;

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH && g_relocation_probe == (void*)&g_attached) g_attached = 1;
    return TRUE;
}

__declspec(dllexport) int helper_add(int left, int right) {
    return left + right;
}

__declspec(dllexport) int helper_status(void) {
    return g_attached == 1;
}
