#pragma once
#include <stdint.h>
struct AllyRequestControl {
 uint32_t magic,version,enabled,local,allies;
 volatile uint32_t serial;
 uint32_t consumed,ally,kind,x,y,status,assigned,frame;
};
// Status: 0 idle, 1 queued, 2 accepted, 3 not allied, 4 not AI,
// 5 not enough available troops, 6 invalid target, 7 unavailable mode, 8 latest request cancelled.
// Kind 4 withdraws the latest accepted request; x carries its serial.
