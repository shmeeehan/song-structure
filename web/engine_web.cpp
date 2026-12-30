// Exposes Engine.h to the draft page. A new effect needs no changes here.
#include "../src/Engine.h"

#define EXPORT(name) extern "C" __attribute__ ((export_name (#name)))

static fx::Engine* engine = nullptr;
static float left[1024], right[1024];

EXPORT (leftPtr)      float* leftPtr()          { return left; }
EXPORT (rightPtr)     float* rightPtr()         { return right; }
EXPORT (prepare)      void prepare (double sr)  { engine = new fx::Engine; engine->prepare (sr); } // once, first
EXPORT (set)          void set (int i, double v)                              { engine->set (i, v); }
EXPORT (setTransport) void setTransport (double bpm, double beat, int playing) { engine->setTransport (bpm, beat, playing != 0); }
EXPORT (process)      void process (int frames)                               { engine->process (left, right, frames); }
EXPORT (paramCount)   int paramCount()          { return fx::numParams; }
EXPORT (paramText)    const char* paramText (int i, int which)
{
    const auto& p = fx::params[i];
    return which == 0 ? p.id : which == 1 ? p.name : p.unit;
}
EXPORT (paramNumber)  double paramNumber (int i, int which)
{
    const auto& p = fx::params[i];
    const double all[] { p.min, p.max, p.initial, p.logarithmic ? 1.0 : 0.0, p.toggle ? 1.0 : 0.0 };
    return all[which];
}

// The few things the C++ library needs from its surroundings. Maths comes from the browser.
extern unsigned char __heap_base;
static unsigned long heapTop = 0;
void* operator new (unsigned long bytes)
{
    if (heapTop == 0) heapTop = (unsigned long) &__heap_base;
    const auto start = (heapTop + 15) & ~15ul;
    heapTop = start + bytes;
    const auto have = __builtin_wasm_memory_size (0) * 65536ul;
    if (heapTop > have) __builtin_wasm_memory_grow (0, (heapTop - have + 65535) / 65536);
    return (void*) start;
}
void* operator new[] (unsigned long bytes)               { return operator new (bytes); }
void operator delete (void*) noexcept                    {}
void operator delete[] (void*) noexcept                  {}
void operator delete (void*, unsigned long) noexcept     {}
void operator delete[] (void*, unsigned long) noexcept   {}
namespace std
{
void __throw_length_error (const char*)         { __builtin_trap(); }
void __throw_bad_alloc()                        { __builtin_trap(); }
void __throw_bad_array_new_length()             { __builtin_trap(); }
}
extern "C" void* memset (void* d, int v, unsigned long n)         { auto* p = (unsigned char*) d; while (n--) *p++ = (unsigned char) v; return d; }
extern "C" void* memcpy (void* d, const void* s, unsigned long n) { auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s; while (n--) *p++ = *q++; return d; }
extern "C" void* memmove (void* d, const void* s, unsigned long n)
{
    auto* p = (unsigned char*) d; auto* q = (const unsigned char*) s;
    if (p < q) while (n--) *p++ = *q++; else while (n--) p[n] = q[n];
    return d;
}
