/* Deliberately not a NativeModBase module: the loader must reject it. */
extern "C" __declspec(dllexport) int DeliberatelyDifferentExport() { return 1; }
