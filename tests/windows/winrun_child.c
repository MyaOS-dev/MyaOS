#include <windows.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char** argv) {
    OSVERSIONINFOA version;
    char environment[64];
    char current_directory[MAX_PATH];
    memset(&version, 0, sizeof(version));
    puts("WINRUN_CHILD_START");
    version.dwOSVersionInfoSize = sizeof(version);
    memset(environment, 0, sizeof(environment));
    memset(current_directory, 0, sizeof(current_directory));
    if (argc == 2 && strcmp(argv[1], "hello world") == 0 && GetVersionExA(&version) &&
        version.dwMajorVersion == 6u && version.dwMinorVersion == 1u &&
        GetEnvironmentVariableA("winrun_test", environment, sizeof(environment)) == 9u &&
        strcmp(environment, "inherited") == 0 && GetCurrentDirectoryA(sizeof(current_directory), current_directory) == 7u &&
        strcmp(current_directory, "Z:\\boot") == 0) {
        puts("WINRUN_CHILD_OK");
        return 37;
    }
    puts("WINRUN_CHILD_FAIL");
    return 1;
}
