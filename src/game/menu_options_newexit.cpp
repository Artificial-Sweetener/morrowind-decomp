// Options menu: confirmation handlers for starting a new game and quitting.
#include <game/data_handler.h>
#include <game/message_box.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuOptions_Newidlebutton;     // 0x007d4fe6
extern UI_ID g_idMenuOptions_Newoverbutton;     // 0x007d4f28
extern UI_ID g_idMenuOptions_Newpressedbutton;  // 0x007d4f5c
extern UI_ID g_idMenuOptions_Exitidlebutton;    // 0x007d4ed0
extern UI_ID g_idMenuOptions_Exitoverbutton;    // 0x007d4e90
extern UI_ID g_idMenuOptions_Exitpressedbutton; // 0x007d4f1c

void NewGame();                            // 0x005faea0

bool UI_OptionsNewButtonReset() {
    if (!UI_GetMessageBoxButton()) {
        NewGame();
        return true;
    }
    Element* pMenu = UI_FindMenu(g_idMenuOptions);
    Element* pIdle = pMenu->FindChild(g_idMenuOptions_Newidlebutton);
    Element* pOver = pMenu->FindChild(g_idMenuOptions_Newoverbutton);
    Element* pPressed = pMenu->FindChild(g_idMenuOptions_Newpressedbutton);
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    pIdle->SetFlag57F2(1);
    pOver->SetFlag57F2(0);
    pPressed->SetFlag57F2(0);
    if (!bHadRequest) pMenu->PerformLayout(1);
    return false;
}

bool UI_OptionsQuitConfirmEvent(Element*, int, int, int, Element*) {
    if (!UI_GetMessageBoxButton()) {
        g_pDataHandler->CancelBackgroundLoad();
        g_pWorldController->m_bStopGameLoop = true;
        UI_RequestMenuModeOff(g_idMenuOptions);
    } else {
        Element* pMenu = UI_FindMenu(g_idMenuOptions);
        Element* pIdle = pMenu->FindChild(g_idMenuOptions_Exitidlebutton);
        Element* pOver = pMenu->FindChild(g_idMenuOptions_Exitoverbutton);
        Element* pPressed = pMenu->FindChild(g_idMenuOptions_Exitpressedbutton);
        bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
        pMenu->TimingUpdate();
        pIdle->SetFlag57F2(1);
        pOver->SetFlag57F2(0);
        pPressed->SetFlag57F2(0);
        if (!bHadRequest) pMenu->PerformLayout(true);
    }
    return true;
}
