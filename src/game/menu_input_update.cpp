// MenuInputController: the menus' part of a frame.
#include <game/debug.h>
#include <game/mouse_controller.h>
#include <game/node_transform.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern bool g_bInFrameCalls;           // 0x007d207e
extern UI_ID g_idMenuConsole;          // 0x007d2ecc
extern UI_ID g_idMenuContents;         // 0x007d3098

void UI_RequestClearHelpMenu();        // 0x00595e20
void UI_HideHelpMenu();                // 0x00595fb0
Element* UI_GetMenuOnTop();            // 0x00595290
void UpdateMenuFocus();                // 0x005958e0
void UI_UpdateHelpMenu();              // 0x00596000
void UI_UpdateMapMenu();               // 0x005e9890

MenuInputController::MenuInputController(MenuController* pController) {   // 0x0058e040
    m_pMenuController = pController;
    Reset();
}

inline void MenuInputController::SettleFrameCalls() {
    for (std::vector<FrameCall>::iterator it = m_vFrameCalls.begin(); it != m_vFrameCalls.end();) {
        if (it->m_cState == FrameCall::STATE_REMOVED) {
            it = m_vFrameCalls.erase(it);
        } else {
            if (it->m_cState == FrameCall::STATE_NEW) it->m_cState = (char)it->m_pElement->m_id;
            it++;
        }
    }
}

// Getters, which the game's own code probably had: with the members read directly,
// VC6 expands the vector's erase in SettleFrameCalls, which the original calls.
static inline Element* GetPointerSource(const MenuInputController* pInput) { return pInput->m_pPointerMoveEventSource; }
static inline UI_ID GetID(const Element* pElement) { return pElement->m_id; }
static inline unsigned int GetRequestTime(const Element* pElement) { return pElement->m_iUpdateReqTimestamp; }
static inline bool InMenuMode() { return g_pWorldController->m_bFlagMenuMode; }
static inline UI_ID GetMenuModeRequest() { return g_pWorldController->m_pMenuController->m_idMenuModeRequest; }
static inline std::vector<Element*>& GetMenus() { return g_pUIMainRoot->m_vChildren; }

void MenuInputController::Update(bool bSkipFrameCalls) {   // 0x0058e190
    MouseController* pMouse = g_pWorldController->m_pMouseController;
    int iX = (int)pMouse->m_fCursorX;
    int iY = (int)pMouse->m_fCursorY;
    if (InMenuMode()) {
        if (!KeyboardInput()) UpdateMouse(false);
        ProcessEvents();
        m_bTransitionToMenuMode = true;
        if (InMenuMode() && g_pWorldController->m_pMouseController->m_iCursor != 0 && g_pWorldController->m_pMouseController->m_iCursor != 1) {
            g_pWorldController->m_pMouseController->SetCursor(0, 0);
            NiMatrix3 kRotation;
            kRotation.MakeYRotation(0.0f);
            NODE_TRANSFORM(g_pWorldController->m_pMouseController->GetCurrentCursor())->SetLocalRotation(kRotation);
        }
    } else if (m_bTransitionToMenuMode) {
        UI_RequestClearHelpMenu();
        m_bTransitionToMenuMode = false;
    }
    if (!InMenuMode()) UI_HideHelpMenu();

    if (!bSkipFrameCalls) {
        if (m_vFrameCalls.size()) {
            SettleFrameCalls();
            g_bInFrameCalls = true;
            int iCalls = m_vFrameCalls.size();
            for (int i = 0; i < iCalls; i++) {
                FrameCall kCall = m_vFrameCalls[i];
                if (kCall.m_pElement->m_cTag == 'X' && kCall.m_cState != FrameCall::STATE_NEW && kCall.m_cState != FrameCall::STATE_REMOVED) {
                    int iMenuX = iX;
                    int iMenuY = iY;
                    Element* pMenu = kCall.m_pElement->GetTopLevelParent();
                    if (pMenu->GetPropertyType(UI_PROPERTY_CURSOR_SCALE)) {
                        float fScale = pMenu->GetProperty(UI_PROPERTY_CURSOR_SCALE, 2, 0, 0).m_fFloat;
                        if (fScale >= 0.0f) {
                            iMenuX = (int)(iX * fScale);
                            iMenuY = (int)(iY * fScale);
                        }
                    }
                    kCall.m_pfnHandler(kCall.m_pElement, UI_PROPERTY_STILL_IDLE, iMenuX, iMenuY, kCall.m_pElement);
                }
            }
        }
        g_bInFrameCalls = false;
        SettleFrameCalls();
    }

    if (!GetPointerSource(this)) {
        if (GetMenuModeRequest() == UI_PROPERTY_NULL || GetMenuModeRequest() == g_idMenuContents || (UI_GetMenuOnTop() && GetID(UI_GetMenuOnTop()) == g_idMenuConsole)) UpdateWorldPointer();
    }
    UpdateMenuFocus();
    UI_UpdateHelpMenu();
    if (!InMenuMode()) UI_UpdateMapMenu();
    // Lays out the menus that asked for it. The three left out do so themselves.
    for (Element **pp = GetMenus().begin(), **ppEnd = GetMenus().end(); pp != ppEnd; pp++) {
        if (GetRequestTime(*pp) && GetID(*pp) != g_idMenuMulti && GetID(*pp) != g_idMenuConsole && GetID(*pp) != g_idMenuMagic) {
            (*pp)->PerformLayout(true);
            DebugTrace("@#$ Closed %s", ((std::string*)(*pp)->m_aName)->c_str());
        }
    }
}
