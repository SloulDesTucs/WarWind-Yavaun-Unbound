#pragma once
// Shared with the Enhanced UI. Modes: self=1, military=2, workers=4.
struct AutocastUnit { unsigned short actor; unsigned char owner,type; unsigned char modes[20]; unsigned lastCast; };
struct AutocastState { unsigned magic,enabled; AutocastUnit units[255]; };
static inline bool AutocastBuff(int s){return s==3||s==7||s==9||s==10||s==12||s==16||s==18;}
static inline bool AutocastHostile(int s){return s==1||s==2;}
static inline bool AutocastDebuff(int s){return s==2;}
static inline int AutocastFirst(int race){return race==0?0:race==1?5:race==2?9:race==3?15:-1;}
static inline int AutocastCount(int race){return race==0?5:race==1?4:race==2?6:race==3?5:0;}
static inline unsigned AutocastModes(int spell){return spell==9||spell==17?1:AutocastBuff(spell)?7:AutocastHostile(spell)?2:0;}
