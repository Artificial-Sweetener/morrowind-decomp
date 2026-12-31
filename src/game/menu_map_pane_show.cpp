// Bringing the map menu's two panes up to date.
#include <game/ui.h>

extern UI_ID g_idMenuMap_world;                     // 0x007d476c
extern UI_ID g_idMenuMap_local;                     // 0x007d4640
extern UI_ID g_idMenuMap_map_pane;                  // 0x007d45f0

void __cdecl UI_UpdateMapMenu() {   // 0x005e9890
    Element* pMenu = UI_FindMenu(g_idMenuMap);
    if (pMenu && pMenu->m_iUpdateReqTimestamp) {
        if (!pMenu->m_bVisibleAtLastUpdate) {
            pMenu->PerformLayout(1);
            return;
        }
        Element* pWorld = pMenu->Get58(g_idMenuMap_world);
        Element* pLocal = pMenu->Get58(g_idMenuMap_local);
        bool bWorldShown = pWorld->m_bVisibleAtLastUpdate;
        bool bLocalShown = pLocal->m_bVisibleAtLastUpdate;
        Element* pPanes = pLocal->Get58(g_idMenuMap_map_pane);
        Element** ppRow = pPanes->m_vChildren.begin();
        Element** ppRowEnd = pPanes->m_vChildren.end();
        while (ppRow != ppRowEnd) {
            Element* pRow = *ppRow++;
            Element** ppTile = pRow->m_vChildren.begin();
            Element** ppTileEnd = pRow->m_vChildren.end();
            if (ppTile != ppTileEnd) {
                do {
                    Element* pTile = *ppTile++;
                    pTile->m_bFlagContentChanged = false;
                } while (ppTile != ppTileEnd);
            }
        }
        pMenu->PerformLayout(1);
        if (!bWorldShown) {
            pWorld->SetVisible(false);
            pWorld->m_pSceneNode->SetAppCulled(true);
            pWorld->m_pSceneNode->Update(0.0f, true, true);
        }
        if (!bLocalShown) {
            pLocal->SetVisible(false);
            pLocal->m_pSceneNode->SetAppCulled(true);
            pLocal->m_pSceneNode->Update(0.0f, true, true);
        }
    }
}
