// The local map marks the doors the player has been close to.
#include <math.h>
#include <stdlib.h>
#include <game/ui.h>

extern UI_ID g_idMenuMap_local_player;    // 0x007d4642
extern UI_ID g_idMenuMap_pane;            // 0x007d4750

void UI_UncoverMapDoor(Element* pElement);    // 0x005eddd0

// NOT MATCHING YET (0x005ef890): 362 bytes, sizes agree; the child counter is
// kept in ecx here and in ebp by the original.
void UI_UncoverNearbyMapDoors() {   // 0x005ef890
    Element* pMenu = UI_FindMenu((unsigned short)g_idMenuMap);
    if (pMenu) {
        bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
        pMenu->TimingUpdate();
        Element* pPane = pMenu->FindChild((unsigned short)g_idMenuMap_pane);
        Element* pPlayer = pMenu->FindChild((unsigned short)g_idMenuMap_local_player);
        int iX = pPlayer->m_iPositionX;
        int iY = pPlayer->m_iPositionY;
        int iChild = 0;
        Element** it = pPane->m_vChildren.begin();
        Element** itEnd = pPane->m_vChildren.end();
        for (; it != itEnd; ++it) {
            // The first two children are not markers.
            if (++iChild > 2 && !(*it)->m_bVisibleAtLastUpdate) {
                int iMarkerX = (*it)->m_iPositionX;
                int iMarkerY = (*it)->m_iPositionY;
                if ((int)sqrt((double)((__max(iX, iMarkerX) - __min(iX, iMarkerX)) * (__max(iX, iMarkerX) - __min(iX, iMarkerX))
                                       + (__max(iY, iMarkerY) - __min(iY, iMarkerY)) * (__max(iY, iMarkerY) - __min(iY, iMarkerY))))
                    < 64)
                    UI_UncoverMapDoor(*it);
            }
        }
        if (!bWaiting) pMenu->PerformLayout(1);
    }
}
