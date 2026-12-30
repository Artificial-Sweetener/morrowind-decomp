// A window's constructor, and the inventory's help for objects in the world. Class and
// member names are working names unless a header already has the class.
#include <game/menu_frame_calls.h>
#include <game/world_controller.h>

class BaseWindow {
public:
    BaseWindow(int iHandle);                    // 0x006b33a0
    virtual ~BaseWindow();
    char m_pad04[0x2C00];
    int m_iField2C04;                           // +0x2C04
    char m_pad2C08[0x10];
};

class OwnedWindow : public BaseWindow {
public:
    OwnedWindow(int iHandle, void* pOwner);     // 0x00654420
    void* m_pOwner;                             // +0x2C18
    int m_iHandle;                              // +0x2C1C
    int m_iCopy;                                // +0x2C20
};

OwnedWindow::OwnedWindow(int iHandle, void* pOwner) : BaseWindow(iHandle) {
    m_iHandle = iHandle;
    m_pOwner = pOwner;
    m_iCopy = m_iField2C04;
}



bool UI_StartWorldTooltip(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005d2560
    FrameCall kCall;
    kCall.m_pfnHandler = UI_UpdateWorldTooltip;
    kCall.m_pElement = UI_FindMenu(g_idMenuInventory);
    g_pWorldController->m_pMenuController->m_pMenuInputController->AddFrameCall(kCall);
    return true;
}

bool UI_StopWorldTooltip(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005d25b0
    FrameCall kCall;
    kCall.m_pfnHandler = UI_UpdateWorldTooltip;
    kCall.m_pElement = UI_FindMenu(g_idMenuInventory);
    g_pWorldController->m_pMenuController->m_pMenuInputController->RemoveFrameCall(kCall);
    return true;
}
