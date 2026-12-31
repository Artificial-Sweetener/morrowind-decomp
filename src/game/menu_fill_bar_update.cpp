// Updating a fill bar that the stats menu and the HUD both have.
#include <math.h>
#include <game/ui.h>

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

void UI_UpdateFillBar(UI_ID id, float fCurrent, float fMax) {   // 0x006262d0
    Element* pMenu = UI_FindMenu((unsigned short)g_idMenuStat);
    if (!pMenu) return;
    int iMenus = 1;
    Element* pHud = UI_FindMenu((unsigned short)g_idMenuMulti);
    if (pHud) iMenus = 2;
    for (int i = 0; i < iMenus; i++) {
        Element* pBar = pMenu->FindChild(id);
        if (pBar) {
            bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
            PropertyKey kKey;
            kKey.m_id = g_idPartFillbar_current;
            // Only whole points are shown.
            if ((int)floor(fCurrent + 0.5f) != (int)floor(pBar->GetProperty(kKey, 2, 0, 0).m_fFloat + 0.5f)) {
                pMenu->TimingUpdate();
                pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_current, ValueOf(fCurrent), 2);
                pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_max, ValueOf(fMax), 2);
                if (!bWaiting && pMenu != pHud) pMenu->PerformLayout(1);
            }
            pMenu = pHud;
        }
    }
}
