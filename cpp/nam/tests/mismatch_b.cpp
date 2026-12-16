// Negative link test (not part of the normal build): TU B, compiled with /arch:AVX2 (or another switch).
#include "nam/NamEngine.h"
int mismatchA();
int main() { namforge::NamEngine e; return mismatchA() + (e.usesA2Engine() ? 1 : 0); }
