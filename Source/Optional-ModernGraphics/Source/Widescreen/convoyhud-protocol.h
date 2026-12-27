#pragma once
#include <stdint.h>
// Read-only display bridge. The existing convoy save/loss logic owns these values.
struct ConvoyHudState {uint32_t magic,version;const bool* enabled;const int* mode;const int* lost;};
