#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <vector>

// Run from the workspace root. The fixture maps an original native game image
// and copies the supplied ending save; it never attaches to the running game.
typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned U32;
struct Point { short x, y; };
static U8* Thing(int id) { return (U8*)(0x5044a0 + id * 124); }
static U16& Word(U8* p, int n) { return *(U16*)(p + n); }
static U8* Unit(int id) { return (U8*)(0x4ea7a0 + Word(Thing(id), 2) * 120); }
static U32 Flags(U8* p) { return *(U32*)(p + 16); }
static Point Pos(int id) { return *(Point*)(Thing(id) + 4); }
static bool Inside(Point p) { return (unsigned)p.x < 192 && (unsigned)p.y < 192; }
static bool Near(Point a, Point b, int distance) {
    return a.x >= b.x - distance && a.x <= b.x + distance &&
           a.y >= b.y - distance && a.y <= b.y + distance;
}
static unsigned randomValue, visualCount, randomCount, soundCount, chainCount;
static bool chainDeaths;
static int visualType, visualSubtype, visualSource, visualResult = 1900;
static void BikerDeathBlast(int source, U32 packedPosition);
static int Native(U32 fn, int a = 0, int d = 0, int b = 0, int c = 0) {
    if (fn == 0x49a7cc) { ++randomCount; return randomValue; }
    // Native damage itself runs unchanged. Only the one-shot graphical object
    // allocation is observed here, avoiding a renderer in this console fixture.
    if (fn == 0x426b34) {
        ++visualCount; visualSubtype = a; visualType = d; visualSource = b;
        if (visualResult > 0 && visualResult <= 2048) {
            Thing(visualResult)[0] = (U8)a; Thing(visualResult)[1] = (U8)d;
        }
        return visualResult;
    }
    if (fn == 0x47c1b0) { ++soundCount; return 0; }
    bool observeDeath = chainDeaths && fn == 0x45aa4c && d > 0 && d < 2048 &&
        Thing(d)[0] == 25 && Thing(d)[1] == 2 && Word(Thing(d), 2) > 0 &&
        Word(Thing(d), 2) < 255 && Word(Unit(d), 0) == d && Word(Unit(d), 16) > 0;
    U32 deathTile = observeDeath ? *(U32*)(Thing(d) + 4) : 0;
    int out;
    __asm {
        pushad
        mov eax, a
        mov edx, d
        mov ebx, b
        mov ecx, c
        call fn
        mov out, eax
        popad
    }
    // Mirror ReplayCombatAfter for this integration case: the damage call
    // completes before a newly killed Biker starts its synchronous own burst.
    if (observeDeath && !Word(Unit(d), 16)) {
        ++chainCount;
        BikerDeathBlast(d, deathTile);
    }
    return out;
}

#include "BikerDeath-Source.h"

