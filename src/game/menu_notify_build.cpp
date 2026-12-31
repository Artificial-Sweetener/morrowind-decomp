// Builds a notification box and starts its countdown.
#include <game/ui.h>
#include <game/world_controller.h>

class DataHandler;
extern DataHandler* g_pDataHandler;              // 0x007c67e0

extern UI_ID g_idMenuNotify1;                    // 0x007d4d2c
extern UI_ID g_idMenuNotify_timestamp;           // 0x007d4ca4
extern UI_ID g_idMenuNotify_image;               // 0x007d4cf0
extern UI_ID g_idMenuNotify_message;             // 0x007d4d64
extern UI_ID g_idPartNonDragMenu_main;           // 0x007d7e50

void UI_CreatePartNonDragMenu(Element* pElement);   // 0x00642550
void UI_ExpireNotifications(int iFirst, int iSecond);   // 0x005f9390
bool UI_NotifyCountdown(Element* pElement);

static inline void SetValue(Element* pElement, Property eProperty, int iValue, int iType) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    pElement->SetProperty(eProperty, kValue, iType);
}

static inline void SetFloatValue(Element* pElement, Property eProperty, float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    pElement->SetProperty(eProperty, kValue, 2);
}

static inline float GetNotifyDuration() {
    if (g_pWorldController && g_pDataHandler) return g_pWorldController->GetFloatGameSetting(0x43b) * 11.0f;
    return 1.1f;
}

void UI_BuildNotifyMenu(Element* pMenu) {   // 0x005f8eb0: working name
    Element* pParent = pMenu->m_pParent;
    pMenu->ReleaseContents(1);
    pMenu->Reinitialize();
    pMenu->ReattachToParent(pParent);
    pMenu->TimingUpdate();
    UI_CreatePartNonDragMenu(pMenu);
    PropertyKey kMenu;
    kMenu.m_id = g_idMenuNotify1;
    SetValue(pMenu, (Property)0xFFFF800A, *(int*)&kMenu, 0x10);
    SetValue(pMenu, (Property)0xFFFF8047, (int)UI_ExpireNotifications, 8);
    pMenu->m_fAbsolutePositionAlignX = 0.5f;
    pMenu->m_fAbsolutePositionAlignY = -1.0f;
    pMenu->m_bFlagConsumeMouseEvents = false;

    Element* pMain = pMenu->FindChild(g_idPartNonDragMenu_main);
    pMain->SetIcon("menu_thin_border.NIF");
    pMain->m_iPaddingAllSides = 6;
    pMain->m_iPaddingBottom = 8;
    pMain->m_bFlagConsumeMouseEvents = false;

    Element* pImage = pMain->CreateImage(g_idMenuNotify_image, "", false);
    pImage->SetWidth(32);
    pImage->SetHeight(32);
    pImage->m_bFlagConsumeMouseEvents = false;
    pImage->SetVisible(false);

    Element* pColumn = pMain->CreateBlock((UI_ID)0xFFFF80B4, false);
    pColumn->SetWidth(320);
    pColumn->SetAutoHeight(true);
    SetFloatValue(pColumn, (Property)0xFFFF8054, 0.5f);
    SetFloatValue(pColumn, (Property)0xFFFF8055, 0.5f);
    SetValue(pColumn, (Property)0xFFFF8061, 0xFFFF80BD, 0x10);
    pColumn->m_bFlagConsumeMouseEvents = false;

    Element* pText = pColumn->CreateLabel(g_idMenuNotify_message, " ", false, false);
    pText->m_bFlagConsumeMouseEvents = false;
    SetValue(pText, (Property)0xFFFF8065, 0xFFFF80C2, 0x10);

    SetFloatValue(pMenu, (Property)g_idMenuNotify_timestamp, GetNotifyDuration());

    FrameCall kCall;
    kCall.m_pElement = pMenu;
    kCall.m_pfnHandler = (bool (__cdecl *)(Element*, int, int, int, Element*))UI_NotifyCountdown;
    g_pWorldController->m_pMenuController->m_pMenuInputController->AddFrameCall(kCall);
}
