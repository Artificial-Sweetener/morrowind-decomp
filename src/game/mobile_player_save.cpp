// Save the player's PCDT record.
#include <string.h>
#include <string>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/dialogue.h>
#include <game/faction.h>
#include <game/global_variable.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/player_bounty.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern NiPoint3 g_akPlayerPositions[30];
extern unsigned int g_uiPlayerPositionCount;

struct PlayerSaveData {
    unsigned int m_uiFlags;                   // +0x00
    unsigned char m_ucLevelProgress;          // +0x04
    float m_afSkillProgress[27];              // +0x08
    unsigned char m_aucAttributeProgress[8];  // +0x74
    int m_iTelekinesis;                       // +0x7C
    float m_fNightEye;                        // +0x80
    int m_iDetectKeyDistance;                 // +0x84
    int m_iDetectEnchantmentDistance;         // +0x88
    int m_iDetectAnimalDistance;              // +0x8C
    NiPoint3 m_kMarkPosition;                 // +0x90
    float m_fMarkFacing;                      // +0x9C
    int m_iMarkGridX;                         // +0xA0
    int m_iMarkGridY;                         // +0xA4
    int m_iLastUsedAmmoCount;                 // +0xA8
    NiMatrix3 m_kPitch;                       // +0xAC
    unsigned char m_aucSpecialization[3];      // +0xD0
};
MW_ASSERT_OFFSET(PlayerSaveData, m_kPitch, 0xAC);
MW_ASSERT_SIZE(PlayerSaveData, 0xD4);

struct RestSaveData {
    unsigned char m_ucHoursRemaining;   // +0x00
    NiPoint3 m_kPosition;               // +0x04
};
MW_ASSERT_SIZE(RestSaveData, 0x10);

struct QuickKeySaveData {
    unsigned char m_ucType;   // +0x00
    char m_acID[32];          // +0x01
    int m_iItemIndex;         // +0x24
};
MW_ASSERT_OFFSET(QuickKeySaveData, m_iItemIndex, 0x24);
MW_ASSERT_SIZE(QuickKeySaveData, 0x28);

struct SavedCellCoordinates {
    int m_iX;
    int m_iY;
};

static inline NiMatrix3 GetPitch(ActorAnimationController* p) { return p->m_kUnknown70; }

// The reference lets VC6 fetch the table pointer after constructing the name.
static inline BountyData* const& GetBountyData(const PlayerBounty& kBounty) { return kBounty.m_pData; }

static inline int LookupValue(BountyData* const& pData, std::string& kName) {
    return pData->GetValue(kName);
}

static inline int ReadBounty(MobilePlayer* pPlayer) {
    PlayerBounty* pBounty = pPlayer->m_pBounty;
    std::string kName("bounty");
    return LookupValue(GetBountyData(*pBounty), kName);
}

static inline void SaveApparatus(TES3File* pFile, unsigned int uiTag, MobilePlayer* p, int i) {
    if (p->m_apLastUsedApparatus[i])
        pFile->WriteChunkData(uiTag, ((BaseObject*)p->m_apLastUsedApparatus[i])->GetObjectID(),
                              strlen(((BaseObject*)p->m_apLastUsedApparatus[i])->GetObjectID()) + 1);
}

static inline Cell* GetLastExteriorCell(DataHandler* p) { return p->m_pLastExteriorCell; }