static int checks;
static void Check(bool ok, const char* name) {
    ++checks;
    if (!ok) { printf("FAIL %s\n", name); fflush(stdout); ExitProcess(1); }
}
static LONG CALLBACK Crash(EXCEPTION_POINTERS* p) {
    printf("Fault %08lx at %08lx\n", p->ExceptionRecord->ExceptionCode, p->ContextRecord->Eip);
    fflush(stdout); ExitProcess(4);
}
static void LoadEnd(const char* path) {
    FILE* f = fopen(path, "rb");
    Check(f != 0, "ending save available");
    char signature[10];
    Check(fread(signature, 1, sizeof signature, f) == sizeof signature, "read save signature");
    for (int block = 0; block <= 13; ++block) {
        U32 width, count;
        Check(fread(&width, 4, 1, f) == 1 && fread(&count, 4, 1, f) == 1 &&
              width && count && width <= 64000000 / count, "read valid save block header");
        size_t size = width * count;
        std::vector<U8> bytes(size);
        Check(fread(bytes.data(), 1, size, f) == size, "read complete save block");
        if (block == 4) {
            Check(size == 2048 * 124, "saved Thing table length");
            memcpy((void*)0x5044a0, bytes.data(), size);
        }
        if (block == 5) {
            Check(size == 255 * 120, "saved Unit extension table length");
            memcpy((void*)0x4ea7a0, bytes.data(), size);
        }
        if (block == 13) {
            Check(size >= 8 * 257, "saved clan table length");
            memcpy((void*)0x5440f8, bytes.data(), 8 * 257);
        }
    }
    fclose(f);
}
static const int source = 700, target = 701;
static void Entity(int id, int extension, int type, int owner, int hp, int task,
                   int x = 80, int y = 80) {
    memset(Thing(id), 0, 124);
    Thing(id)[0] = (U8)type; Thing(id)[1] = 2; Thing(id)[24] = (U8)owner;
    Word(Thing(id), 2) = (U16)extension;
    Word(Thing(id), 4) = (U16)x; Word(Thing(id), 6) = (U16)y;
    *(U32*)(Thing(id) + 16) = 0x80;
    memset(Unit(id), 0, 120);
    Word(Unit(id), 0) = (U16)id; Word(Unit(id), 16) = (U16)hp;
    Unit(id)[21] = (U8)task;
}
static void Setup() {
    memset((void*)0x5044a0, 0, 2048 * 124);
    memset((void*)0x4ea7a0, 0, 255 * 120);
    Entity(source, 230, 25, 5, 0, 2);
    Entity(target, 231, 38, 4, 100, 0);
    *(U8*)0x4b342c = 1; // Keep the fixture away from player-local alert rendering.
    BikerBlastActive = BikerBlastScope{};
    visualCount = randomCount = soundCount = chainCount = 0;
    chainDeaths = false;
    visualResult = 1900;
    randomValue = 3;
}
static void Arm(int victim = target, int raw = -8) {
    BikerBlastActive.source = source;
    BikerBlastActive.ext = Word(Thing(source), 2);
    BikerBlastActive.owner = Thing(source)[24];
    BikerBlastActive.victim = victim;
    BikerBlastActive.raw = raw;
}
static void Damage(int actor = source, int victim = target, int raw = -8, int armor = 0) {
    Native(0x45aa4c, actor, victim, raw, armor);
}
static void NoDamage(const char* name, int actor = source, int victim = target,
                     int raw = -8, int armor = 0) {
    U16 before = Word(Unit(victim), 16);
    Damage(actor, victim, raw, armor);
    Check(Word(Unit(victim), 16) == before, name);
}

