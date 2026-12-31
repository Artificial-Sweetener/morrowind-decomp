// The help menu's charge bar and the scroll bar's drag and held-button
// repeat. Function names are working names.
#include <game/audio_controller.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/object.h>
#include <game/sound.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idPartHelpMenu_fillbar;          // 0x007d7c52

// Form the by-value property separately in each charge path for VC6.
static inline PropertyValue ChargeValue(float fCharge) {
    PropertyValue kCharge;
    kCharge.m_fFloat = fCharge;
    return kCharge;
}

void __stdcall UI_UpdateHelpCharge(Object* pItem, ItemData* pData, int iUnused) {
    Element* pMenu = UI_FindHelpLayerMenu((UI_ID)UI_ID_HELP_MENU);
    if (!pMenu) return;
    if (!pItem->GetEnchantment()) return;
    Enchantment* pEnchantment = pItem->GetEnchantment();
    Element* pBar = pMenu->Get58(g_idPartHelpMenu_fillbar);
    pMenu->TimingUpdate();
    if (pBar) {
        if (pData) {
            pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_current,
                              ChargeValue(pData->m_fCharge), 2);
        } else {
            pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_current,
                              ChargeValue((float)pEnchantment->m_usMaxCharge), 2);
        }
    }
    pMenu->PerformLayout(1);
}

extern UI_ID g_idPartScrollBar_flow;            // 0x007d7ff0
extern UI_ID g_idPartScrollBar_curr_x;          // 0x007d80f0
extern bool g_bPointerDragging;                          // 0x007d207d

bool UI_DragScrollBar(Element* pElement, int iEvent, int iX, int iY, Element* pSource) {   // 0x00647230
    int iScaledX;
    int iScaledY;
    Element* pTop = pElement->GetTopLevelParent();
    if (pTop->GetPropertyType((int)UI_PROPERTY_CURSOR_SCALE)) {
        iScaledX = (int)(pTop->GetProperty((int)UI_PROPERTY_CURSOR_SCALE, 2, 0, 0).m_fFloat * (double)iX);
        iScaledY = (int)(pTop->GetProperty((int)UI_PROPERTY_CURSOR_SCALE, 2, 0, 0).m_fFloat * (double)iY);
    } else {
        iScaledY = iY;
        iScaledX = iX;
    }
    PropertyKey kFlow = *(const PropertyKey*)&g_idPartScrollBar_flow;
    Property eFlow = pElement->GetProperty(kFlow, 0x10, 0, 0).m_eProperty;
    if (eFlow == UI_PROPERTY_TOP_TO_BOTTOM) {
        int iPosition = pSource->GetProperty((int)UI_PROPERTY_ABS_Y, 1, 0, 0).m_iInteger - iScaledY;
        pElement->SetProperty(g_idPartScrollBar_curr_x, iPosition, 1);
    } else {
        int iPosition = iScaledX - pSource->GetProperty((int)UI_PROPERTY_ABS_X, 1, 0, 0).m_iInteger;
        pElement->SetProperty(g_idPartScrollBar_curr_x, iPosition, 1);
    }
    g_bPointerDragging = true;
    g_pWorldController->m_pSoundMenuClick->Play(0,
        g_pWorldController->m_pAudioController->m_ucVolumeMaster, 1.0f, true);
    return true;
}

extern UI_ID g_idPartScrollBar_timer;           // 0x007d8088
extern UI_ID g_idPartScrollBar_acceltimer;      // 0x007d7fcc
void __cdecl UI_UpdateScrollBar(Element* pElement, int iA, int iB, int iC, Element* pSource);   // 0x00647a60

bool UI_HoldScrollButton(Element* pElement, int iA, int iB, int iC, Element* pSource) {   // 0x00647970
    PropertyKey kTimer = *(PropertyKey*)&g_idPartScrollBar_timer;
    float fTimer = pElement->GetProperty(kTimer, 2, 0, 0).m_fFloat;
    PropertyKey kAccel = *(PropertyKey*)&g_idPartScrollBar_acceltimer;
    float fAccel = pElement->GetProperty(kAccel, 2, 0, 0).m_fFloat;
    float fTime = g_pWorldController->m_fDeltaTime;
    fTime += fTimer;
    fTimer = fTime;
    if (fTimer > 0.05f) {
        UI_UpdateScrollBar(pElement, iA, iB, iC, pSource);
        fTimer = 0.0f;
        fAccel += 0.5f;
        if (fAccel > 3.0f) fAccel = 3.0f;
    }
    PropertyValue kNewTimer;
    kNewTimer.m_fFloat = fTimer;
    pElement->SetProperty((Property)(unsigned short)g_idPartScrollBar_timer, kNewTimer, 2);
    PropertyValue kNewAccel;
    kNewAccel.m_fFloat = fAccel;
    pElement->SetProperty((Property)(unsigned short)g_idPartScrollBar_acceltimer, kNewAccel, 2);
    return true;
}
