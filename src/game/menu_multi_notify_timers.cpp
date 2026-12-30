// The timers that hide the HUD's weapon and map name notices. Function names
// are working names.
#include <game/menu_frame_calls.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_map_notify;              // 0x007d4abc
extern UI_ID g_idMenuMulti_weapon_magic_timer;      // 0x007d4abe
extern UI_ID g_idMenuMulti_map_timer;               // 0x007d4ae6
extern UI_ID g_idMenuMulti_weapon_magic_notify;     // 0x007d4aea

static inline void UI_SetFloat(Element* pElement, const UI_ID& id, float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    pElement->SetProperty((Property)(unsigned short)id, kValue, 2);
}

// Both match (224 bytes each), but are not registered: build/function_index.json has
// the two as one function of 448 bytes.
#define NOTICE_TIMER(Name, timer, notify) \
bool Name(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) { \
    Element* pTop = pElement->GetTopLevelParent(); \
    PropertyKey kTimer; \
    kTimer.m_id = timer; \
    float fLeft = pTop->GetProperty(kTimer, 2, 0, 0).m_fFloat - g_pWorldController->m_fDeltaTime; \
    UI_SetFloat(pTop, timer, fLeft); \
    if (fLeft < 0.0f) { \
        FrameCall kCall; \
        kCall.m_pElement = pTop; \
        kCall.m_pfnHandler = Name; \
        g_pWorldController->m_pMenuController->m_pMenuInputController->RemoveFrameCall(kCall); \
        UI_SetFloat(pTop, timer, 0.0f); \
        Element* pNotice = pTop->FindChild(notify); \
        pTop->TimingUpdate(); \
        pNotice->SetFlag57F2(0); \
    } \
    return true; \
}

NOTICE_TIMER(UI_WeaponNoticeTimer, g_idMenuMulti_weapon_magic_timer, g_idMenuMulti_weapon_magic_notify)   // 0x005f55f0
NOTICE_TIMER(UI_MapNoticeTimer, g_idMenuMulti_map_timer, g_idMenuMulti_map_notify)   // 0x005f56d0
