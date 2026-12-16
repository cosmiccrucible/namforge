// Negative link test (not part of the normal build): TU A, default flags.
#include "nam/NamEngine.h"
int mismatchA() { namforge::NamEngine e; return e.usesA2Engine() ? 1 : 0; }
