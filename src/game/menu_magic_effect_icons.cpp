// The magic menu and the HUD share one icon per active effect.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/data_handler.h>
#include <game/iterated_list.h>
#include <game/magic_effect.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMagicMenu_icons_list;
extern UI_ID g_idMagicMenu_t_icon_row_1;
extern UI_ID g_idMagicMenu_t_icon_row_2;
extern UI_ID g_idMagicMenu_t_icon_row_3;
extern UI_ID g_idMagicMenu_NumberIcons;           // 0x007d42d4
extern UI_ID g_idMagicMenu_Icons;                 // 0x007d433c
extern UI_ID g_idMenuMulti_magic_icons_layout;
extern UI_ID g_idMenuMulti_magic_icons_1;
extern UI_ID g_idMenuMulti_magic_icons_2;
extern UI_ID g_idMenuMulti_magic_icons_3;
extern UI_ID g_idMenuMulti_magic_icons_box;

bool UI_ShowMagicEffectHelp(Element*, int, int, int, Element*);   // 0x005e4fc0
bool UI_MagicMenuLimitSize();

struct DeferredCall {
    Element* m_pElement;
    bool (*m_pfnHandler)();
    int m_iUnused;
};
struct CallSink {
    void Push(DeferredCall kCall);
};

struct IconSource {
    MagicSourceInstance* m_pSource;    // +0x00
    BaseObject* m_pItem;               // +0x04
    int m_iUnknown08;                  // +0x08
    int m_iDuration;                   // +0x0C
};
MW_ASSERT_SIZE(IconSource, 0x10);

struct EffectIcon {
    MagicEffect* m_pEffect;            // +0x00
    IteratedList m_kSources;           // +0x04
    MagicSourceInstance* m_pFadeSource; // +0x18
    Element* m_pMenuIcon;              // +0x1C
    Element* m_pHudIcon;               // +0x20
    int m_iDuration;                   // +0x24
    bool m_bAbility;                   // +0x28
};
MW_ASSERT_SIZE(EffectIcon, 0x2C);
MW_ASSERT_OFFSET(EffectIcon, m_pFadeSource, 0x18);
MW_ASSERT_OFFSET(EffectIcon, m_bAbility, 0x28);

extern IteratedList g_kBirthSignList;    // 0x007d4398: the magic menu's effect groups

static inline int GetWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT)
        return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetLeftPadding(Element* pElement) {
    return pElement->m_iPaddingLeft > 0 ? pElement->m_iPaddingLeft : pElement->m_iPaddingAllSides;
}

static inline int GetRightPadding(Element* pElement) {
    if (pElement->m_iPaddingRight <= 0) return pElement->m_iPaddingAllSides;
    return pElement->m_iPaddingRight;
}

static inline void ResolveIconPath(MagicEffect* pEffect) {
    bool bEmpty = false;
    if (!strlen(pEffect->m_szIcon)) bEmpty = true;
    char* pcIcon = g_kThreadSafeStringBuffer.Get();
    sprintf(pcIcon, "%s\\%s", "Icons", pEffect->m_szIcon);
    if (!ResolveAssetPath(pcIcon, 0) || bEmpty) {
        sprintf(pcIcon, "%s\\Default Icon.tga", "Icons");
        ResolveAssetPath(pcIcon, 0);
    }
}

// The original reads NumberIcons from the list sentinel after the active effect loop.
static inline void SetIconProperties(Element* pImage, EffectIcon* pIcon, const ActiveMagicEffectIterator& itEnd) {
    PropertyValue kValue;
    kValue.m_iInteger = 0;
    pImage->SetProperty(UI_PROPERTY_BORDER, kValue, 1);
    kValue.m_iInteger = 0;
    pImage->SetProperty(UI_PROPERTY_PADDING, kValue, 1);
    kValue.m_iInteger = (*itEnd).m_ucMagicInstanceEffectIndex;
    pImage->SetProperty((unsigned short)g_idMagicMenu_NumberIcons, kValue, 1);
    pImage->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowMagicEffectHelp, 0x20);
    kValue.m_pPointer = pIcon;
    pImage->SetProperty((unsigned short)g_idMagicMenu_Icons, kValue, 8);
}

