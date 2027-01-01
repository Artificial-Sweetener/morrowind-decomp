// TES3::CriticalSection: the Win32 critical section as the game wraps it.
// Built with VC7.0: Enter puts the section in its argument's place and jumps
// to the import, where VC6 pushes it and calls.
#include <game/critical_section.h>

// Declared here so that the file builds without the Windows headers.
struct _RTL_CRITICAL_SECTION;
extern "C" {
__declspec(dllimport) void __stdcall EnterCriticalSection(_RTL_CRITICAL_SECTION* pSection);
__declspec(dllimport) void __stdcall LeaveCriticalSection(_RTL_CRITICAL_SECTION* pSection);
}

void CriticalSection::Enter(const char* pcOwner) {   // 0x00693f00
    EnterCriticalSection((_RTL_CRITICAL_SECTION*)this);
}

void CriticalSection::Leave() {   // 0x00693f10
    LeaveCriticalSection((_RTL_CRITICAL_SECTION*)this);
}
