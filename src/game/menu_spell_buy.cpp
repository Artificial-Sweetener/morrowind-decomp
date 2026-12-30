// Buying a spell from the spell service list. Function names are working names.
#include <game/data_handler.h>
#include <game/magic.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/skill.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuServiceSpells_Actor;           // 0x007d6194
extern UI_ID g_idMenuServiceSpells_Spell;           // 0x007d61c0
extern UI_ID g_idMenuServiceSpells;                 // 0x007d6208

class UI_Merchant {
public:
    int GetBuyPrice(int iValue, int iBuying);        // 0x0052aa50: working name
};

class UI_SoundPlayer {
public:
    void Play(BaseObject* pSound, int iA, int iB);  // 0x00411050: working name
};

void __cdecl UI_RemoveSpellFromList(Spell* pSpell); // 0x005e3d10: working name
bool __cdecl UI_DialogKeyHandler(Element* pElement, int iA, int iB, int iC, Element* pSource);   // 0x00727b50: working name
void __cdecl UI_SetupServiceSpells(MobileActor* pActor);   // 0x00616360: working name

bool __cdecl UI_BuySpell(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x00616690
    Element* pMenu = UI_FindMenu(g_idMenuServiceSpells);
    if (pMenu) {
        PropertyKey kActor = *(PropertyKey*)&g_idMenuServiceSpells_Actor;
        MobileActor* pActor = (MobileActor*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
        if (pActor) {
            PropertyKey kSpell = *(PropertyKey*)&g_idMenuServiceSpells_Spell;
            Spell* pSpell = (Spell*)pSource->GetProperty(kSpell, 8, 0, 0).m_pPointer;
            if (pSpell) {
                int iValue = (int)(g_pWorldController->GetFloatGameSetting(GMST_fSpellValueMult) * pSpell->m_usMagickaCost);
                unsigned int uiPrice = ((UI_Merchant*)pActor)->GetBuyPrice(iValue, 1);
                if (uiPrice <= (unsigned int)g_pWorldController->GetMobilePlayer()->GetGoldHeld()) {
                    NPC* pNPC = ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC;
                    pNPC->AddSpell(pSpell);
                    g_pWorldController->GetMobilePlayer()->ModGoldHeld(-(int)uiPrice);
                    BaseObject* pGold = g_pDataHandler->m_pNonDynamicData->ResolveObject("gold_001");
                    ((UI_SoundPlayer*)g_pWorldController)->Play(pGold, 0, 0);
                    pActor->m_iBarterGold += uiPrice;
                    UI_RemoveSpellFromList(pSpell);
                    Element* pList = UI_FindMenu(g_idMenuServiceSpells);
                    if (pList) delete pList;
                    Element* pDialog = UI_FindMenu(g_idMenuDialog);
                    UI_ReenableMenuDialog();
                    if (pDialog) UI_DialogKeyHandler(pDialog, 0, 0, 0, pDialog);
                    UI_SetupServiceSpells(pActor);
                }
            }
        }
    }
    return true;
}

// MobileActor::GetFatigueTerm, inlined for both participants.
static inline float FatigueTerm(MobileActor* pActor) {
    float fBase = g_pWorldController->GetFloatGameSetting(GMST_fFatigueBase);
    float fTerm = fBase;
    float fFraction = 1.0f - pActor->m_kFatigue.GetNormalized();
    fTerm -= g_pWorldController->GetFloatGameSetting(GMST_fFatigueMult) * fFraction;
    if (fTerm < 0.0f) return 0.0f;
    return fTerm;
}

static inline bool UseBuyPrice(bool bBuying, float fBuy, float fSell) {
    if (bBuying) return true;
    return fSell > fBuy;
}

int UI_Merchant::GetBuyPrice(int iValue, int iBuying) {
    MobileNPC* pMerchant = (MobileNPC*)this;
    if (pMerchant->m_cActorType != ACTOR_TYPE_NPC) return iValue;

    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    float fMercantile = pPlayer->GetSkillValue(SKILL_MERCANTILE);
    if (fMercantile > 100.0f) fMercantile = 100.0f;
    float fLuck = pPlayer->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
    if (fLuck > 10.0f) fLuck = 10.0f;
    float fPersonality = pPlayer->m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent() * 0.2f;
    if (fPersonality > 10.0f) fPersonality = 10.0f;
    float fDisposition = pMerchant->GetDisposition() - 50.0f;
    float fPlayer = FatigueTerm(pPlayer) * (fDisposition + fMercantile + fLuck + fPersonality);

    float fNPCMercantile = pMerchant->GetSkillValue(SKILL_MERCANTILE);
    if (fNPCMercantile > 100.0f) fNPCMercantile = 100.0f;
    float fNPCLuck = pMerchant->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent() * 0.1f;
    if (fNPCLuck > 10.0f) fNPCLuck = 10.0f;
    float fNPCPersonality = pMerchant->m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent() * 0.2f;
    if (fNPCPersonality > 10.0f) fNPCPersonality = 10.0f;
    float fMerchant = FatigueTerm(pMerchant) * (fNPCPersonality + fNPCLuck + fNPCMercantile);

    float fBuy = (100.0f - (fPlayer - fMerchant) * 0.5f) * 0.01;
    float fSell = (50.0f - (fMerchant - fPlayer) * 0.5f) * 0.01;
    if (UseBuyPrice((unsigned char)iBuying != 0, fBuy, fSell)) {
        if (fBuy >= 1.0f) iValue += (int)((fBuy - 1.0f) * iValue);
        else iValue = (int)(iValue * fBuy);
    } else {
        if (fSell >= 1.0f) iValue += (int)((fSell - 1.0f) * iValue);
        else iValue = (int)(iValue * fSell);
    }
    return iValue < 1 ? 1 : iValue;
}
