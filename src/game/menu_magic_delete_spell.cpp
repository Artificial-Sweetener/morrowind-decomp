// Confirm deletion of a spell from the magic menu.
#include <game/actor.h>
#include <game/debug.h>
#include <game/magic.h>
#include <game/message_box.h>
#include <game/mobile.h>
#include <game/spell_list.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMagic_Spell;

void UI_ClearBirthSignLists(Element* pMenu);
void UI_BuildMagicMenu(Element* pMenu);
void UpdateActiveMagicEffectIcons();
void LoadMenuPosition(Element* pMenu, int iArg);

// These three menu operations are inlined in the callback.
static inline void DeselectMagic() {
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) return;
    pMenu->TimingUpdate();
    pMenu->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sNone));
    if (UI_FindMenu(g_idMenuMulti)) {
        UI_SetHudMagicText(g_szEmptyString, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNone), 0);
        UI_UpdateCurrentMagicFillBar(0, 1, -1.0f, -1.0f, -1.0f);
    }
    g_pWorldController->GetMobilePlayer()->SetCurrentMagicFromSourceCombo((void*)0, 0);
    g_pWorldController->GetMobilePlayer()->SetCurrentMagicFromEquipmentStack(0);
}

static inline void CloseMagicMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (pMenu) {
        DebugTrace(pMenu, UI_GetIDName(g_idMenuMagic));
        PropertyValue kNone;
        kNone.m_iInteger = UI_PROPERTY_NULL;
        pMenu->SetProperty(UI_PROPERTY_DESTROY, kNone, 0x10);
        UI_ClearBirthSignLists(pMenu);
        delete pMenu;
    }
}

static inline void OpenMagicMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuMagic);
    if (!pMenu) {
        pMenu = UI_CreateMenu(g_idMenuMagic);
        UI_BuildMagicMenu(pMenu);
        UpdateActiveMagicEffectIcons();
    }
    pMenu->TimingUpdate();
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    LoadMenuPosition(pMenu, 0);
    pMenu->PerformLayout(1);
}

bool UI_OnDeleteSpellAnswer() {   // 0x005e6170
    if (UI_GetMessageBoxButton() == 0) {
        Element* pMenu = UI_FindMenu(g_idMenuMagic);
        if (pMenu) {
            pMenu->TimingUpdate();
            PropertyKey kSelected = *(PropertyKey*)&g_idMagicSelectedProperty;
            Element* pEntry = (Element*)pMenu->GetProperty(kSelected, 8, 0, 0).m_pPointer;
            if (pEntry) {
                PropertyKey kSpell = *(PropertyKey*)&g_idMenuMagic_Spell;
                Spell* pSpell = (Spell*)pEntry->GetProperty(kSpell, 8, 0, 0).m_pPointer;
                if (pSpell) {
                    if (pSpell == g_pWorldController->GetMobilePlayer()->m_kCurrentSpell.m_pSpell) {
                        DeselectMagic();
                    }

                    CloseMagicMenu();
                    g_pWorldController->GetMobilePlayer()->GetSpellList()->RemoveByObject(pSpell);
                    Actor* pActor = g_pWorldController->GetMobilePlayer()->GetActorBase();
                    if (pActor->IsActorInstance()) pActor->GetBaseActor()->SetObjectModified(true);
                    else pActor->SetObjectModified(true);

                    OpenMagicMenu();
                }
            }
        }
        UI_RequestMenuModeOn(0);
    }
    return true;
}