int main(int argc, char** argv) {
    AddVectoredExceptionHandler(1, Crash);
    if (VirtualAlloc((void*)0x400000, 0x270000, MEM_COMMIT | MEM_RESERVE,
                     PAGE_EXECUTE_READWRITE) != (void*)0x400000) return 77;
    FILE* f = fopen(argc > 2 ? argv[2] : "work/shared-native-image.bin", "rb");
    Check(f != 0, "original native mapped image available");
    fseek(f, 0, SEEK_END); long imageSize = ftell(f); rewind(f);
    Check(imageSize > 0x200000 && imageSize <= 0x260000, "native mapped image size fits reserved range");
    Check(fread((void*)0x400000, 1, imageSize, f) == (size_t)imageSize, "read complete native image");
    fclose(f);
    LoadEnd(argc > 1 ? argv[1] : "work/recording-20261029-202930/s1-end.NSV");
    const U8 original[10] = { 0x80, 0x7e, 0x01, 0x08, 0x0f, 0x85, 0xcd, 0x0d, 0x00, 0x00 };
    Check(!memcmp((void*)0x45ab56, original, sizeof original), "supported native gate bytes match");

    Setup(); Arm();
    NoDamage("original native routine rejects a dead Biker even when the intended burst is scoped");
    *(U8*)0x45ab56 = 0xe9;
    *(U32*)0x45ab57 = (U32)BikerDamageSourceEntry - 0x45ab5b;
    memset((void*)0x45ab5b, 0x90, 5);
    FlushInstructionCache(GetCurrentProcess(), (void*)0x45ab56, sizeof original);

    Setup();
    NoDamage("patched routine still rejects an unscoped dead Biker");
    Arm(); Damage();
    Check(Word(Unit(target), 16) == 92, "scoped dead Biker deals exactly eight native HP damage");
    Check(Thing(source)[0] == 25 && Thing(source)[1] == 2 && Unit(source)[21] == 2 &&
          Word(Unit(source), 16) == 0, "native damage leaves the dying Biker identity and task intact");
    for (int amount = 5; amount <= 9; ++amount) {
        Setup(); Arm(target, -amount); Damage(source, target, -amount);
        Check(Word(Unit(target), 16) == 100 - amount, "every permitted burst amount is applied exactly");
    }
    Setup(); Arm(); Damage(source, target, -7);
    Check(Word(Unit(target), 16) == 100, "wrong raw damage cannot inherit active scope");
    Setup(); Arm(); NoDamage("armor-enabled call cannot inherit burst scope", source, target, -8, 1);
    Setup(); Arm(target, -4); NoDamage("scope cannot authorize damage below five", source, target, -4);
    Setup(); Arm(target, -10); NoDamage("scope cannot authorize damage above nine", source, target, -10);
    Setup(); Arm(); Entity(702, 232, 38, 4, 100, 0);
    NoDamage("wrong victim cannot inherit burst scope", source, 702);
    Setup(); Arm(); Entity(702, 232, 25, 5, 0, 2);
    NoDamage("unrelated dead Biker cannot inherit burst scope", 702);
    Setup(); Arm(); ++BikerBlastActive.ext;
    NoDamage("changed source extension rejects stale scope");
    Setup(); Arm(); ++BikerBlastActive.owner;
    NoDamage("changed source owner rejects stale scope");
    Setup(); Arm(); Thing(source)[0] = 24;
    NoDamage("other dead unit type remains rejected");
    Setup(); Arm(); Word(Unit(source), 0) = 699;
    NoDamage("extension self-identity mismatch remains rejected");
    Setup(); Arm(); Word(Unit(source), 16) = 1;
    NoDamage("scope cannot authorize an invalid living-HP dying source");
    Setup(); Unit(source)[21] = 0; Word(Unit(source), 16) = 100; Damage();
    Check(Word(Unit(target), 16) == 92, "unscoped ordinary live-source native damage is preserved");
    Setup(); Thing(source)[1] = 8; Damage();
    Check(Word(Unit(target), 16) == 92, "native category-eight dead-task exemption is preserved");

    Setup();
    Check(BikerBlastTarget(target), "living hired unit is eligible for blast");
    Check(!BikerBlastTarget(-1) && !BikerBlastTarget(0) && !BikerBlastTarget(2048),
          "invalid blast target IDs are rejected");
    Word(Unit(target), 16) = 0;
    Check(!BikerBlastTarget(target), "dead unit is ineligible for blast");
    Setup(); Thing(target)[1] = 1;
    Check(!BikerBlastTarget(target), "building is ineligible for unit-only blast");
    Setup(); Thing(target)[1] = 3;
    Check(!BikerBlastTarget(target), "vehicle is ineligible for unit-only blast");
    Setup(); Word(Unit(target), 0) = 702;
    Check(!BikerBlastTarget(target), "stale target extension is ineligible");
    Setup(); Word(Thing(target), 2) = 255;
    Check(!BikerBlastTarget(target), "out-of-range target extension is rejected before dereference");
    Setup(); *(U32*)(Thing(target) + 16) = 0;
    Check(!BikerBlastTarget(target), "unhired Inn visitor is ineligible for blast");
    Setup(); *(U32*)(Thing(target) + 16) |= 0x20;
    Check(!BikerBlastTarget(target), "unit hidden inside another object is ineligible for ground blast");
    Setup(); Unit(target)[21] = 3;
    Check(!BikerBlastTarget(target), "already dying unit is ineligible despite stale positive HP");
    Setup();
    for (int buff = 1; buff <= 20; ++buff) {
        Thing(target)[27] = (U8)buff;
        Check(BikerBlastTarget(target), "active spell buff cannot grant immunity to the blast");
    }
    Setup(); Word(Thing(target), 4) = 192;
    Check(!BikerBlastTarget(target), "off-map target is ineligible for blast");

    for (int random = 0; random <= 4; ++random) {
        Setup(); randomValue = random;
        BikerDeathBlast(source, 80u | (80u << 16));
        Check(Word(Unit(target), 16) == 95 - random, "production burst uses five-to-nine damage through real native routine");
        Check(randomCount == 1, "production burst rolls once for its one eligible adjacent target");
        Check(!BikerBlastActive.source, "production burst clears source scope after damage");
        Check(visualCount == 1, "production burst emits one explosion visual");
        Check(visualType == 7 && visualSubtype == 4 && visualSource == source &&
              *(U32*)(Thing(1900) + 10) == 0x80010104 &&
              Pos(1900).x == 80 && Pos(1900).y == 80 && Thing(1900)[24] == 5,
              "production visual retains native effect category, sprite, tile and owner");
        Check(soundCount == 1, "production burst requests one native coordinate explosion sound");
    }
    for (int random = 0; random <= 5; ++random) {
        Setup(); Thing(source)[0] = 15; randomValue = random;
        BikerDeathBlast(source, 80u | (80u << 16));
        Check(Word(Unit(target), 16) == 97 - random,
              "Rover death burst keeps its three-to-eight damage roll");
        Check(randomCount == 1 && visualCount == 0 && soundCount == 0,
              "Rover burst applies damage without replacing its native death animation");
        Check(!BikerBlastActive.source, "Rover burst clears source scope after damage");
    }
    Setup(); Entity(702, 232, 38, 5, 100, 0, 81, 81);
    Entity(703, 233, 38, 6, 100, 0, 82, 80);
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(Word(Unit(target), 16) == 92 && Word(Unit(702), 16) == 92,
          "burst hits adjacent enemy and friendly units, including diagonal adjacency");
    Check(Word(Unit(703), 16) == 100, "burst cannot reach a unit two tiles away");
    Check(Word(Unit(source), 16) == 0 && Unit(source)[21] == 2,
          "production burst preserves native death state");
    Setup(); Arm(799, -6); BikerBlastScope previous = BikerBlastActive;
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(!memcmp(&BikerBlastActive, &previous, sizeof previous),
          "production burst restores a previous nested scope");
    Setup();
    Entity(target, 231, 25, 4, 5, 0, 81, 80);
    Entity(702, 232, 38, 6, 100, 0, 82, 80);
    Arm(799, -6); previous = BikerBlastActive;
    chainDeaths = true;
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(chainCount == 1 && Word(Unit(target), 16) == 0 && Unit(target)[21] == 2,
          "real native lethal damage starts the second Biker death exactly once");
    Check(Word(Unit(702), 16) == 92,
          "nested Biker burst reaches its own adjacent target beyond the first burst");
    Check(visualCount == 2 && soundCount == 2,
          "chain death produces one visual and sound per dying Biker");
    Check(!memcmp(&BikerBlastActive, &previous, sizeof previous),
          "actual nested death bursts restore the outer preexisting scope");
    Setup(); Thing(source)[0] = 24;
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(Word(Unit(target), 16) == 100 && randomCount == 0 && visualCount == 0,
          "invalid source fails closed without random, visuals or damage");
    Setup(); visualResult = 0;
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(Word(Unit(target), 16) == 92 && visualCount == 1 && soundCount == 1,
          "visual allocation failure does not suppress burst damage or sound");
    Setup(); visualResult = 2048;
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(Word(Unit(target), 16) == 92 && Pos(2048).x == 80 && Pos(2048).y == 80 &&
          *(U32*)(Thing(2048) + 10) == 0x80010104,
          "native allocator final object ID 2048 is accepted for visual placement");
    Setup(); visualResult = 2049;
    U32 outsideSprite = *(U32*)(Thing(2049) + 10);
    BikerDeathBlast(source, 80u | (80u << 16));
    Check(Word(Unit(target), 16) == 92 && *(U32*)(Thing(2049) + 10) == outsideSprite,
          "out-of-range visual allocation result is ignored without suppressing damage");

    printf("PASS %d Biker native-damage and production-burst checks using the original mapped image and supplied ending save.\n", checks);
    return 0;
}
