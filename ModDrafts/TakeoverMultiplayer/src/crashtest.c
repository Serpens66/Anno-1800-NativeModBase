#include <windows.h>
int main(void) { if (!LoadLibraryA("crashlog.asi")) return 9; __try { *(volatile int *)16 = 1; } __except (1) { return 7; } return 0; }
