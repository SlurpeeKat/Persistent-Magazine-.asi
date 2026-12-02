// GH0ST_PersistentMags.asi v1.0 (Dec 2 2026): dropped (ejected) magazines stay on the ground longer - no UE4SS.
// How the game does it (Stalker2-Win64-Shipping.exe 174,735,920 B): every reload montage carries an AnimNotify_EjectMagazine; its Notify()
// (exe+0x67F0418) spawns an AEjectedMagazine and calls AActor::SetLifeSpan(magazine, notify->LifeSpan) at exe+0x67F060B. Every base montage
// stores LifeSpan = 15.0 s. This file changes only that one call: SetLifeSpan(magazine, max(LifeSpan, Seconds)), Seconds from the ini (default 90).
// The bytes are checked first; on any other game build it changes nothing and says so in GH0ST_PersistentMags.log.
typedef unsigned long long u64; typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16; typedef void* HANDLE;
extern "C" {
__declspec(dllimport) void* __stdcall GetModuleHandleA(const char*);
__declspec(dllimport) u32 __stdcall GetModuleFileNameA(void*, char*, u32);
__declspec(dllimport) void* __stdcall VirtualAlloc(void*, u64, u32, u32);
__declspec(dllimport) int __stdcall VirtualProtect(void*, u64, u32, u32*);
__declspec(dllimport) HANDLE __stdcall CreateFileA(const char*, u32, u32, void*, u32, u32, HANDLE);
__declspec(dllimport) int __stdcall WriteFile(HANDLE, const void*, u32, u32*, void*);
__declspec(dllimport) int __stdcall CloseHandle(HANDLE);
__declspec(dllimport) u32 __stdcall SetFilePointer(HANDLE, long, long*, u32);
__declspec(dllimport) u32 __stdcall GetPrivateProfileIntA(const char*, const char*, int, const char*);
__declspec(dllimport) void __stdcall GetLocalTime(u16*);
__declspec(dllimport) int __stdcall FlushInstructionCache(HANDLE, const void*, u64);
__declspec(dllimport) HANDLE __stdcall GetCurrentProcess(void);
__declspec(dllimport) int __stdcall DisableThreadLibraryCalls(void*);
__declspec(dllimport) int __cdecl wsprintfA(char*, const char*, ...);
}
static char g_dir[600], g_log[640], g_ini[640];
static void logf_(const char* s) {
    HANDLE h = CreateFileA(g_log, 0x40000000, 3, 0, 4, 0x80, 0); if (h == (HANDLE)-1) return;
    SetFilePointer(h, 0, 0, 2); u16 t[8]; GetLocalTime(t); char b[700]; int n = wsprintfA(b, "%02d:%02d:%02d %s\r\n", t[4], t[5], t[6], s);
    u32 w; WriteFile(h, b, n, &w, 0); CloseHandle(h);
}
static const u32 SITE = 0x67F0603;      // movss xmm1,[rsi+40h] ; mov rcx,rbx ; call SetLifeSpan
static const u8 WANT[13] = {0xF3, 0x0F, 0x10, 0x4E, 0x40, 0x48, 0x89, 0xD9, 0xE8, 0xA0, 0x52, 0x0B, 0x00};
extern "C" int _fltused = 0;
static float g_secs = 90.0f; static void (*g_orig)(void*, float); static volatile u32 g_logged;
static void hook(void* mag, float life) {
    float use = (life > 0.0f && life < g_secs) ? g_secs : life;
    if (g_logged < 3) { g_logged++; char b[160]; wsprintfA(b, "magazine dropped: game lifespan %d s -> %d s", (int)life, (int)use); logf_(b); }
    g_orig(mag, use);
}
static void install() {
    u8* B = (u8*)GetModuleHandleA(0); u8* a = B + SITE;
    int secs = (int)GetPrivateProfileIntA("PersistentMags", "Seconds", 90, g_ini); if (secs < 1) secs = 1; if (secs > 3600) secs = 3600; g_secs = (float)secs;
    for (int i = 0; i < 13; i++) if (a[i] != WANT[i]) { logf_("game build not recognised (bytes at the magazine lifespan call differ) - NOTHING changed"); return; }
    u8* call = a + 8; u8* target = call + 5 + *(int*)(call + 1); g_orig = (void (*)(void*, float))target;
    u8* mem = 0; u32 nt = *(u32*)(B + *(u32*)(B + 0x3C) + 0x50);      // SizeOfImage: a jump pad within +-2 GB of the call
    for (u64 p = ((u64)B + nt + 0xFFFF) & ~0xFFFFull; p < (u64)B + 0x70000000ull && !mem; p += 0x10000) mem = (u8*)VirtualAlloc((void*)p, 0x1000, 0x3000, 0x40);
    if (!mem) { logf_("no memory near the game for the jump pad - NOTHING changed"); return; }
    mem[0] = 0x48; mem[1] = 0xB8; *(u64*)(mem + 2) = (u64)&hook; mem[10] = 0xFF; mem[11] = 0xE0;      // mov rax, hook ; jmp rax
    FlushInstructionCache(GetCurrentProcess(), mem, 16);
    u32 old; if (!VirtualProtect(call, 5, 0x40, &old)) { logf_("game code could not be written - NOTHING changed"); return; }
    *(int*)(call + 1) = (int)(mem - (call + 5)); VirtualProtect(call, 5, old, &old); FlushInstructionCache(GetCurrentProcess(), call, 5);
    char b[200]; wsprintfA(b, "v1.0 ready: ejected magazines stay %d s (game default 15 s). Change Seconds= in GH0ST_PersistentMags.ini", secs); logf_(b);
}
extern "C" int __stdcall DllMain(void* h, u32 why, void*) {
    if (why == 1) {
        DisableThreadLibraryCalls(h);
        u32 n = GetModuleFileNameA(h, g_dir, 590); while (n && g_dir[n - 1] != '\\') n--; g_dir[n] = 0;
        wsprintfA(g_log, "%sGH0ST_PersistentMags.log", g_dir); wsprintfA(g_ini, "%sGH0ST_PersistentMags.ini", g_dir);
        install();      // the code is in the exe image already at load time; one 4-byte change, no thread needed
    }
    return 1;
}
