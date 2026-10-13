#define _WIN32_WINNT 0x0602
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <string.h>

static volatile LONG g_tls_seen;
static volatile LONG g_wait_value;

__declspec(dllimport) int helper_add(int left, int right);

static void NTAPI winrun_tls_callback(PVOID module, DWORD reason, PVOID reserved) {
    (void)module;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        g_tls_seen = 1;
    }
}

#ifdef __GNUC__
PIMAGE_TLS_CALLBACK g_winrun_tls_callback __attribute__((section(".CRT$XLB"), used)) = winrun_tls_callback;
#endif

static DWORD WINAPI winrun_worker(LPVOID parameter) {
    (void)parameter;
    InterlockedExchange(&g_wait_value, 1);
    WakeByAddressSingle((void*)&g_wait_value);
    return 23u;
}

int main(void) {
    OSVERSIONINFOA version;
    HANDLE heap;
    char* text;
    void* page;
    DWORD old_protection = 0;
    int heap_ok;
    int vm_ok;
    unsigned char random_bytes[16];
    int random_ok = 0;
    LONG wait_compare = 0;
    int wait_ok = 0;
    HANDLE thread;
    BOOL wait_call = FALSE;
    DWORD wait_result = WAIT_FAILED;
    HMODULE helper_module;
    HMODULE forward_module;
    int (WINAPI *ordinal_status)(void);
    int (WINAPI *forwarded_add)(int, int);
    int dll_ok = 0;
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    char child_command[] = "\"/boot/winrun_child.exe\" \"hello world\"";
    DWORD child_exit = STILL_ACTIVE;
    int process_ok = 0;
    char environment_value[64];
    char expanded[128];
    char current_directory[MAX_PATH];
    LPCH environment_block;
    int environment_ok = 0;

    memset(&version, 0, sizeof(version));
    version.dwOSVersionInfoSize = sizeof(version);
    if (!GetVersionExA(&version)) {
        puts("WINRUN_GATE_FAIL version");
        return 1;
    }

    heap = GetProcessHeap();
    text = (char*)HeapAlloc(heap, HEAP_ZERO_MEMORY, 8u);
    if (text) {
        memcpy(text, "heap", 5u);
        text = (char*)HeapReAlloc(heap, 0u, text, 32u);
    }
    heap_ok = text && strcmp(text, "heap") == 0 && HeapSize(heap, 0u, text) == 32u;

    page = VirtualAlloc(NULL, 4096u, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (page) {
        memcpy(page, "vm", 3u);
    }
    vm_ok = page && VirtualProtect(page, 4096u, PAGE_READONLY, &old_protection) &&
        old_protection == PAGE_READWRITE;

    memset(random_bytes, 0, sizeof(random_bytes));
    if (BCryptGenRandom(NULL, random_bytes, sizeof(random_bytes), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0) {
        for (unsigned int i = 0; i < sizeof(random_bytes); i++) random_ok |= random_bytes[i] != 0;
    }
    g_wait_value = 0;
    thread = CreateThread(NULL, 0u, winrun_worker, NULL, 0u, NULL);
    if (thread) {
        wait_call = WaitOnAddress(&g_wait_value, &wait_compare, sizeof(g_wait_value), 2000u);
        wait_result = WaitForSingleObject(thread, 2000u);
        wait_ok = wait_call && g_wait_value == 1 && wait_result == WAIT_OBJECT_0;
        CloseHandle(thread);
    }

    helper_module = LoadLibraryA("helper.dll");
    forward_module = LoadLibraryA("forward.dll");
    ordinal_status = helper_module ? (void*)GetProcAddress(helper_module, (LPCSTR)8) : NULL;
    forwarded_add = forward_module ? (void*)GetProcAddress(forward_module, "forwarded_add") : NULL;
    dll_ok = helper_add(20, 22) == 42 && ordinal_status && ordinal_status() &&
        forwarded_add && forwarded_add(40, 2) == 42;

    memset(environment_value, 0, sizeof(environment_value));
    memset(expanded, 0, sizeof(expanded));
    memset(current_directory, 0, sizeof(current_directory));
    environment_block = NULL;
    if (SetEnvironmentVariableA("WINRUN_TEST", "inherited")) {
        environment_block = GetEnvironmentStringsA();
        environment_ok = GetEnvironmentVariableA("winrun_test", environment_value, sizeof(environment_value)) == 9u &&
            strcmp(environment_value, "inherited") == 0 &&
            ExpandEnvironmentStringsA("%WINRUN_TEST%\\ok", expanded, sizeof(expanded)) == 13u &&
            strcmp(expanded, "inherited\\ok") == 0 && environment_block &&
            FreeEnvironmentStringsA(environment_block) && SetCurrentDirectoryA("Z:\\boot") &&
            GetCurrentDirectoryA(sizeof(current_directory), current_directory) == 7u &&
            strcmp(current_directory, "Z:\\boot") == 0;
    }

    memset(&startup, 0, sizeof(startup));
    memset(&process, 0, sizeof(process));
    startup.cb = sizeof(startup);
    if (CreateProcessA(NULL, child_command, NULL, NULL, FALSE, 0u, NULL, "Z:\\boot", &startup, &process)) {
        process_ok = process.dwProcessId != 0u && GetProcessId(process.hProcess) == process.dwProcessId &&
            WaitForSingleObject(process.hProcess, 30000u) == WAIT_OBJECT_0 &&
            GetExitCodeProcess(process.hProcess, &child_exit) && child_exit == 37u;
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }

    if (g_tls_seen && heap_ok && vm_ok && random_ok && wait_ok && dll_ok && environment_ok && process_ok && version.dwMajorVersion == 6u &&
        version.dwMinorVersion == 1u && version.dwBuildNumber == 7601u) {
        puts("WINRUN_GATE_OK");
        return 0;
    }

    printf(
        "WINRUN_GATE_FAIL tls=%ld heap=%d vm=%d random=%d wait=%d dll=%d env=%d process=%d child=%lu call=%d value=%ld join=%lu version=%lu.%lu.%lu\n",
        g_tls_seen,
        heap_ok,
        vm_ok,
        random_ok,
        wait_ok,
        dll_ok,
        environment_ok,
        process_ok,
        child_exit,
        wait_call,
        g_wait_value,
        wait_result,
        version.dwMajorVersion,
        version.dwMinorVersion,
        version.dwBuildNumber
    );
    return 1;
}
