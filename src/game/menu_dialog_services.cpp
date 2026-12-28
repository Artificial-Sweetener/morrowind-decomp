// The dialogue menu's service buttons (0x005befd0-0x005bf7be). Each first lets
// the actor refuse to serve the player, then opens the service's own menu.
// Function names are working names.
#include <string.h>
#include <game/debug.h>
#include <game/menu_dialog.h>
#include <game/object_type.h>

extern UI_ID g_idMenuSpellmaking;                   // 0x007d698c
extern UI_ID g_idMenuEnchantment;                   // 0x007d36bc
// The spellmaking and enchantment menus were opened from here: an actor does
// the work and asks for gold.
extern bool g_bSpellmakingService;                  // 0x007d69fc
extern bool g_bEnchantingService;                   // 0x007d36f0

class InventoryTile;
void UI_OpenBarterMenu(Actor* pMerchant);           // 0x005a3c00
void UI_ShowRepairServiceMenu(MobileActor* pActor); // 0x00615160 (MWSE name)
void UI_SetupServiceSpells(MobileActor* pActor);    // 0x00616360
void UI_ShowTrainingMenu(MobileActor* pActor);      // 0x00617b20
void UI_ShowTravelMenu(MobileActor* pActor);        // 0x00619170
void UI_OpenSpellmakingMenu();                      // 0x00621450
void UI_OpenEnchantmentMenu(InventoryTile* pTile);  // 0x005c2990

// If the actor refuses to serve the player, shows what they say, runs its
// result script and returns true.
static inline bool RefuseService(MobileActor* pActor) {
    Dialogue* pRefusals = GetDialogue(DIALOGUE_PERSUASION, PERSUASION_SERVICE_REFUSAL);
    Reference* pSpeaker = pActor->m_pReference;
    DialogueInfo* pInfo = pRefusals->GetFilteredInfo(pSpeaker->m_pBaseObject, pSpeaker, true);
    if (pInfo) {
        const char* pcText = pInfo->GetText();
        if (pcText && strlen(pcText)) {
            const char* pcHeader = (const char*)g_pWorldController->GetGameSettingValue(GMST_sServiceRefusal);
            UI_ShowInDialogueMenu(pcHeader, RESPONSE_HEADER, 0);
            UI_ShowInDialogueMenu(pcText, RESPONSE_TEXT, 0);
            pInfo->RunScript(pSpeaker);
            return true;
        }
    }
    return false;
}

static inline void HideDialogueMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (pMenu) {
        bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
        pMenu->TimingUpdate();
        pMenu->SetVisible(false);
        if (!bWaiting) pMenu->PerformLayout(1);
    }
}

// The seven services below match byte for byte, but build/function_index.json
// lists each of them as two functions (cut at +0x2A, after the first return),
// so they cannot be registered yet.

// NOT MATCHING YET (0x005befd0): only the index's boundary is in the way.
bool UI_DialogueBarterClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) {
        if (g_pDialogueActor->m_pReference) {
            Actor* pMerchant = (Actor*)g_pDialogueActor->m_pReference->m_pBaseObject;
            HideDialogueMenu();
            g_pWorldController->m_pMenuController->m_idMenuModeRequest = g_idMenuBarter;
            UI_OpenBarterMenu(pMerchant);
            UI_SetBarterObjectRefr((int)g_pDialogueActor->m_pReference);
        } else {
            DebugTrace("@#$ ERROR opening Barter Menu!!!");
        }
    }
    return true;
}

// NOT MATCHING YET (0x005bf130): only the index's boundary is in the way.
bool UI_DialogueRepairClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) UI_ShowRepairServiceMenu(g_pDialogueActor);
    return true;
}

// NOT MATCHING YET (0x005bf210): only the index's boundary is in the way.
bool UI_DialogueSpellsClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) UI_SetupServiceSpells(g_pDialogueActor);
    return true;
}

// NOT MATCHING YET (0x005bf2f0): only the index's boundary is in the way.
bool UI_DialogueTrainingClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) {
        Reference* pTrainer = g_pDialogueActor->m_pReference;
        if (pTrainer && pTrainer->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_NPC) UI_ShowTrainingMenu(g_pDialogueActor);
    }
    return true;
}

// NOT MATCHING YET (0x005bf3f0): only the index's boundary is in the way.
bool UI_DialogueTravelClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) UI_ShowTravelMenu(g_pDialogueActor);
    return true;
}

// NOT MATCHING YET (0x005bf4d0): only the index's boundary is in the way.
bool UI_DialogueSpellmakingClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) {
        if (g_pDialogueActor->m_pReference) {
            g_bSpellmakingService = true;
            UI_OpenSpellmakingMenu();
            UI_RequestMenuModeOn(g_idMenuSpellmaking);
        } else {
            DebugTrace("@#$ ERROR opening Spells Menu!!!");
        }
    }
    return true;
}

// NOT MATCHING YET (0x005bf5e0): only the index's boundary is in the way.
// The error message is the spellmaking one in the original too.
bool UI_DialogueEnchantingClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (!RefuseService(g_pDialogueActor)) {
        if (g_pDialogueActor->m_pReference) {
            g_bEnchantingService = true;
            UI_OpenEnchantmentMenu(0);
            UI_RequestMenuModeOn(g_idMenuEnchantment);
        } else {
            DebugTrace("@#$ ERROR opening Spells Menu!!!");
        }
    }
    return true;
}

// UI_GetServiceActor, inline.
static inline MobileActor* GetMenuActor() {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (!pMenu) return 0;
    PropertyKey kActor;
    kActor.m_id = g_idPartHyperText_actor;
    return (MobileActor*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
}

// "Companion Share": opens the companion's inventory. Nobody refuses this.
bool UI_DialogueShareClick(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    if (pMenu->FindChild(g_idMenuDialog_answer_block) && g_bGoodbyeChoice) return true;
    if (g_pDialogueActor->m_pReference) {
        MobileActor* pActor = GetMenuActor();
        Reference* pReference = g_pDialogueActor->m_pReference;
        UI_ShowContentsMenu(pReference->m_pBaseObject, pReference, pActor, 0);
        HideDialogueMenu();
    }
    return true;
}
