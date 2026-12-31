#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <game/menu_position.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuConsole;
extern UI_ID g_idMenuMulti_main;
extern UI_ID g_idMenuMulti_title_button_1;
extern UI_ID g_idMenuMulti_title_button_2;
extern int g_iHudWidth;
extern int g_iHudHeight;
extern int g_iHudX;
extern int g_iHudY;

void UI_LayoutMultiMenu(int iVisible);
bool UI_DockMenu(Element* pMenu, int iEvent, int iData0, int iData1, Element* pWidget);
bool UI_UndockMenu(Element* pMenu, int iEvent, int iData0, int iData1, Element* pWidget);
bool MenuInventory_Rebuild(Element* pMenu, int iEvent, int iData0, int iData1, Element* pWidget);

static inline Element* FindActiveMenu(UI_ID id) {
    if (g_pWorldController && g_pWorldController->m_pMenuController) {
        Element* pRoot = g_pUIMainRoot;
        for (Element** pp = pRoot->m_vChildren.begin(); pp != pRoot->m_vChildren.end(); ++pp) {
            if ((*pp)->m_id == id) return *pp;
        }
    }
    return 0;
}

static inline int GetEffectiveWidth(Element* pMenu) {
    if (pMenu->m_pParent && pMenu->m_iWidth == UI_PROPERTY_INHERIT) return pMenu->m_pParent->GetResolvedWidth();
    return abs(pMenu->m_iWidth);
}

static inline int GetEffectiveHeight(Element* pMenu) {
    if (pMenu->m_pParent && pMenu->m_iHeight == UI_PROPERTY_INHERIT) return pMenu->m_pParent->GetResolvedHeight();
    return abs(pMenu->m_iHeight);
}

static inline int GetWidthLimit(Element* pMenu) {
    if (pMenu->m_pParent && pMenu->m_iMaxWidth == UI_PROPERTY_INHERIT) return pMenu->m_pParent->GetMaxWidth();
    return pMenu->m_iMaxWidth < 0 ? 0x3fffffff : pMenu->m_iMaxWidth;
}

static inline int GetHeightLimit(Element* pMenu) {
    if (pMenu->m_pParent && pMenu->m_iMaxHeight == UI_PROPERTY_INHERIT) return pMenu->m_pParent->GetMaxHeight();
    return pMenu->m_iMaxHeight < 0 ? 0x3fffffff : pMenu->m_iMaxHeight;
}

static inline void MoveMenuPosition(Element* pMenu, int iX, int iY) {
    if (pMenu->m_iPositionX != iX) pMenu->m_bFlagPosChanged = true;
    pMenu->m_iCachedOffsetX += iX - pMenu->m_iPositionX;
    pMenu->m_iPositionX = iX;
    if (pMenu->m_iPositionY != iY) pMenu->m_bFlagPosChanged = true;
    pMenu->m_iCachedOffsetY += iY - pMenu->m_iPositionY;
    pMenu->m_iPositionY = iY;
}


