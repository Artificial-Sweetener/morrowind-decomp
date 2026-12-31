#include <stdio.h>
#include <windows.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

#include <string.h>
void UI_SaveMenuPosition(Element* pElement, int) {
    if (g_pWorldController->m_bFlagMenuMode && pElement) {
        Element* pMenu = pElement->GetTopLevelParent();
        char* pcKey = g_kThreadSafeStringBuffer.Get();
        char* pcValue = g_kThreadSafeStringBuffer.GetSecondary();
        UI_ID idRequested = g_pWorldController->m_pMenuController->m_idMenuModeRequest;
        int iKeyLength;
        if (idRequested != pMenu->m_id && idRequested != UI_PROPERTY_NULL) {
            const char* pcName = ((const std::string*)pMenu->m_aName)->c_str();
            iKeyLength = sprintf(pcKey, "%s-%s", pcName, UI_GetIDName(idRequested));
        } else {
            iKeyLength = sprintf(pcKey, "%s", ((const std::string*)pMenu->m_aName)->c_str());
        }

        char acPadding[] = "                                ";
        acPadding[sizeof(acPadding) - 1 - iKeyLength] = 0;

        const float fViewWidth = g_pWorldController->m_iViewWidth;
        const float fViewHeight = g_pWorldController->m_iViewHeight;
        const float fMovedWidth = pMenu->GetProperty((int)UI_PROPERTY_MOVED_WIDTH, 1, 0, 0).m_iInteger;
        const float fMovedHeight = pMenu->GetProperty((int)UI_PROPERTY_MOVED_HEIGHT, 1, 0, 0).m_iInteger;
        const int iMovedX = pMenu->GetProperty((int)UI_PROPERTY_MOVED_X, 1, 0, 0).m_iInteger;
        const int iMovedY = pMenu->GetProperty((int)UI_PROPERTY_MOVED_Y, 1, 0, 0).m_iInteger;
        const float fHomeWidth = pMenu->GetProperty((int)UI_PROPERTY_HOME_WIDTH, 1, 0, 0).m_iInteger;
        const float fHomeHeight = pMenu->GetProperty((int)UI_PROPERTY_HOME_HEIGHT, 1, 0, 0).m_iInteger;
        const int iHomeX = pMenu->GetProperty((int)UI_PROPERTY_HOME_X, 1, 0, 0).m_iInteger;
        const int iHomeY = pMenu->GetProperty((int)UI_PROPERTY_HOME_Y, 1, 0, 0).m_iInteger;
        const Property eDocked = pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_DOCKED, 0x10, 0, 0).m_eProperty;
        const Property eHome = pMenu->GetProperty((int)UI_PROPERTY_MENU_IS_HOME, 0x10, 0, 0).m_eProperty;

        const float fHalfHeight = fViewHeight * 0.5f;
        const float fHalfWidth = fViewWidth * 0.5f;

        const float fCoordinateMovedX = iMovedX;
        const float fOffsetMovedX = (fCoordinateMovedX + fHalfWidth);
        const float fAvailableMovedX = (float)((fViewWidth - fMovedWidth));
        const float fFractionMovedX = fOffsetMovedX / fAvailableMovedX;
        const float fFractionMovedWidth = fMovedWidth / fViewWidth;

        const float fCoordinateMovedY = iMovedY;
        const float fAvailableMovedY = (fViewHeight - fMovedHeight);
        const float fFractionMovedY = (fHalfHeight - fCoordinateMovedY) / fAvailableMovedY;
        const float fFractionMovedHeight = fMovedHeight / fViewHeight;

        const float fAvailableHomeX = fViewWidth - fHomeWidth;
        const float fCoordinateHomeY = iHomeY;
        const float fAvailableHomeY = fViewHeight - fHomeHeight;
        sprintf(pcValue, "1.7 %s %7.4f %7.4f %7.4f %7.4f   %7.4f %7.4f %7.4f %7.4f  %i %i %i",
                acPadding,
                fHomeWidth / fViewWidth, fHomeHeight / fViewHeight,
                (iHomeX + fHalfWidth) / fAvailableHomeX,
                (fHalfHeight - fCoordinateHomeY) / fAvailableHomeY,
                fFractionMovedWidth, fFractionMovedHeight,
                fFractionMovedX, fFractionMovedY,
                eHome == UI_PROPERTY_TRUE, eDocked == UI_PROPERTY_TRUE, !pMenu->m_bVisible);

        UI_ID idMenu;
        memcpy(&idMenu, &pMenu->m_id, sizeof(idMenu));
        UI_GetMainMenuIndex(idMenu);
        WritePrivateProfileStringA("MenuStates", pcKey, pcValue, ".\\Morrowind.ini");
    }
}
