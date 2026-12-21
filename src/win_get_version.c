#include <windows.h>
#include <stdio.h>

// Function to retrieve and display Windows OS name and version
void windows_get_system_name(char *name, int len) {
	OSVERSIONINFOEX osVersionInfo;

	if (len<15)
		return ;

    ZeroMemory(&osVersionInfo, sizeof(OSVERSIONINFOEX));
    osVersionInfo.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEX);

    if (GetVersionEx((LPOSVERSIONINFO)&osVersionInfo)) {
//        printf("Operating System Name: ");
        if (osVersionInfo.dwMajorVersion == 10) {
            printf("Windows 10/11\n"); // Simplified for common modern versions
        } else if (osVersionInfo.dwMajorVersion == 6) {
            if (osVersionInfo.dwMinorVersion == 3) {
            	strcpy(name, "Windows 8.1");
//                printf("Windows 8.1\n");
            } else if (osVersionInfo.dwMinorVersion == 2) {
            	strcpy(name, "Windows 8");
                printf("Windows 8\n");
            } else if (osVersionInfo.dwMinorVersion == 1) {
                printf("Windows 7\n");
            } else if (osVersionInfo.dwMinorVersion == 0) {
                printf("Windows Vista\n");
            }
        } else if (osVersionInfo.dwMajorVersion == 5) {
            if (osVersionInfo.dwMinorVersion == 1) {
                printf("Windows XP\n");
            } else if (osVersionInfo.dwMinorVersion == 0) {
                printf("Windows 2000\n");
            }
        } else {
            printf("Unknown Windows Version\n");
        }

        printf("Version: %lu.%lu (Build %lu)\n",
               osVersionInfo.dwMajorVersion,
               osVersionInfo.dwMinorVersion,
               osVersionInfo.dwBuildNumber);
    } else {
        printf("Failed to retrieve OS version information. Error code: %lu\n", GetLastError());
    }
}

int main() {
	char name[20];
	strcpy(name, "unknown");
	windows_get_system_name(name, sizeof(name));
	printf("system name: %s\n", name);
	return 0;
}