// Scroll bar, dialogue and message box event handlers. Function names are
// working names.
#include <stdio.h>
#include <windows.h>
#include <game/message_box.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

#include <game/reference.h>

struct MenuCursor {
    void UI_ShowCursorAndRestoreMenus();            // 0x00596790
};
extern UI_ID g_idPartScrollBar_flow;                // 0x007d7ff0
extern UI_ID g_idPartScrollBar_align;               // 0x007d8008
extern UI_ID g_idPartScrollBar_last_current;        // 0x007d7ffc
extern UI_ID g_idPartScrollBar_changed;             // 0x007d8054
extern UI_ID g_idMenuDialog_answer_block;           // 0x007d3430
extern UI_ID g_idMenuPersuasion;                    // 0x007d5050
extern UI_ID g_idMenuMessage_button_num;            // 0x007d48d4
extern UI_ID g_idMenuMulti_last_menu;               // 0x007d4a72
extern bool g_bGoodbyeChoice;                       // 0x007d3568
extern bool g_bMessageKeepMenuMode;                 // 0x007d49e8

void __cdecl UI_SetDialogueActor(void* pActor);     // 0x005ffcf0: working name

// Setting the alignment reports a change if the scroll bar was current.
bool __cdecl UI_ScrollBarEvent(Element* pElement, UI_ID idProperty, int, unsigned char ucType) {   // 0x00647130
    PropertyKey kFlow = *(PropertyKey*)&g_idPartScrollBar_flow;
    // Grouping the callback fields keeps the type in BL across GetProperty.
    struct ScrollPropertyUpdate {
        unsigned char m_ucType;
        UI_ID m_idProperty;
    };
    ScrollPropertyUpdate kUpdate = { static_cast<unsigned char>(ucType & 0x7F), idProperty };
    pElement->GetProperty(kFlow, 0x10, 0, 0);
    if (kUpdate.m_ucType == 2 && kUpdate.m_idProperty == g_idPartScrollBar_align) {
        PropertyKey kLast = *(PropertyKey*)&g_idPartScrollBar_last_current;
        if (pElement->GetProperty(kLast, 0x10, 0, 0).m_eProperty == UI_PROPERTY_TRUE) {
            PropertyValue kFalse;
            kFalse.m_iInteger = UI_PROPERTY_FALSE;
            pElement->SetProperty((Property)(unsigned short)g_idPartScrollBar_last_current, kFalse, 0x10);
            pElement->DispatchInputEvent(g_idPartScrollBar_changed, 0, 0, pElement);
        }
    }
    return true;
}

// The "Persuasion" entry of the dialogue menu: opens the persuasion menu, or
// closes it if it is open. Working name.
bool UI_DialoguePersuasionClick() {   // 0x005bef00
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (pMenu) {
        if (pMenu->m_id == g_idMenuDialog) {
            if (pMenu->Get58(g_idMenuDialog_answer_block) && !g_bGoodbyeChoice) return true;
            UI_FindMenu(g_idMenuPersuasion);
        }
        if (pMenu->Get58(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
        if (UI_FindMenu(g_idMenuPersuasion)) {
            UI_ClosePersuasionMenu();
            return true;
        }
        PropertyKey kActor;
        kActor.m_id = g_idPartHyperText_actor;
        UI_SetDialogueActor(pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer);
    }
    return true;
}

bool __cdecl UI_MessageButtonClick(Element* pElement, int iA, int iEvent, int iC, int iD) {   // 0x005f2090
    if (iEvent == 0x20) {
        Element* pMenu = pElement->GetTopLevelParent();
        PropertyKey kButton = *(PropertyKey*)&g_idMenuMessage_button_num;
        g_iMessageBoxButton = pElement->GetProperty(kButton, 1, 0, 0).m_iInteger;
        PropertyKey kResult = *(PropertyKey*)&g_idMenuMessage_on_result;
        void (__cdecl* pfnResult)(Element*, int, int, int, int) =
            (void (__cdecl*)(Element*, int, int, int, int))pMenu->GetProperty(kResult, 0x20, 0, 0).m_pPointer;
        if (!g_bMessageKeepMenuMode) UI_RequestMenuModeOff(g_idMenuMessage);
        Element* pMessage = UI_FindMenu(g_idMenuMessage);
        if (pMessage) delete pMessage;
        if (pfnResult) pfnResult(pElement, iA, 0x20, iC, iD);
        g_pWorldController->m_pMenuController->m_pMenuInputController->FlushBufferedTextEvents();
    }
    return true;
}

void __cdecl UI_SaveLastMenu(Element* pElement) {   // 0x005f4830
    char* pcText = g_kThreadSafeStringBuffer.Get();
    PropertyKey kLast;
    kLast.m_id = g_idMenuMulti_last_menu;
    int iLastMenu = pElement->GetProperty(kLast, 1, 0, 0).m_iInteger;
    sprintf(pcText, "%i", iLastMenu);
    WritePrivateProfileStringA("MenuStates", "LastMenuUpWas", pcText, ".\\Morrowind.ini");
    ((MenuCursor*)g_pWorldController->m_pMenuController)->UI_ShowCursorAndRestoreMenus();
}
