// Refresh the inventory selection menu, reusing entries for the same item.
#include <algorithm>
#include <game/actor.h>
#include <game/light.h>
#include <game/object_type.h>
#include <game/ui.h>

extern UI_ID g_idMenuInventorySelect;
extern UI_ID g_idPartScrollPane_pane;
extern UI_ID g_idMenuInventorySelect_container;
extern UI_ID g_idMenuInventorySelect_end_marker;
extern UI_ID g_idMenuInventorySelect_object;
extern PropertyKey g_kMenuInventorySelect_extra;  // Four-byte view of the extra ID at 0x007d3c48.
extern UI_ID g_idMenuInventorySelect_count;
extern UI_ID g_idMenuInventorySelect_filter_object;
extern UI_ID g_idMenuInventorySelect_filter_extra;
extern void (*g_pfnSelectFilter)();

typedef bool (*InventorySelectFilter)(Element*, int, int, int, Element*);
bool UI_CompareInventoryChoices(Element* pLeft, Element* pRight);   // 0x005d4420
void UI_AddInventoryChoice(Element* pPane, BaseObject* pObject, ItemData* pData, int iCount);   // 0x005d46b0
void UI_UpdateSelectCount(Element* pElement);   // 0x005d4980

// Only entries before the marker are available for reuse.
static inline Element* FindChoice(Element* pPane, BaseObject* pObject, ItemData* pData, Element*& pChoice) {
    for (unsigned int j = 0; j < pPane->m_vChildren.size(); ++j) {
        Element* pChild = pPane->m_vChildren[j];
        pChoice = pChild;
        if (pChild->m_id == g_idMenuInventorySelect_end_marker) {
            pChoice = 0;
            return 0;
        }
        PropertyKey kObject;
        kObject.m_id = g_idMenuInventorySelect_object;
        if (pChild->GetProperty(kObject, 8, 0, 0).m_pPointer != pObject) continue;
        PropertyKey kExtra = g_kMenuInventorySelect_extra;
        if (pChild->GetProperty(kExtra, 8, 0, 0).m_pPointer == pData) return pChild;
    }
    return pChoice;
}

static inline IteratedList::Node* BeginChoices(Element* pPane, IteratedList& rkStacks, Element*& pChoice) {
    pChoice = 0;
    pPane->CreateBlock(g_idMenuInventorySelect_end_marker, false);
    return rkStacks.GetFirst();
}

static inline void RefreshChoices(Element* pPane) {
    unsigned int i;
    for (i = 0; i < pPane->m_vChildren.size(); ++i)
        UI_UpdateSelectCount(pPane->m_vChildren[i]);
    std::sort(pPane->m_vChildren.begin(), pPane->m_vChildren.end(), UI_CompareInventoryChoices);
}

// 0x005d3e70 (TES3_UpdateInventorySelectTiles)
int UI_FillInventorySelectMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuInventorySelect);
    if (!pMenu) return 0;

    Element* pPane = pMenu->Get58(g_idPartScrollPane_pane);
    int iChoices = 0;
    // A local UI_ID selects the short overload and keeps the pane save after the id store.
    UI_ID idContainer = g_idMenuInventorySelect_container;
    Inventory* pInventory = (Inventory*)pMenu->GetProperty(idContainer, 8, 0, 0).m_pPointer;
    IteratedList& rkStacks = pInventory->m_kItemStacks;
    Element* pChoice;
    for (IteratedList::Node* pNode = BeginChoices(pPane, rkStacks, pChoice); pNode; pNode = pNode->m_pNext) {
        ItemStack* pStack = (ItemStack*)pNode->m_pData;
        BaseObject* pObject = pStack->m_pObject;
        ItemDataArray* pVariables = pStack->m_pVariables;
        int iTotal = pStack->m_iCount;
        int i = 0;
        if (iTotal > 0) {
            int iRemaining = iTotal;
            for (;;) {
                // Items with individual data get one row each. Group the rest.
                ItemData* pData;
                int iCount;
                if (pVariables && (unsigned int)i < pVariables->m_uiSize) {
                    pData = pVariables->m_pData[i];
                    iCount = 1;
                } else {
                    pData = 0;
                    iCount = iRemaining;
                }

                pMenu->SetProperty(g_idMenuInventorySelect_filter_object, (int)pObject, 8);
                pMenu->SetProperty(g_idMenuInventorySelect_filter_extra, (int)pData, 8);
                bool bShow = false;
                if (g_pfnSelectFilter) {
                    bShow = ((InventorySelectFilter)g_pfnSelectFilter)(pMenu, UI_PROPERTY_NULL, 0, 0, pMenu);
                } else {
                    Element* pSelect = UI_FindMenu(g_idMenuInventorySelect);
                    if (pSelect) {
                        BaseObject* pFilter = (BaseObject*)pSelect->GetPointerProperty(
                            (unsigned short)g_idMenuInventorySelect_filter_object, 0);
                        if (pFilter) {
                            UI_GetInventorySelectFilterExtra();
                            bShow = pFilter->m_kObjectType.Get() != OBJECT_TYPE_LIGHT
                                || (((Light*)pFilter)->m_uiFlags & 2);
                        }
                    }
                }
                if (bShow) {
                    if (FindChoice(pPane, pObject, pData, pChoice)) {
                        pChoice->MoveToParent(pPane, 0);
                        pChoice->SetProperty(g_idMenuInventorySelect_count, iCount, 1);
                    } else {
                        UI_AddInventoryChoice(pPane, pObject, pData, iCount);
                    }
                    ++iChoices;
                }
                if (!pVariables || (unsigned int)i >= pVariables->m_uiSize) break;
                ++i;
                --iRemaining;
                if (i >= iTotal) break;
            }
        }
    }

    // The marker separates the old entries from those moved or added this pass.
    unsigned int i;
    for (i = 0; i < pPane->m_vChildren.size(); ++i) {
        Element* pChild = pPane->m_vChildren[0];
        if (pChild->m_id == g_idMenuInventorySelect_end_marker) i = pPane->m_vChildren.size();
        delete pChild;
    }
    RefreshChoices(pPane);
    return iChoices;
}
