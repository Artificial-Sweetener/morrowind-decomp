// Laying out the item tiles of the barter menu. Function names are working names.
#include <math.h>
#include <stdlib.h>
#include <game/inventory_data.h>
#include <game/ui.h>

extern UI_ID g_idMenuBarter_bucket;                 // 0x007d26b6
extern UI_ID g_idMenuBarter_scrollpane;             // 0x007d26e2
extern UI_ID g_idMenuBarter_Thing;                  // 0x007d284c
extern bool g_bUnknown7D2880;                       // 0x007d2880: the tiles have to be laid out again

const int TILE_HEIGHT = 44;

static inline int GetHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline InventoryTile* GetTile(Element* pElement, PropertyKey kKey) {
    return (InventoryTile*)pElement->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

// When the number of tiles that fit in a column has changed, collects all tiles
// in the bucket in their sorted order and deals them out into columns again.
bool __cdecl UI_BarterOnUpdate(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005a3e80
    pElement = UI_FindMenu(g_idMenuBarter);
    PropertyValue kTrue;
    kTrue.m_iInteger = UI_PROPERTY_TRUE;
    pElement->SetProperty(UI_PROPERTY_UPDATE_DISABLE, kTrue, 0x10);
    Element* pScrollPane = pElement->Get58(g_idMenuBarter_scrollpane);
    Element* pFrame = UI_GetScrollPaneFrame(pScrollPane);
    Element* pContent = WidgetScrollPane_GetContentPane(pScrollPane);
    Element* pBucket = pElement->Get58(g_idMenuBarter_bucket);
    int iCount = 0;
    int iLongest = 0;
    for (Element** ppColumn = pContent->m_vChildren.begin(); ppColumn != pContent->m_vChildren.end(); ppColumn++) {
        int iInColumn = 0;
        for (Element** ppTile = (*ppColumn)->m_vChildren.begin(); ppTile != (*ppColumn)->m_vChildren.end(); ppTile++) {
            iInColumn++;
            iCount++;
        }
        iLongest = iLongest > iInColumn ? iLongest : iInColumn;
    }
    int iRows = (int)floor((double)(GetHeightOf(pFrame) / TILE_HEIGHT));
    int iColumns = (int)ceil((float)iCount / iRows);
    if (iRows != iLongest || g_bUnknown7D2880) {
        for (std::vector<Element*>::reverse_iterator itColumn = pContent->m_vChildren.rbegin(); itColumn != pContent->m_vChildren.rend(); ++itColumn) {
            for (std::vector<Element*>::reverse_iterator itTile = (*itColumn)->m_vChildren.rbegin(); itTile != (*itColumn)->m_vChildren.rend(); ++itTile) {
                Element* pTile = *itTile;
                Element** ppPlace = pBucket->m_vChildren.begin();
                for (; ppPlace != pBucket->m_vChildren.end(); ppPlace++) {
                    InventoryTile* pOther = GetTile(*ppPlace, *(PropertyKey*)&g_idMenuBarter_Thing);
                    if (pOther->IsSortedBefore(GetTile(pTile, *(PropertyKey*)&g_idMenuBarter_Thing))) break;
                }
                pTile->MoveToParent(pBucket, (int)ppPlace);
            }
        }
        bool bNewColumn = false;
        Element** ppColumn = pContent->m_vChildren.begin();
        std::vector<Element*>::reverse_iterator itTile = pBucket->m_vChildren.rbegin();
        for (int i = 0; i < iColumns; i++) {
            Element* pColumn = *ppColumn;
            if (ppColumn == pContent->m_vChildren.end()) bNewColumn = true;
            if (bNewColumn) {
                pColumn = pContent->CreateBlock(UI_PROPERTY_NULL, false);
                pColumn->SetAutoWidth(true);
                pColumn->SetAutoHeight(true);
                PropertyValue kDown;
                kDown.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
                pColumn->SetProperty(UI_PROPERTY_FLOW, kDown, 0x10);
            }
            for (int j = 0; j < iRows; j++) {
                if (itTile != pBucket->m_vChildren.rend()) {
                    (*itTile)->MoveToParent(pColumn, 0);
                    itTile = pBucket->m_vChildren.rbegin();
                }
            }
            if (!bNewColumn) ppColumn++;
        }
        g_bUnknown7D2880 = true;
        if ((Property)iEvent == UI_PROPERTY_UPDATE) {
            pElement->TimingUpdate();
            pElement->PerformLayout(1);
        }
    }
    UI_ScrollPane_UpdateScrollBars(pElement);
    g_bUnknown7D2880 = false;
    PropertyValue kFalse;
    kFalse.m_iInteger = UI_PROPERTY_FALSE;
    pElement->SetProperty(UI_PROPERTY_UPDATE_DISABLE, kFalse, 0x10);
    return true;
}
