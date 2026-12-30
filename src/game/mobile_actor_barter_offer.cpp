// A merchant making up its mind about an offer.
#include <stdlib.h>
#include <game/merchant.h>
#include <game/mobile.h>
#include <game/skill.h>
#include <game/world_controller.h>

// MobileActor::GetFatigueTerm, inlined for both participants.
static inline float FatigueTerm(MobileActor* pActor) {
    float fMax = g_pWorldController->GetFloatGameSetting(GMST_fFatigueBase);
    float fFraction = 1.0f - pActor->m_kFatigue.GetNormalized();
    float fTerm = fMax - g_pWorldController->GetFloatGameSetting(GMST_fFatigueMult) * fFraction;
    if (fTerm < 0.0f) return 0.0f;
    return fTerm;
}

// Only an NPC haggles. The chance is made a fraction and a percentage again, and
// abs() makes a merchant that outdoes the player as good for it as the reverse.
bool UI_Merchant::AcceptsBarterOffer(int iRoll, int iPercent, bool bBuying) {   // 0x0052ad30
    MobileNPC* pMerchant = (MobileNPC*)this;
    if (pMerchant->m_cActorType != ACTOR_TYPE_NPC && iPercent != 0) return false;
    if (iPercent == 0) return true;

    float fDispositionMod = g_pWorldController->GetFloatGameSetting(GMST_fDispositionMod);
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    float fMercantile = pPlayer->GetSkillValue(SKILL_MERCANTILE);
    float fLuck = pPlayer->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent();
    fLuck *= 0.1f;
    float fPersonality = pPlayer->m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent();
    fPersonality *= 0.2f;
    float fDisposition = (pMerchant->GetDisposition() - 50) * fDispositionMod;
    float fPlayer = FatigueTerm(pPlayer) * (fDisposition + fPersonality + fLuck + fMercantile);

    float fNPCMercantile = pMerchant->GetSkillValue(SKILL_MERCANTILE);
    float fNPCLuck = pMerchant->m_akAttributes[ATTRIBUTE_LUCK].GetCurrent();
    fNPCLuck *= 0.1f;
    float fNPCPersonality = pMerchant->m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent();
    fNPCPersonality *= 0.2f;
    float fMerchant = FatigueTerm(pMerchant) * (fNPCPersonality + fNPCLuck + fNPCMercantile);

    float fChance;
    if (bBuying) {
        fChance = g_pWorldController->GetFloatGameSetting(GMST_fBargainOfferMulti) * iPercent
            + g_pWorldController->GetFloatGameSetting(GMST_fBargainOfferBase) + abs((int)(fPlayer - fMerchant));
        fChance *= 0.01;
        fChance *= 100.0f;
    } else {
        fChance = g_pWorldController->GetFloatGameSetting(GMST_fBargainOfferMulti) * iPercent
            + g_pWorldController->GetFloatGameSetting(GMST_fBargainOfferBase) + abs((int)(fMerchant - fPlayer));
        fChance *= 0.01;
        fChance *= 100.0f;
    }
    if (iRoll <= fChance) return true;
    return false;
}
