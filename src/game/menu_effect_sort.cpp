// The enchanting and spellmaking menus keep their effect lists sorted by
// name (a bubble sort over the list's children).
#include <string.h>
#include <game/ui.h>
#include <game/world_controller.h>

// What an effect row's property points to, as far as used here.
struct EffectRowData {
    char m_pad00[0x10];
    int m_iEffect;       // +0x10
};

static inline Element* GetElementProperty(Element* pMenu, PropertyKey kKey) {
    return (Element*)pMenu->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline const char* GetEffectName(Element* pRow, const UI_ID& idProperty) {
    PropertyKey kKey;
    kKey.m_id = idProperty;
    EffectRowData* pData = (EffectRowData*)pRow->GetProperty(kKey, 8, 0, 0).m_pPointer;
    int iEffect = pData->m_iEffect;
    return (const char*)g_pWorldController->GetGameSettingValue(g_aiMagicEffectNameSettings[iEffect]);
}

#define SORT_EFFECTS(Name, menu, scroll, row) \
void Name() { \
    Element* pMenu = UI_FindMenu(menu); \
    if (!pMenu) return; \
    PropertyKey kScroll = *(PropertyKey*)&scroll; \
    Element* pPane = WidgetScrollPane_GetContentPane(GetElementProperty(pMenu, kScroll)); \
    if (!pPane) return; \
    std::vector<Element*>& vRows = pPane->m_vChildren; \
    bool bSorted; \
    do { \
        bSorted = true; \
        int iCount = vRows.size(); \
        for (int i = 0; i < iCount; i++) { \
            const char* pcName = GetEffectName(vRows[i], row); \
            for (int j = i + 1; j < iCount; j++) { \
                Element* pOther = vRows[j]; \
                if (_stricmp(pcName, GetEffectName(pOther, row)) > 0) { \
                    pOther->SwapWithPrevious(1); \
                    bSorted = false; \
                } \
            } \
        } \
    } while (!bSorted); \
}

SORT_EFFECTS(UI_SortEnchantingMenu, g_idMenuEnchantment, g_idMenuEnchantment_EffectsScroll, g_idMenuEnchantment_Effect)
SORT_EFFECTS(UI_SortSpellmakingMenu, g_idMenuSpellmaking, g_idMenuSpellmaking_EffectsScroll, g_idMenuSpellmaking_Effect)