void UpdateActiveMagicEffectIcons() {   // 0x005e2480
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return;

    PropertyKey kKey = *(PropertyKey*)&g_idMagicMenu_icons_list;
    Element* pList = (Element*)pMenu->GetProperty(kKey, 8, 0, 0).m_pPointer;
    Element* pFirst = pList->Get58(g_idMagicMenu_t_icon_row_1);
    Element* pSecond = pList->Get58(g_idMagicMenu_t_icon_row_2);
    Element* pThird = pList->Get58(g_idMagicMenu_t_icon_row_3);
    // ResolveIconPath writes to the same buffer on this thread.
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    pFirst->DestroyChildren();
    pSecond->DestroyChildren();
    pThird->DestroyChildren();

    for (IteratedList::Node* p = g_kBirthSignList.GetFirst(); p; p = g_kBirthSignList.GetNext()) {
        EffectIcon* pIcon = (EffectIcon*)p->m_pData;
        for (IteratedList::Node* q = pIcon->m_kSources.GetFirst(); q; q = pIcon->m_kSources.GetNext())
            delete (IconSource*)q->m_pData;
        pIcon->m_kSources.RemoveAll();
        delete pIcon;
    }
    g_kBirthSignList.RemoveAll();

    Element* pRow;
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    int iCount = 0;
    ActiveMagicEffectIterator it = pPlayer->m_kActiveMagicEffects.begin();
    for (; it != pPlayer->m_kActiveMagicEffects.end(); it++) {
        MagicEffect* pEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect((*it).m_sMagicEffectID);
        if (pEffect) {
            MagicSourceInstance* pSource = g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(
                (*it).m_uiMagicInstanceSerial);
            if (pSource) {
                EffectIcon* pIcon = 0;
                bool bSearching = true;
                for (IteratedList::Node* p = g_kBirthSignList.GetFirst(); p && bSearching; p = g_kBirthSignList.GetNext()) {
                    EffectIcon* pGroup = (EffectIcon*)p->m_pData;
                    if (pGroup->m_pEffect == pEffect) {
                        pIcon = pGroup;
                        bSearching = false;
                    }
                }

                IconSource* pEntry = new IconSource;
                pEntry->m_pSource = pSource;
                for (int i = 0; i < 8; i++) {
                    // Keeping just the wanted ID in a local lets VC6 spill the group and iterator.
                    int iWanted = pEffect->m_iID;
                    if (pSource->m_kSourceCombo.m_pSpell->m_akEffects[i].m_sEffectID == iWanted)
                        pEntry->m_iDuration = pSource->m_kSourceCombo.m_pSpell->m_akEffects[i].m_iDuration;
                }
                if (!pSource->m_kCastingItem.m_pObject)
                    pEntry->m_pItem = 0;
                else
                    pEntry->m_pItem = pSource->m_kCastingItem.m_pObject;

                if (pIcon) {
                    if (pSource->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_ABILITY)
                        pIcon->m_bAbility = true;
                    pIcon->m_kSources.AddTail(pEntry);
                } else {
                    pIcon = new EffectIcon;
                    if (pSource->m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_ABILITY)
                        pIcon->m_bAbility = true;
                    else
                        pIcon->m_bAbility = false;
                    pIcon->m_pEffect = pEffect;
                    pIcon->m_kSources.AddTail(pEntry);
                    g_kBirthSignList.AddTail(pIcon);
                }
            }
        }
    }

    // The menu fits 21 icons per row. The HUD uses the available width instead.
    for (p = g_kBirthSignList.GetFirst(); p; p = g_kBirthSignList.GetNext()) {
        EffectIcon* pIcon = (EffectIcon*)p->m_pData;
        MagicEffect* pEffect = pIcon->m_pEffect;
        if (!pIcon->m_bAbility) {
            pIcon->m_pFadeSource = 0;
            for (IteratedList::Node* q = pIcon->m_kSources.GetFirst(); q; q = pIcon->m_kSources.GetNext()) {
                IconSource* pEntry = (IconSource*)q->m_pData;
                if (!pIcon->m_pFadeSource || pEntry->m_iDuration > pIcon->m_iDuration) {
                    pIcon->m_pFadeSource = pEntry->m_pSource;
                    pIcon->m_iDuration = pEntry->m_iDuration;
                }
            }
        }
        if (iCount < 21) pRow = pFirst;
        else if (iCount < 42) pRow = pSecond;
        else pRow = pThird;

        ResolveIconPath(pEffect);
        Element* pImage = pRow->CreateImage(UI_PROPERTY_NULL, pcPath, false);
        pIcon->m_pMenuIcon = pImage;
        pIcon->m_pHudIcon = 0;
        SetIconProperties(pImage, pIcon, it);
        iCount++;
    }

    // The HUD uses separate branches for the first source and a longer one.
    Element* pHud = UI_FindMenu(g_idMenuMulti);
    if (pHud) {
        iCount = 0;
        Element* pLayout = pHud->Get58(g_idMenuMulti_magic_icons_layout);
        int iWidth = GetWidthOf(pLayout);
        int iLeft = GetLeftPadding(pLayout);
        int iRight = GetRightPadding(pLayout);
        int iColumns = (iWidth - iRight - iLeft) / 16;
        pFirst = pHud->Get58(g_idMenuMulti_magic_icons_1);
        pSecond = pHud->Get58(g_idMenuMulti_magic_icons_2);
        pThird = pHud->Get58(g_idMenuMulti_magic_icons_3);
        pHud->TimingUpdate();
        pFirst->DestroyChildren();
        pSecond->DestroyChildren();
        pThird->DestroyChildren();

        for (IteratedList::Node* p = g_kBirthSignList.GetFirst(); p; p = g_kBirthSignList.GetNext()) {
            EffectIcon* pIcon = (EffectIcon*)p->m_pData;
            MagicEffect* pEffect = pIcon->m_pEffect;
            if (!pIcon->m_bAbility) {
                pIcon->m_pFadeSource = 0;
                for (IteratedList::Node* q = pIcon->m_kSources.GetFirst(); q; q = pIcon->m_kSources.GetNext()) {
                    IconSource* pEntry = (IconSource*)q->m_pData;
                    if (pIcon->m_pFadeSource) {
                        if (pEntry->m_iDuration > pIcon->m_iDuration) {
                            pIcon->m_pFadeSource = pEntry->m_pSource;
                            pIcon->m_iDuration = pEntry->m_iDuration;
                        }
                    } else {
                        pIcon->m_pFadeSource = pEntry->m_pSource;
                        pIcon->m_iDuration = pEntry->m_iDuration;
                    }
                }
            }
            if (iCount < iColumns) pRow = pFirst;
            else if (iCount < 2 * iColumns) pRow = pSecond;
            else pRow = pThird;

            ResolveIconPath(pEffect);
            Element* pImage = pRow->CreateImage(UI_PROPERTY_NULL, pcPath, false);
            pIcon->m_pHudIcon = pImage;
            SetIconProperties(pImage, pIcon, it);
            iCount++;
        }
    }

    pFirst = pHud->Get58(g_idMenuMulti_magic_icons_1);
    if (pFirst->m_vChildren.begin() == pFirst->m_vChildren.end()) pFirst->SetVisible(false);
    else pFirst->SetVisible(true);
    pSecond = pHud->Get58(g_idMenuMulti_magic_icons_2);
    if (pSecond->m_vChildren.begin() == pSecond->m_vChildren.end()) pSecond->SetVisible(false);
    else pSecond->SetVisible(true);
    pThird = pHud->Get58(g_idMenuMulti_magic_icons_3);
    if (pThird->m_vChildren.begin() == pThird->m_vChildren.end()) pThird->SetVisible(false);
    else pThird->SetVisible(true);
    Element* pBox = pHud->Get58(g_idMenuMulti_magic_icons_box);
    if (pFirst->m_bVisibleAtLastUpdate || pSecond->m_bVisibleAtLastUpdate || pThird->m_bVisibleAtLastUpdate)
        pBox->SetVisible(true);
    else pBox->SetVisible(false);

    DeferredCall kCall;
    kCall.m_pElement = pMenu;
    kCall.m_pfnHandler = UI_MagicMenuLimitSize;
    ((CallSink*)g_pWorldController->m_pMenuController->m_pMenuInputController)->Push(kCall);
}
