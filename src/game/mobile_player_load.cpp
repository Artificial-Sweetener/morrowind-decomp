// Restoring the player from a PCDT record. The record layouts and field
// names are working names.
#include <string.h>
#include <game/actor_animation_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/faction.h>
#include <game/global_variable.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/player_bounty.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern NiPoint3 g_akPlayerPositions[30];       // 0x007cf3f0
extern unsigned int g_uiPlayerPositionCount;   // 0x007cf638

struct SavedQuickKey {
    signed char m_cType;
    char m_szID[32];
    void* m_pItemData;
};
MW_ASSERT_SIZE(SavedQuickKey, 0x28);

struct SavedRestData {
    unsigned int m_uiHours;
    NiPoint3 m_kPosition;
};
MW_ASSERT_SIZE(SavedRestData, 0x10);

struct SavedPlayerData {
    unsigned int m_uiFlags;
    unsigned int m_uiLevelUpProgress;
    float m_afSkillProgress[27];
    unsigned char m_aucAttributeCount[8];   // +0x74
    int m_iTelekinesis;
    float m_fNightEye;
    int m_iDetectKeyDistance;
    int m_iDetectEnchantmentDistance;
    int m_iDetectAnimalDistance;
    NiPoint3 m_kMarkPosition;               // +0x90
    float m_fMarkFacing;
    int m_iMarkGridX;
    int m_iMarkGridY;
    int m_iLastUsedAmmoCount;
    char m_padAC[0xBC - 0xAC];
    float m_fRotationX;
    float m_fRotationY;
    char m_padC4[0xD0 - 0xC4];
    unsigned char m_aucSpecializationCount[3];
};
MW_ASSERT_OFFSET(SavedPlayerData, m_kMarkPosition, 0x90);
MW_ASSERT_OFFSET(SavedPlayerData, m_aucSpecializationCount, 0xD0);
MW_ASSERT_SIZE(SavedPlayerData, 0xD4);

// Keeping this inline lets VC6 retain pcID in esi when it clears the faction record.
static inline void SetLastExteriorPosition(DataHandler* pHandler, const int* piPosition) {
    pHandler->m_iLastExteriorCellPositionX = piPosition[0];
    pHandler->m_iLastExteriorCellPositionY = piPosition[1];
}

