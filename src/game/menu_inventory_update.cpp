// Laying out the inventory menu: the item tiles, the character's picture and
// the armor rating.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <game/inventory_data.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern "C" __declspec(dllimport) int sprintf(char* pcBuffer, const char* pcFormat, ...);
void UI_UpdateInventoryPaperDoll();                 // 0x005cab40
extern UI_ID g_idMenuInventory_ArmorRating;         // 0x007d3b1c
extern UI_ID g_idMenuInventory_CharacterImage;      // 0x007d3a9c
extern UI_ID g_idMenuInventory_Thing;               // 0x007d3a70
extern UI_ID g_idMenuInventory_Weightbar;           // 0x007d3a64
extern UI_ID g_idMenuInventory_bucket;              // 0x007d3908
extern UI_ID g_idMenuInventory_character_box;       // 0x007d3b5c
extern UI_ID g_idMenuInventory_scrollpane;          // 0x007d3b44

const int TILE_HEIGHT = 44;
const int MIN_WEIGHTBAR_WIDTH = 60;
const int MIN_WIDTH_FOR_RATING_LABEL = 72;

static inline int GetWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == (int)UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}
static inline int GetHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == (int)UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}
static inline int GetPaddingTop(Element* pElement) {
    if (pElement->m_iPaddingTop <= 0) return pElement->m_iPaddingAllSides;
    return pElement->m_iPaddingTop;
}
static inline int GetPaddingBottom(Element* pElement) {
    if (pElement->m_iPaddingBottom <= 0) return pElement->m_iPaddingAllSides;
    return pElement->m_iPaddingBottom;
}
static inline int GetBorderTop(Element* pElement) {
    if (pElement->m_iBorderTop <= 0) return pElement->m_iBorderAllSides;
    return pElement->m_iBorderTop;
}
static inline int GetBorderBottom(Element* pElement) {
    if (pElement->m_iBorderBottom <= 0) return pElement->m_iBorderAllSides;
    return pElement->m_iBorderBottom;
}
static inline InventoryTile* GetTile(Element* pElement, PropertyKey kKey) {
    return (InventoryTile*)pElement->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

// When the number of tiles that fit in a column has changed, or an update was
// requested, collects all tiles in the bucket in their sorted order and deals
// them out into columns again. Then the character's picture gets a size that
// fits its box, and the armor rating its text.
bool MenuInventory_OnUpdate(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x005cadd0
    pElement = UI_FindMenu(g_idMenuInventory);
    if (pElement) {
        PropertyValue kTrue;
        kTrue.m_iInteger = UI_PROPERTY_TRUE;
        pElement->SetProperty(UI_PROPERTY_UPDATE_DISABLE, kTrue, 0x10);
        Element* pScrollPane = pElement->FindChild(g_idMenuInventory_scrollpane);
        Element* pFrame = UI_GetScrollPaneFrame(pScrollPane);
        Element* pContent = WidgetScrollPane_GetContentPane(pScrollPane);
        Element* pBucket = pElement->FindChild(g_idMenuInventory_bucket);
        bool bBusy = pElement->m_iUpdateReqTimestamp != 0;
        pElement->TimingUpdate();
        int iCount = 0;
        int iLongest = 0;
        for (Element** ppColumn = pContent->m_vChildren.begin(); ppColumn != pContent->m_vChildren.end(); ppColumn++) {
            int iInColumn = 0;
            for (Element** ppTile = (*ppColumn)->m_vChildren.begin(); ppTile != (*ppColumn)->m_vChildren.end(); ppTile++) {
                if ((*ppTile)->m_bVisible) {
                    iInColumn++;
                    iCount++;
                }
            }
            iLongest = iLongest > iInColumn ? iLongest : iInColumn;
        }
        for (Element** ppTile = pBucket->m_vChildren.begin(); ppTile != pBucket->m_vChildren.end(); ppTile++) iCount++;
        int iRows = (int)floor((double)(GetHeightOf(pFrame) / TILE_HEIGHT)) < 1 ? 1 : (int)floor((double)(GetHeightOf(pFrame) / TILE_HEIGHT));
        int iColumns = (int)ceil((float)iCount / iRows);
        if (iRows != iLongest || g_bMenuInventoryUpdateRequested) {
            for (std::vector<Element*>::reverse_iterator itColumn = pContent->m_vChildren.rbegin(); itColumn != pContent->m_vChildren.rend(); ++itColumn) {
                for (std::vector<Element*>::reverse_iterator itTile = (*itColumn)->m_vChildren.rbegin(); itTile != (*itColumn)->m_vChildren.rend(); ++itTile) {
                    Element* pTileElement = *itTile;
                    InventoryTile* pTile = GetTile(pTileElement, *(PropertyKey*)&g_idMenuInventory_Thing);
                    if (pTile->m_uiFlags != TILE_FLAGS_EQUIPPED) {
                        if (!strcmp("Textures\\menu_icon_magic_equip.tga", pTileElement->GetFilename())) {
                            pTileElement->SetIcon("Textures\\menu_icon_magic.tga");
                        } else if (!strcmp("Textures\\menu_icon_equip.tga", pTileElement->GetFilename())) {
                            pTileElement->SetIcon("Textures\\menu_icon_none.tga");
                        }
                        pTileElement->m_fAlpha = 1.0f;
                        pTileElement->m_bFlagColourChanged = true;
                    }
                    Element** ppPlace = pBucket->m_vChildren.begin();
                    for (; ppPlace != pBucket->m_vChildren.end(); ppPlace++) {
                        if (GetTile(*ppPlace, *(PropertyKey*)&g_idMenuInventory_Thing)->IsSortedBefore(pTile)) break;
                    }
                    pTileElement->MoveToParent(pBucket, ppPlace);
                }
            }
            std::vector<Element*>::reverse_iterator itTile = pBucket->m_vChildren.rbegin();
            bool bNewColumn = false;
            Element** ppColumn = pContent->m_vChildren.begin();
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
            g_bMenuInventoryUpdateRequested = true;
            pElement->PerformLayout(1);
        }
        pElement->TimingUpdate();
        Element* pBox = pElement->FindChild(g_idMenuInventory_character_box);
        Element* pImage = pElement->FindChild(g_idMenuInventory_CharacterImage);
        Element* pRating = pElement->FindChild(g_idMenuInventory_ArmorRating);
        int iBox = GetHeightOf(pBox);
        int iBottom = GetPaddingBottom(pBox);
        int iTop = GetPaddingTop(pBox);
        int iRating = GetHeightOf(pRating);
        int iRatingBottom = GetBorderBottom(pRating);
        int iRatingTop = GetBorderTop(pRating);
        int iHeight = iBox - iBottom - iTop - iRating - iRatingBottom - iRatingTop;
        int iWidth = GetWidthOf(pImage);   // the original computes this width and never uses it
        float fWidth = iHeight * 0.5f;
        iWidth = (int)floor(fWidth + 0.5f);
        if (iWidth != GetWidthOf(pImage) || iHeight != GetHeightOf(pImage)) g_bMenuInventoryUpdateRequested = true;
        pImage->SetProperty(UI_PROPERTY_WIDTH, iWidth, 1);
        pImage->SetProperty(UI_PROPERTY_HEIGHT, iHeight, 1);
        Element* pWeightbar = pElement->FindChild(g_idMenuInventory_Weightbar);
        int iBarWidth = iWidth + 8;
        if (iBarWidth <= MIN_WEIGHTBAR_WIDTH) iBarWidth = MIN_WEIGHTBAR_WIDTH;
        pWeightbar->SetWidth(iBarWidth);
        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
        if (g_bMenuInventoryUpdateRequested) {
            if (iWidth < MIN_WIDTH_FOR_RATING_LABEL) {
                sprintf(pcBuffer, "%d", (int)g_pWorldController->GetMobilePlayer()->CalculateArmorRating(0));
            } else {
                sprintf(pcBuffer, "%s: %d", (const char*)g_pWorldController->GetGameSettingValue(0x3E),
                        (int)g_pWorldController->GetMobilePlayer()->CalculateArmorRating(0));
            }
            pRating->SetText(pcBuffer);
            if (g_bMenuInventoryUpdateRequested) {
                UI_UpdateInventoryPaperDoll();
                pElement->PerformLayout(1);
            }
        }
        if (!bBusy) pElement->m_iUpdateReqTimestamp = 0;
        pBox->SetVisible(true);
        g_bMenuInventoryUpdateRequested = false;
        UI_ScrollPane_UpdateScrollBars(pElement);
        PropertyValue kFalse;
        kFalse.m_iInteger = UI_PROPERTY_FALSE;
        pElement->SetProperty(UI_PROPERTY_UPDATE_DISABLE, kFalse, 0x10);
    }
    return true;
}
