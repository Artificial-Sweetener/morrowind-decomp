// Small menu handlers: page turning, closing, message answers, an option
// toggle, an event dispatcher and the skills menu refresh. Function names are
// working names unless a header already has them.
#include <vector>
#include <game/actor.h>
#include <game/audio_controller.h>
#include <game/class.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/iterated_list.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern "C" __declspec(dllimport) int __stdcall WritePrivateProfileStringA(const char* pcSection,
    const char* pcKey, const char* pcValue, const char* pcFile);
extern "C" __declspec(dllimport) int __cdecl sprintf(char* pcBuffer, const char* pcFormat, ...);

enum PageAndCloseSetting {
    GMST_sStrafe = 0x2D5,
    GMST_sTurn = 0x2D6
};

extern UI_ID g_idMenuBook;                      // 0x007d2a18
extern UI_ID g_idMenuSkills;                    // 0x007d65bc
extern int g_iBookPage;                         // 0x007d2b20
extern bool g_bOptionJoystickXTurns;                 // 0x007d16dc
void __cdecl ShowBookPage(Element* pMenu, int iPage, int iUnknown);   // 0x005ad6f0
void __cdecl FillSkillsMenu(Element* pMenu);    // 0x0061d380
void __cdecl LoadMenuPosition(Element* pMenu, int iUnknown);   // 0x005972c0

static inline void PlayPageSound(const char* pcSoundID) {
    g_pDataHandler->AddSoundById(pcSoundID, 0, 0,
        g_pWorldController->m_pAudioController->m_ucVolumeEffects * g_pWorldController->m_pAudioController->m_ucVolumeMaster / 250, 1.0f, 0);
}

static inline const char* GetSettingText(int iGameSetting) { return (const char*)g_pWorldController->GetGameSettingValue(iGameSetting); }

bool UI_RaiseAndSelect(Element* pSource, int iA, int iB, int iC, int iD) {      // 0x00642820
    Element* pMenu = pSource->GetTopLevelParent();
    pMenu->ReaddToParent();
    PropertyValue kValue;
    kValue.m_iInteger = UI_PROPERTY_TRUE;
    pMenu->SetProperty(UI_PROPERTY_Y_VISIBLE, kValue, 0x10);
    return true;
}

bool UI_ToggleJoystickXTurns(Element* pButton) {     // 0x005bcf90
    if (pButton) {
        Element* pMenu = pButton->GetTopLevelParent();
        pMenu->TimingUpdate();
        if (g_bOptionJoystickXTurns) {
            pButton->SetText(GetSettingText(GMST_sStrafe));
            g_bOptionJoystickXTurns = false;
            WritePrivateProfileStringA("General", "Joystick X Turns", "0", ".\\Morrowind.ini");
        } else {
            pButton->SetText(GetSettingText(GMST_sTurn));
            g_bOptionJoystickXTurns = true;
            WritePrivateProfileStringA("General", "Joystick X Turns", "1", ".\\Morrowind.ini");
        }
        pMenu->PerformLayout(1);
    }
    return true;
}

bool UI_BookPreviousPage() {                    // 0x005ac8c0
    if (!g_iBookPage) return true;
    g_iBookPage -= 2;
    Element* pMenu = UI_FindMenu(g_idMenuBook);
    pMenu->TimingUpdate();
    ShowBookPage(pMenu, g_iBookPage, 0);
    ShowBookPage(pMenu, g_iBookPage + 1, 0);
    PlayPageSound("Book page");
    pMenu->PerformLayout(1);
    return true;
}

void SkillsMenuEventHandler();                  // 0x00727b50

void UI_RefreshSkillsMenu() {                   // 0x0061db40
    Element* pMenu = UI_FindMenu(g_idMenuSkills);
    if (!pMenu) {
        pMenu = UI_CreateMenu(g_idMenuSkills);
        FillSkillsMenu(pMenu);
        LoadMenuPosition(pMenu, 0);
    } else {
        Element* pOpen = UI_FindMenu(g_idMenuSkills);
        if (pOpen) {
            PropertyValue kValue;
            kValue.m_iInteger = UI_PROPERTY_TRUE;
            pOpen->SetProperty(UI_PROPERTY_Y_VISIBLE, kValue, 0x10);
            pOpen->TimingUpdate();
            pOpen->PerformLayout(1);
        } else {
            UI_RefreshSkillsMenu();
        }
    }
    pMenu->TimingUpdate();
    pMenu->SetProperty(UI_PROPERTY_BECOME_FRONT, (int)SkillsMenuEventHandler, 0x20);
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    pMenu->PerformLayout(1);
}

extern UI_ID g_idMenuServiceWindow;                // 0x007d6f1e
extern bool g_bKeepServiceActor;                // 0x007d32d4
extern Class* g_pCustomClass;                  // 0x007d32d0

bool UI_CloseServiceMenu() {                    // 0x0062eb40
    Element* pMenu = UI_FindMenu(g_idMenuServiceWindow);
    if (pMenu) {
        DebugTrace(pMenu, UI_GetIDName(g_idMenuServiceWindow));
        UI_SaveMenuPosition(pMenu, 0);
        delete pMenu;
    }
    if (!g_bKeepServiceActor) {
        IteratedList* pList = g_pDataHandler->m_pNonDynamicData->m_pClasses;
        Class* pClass = g_pCustomClass;
        pList->RemoveNode(pList->FindData(pClass));
        // As in the original: the second delete only ever sees a null.
        if (pClass) delete pClass;
        else delete g_pCustomClass;
    }
    g_pCustomClass = 0;
    UI_RequestMenuModeOff(0);
    return true;
}