// 0x00567040
void MobilePlayer::LoadPlayerData(TES3File* pFile) {
    if (pFile->GetFirstSubrecord() != 'TDCP') return;
    char* pcID = g_kThreadSafeStringBuffer.Get();
    int iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case '0MAN':
            pFile->ReadChunkData(pcID, 32);
            m_apLastUsedApparatus[0] = g_pDataHandler->GetNonDynamicData()->ResolveObject(pcID);
            if (!m_apLastUsedApparatus[0]) ReportWarning("Unable to locate PC's '%s' apparatus for slot 0.", pcID);
            break;
        case '1MAN':
            pFile->ReadChunkData(pcID, 32);
            m_apLastUsedApparatus[1] = g_pDataHandler->GetNonDynamicData()->ResolveObject(pcID);
            if (!m_apLastUsedApparatus[1]) ReportWarning("Unable to locate PC's '%s' apparatus for slot 1.", pcID);
            break;
        case '2MAN':
            pFile->ReadChunkData(pcID, 32);
            m_apLastUsedApparatus[2] = g_pDataHandler->GetNonDynamicData()->ResolveObject(pcID);
            if (!m_apLastUsedApparatus[2]) ReportWarning("Unable to locate PC's '%s' apparatus for slot 2.", pcID);
            break;
        case '3MAN':
            pFile->ReadChunkData(pcID, 32);
            m_apLastUsedApparatus[3] = g_pDataHandler->GetNonDynamicData()->ResolveObject(pcID);
            if (!m_apLastUsedApparatus[3]) ReportWarning("Unable to locate PC's '%s' apparatus for slot 3.", pcID);
            break;
        case '9MAN':
            pFile->ReadChunkData(&g_uiPlayerPositionCount, sizeof(g_uiPlayerPositionCount));
            break;
        case 'EREW':
            if (pFile->GetChunkSize() == 38 * sizeof(float)) {
                if (!m_pfHumanStatsBackup) m_pfHumanStatsBackup = new float[38];
                pFile->ReadChunkData(m_pfHumanStatsBackup, 38 * sizeof(float));
            } else {
                ReportWarning("Invalid Pre WereWolf data found in file '%s'.", pFile->m_szFileName);
            }
            break;
        case 'MANE': {
            int aiGrid[2];
            pFile->ReadChunkData(aiGrid, sizeof(aiGrid));
            g_pDataHandler->m_pLastExteriorCell = g_pDataHandler->GetNonDynamicData()->GetCellByGrid(aiGrid[0], aiGrid[1]);
            if (!g_pDataHandler->m_pLastExteriorCell)
                ReportWarning("Unable to locate PC's last exterior cell (%i, %i).", aiGrid[0], aiGrid[1]);
            break;
        }
        case 'MAND': {
            pFile->ReadChunkData(pcID, 0);
            Dialogue* pTopic = g_pDataHandler->GetNonDynamicData()->FindDialogue(pcID);
            if (pTopic) {
                if (pTopic->GetDeleted()) {
                    if (pTopic->GetFromMaster()) {
                        ReportWarning("Master file topic '%s' has been deleted by '%s'. This may break some quests. "
                                      "You should probably remove the plug-in from the data files. If you are certain "
                                      "you don't need the topic you can resave your game and this message will not appear anymore.",
                                      pTopic->GetTopicName(), pTopic->GetSourceMod()->m_szFileName);
                    } else {
                        ReportWarning("Topic '%s' has been deleted by '%s'. This may break some quests. "
                                      "You should probably remove the plug-in from the data files. If you are certain "
                                      "you don't need the topic you can resave your game and this message will not appear anymore.",
                                      pTopic->GetTopicName(), pTopic->GetSourceMod()->m_szFileName);
                    }
                } else {
                    AddTopic(pTopic);
                }
            } else {
                ReportWarning("Unable to locate Dialogue '%s' in PC mob load.", pcID);
            }
            break;
        }
        case 'MANC': {
            int iBounty;
            pFile->ReadChunkData(&iBounty, sizeof(iBounty));
            m_pBounty->SetBountyValue(iBounty);
            UI_UpdateStatsPane();
            break;
        }
        case 'MANB':
            pFile->ReadChunkData(pcID, 32);
            m_pBirthsign = g_pDataHandler->GetNonDynamicData()->FindBirthsign(pcID);
            if (!m_pBirthsign) ReportWarning("Unable to locate PC's BirthSign '%s'.", pcID);
            break;
        case 'MANF': {
            FactionPlayerData kFaction;
            memset(&kFaction, 0, sizeof(kFaction));
            pFile->ReadChunkData(&kFaction, sizeof(kFaction));
            Faction* pFaction = g_pDataHandler->GetNonDynamicData()->FindFaction(kFaction.m_szID);
            if (pFaction) pFaction->LoadPlayerData(&kFaction);
            else ReportWarning("Unable to find faction '%s' to restore PC data.", kFaction.m_szID);
            break;
        }
        case 'MANS':
            if (pFile->GetChunkSize() == sizeof(g_akPlayerPositions))
                pFile->ReadChunkData(g_akPlayerPositions, sizeof(g_akPlayerPositions));
            break;
        case 'MANL': {
            int aiPosition[2];
            pFile->ReadChunkData(aiPosition, sizeof(aiPosition));
            SetLastExteriorPosition(g_pDataHandler, aiPosition);
            break;
        }
        case 'MANM':
            // Holds the cell until PNAM supplies the coordinates.
            pFile->ReadChunkData(pcID, 0);
            m_pMarkLocation = (MarkLocation*)g_pDataHandler->GetNonDynamicData()->GetCellByName(pcID);
            break;
        case 'MANP': {
            SavedPlayerData kData;
            pFile->ReadChunkData(&kData, sizeof(kData));
            if (kData.m_uiFlags & 1) m_bViewSwitchDisabled = true;
            if (kData.m_uiFlags & 4) m_bControlsDisabled = true;
            if (kData.m_uiFlags & 0x1000) m_bJumpingDisabled = true;
            if (kData.m_uiFlags & 0x2000) m_bMouseLookDisabled = true;
            if (kData.m_uiFlags & 0x4000) m_bVanityDisabled = true;
            if (kData.m_uiFlags & 0x8000) m_bAttackDisabled = true;
            if (kData.m_uiFlags & 0x10000) m_bMagicDisabled = true;
            if (kData.m_uiFlags & 0x10) m_bSleeping = true;
            if (kData.m_uiFlags & 0x20) m_cUnknown5BA = 1;
            if (kData.m_uiFlags & 0x40) m_bWaiting = true;
            if (kData.m_uiFlags & 0x80) m_bWeaponReady = true;
            if (kData.m_uiFlags & 0x100) m_bCastReady = true;
            if (kData.m_uiFlags & 0x200) m_bInJail = true;
            if (kData.m_uiFlags & 0x400) m_bBountySuspended = true;
            if (kData.m_uiFlags & 0x800) m_acUnknown669[0] = 1;
            if (kData.m_uiFlags & 0x20000) m_pad5BF = 1;
            if (kData.m_uiFlags & 0x40000) g_pWorldController->m_bFlagTeleportingDisabled = true;
            else g_pWorldController->m_bFlagTeleportingDisabled = false;
            if (kData.m_uiFlags & 0x80000) g_pWorldController->m_bFlagLevitationDisabled = true;
            else g_pWorldController->m_bFlagLevitationDisabled = false;
            if ((kData.m_uiFlags & 0x100000) && m_pKnownWerewolf) m_pKnownWerewolf->m_fValue = 1.0f;
            m_iLevelUpProgress = kData.m_uiLevelUpProgress & 0xFF;
            // Separate float locals keep the loads and stores on the x87 stack.
            float fX = kData.m_fRotationX;
            Reference* pPlayer = g_pDataHandler->GetNonDynamicData()->m_pPlayerSaveGame;
            pPlayer->m_kOrientation.x = fX;
            float fY = kData.m_fRotationY;
            pPlayer->m_kOrientation.y = fY;
            memcpy(m_afSkillProgress, kData.m_afSkillProgress, sizeof(m_afSkillProgress));
            for (int i = 0; i < 8; i++) m_aiLevelupPerAttributeCount[i] = kData.m_aucAttributeCount[i];
            for (int j = 0; j < 3; j++) m_aiLevelupPerSpecialization[j] = kData.m_aucSpecializationCount[j];
            m_iTelekinesis = kData.m_iTelekinesis;
            m_fNightEye = kData.m_fNightEye;
            m_iDetectAnimalDistance = kData.m_iDetectAnimalDistance;
            m_iDetectKeyDistance = kData.m_iDetectKeyDistance;
            m_iDetectEnchantmentDistance = kData.m_iDetectEnchantmentDistance;
            Cell* pCell = (Cell*)m_pMarkLocation;
            if (pCell) {
                m_pMarkLocation = 0;
                if (!pCell->IsInterior())
                    pCell = g_pDataHandler->GetNonDynamicData()->GetCellByGrid(kData.m_iMarkGridX, kData.m_iMarkGridY);
                if (pCell) {
                    m_pMarkLocation = new MarkLocation;
                    m_pMarkLocation->m_pCell = pCell;
                    m_pMarkLocation->m_kPosition = kData.m_kMarkPosition;
                    m_pMarkLocation->m_fFacing = kData.m_fMarkFacing;
                }
            }
            m_iLastUsedAmmoCount = kData.m_iLastUsedAmmoCount;
            break;
        }
        case 'MANR': {
            SavedRestData kRest;
            pFile->ReadChunkData(&kRest, sizeof(kRest));
            m_iRestHoursRemaining = kRest.m_uiHours & 0xFF;
            // MWSE's restWaitPosition at +0x5D8. VC6 copies one coordinate at a time.
            memcpy(m_pad5D8, &kRest.m_kPosition.x, sizeof(float));
            memcpy(m_pad5D8 + 4, &kRest.m_kPosition.y, sizeof(float));
            memcpy(m_pad5D8 + 8, &kRest.m_kPosition.z, sizeof(float));
            break;
        }
        case 'MANK': {
            SavedQuickKey akKeys[10];
            memset(akKeys, 0, sizeof(akKeys));
            pFile->ReadChunkData(akKeys, sizeof(akKeys));
            for (int i = 0; i < 10; i++) {
                g_akQuickKeys[i + 1].m_iType = akKeys[i].m_cType;
                g_akQuickKeys[i + 1].m_pItemData = 0;
                g_akQuickKeys[i + 1].m_pSpell = 0;
                g_akQuickKeys[i + 1].m_pObject = 0;
                if (akKeys[i].m_szID[0]) {
                    BaseObject* pObject = g_pDataHandler->GetNonDynamicData()->ResolveObject(akKeys[i].m_szID);
                    if (pObject) {
                        if (pObject->m_kObjectType.Get() == OBJECT_TYPE_SPELL) {
                            g_akQuickKeys[i + 1].m_pSpell = pObject;
                        } else {
                            g_akQuickKeys[i + 1].m_pObject = pObject;
                            g_akQuickKeys[i + 1].m_pItemData = akKeys[i].m_pItemData;
                        }
                        continue;
                    }
                }
                g_akQuickKeys[i + 1].m_iType = 0;
            }
            break;
        }
        case 'MANX':
            pFile->ReadChunkData(pcID, 64);
            g_pDataHandler->m_pLastExteriorCell = g_pDataHandler->GetNonDynamicData()->GetCellByName(pcID);
            if (!g_pDataHandler->m_pLastExteriorCell)
                ReportWarning("Unable to locate PC's last exterior cell '%s'.", pcID);
            break;
        case 'TDAA':
            pFile->ReadChunkData(&m_pActorAnimationController->m_ucAttackAnimGroup, 0x2C);
            break;
        case 'SINA': {
            AnimationStateAttachment* pState = new AnimationStateAttachment(0);
            pFile->ReadChunkData(pState, sizeof(*pState));
            ::operator delete(m_pSavedAnimationState);
            m_pSavedAnimationState = pState;
            break;
        }
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
}