bool LoadMenuPosition(Element* pElement, UI_ID idOverride) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->GetProperty((int)UI_PROPERTY_SAVABLE_MENU, 0x10, 0, 0).m_eProperty != UI_PROPERTY_TRUE) return false;

    float fVersion = 0.0f;
    int iDocked = -1;
    int iHidden = 0;
    int iHome = 0;
    UI_ID idMode = g_pWorldController->m_pMenuController->m_idMenuModeRequest;
    bool bChanged = false;
    if (idOverride) idMode = idOverride;
    if (idMode == pMenu->m_id) idMode = UI_PROPERTY_NULL;

    bool bPendingLayout = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();

    char* pcKey = g_kThreadSafeStringBuffer.Get();
    char* pcState = g_kThreadSafeStringBuffer.GetSecondary();
    if (idMode != UI_PROPERTY_NULL) {
        const char* pcName = ((const std::string*)pMenu->m_aName)->c_str();
        sprintf(pcKey, "%s-%s", pcName, UI_GetIDName(idMode));
    } else {
        sprintf(pcKey, "%s", ((const std::string*)pMenu->m_aName)->c_str());
    }

    int iMovedHeight;
    if (GetPrivateProfileStringA("MenuStates", pcKey, g_szEmptyString, pcState, 0x200, ".\\Morrowind.ini")) {
        float fHomeWidth, fHomeHeight, fHomeX, fHomeY;
        float fMovedWidth, fMovedHeight, fMovedX, fMovedY;
        sscanf(pcState, "%f  %f %f %f %f   %f %f %f %f   %i %i %i", &fVersion,
               &fHomeWidth, &fHomeHeight, &fHomeX, &fHomeY,
               &fMovedWidth, &fMovedHeight, &fMovedX, &fMovedY, &iHome, &iDocked, &iHidden);
        if (iDocked == 0) iHidden = 0;
        if (fVersion != 1.7f) goto UseDefaultPosition;

        float fViewWidth = g_pWorldController->m_iViewWidth;
        float fViewHeight = g_pWorldController->m_iViewHeight;
        int iHomeWidth = (int)(fViewWidth * fHomeWidth);
        int iHomeHeight = (int)(fViewHeight * fHomeHeight);
        float fHalfWidth = fViewWidth * 0.5f;
        int iHomeX = (int)(fHomeX * (fViewWidth - iHomeWidth) - fHalfWidth);
        float fHalfHeight = fViewHeight * 0.5f;
        int iHomeY = (int)(fHalfHeight + (-(fHomeY * (fViewHeight - iHomeHeight))));
        int iMovedWidth = (int)(fViewWidth * fMovedWidth);
        iMovedHeight = (int)(fViewHeight * fMovedHeight);
        int iMovedX = (int)(fMovedX * (fViewWidth - iMovedWidth) - fHalfWidth);
        int iMovedY = (int)(fHalfHeight + (-(fMovedY * (fViewHeight - iMovedHeight))));

        if (iMovedWidth != pMenu->GetProperty((int)UI_PROPERTY_MOVED_WIDTH, 1, 0, 0).m_iInteger ||
            iMovedHeight != pMenu->GetProperty((int)UI_PROPERTY_MOVED_HEIGHT, 1, 0, 0).m_iInteger ||
            iMovedX != pMenu->GetProperty((int)UI_PROPERTY_MOVED_X, 1, 0, 0).m_iInteger ||
            iMovedY != pMenu->GetProperty((int)UI_PROPERTY_MOVED_Y, 1, 0, 0).m_iInteger ||
            (iHomeWidth != pMenu->GetProperty((int)UI_PROPERTY_HOME_WIDTH, 1, 0, 0).m_iInteger ||
             iHomeHeight != pMenu->GetProperty((int)UI_PROPERTY_HOME_HEIGHT, 1, 0, 0).m_iInteger ||
             iHomeX != pMenu->GetProperty((int)UI_PROPERTY_HOME_X, 1, 0, 0).m_iInteger ||
             iHomeY != pMenu->GetProperty((int)UI_PROPERTY_HOME_Y, 1, 0, 0).m_iInteger) ||
            iHidden != !pMenu->m_bVisibleAtLastUpdate) {
            bChanged = true;
        }

        pMenu->SetProperty(UI_PROPERTY_MOVED_WIDTH, iMovedWidth, 1);
        pMenu->SetProperty(UI_PROPERTY_MOVED_HEIGHT, iMovedHeight, 1);
        pMenu->SetProperty(UI_PROPERTY_MOVED_X, iMovedX, 1);
        pMenu->SetProperty(UI_PROPERTY_MOVED_Y, iMovedY, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_WIDTH, iHomeWidth, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_HEIGHT, iHomeHeight, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_X, iHomeX, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_Y, iHomeY, 1);
        PropertyValue kVisibility;
        kVisibility.m_iInteger = iHidden ? UI_PROPERTY_FALSE : UI_PROPERTY_TRUE;
        pMenu->SetProperty(UI_PROPERTY_MENU_IS_VISIBLE, kVisibility, 0x10);

        if (iHome > 0) {
            PropertyValue kFlag;
            kFlag.m_iInteger = UI_PROPERTY_TRUE;
            pMenu->SetProperty(UI_PROPERTY_MENU_IS_HOME, kFlag, 0x10);
            UIEventCallback pfnMoveHome = (UIEventCallback)pMenu->GetProperty((int)UI_PROPERTY_MOVE_HOME, 0x20, 0, 0).m_pPointer;
            if (!pfnMoveHome) goto UseDefaultPosition;
            pfnMoveHome(pMenu, UI_PROPERTY_MOVE_HOME, 0, 0, pMenu);
        } else {
            if (pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_HOME, 0x10, 0, 0).m_eProperty != UI_PROPERTY_FALSE ||
                GetEffectiveWidth(pMenu) != iMovedWidth || GetEffectiveHeight(pMenu) != iMovedHeight ||
                pMenu->m_iPositionX != iMovedX || pMenu->m_iPositionY != iMovedY) {
                bChanged = true;
            }
            PropertyValue kFlag;
            kFlag.m_iInteger = UI_PROPERTY_FALSE;
            pMenu->SetProperty(UI_PROPERTY_MENU_IS_HOME, kFlag, 0x10);
            pMenu->SetWidth(iMovedWidth);
            pMenu->SetHeight(iMovedHeight);
            MoveMenuPosition(pMenu, iMovedX, iMovedY);
        }
    } else {
UseDefaultPosition:
        if (!FindActiveMenu(g_idMenuMulti)) UI_LayoutMultiMenu(1);
        Element* pMulti = FindActiveMenu(g_idMenuMulti);
        int iWidth, iX, iY;
        if (pMulti) {
            pMulti->FindChild(g_idMenuMulti_main);
            iWidth = g_iHudWidth;
            iMovedHeight = g_iHudHeight;
            iX = g_iHudX;
            iY = g_iHudY;
            if (GetWidthLimit(pMenu) && GetWidthLimit(pMenu) <= iWidth) {
                iX += (iWidth - GetWidthLimit(pMenu)) / 2;
                iWidth = GetWidthLimit(pMenu);
            }
            if (GetHeightLimit(pMenu) && GetHeightLimit(pMenu) <= iMovedHeight) {
                iY -= (iMovedHeight - GetHeightLimit(pMenu)) / 2;
                if (pMenu->m_pParent && pMenu->m_iMaxHeight == (int)UI_PROPERTY_INHERIT) {
                    iMovedHeight = pMenu->m_pParent->GetMaxHeight();
                } else if (pMenu->m_iMaxHeight >= 0) {
                    iMovedHeight = pMenu->m_iMaxHeight;
                } else {
                    iMovedHeight = 0x3fffffff;
                }
            }
        } else {
            iWidth = (int)(g_pWorldController->m_iViewWidth * 0.8f);
            iMovedHeight = (int)(g_pWorldController->m_iViewHeight * 0.8f);
            iX = -(iWidth / 2);
            iY = iMovedHeight / 2;
        }
        iDocked = 1;
        pMenu->SetWidth(iWidth);
        pMenu->SetHeight(iMovedHeight);
        MoveMenuPosition(pMenu, iX, iY);
        pMenu->SetProperty(UI_PROPERTY_MOVED_WIDTH, iWidth, 1);
        pMenu->SetProperty(UI_PROPERTY_MOVED_HEIGHT, iMovedHeight, 1);
        pMenu->SetProperty(UI_PROPERTY_MOVED_X, iX, 1);
        pMenu->SetProperty(UI_PROPERTY_MOVED_Y, iY, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_WIDTH, iWidth, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_HEIGHT, iMovedHeight, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_X, iX, 1);
        pMenu->SetProperty(UI_PROPERTY_HOME_Y, iY, 1);
        PropertyValue kFlag;
        kFlag.m_iInteger = UI_PROPERTY_TRUE;
        pMenu->SetProperty(UI_PROPERTY_MENU_IS_VISIBLE, kFlag, 0x10);
        bChanged = true;
        UI_SaveMenuPosition(pMenu, 0);
    }

    UI_ID idMenu = pMenu->m_id;
    if (UI_GetMainMenuIndex(idMenu) != -1 && idMode == UI_PROPERTY_NULL) {
        if (iDocked > 0) {
            PropertyValue kFlag;
            kFlag.m_iInteger = UI_PROPERTY_TRUE;
            pMenu->SetProperty(UI_PROPERTY_MENU_IS_DOCKED, kFlag, 0x10);
            UI_DockMenu(pMenu, UI_PROPERTY_MENU_IS_DOCKED, 0, 0, pMenu);
        } else {
            PropertyValue kFlag;
            kFlag.m_iInteger = UI_PROPERTY_FALSE;
            pMenu->SetProperty(UI_PROPERTY_MENU_IS_DOCKED, kFlag, 0x10);
            UI_UndockMenu(pMenu, UI_PROPERTY_MENU_IS_DOCKED, 0, 0, pMenu);
        }
        bChanged = true;
    }

    if ((g_pWorldController->m_bFlagEventMenuModeOff || g_pWorldController->m_bFlagMenuMode) &&
        pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_DOCKED, 0x10, 0, 0).m_eProperty == UI_PROPERTY_FALSE) {
        if (pMenu->m_bVisibleAtLastUpdate) {
            bChanged = true;
            pMenu->SetVisible(false);
        }
    } else if (pMenu->m_id != g_idMenuConsole) {
        bool bVisible = !iHidden;
        if (UI_GetMainMenuIndex(pMenu->m_id) != -1 && FindActiveMenu(g_idMenuOptions)) bVisible = false;
        if (iDocked && !g_pWorldController->m_bFlagMenuMode && !g_pWorldController->m_bFlagEventMenuModeOn) bVisible = false;
        if (pMenu->m_bVisibleAtLastUpdate != bVisible) {
            bChanged = true;
            pMenu->SetVisible(bVisible);
            if (pMenu == FindActiveMenu(g_idMenuInventory) && bVisible) {
                if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) pMenu->SetVisible(false);
                else MenuInventory_Rebuild(pMenu, UI_PROPERTY_VISIBILITY_SHOW, 0, 0, pMenu);
            } else if (pMenu == FindActiveMenu(g_idMenuMagic) && bVisible &&
                       g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) {
                pMenu->SetVisible(false);
            }
        }
    }

    Element* pDockButton = pMenu->FindChild(g_idMenuMulti_title_button_1);
    Element* pUndockButton = pMenu->FindChild(g_idMenuMulti_title_button_2);
    if (pDockButton && pUndockButton) {
        bool bDockWasVisible = pDockButton->m_bVisibleAtLastUpdate;
        bool bUndockWasVisible = pUndockButton->m_bVisibleAtLastUpdate;
        if (iDocked < 0) {
            pDockButton->SetVisible(false);
            pUndockButton->SetVisible(false);
        } else if (iDocked == 0) {
            pDockButton->SetVisible(false);
            pUndockButton->SetVisible(true);
        } else {
            pDockButton->SetVisible(true);
            pUndockButton->SetVisible(false);
        }
        if (bDockWasVisible != pDockButton->m_bVisibleAtLastUpdate ||
            bUndockWasVisible != pUndockButton->m_bVisibleAtLastUpdate) bChanged = true;
    }

    if (!bPendingLayout) pMenu->PerformLayout(1);
    return bChanged && bPendingLayout;
}