typedef bool (*MenuEventHandler)(Element*, int, int, int, Element*);
extern UI_ID g_idMenuConsole;         // 0x007d2ecc
static inline bool DispatchToTop(int iSecond, int iThird, int iFourth, Element* pSource) {
    Element* pTop = g_pUIMainRoot->m_vChildren.begin()[1];
    bool bResult = true;
    if (pSource == pTop) return bResult;
    if (pTop != UI_FindMenu(g_idMenuConsole)) {
        MenuEventHandler pfnHandler = (MenuEventHandler)pTop->GetProperty(UI_PROPERTY_UNFOCUS, 0x20, 0, 0).m_pPointer;
        if (pfnHandler) bResult = pfnHandler(pTop, UI_PROPERTY_UNFOCUS, iThird, iFourth, pSource);
    }
    return bResult;
}

bool UI_DispatchMenuEvent(Element* pMenu, int iSecond, int iThird, int iFourth, Element* pSource) {   // 0x005b24d0
    if (!pMenu) return false;
    if (pMenu->m_id != g_idMenuConsole) return true;
    return DispatchToTop(iSecond, iThird, iFourth, pSource);
}

extern UI_ID g_idMenuMessage_button_num;        // 0x007d48d4
extern bool g_bMessageKeepMenuMode;             // 0x007d49e8
extern int g_iUnknown7B88C0;                    // 0x007b88c0

bool UI_AnswerMessage(Element* pButton, int iFirst, int iSecond, int iThird, int iFourth) {   // 0x005f1fe0
    Element* pMenu = pButton->GetTopLevelParent();
    PropertyKey kNumber = *(PropertyKey*)&g_idMenuMessage_button_num;
    g_iUnknown7B88C0 = pButton->GetProperty(kNumber, 1, 0, 0).m_iInteger;
    PropertyKey kResult = *(PropertyKey*)&g_idMenuMessage_on_result;
    MenuEventHandler pfnResult = (MenuEventHandler)pMenu->GetProperty(kResult, 0x20, 0, 0).m_pPointer;
    if (!g_bMessageKeepMenuMode) UI_RequestMenuModeOff(g_idMenuMessage);
    Element* pMessage = UI_FindMenu(g_idMenuMessage);
    if (pMessage) delete pMessage;
    if (pfnResult) pfnResult(pButton, iFirst, iSecond, iThird, (Element*)iFourth);
    return true;
}

extern UI_ID g_idPartScrollBar_current;         // 0x007d8078
extern UI_ID g_idMenuRestWait_hours;            // 0x007d5a5c
extern UI_ID g_idMenuRestWait_hour_text;        // 0x007d5a64
bool UI_ScrollRestHours(Element* pScroll) {     // 0x00610980
    PropertyKey kCurrent;
    kCurrent.m_id = g_idPartScrollBar_current;
    int iHours = pScroll->GetProperty(kCurrent, 1, 0, 0).m_iInteger + 1;
    Element* pMenu = pScroll->GetTopLevelParent();
    pMenu->TimingUpdate();
    PropertyKey kText = *(PropertyKey*)&g_idMenuRestWait_hour_text;
    Element* pText = (Element*)pMenu->GetProperty(kText, 8, 0, 0).m_pPointer;
    pMenu->SetProperty((Property)g_idMenuRestWait_hours, iHours, 1);
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    sprintf(pcBuffer, "%d", iHours);
    pText->SetText(pcBuffer);
    pMenu->PerformLayout(1);
    return true;
}

extern UI_ID g_idMenuInventorySelect;           // 0x007d3c14
extern UI_ID g_idMenuInventorySelect_object_refr;   // 0x007d3c96
void UI_CloseInventorySelect() {                // 0x005d3800
    Element* pMenu = UI_FindMenu(g_idMenuInventorySelect);
    if (pMenu) {
        Element* pSelect = UI_FindMenu(g_idMenuInventorySelect);
        UI_SaveMenuPosition(pSelect, 0);
        PropertyKey kKey;
        kKey.m_id = g_idMenuInventorySelect_object_refr;
        Reference* pReference = (Reference*)pSelect->GetProperty(kKey, 8, 0, 0).m_pPointer;
        if (pReference && pReference->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_CONTAINER) {
            ((Actor*)pReference->m_pBaseObject)->OnCloseInventory(pReference, 0);
        }
        delete pMenu;
    }
}

extern UI_ID g_idMenuSave;                      // 0x007d5c20
extern UI_ID g_idMenuSave_SaveScroll;           // 0x007d5c0c
extern UI_ID g_idMenuSave_file;                 // 0x007d5bd2
void UI_CloseSaveMenu() {                       // 0x00611600
    Element* pMenu = UI_FindMenu(g_idMenuSave);
    if (pMenu) {
        Element* pPane = WidgetScrollPane_GetContentPane(pMenu->Get58(g_idMenuSave_SaveScroll));
        for (Element** pp = pPane->m_vChildren.begin(); pp != pPane->m_vChildren.end(); pp++) {
            Element* pEntry = *pp;
            PropertyKey kKey;
            kKey.m_id = g_idMenuSave_file;
            TES3File* pFile = (TES3File*)pEntry->GetProperty(kKey, 8, 0, 0).m_pPointer;
            if (pFile) delete pFile;
        }
        pMenu->RemoveProperty(UI_PROPERTY_DESTROY);
        delete pMenu;
    }
}
