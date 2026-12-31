// Showing the idle, over or pressed picture of the book and scroll menu buttons.
// Function names are working names.
#include <game/ui.h>

extern UI_ID g_idMenuBook_PickupButton;             // 0x007d5e70
extern UI_ID g_idMenuScroll_Close;                  // 0x007d5eb8
extern UI_ID g_idMenuScroll_button_take_idle;                     // 0x007d5e30
extern UI_ID g_idMenuScroll_button_close_idle;                     // 0x007d5ed0
extern UI_ID g_idMenuScroll_button_take_over;                     // 0x007d5e06
extern UI_ID g_idMenuScroll_button_close_over;                     // 0x007d5e44
extern UI_ID g_idMenuScroll_button_take_pressed;                     // 0x007d5e20
extern UI_ID g_idMenuScroll_button_close_pressed;                     // 0x007d5e3a

bool __cdecl UI_BookButtonState(Element* pElement, unsigned short usEvent, int iData0, int iData1, Element* pSource) {   // 0x00613b40
    Element* pMenu = pSource->GetTopLevelParent();
    bool bBusy = pMenu->m_iUpdateReqTimestamp != 0;
    UI_ID idSource = pSource->m_id;
    UI_ID aidButtons[2] = { g_idMenuBook_PickupButton, g_idMenuScroll_Close };
    UI_ID aidPictures[3][2] = {
        { g_idMenuScroll_button_take_idle, g_idMenuScroll_button_close_idle },
        { g_idMenuScroll_button_take_over, g_idMenuScroll_button_close_over },
        { g_idMenuScroll_button_take_pressed, g_idMenuScroll_button_close_pressed },
    };
    int iState;
    if (usEvent == 0x8032) {
        iState = 0;
    } else if (usEvent == 0x8033) {
        iState = 1;
    } else if (usEvent == 0x8034) {
        iState = 2;
    } else {
        return true;
    }
    int iButton = -1;
    for (int i = 0; i < 2; i++) {
        if (idSource == aidButtons[i]) {
            iButton = i;
            break;
        }
    }
    if (iButton != -1) {
        for (int j = 0; j < 3; j++) {
            bool bShow = j == iState;
            Element* pPicture = pMenu->FindChild(aidPictures[j][iButton]);
            if (pPicture->m_bVisibleAtLastUpdate != bShow) {
                pMenu->TimingUpdate();
                pPicture->SetVisible(bShow);
            }
        }
        if (!bBusy && pMenu->m_iUpdateReqTimestamp) {
            pMenu->PerformLayout(1);
        }
    }
    return true;
}
