// NPC: how much it likes the player.
#include <game/faction.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/world_controller.h>

// These belong in game_setting_ids.h, but BodyPart::CreateNode (0x004a1760)
// depends on how many names are declared before it and stops matching.
enum {
    GMST_fDispRaceMod = 0x467,
    GMST_fDispPersonalityMult = 0x468,
    GMST_fDispPersonalityBase = 0x469,
    GMST_fDispFactionMod = 0x46A,
    GMST_fDispFactionRankBase = 0x46B,
    GMST_fDispFactionRankMult = 0x46C,
    GMST_fDispDiseaseMod = 0x46E,
    GMST_fDispWeaponDrawn = 0x470
};

// The clamped result is what the player sees, from 0 to 100. A member in good
// standing is judged by the faction's opinion of itself; anyone else by its
// worst opinion of a faction they have joined.
int NPC::CalculateDisposition(bool bClamp) {   // 0x004da330
    float fDisposition = (float)GetDispositionRaw();
    Actor* pPlayer = g_pWorldController->GetMobilePlayer()->m_pNPCInstance;
    Faction* pFaction = GetFaction();
    Race* pPlayerRace = pPlayer->GetRace();
    if (GetRace() == pPlayerRace) fDisposition += g_pWorldController->GetFloatGameSetting(GMST_fDispRaceMod);
    fDisposition += g_pWorldController->GetFloatGameSetting(GMST_fDispPersonalityMult)
        * (g_pWorldController->GetMobilePlayer()->m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent()
            - g_pWorldController->GetFloatGameSetting(GMST_fDispPersonalityBase));

    if (pFaction) {
        Faction* pJoinedFaction = 0;
        int iRank = 0;
        int iReaction = 0;
        if (pFaction->GetPlayerJoined() && !pFaction->GetPlayerExpelled()) {
            for (IteratedList::Node* pNode = pFaction->m_kReactions.GetFirst(); pNode; pNode = pFaction->m_kReactions.GetNext()) {
                FactionReaction* pReaction = (FactionReaction*)pNode->m_pData;
                if (pReaction->m_pFaction == pFaction) {
                    iReaction = pReaction->m_iReaction;
                    pJoinedFaction = pFaction;
                }
            }
        } else {
            iReaction = pFaction->GetLowestJoinedReaction(&pJoinedFaction);
        }
        if (pJoinedFaction > 0) iRank = pJoinedFaction->GetEffectivePlayerRank();   // `> 0` on a pointer, as in the original
        float fRankFactor = iRank * g_pWorldController->GetFloatGameSetting(GMST_fDispFactionRankMult);
        fRankFactor += g_pWorldController->GetFloatGameSetting(GMST_fDispFactionRankBase);
        fDisposition += iReaction * g_pWorldController->GetFloatGameSetting(GMST_fDispFactionMod) * fRankFactor;
    }

    fDisposition -= g_pWorldController->GetMobilePlayer()->GetBounty() * g_pWorldController->GetFloatGameSetting(GMST_fDispCrimeMod);
    if (g_pWorldController->GetMobilePlayer()->IsDiseased()) {
        fDisposition += g_pWorldController->GetFloatGameSetting(GMST_fDispDiseaseMod);
    }
    if (g_pWorldController->GetMobilePlayer()->GetFlagWeaponDrawn()) {
        fDisposition += g_pWorldController->GetFloatGameSetting(GMST_fDispWeaponDrawn);
    }
    if (bClamp) {
        if (fDisposition < 0.0f) fDisposition = 0.0f;
        else if (fDisposition > 100.0f) fDisposition = 100.0f;
    }
    return (int)fDisposition;
}