void MobilePlayer::SavePlayerData(TES3File* pFile) {
    BaseObject kRecord;
    kRecord.m_kObjectType.Set('TDCP');
    kRecord.WriteFileHeader(pFile);
    bool bThirdPerson = Is3rdPerson();
    char* pcName = g_kThreadSafeStringBuffer.Get();
    for (IteratedList::Node* pNode = m_pDialogueList->GetFirst(); pNode; pNode = m_pDialogueList->GetNext()) {
        strcpy(pcName, ((Dialogue*)pNode->m_pData)->GetTopicName());
        pFile->WriteChunkData('MAND', pcName, strlen(pcName) + 1);
    }

    PlayerSaveData kData;
    memset(&kData, 0, sizeof(kData));
    kData.m_uiFlags = 0;
    if (m_bViewSwitchDisabled) kData.m_uiFlags = 1;
    if (m_bControlsDisabled) kData.m_uiFlags |= 4;
    if (m_bJumpingDisabled) kData.m_uiFlags |= 0x1000;
    if (m_bMouseLookDisabled) kData.m_uiFlags |= 0x2000;
    if (m_bVanityDisabled) kData.m_uiFlags |= 0x4000;
    if (m_bAttackDisabled) kData.m_uiFlags |= 0x8000;
    if (m_bMagicDisabled) kData.m_uiFlags |= 0x10000;
    if (m_bSleeping) kData.m_uiFlags |= 0x10;
    if (m_cUnknown5BA) kData.m_uiFlags |= 0x20;
    if (m_bWaiting) kData.m_uiFlags |= 0x40;
    if (m_bWeaponReady) kData.m_uiFlags |= 0x80;
    if (m_bCastReady) kData.m_uiFlags |= 0x100;
    if (m_bInJail) kData.m_uiFlags |= 0x200;
    if (m_bBountySuspended) kData.m_uiFlags |= 0x400;
    if (m_acUnknown669[0]) kData.m_uiFlags |= 0x800;
    if (bThirdPerson) kData.m_uiFlags |= 0x20000;
    if (g_pWorldController->m_bFlagTeleportingDisabled) kData.m_uiFlags |= 0x40000;
    if (g_pWorldController->m_bFlagLevitationDisabled) kData.m_uiFlags |= 0x80000;
    if (m_pKnownWerewolf && m_pKnownWerewolf->m_fValue != 0.0f) kData.m_uiFlags |= 0x100000;

    kData.m_kPitch = GetPitch(m_pPlayerAnimationController);
    kData.m_ucLevelProgress = m_iLevelUpProgress;
    memcpy(kData.m_afSkillProgress, m_afSkillProgress, sizeof(m_afSkillProgress));
    for (int i = 0; i < 8; ++i) kData.m_aucAttributeProgress[i] = m_aiLevelupPerAttributeCount[i];
    for (int j = 0; j < 3; ++j) kData.m_aucSpecialization[j] = m_aiLevelupPerSpecialization[j];

    kData.m_iTelekinesis = m_iTelekinesis;
    kData.m_fNightEye = m_fNightEye;
    kData.m_iDetectAnimalDistance = m_iDetectAnimalDistance;
    kData.m_iDetectKeyDistance = m_iDetectKeyDistance;
    kData.m_iDetectEnchantmentDistance = m_iDetectEnchantmentDistance;
    if (m_pMarkLocation && m_pMarkLocation->m_pCell) {
        pFile->WriteChunkData('MANM', m_pMarkLocation->m_pCell->GetObjectID(),
                              strlen(m_pMarkLocation->m_pCell->GetObjectID()) + 1);
        kData.m_kMarkPosition = m_pMarkLocation->m_kPosition;
        kData.m_fMarkFacing = m_pMarkLocation->m_fFacing;
        kData.m_iMarkGridX = m_pMarkLocation->m_pCell->GetExteriorGridX();
        kData.m_iMarkGridY = m_pMarkLocation->m_pCell->GetExteriorGridY();
    }
    kData.m_iLastUsedAmmoCount = m_iLastUsedAmmoCount;
    pFile->WriteChunkData('MANP', &kData, sizeof(kData));
    pFile->WriteChunkData('MANS', g_akPlayerPositions, sizeof(g_akPlayerPositions));
    pFile->WriteChunkData('9MAN', &g_uiPlayerPositionCount, sizeof(g_uiPlayerPositionCount));
    if (m_bSleeping || m_cUnknown5BA || m_bWaiting) {
        RestSaveData kRest;
        kRest.m_ucHoursRemaining = m_iRestHoursRemaining;
        // The rest or wait position at +0x5D8.
        memcpy(&kRest.m_kPosition.x, m_pad5D8, sizeof(float));
        memcpy(&kRest.m_kPosition.y, m_pad5D8 + 4, sizeof(float));
        memcpy(&kRest.m_kPosition.z, m_pad5D8 + 8, sizeof(float));
        pFile->WriteChunkData('MANR', &kRest, sizeof(kRest));
    }

    int iBounty = ReadBounty(this);
    if (iBounty) pFile->WriteChunkData('MANC', &iBounty, sizeof(iBounty));
    if (m_pBirthsign)
        pFile->WriteChunkData('MANB', ((BaseObject*)m_pBirthsign)->GetObjectID(),
                              strlen(((BaseObject*)m_pBirthsign)->GetObjectID()) + 1);
    SaveApparatus(pFile, '0MAN', this, 0);
    SaveApparatus(pFile, '1MAN', this, 1);
    SaveApparatus(pFile, '2MAN', this, 2);
    SaveApparatus(pFile, '3MAN', this, 3);

    SavedCellCoordinates kGrid;
    if (GetLastExteriorCell(g_pDataHandler)) {
        kGrid.m_iX = GetLastExteriorCell(g_pDataHandler)->GetExteriorGridX();
        kGrid.m_iY = GetLastExteriorCell(g_pDataHandler)->GetExteriorGridY();
        pFile->WriteChunkData('MANE', &kGrid, sizeof(kGrid));
    }
    kGrid.m_iX = g_pDataHandler->m_iLastExteriorCellPositionX;
    kGrid.m_iY = g_pDataHandler->m_iLastExteriorCellPositionY;
    if (kGrid.m_iX != 0x7FFFFFFF || kGrid.m_iY != 0x7FFFFFFF)
        pFile->WriteChunkData('MANL', &kGrid, sizeof(kGrid));

    IteratedList* pFactions = g_pDataHandler->GetNonDynamicData()->m_pFactions;
    for (pNode = pFactions->GetFirst(); pNode; pNode = pFactions->GetNext()) {
        Faction* pFaction = (Faction*)pNode->m_pData;
        if (pFaction && !pFaction->HasNoPlayerData()) {
            FactionPlayerData kFaction;
            pFaction->SavePlayerData(&kFaction);
            pFile->WriteChunkData('MANF', &kFaction, sizeof(kFaction));
        }
    }
    if (IsActiveInline() && IsAttackingOrCasting() && m_pActorAnimationController)
        pFile->WriteChunkData('TDAA', &m_pActorAnimationController->m_ucAttackAnimGroup, 0x2C);

    QuickKeySaveData akKeys[10];
    memset(akKeys, 0, sizeof(akKeys));
    for (int iKey = 0; iKey < 10; ++iKey) {
        akKeys[iKey].m_ucType = g_akQuickKeys[iKey + 1].m_iType;
        akKeys[iKey].m_iItemIndex = -1;
        if (g_akQuickKeys[iKey + 1].m_pObject) {
            strcpy(akKeys[iKey].m_acID, ((BaseObject*)g_akQuickKeys[iKey + 1].m_pObject)->GetObjectID());
            if (g_akQuickKeys[iKey + 1].m_pItemData) {
                ItemStack* pStack = GetActorBase()->GetInventory()->FindItemStack((BaseObject*)g_akQuickKeys[iKey + 1].m_pObject);
                if (pStack)
                    akKeys[iKey].m_iItemIndex = FindItemDataIndex(pStack->m_pVariables,
                                                               (ItemData*)g_akQuickKeys[iKey + 1].m_pItemData);
            }
        } else if (g_akQuickKeys[iKey + 1].m_pSpell) {
            strcpy(akKeys[iKey].m_acID, ((BaseObject*)g_akQuickKeys[iKey + 1].m_pSpell)->GetObjectID());
        }
    }
    pFile->WriteChunkData('MANK', akKeys, sizeof(akKeys));
    if (!bThirdPerson && IsAttackingOrCasting()) {
        AnimationData* pAnimation = m_pFirstPersonReference->GetAttachedAnimationData();
        if (pAnimation) {
            AnimationStateAttachment* pState = new AnimationStateAttachment(0);
            char cGroup = pAnimation->m_acCurrentAnimGroup[0];
            pState->m_cAnimGroup = cGroup;
            pState->m_fTiming = pAnimation->m_afTiming[0];
            pFile->WriteChunkData('SINA', pState, sizeof(*pState));
            delete pState;
        }
    }
    if (m_pfHumanStatsBackup) pFile->WriteChunkData('EREW', m_pfHumanStatsBackup, 0x98);
    pFile->EndRecord();
}
