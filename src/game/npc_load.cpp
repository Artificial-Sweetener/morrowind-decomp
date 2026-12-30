// TES3::NPC: reading an NPC record.
#include <stdlib.h>
#include <string.h>
#include <game/ai_config.h>
#include <game/creature.h>
#include <game/debug.h>
#include <game/npc.h>
#include <game/reference.h>
#include <game/saved_records.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/util.h>

// The NPDT subrecord comes in four sizes; the newest is NPC's own data from
// the level to the barter gold. Working names.
struct AutoCalcNPCData {
    short m_sLevel;
    unsigned char m_ucDisposition;
    unsigned char m_ucReputation;
    unsigned char m_ucFactionRank;
    int m_iBarterGold;
};
MW_ASSERT_SIZE(AutoCalcNPCData, 12);

struct OldAutoCalcNPCData {
    int m_iLevel;
    int m_iDisposition;
    int m_iReputation;
    int m_iFactionRank;
    int m_iBarterGold;
};
MW_ASSERT_SIZE(OldAutoCalcNPCData, 20);

struct OldNPCData {
    int m_iLevel;
    int m_aiAttributes[8];
    int m_aiSkills[27];
    int m_iHealth;
    int m_iMagicka;
    int m_iFatigue;
    int m_iDisposition;
    int m_iReputation;
    int m_iFactionRank;
    int m_iBarterGold;
};
MW_ASSERT_SIZE(OldNPCData, 172);

static inline char* ReadText(TES3File* pFile, unsigned int uiSize) {
    char* pcText = (char*)malloc(uiSize + 1);
    pFile->ReadChunkData(pcText, uiSize);
    pcText[uiSize] = 0;
    return pcText;
}

#define READ_FOLLOW_PACKAGE(iPackageType) { \
            pFollow = new AIFollowConfig; \
            SavedFollowPackage kSaved; \
            memset(&kSaved, 0, sizeof(kSaved)); \
            pFile->ReadChunkData(&kSaved, 0); \
            pFollow->m_iType = iPackageType; \
            pFollow->m_kDestination = kSaved.m_kDestination; \
            if (kSaved.m_usDuration > 24) kSaved.m_usDuration = kSaved.m_usDuration / 100; \
            pFollow->m_ucDuration = ClampInt(kSaved.m_usDuration, 0, 24); \
            pFollow->m_bReset = true; \
            pFollow->m_pcTargetID = (char*)malloc(32); \
            strcpy(pFollow->m_pcTargetID, kSaved.m_szTarget); \
            pFollow->m_pcCellName = 0; \
            ((IteratedList*)GetAIConfigsList())->AddTail(pFollow); \
            break; \
        }

// Until ResolveInternalIDs everything the record refers to is kept by name.
bool NPC::LoadObjectSpecific(TES3File* pFile) {   // 0x004d6350
    int iRecordTag = pFile->GetFirstSubrecord();
    AIFollowConfig* pFollow = 0;
    bool bPlayer = false;
    if (iRecordTag != '_CPN') return false;
    unsigned int uiFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    m_uiObjectFlags = uiFlags;
    SetSharedStrings(false);
    char szID[32];
    for (int iTag = pFile->GetNextSubrecord(); iTag; iTag = pFile->GetNextSubrecord()) {
        bool bHaveTag = false;
        switch (iTag) {
        case 'EMAN':
            pFile->ReadChunkData(szID, sizeof(szID));
            PhysicalObject::SetID(szID);
            if (!_stricmp(PhysicalObject::GetObjectID(), "Player")) bPlayer = true;
            break;
        case 'ELED':
            if (!bPlayer) SetDeleted(true);
            break;
        case 'LDOM':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetModelPath(szID);
            if (!m_pcModel || !_stricmp(m_pcModel, "man_size_test.nif") || !_stricmp(m_pcModel, "base_anim.nif")
                || !_stricmp(m_pcModel, "base_anim_female.nif")) SetModelPath(0);
            break;
        case 'MANF':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetName(szID);
            break;
        case 'MANR':
            pFile->ReadChunkData((void*)m_pLinkedObjectIDs->m_pcRaceID, 32);
            break;
        case 'MANC':
            pFile->ReadChunkData((void*)m_pLinkedObjectIDs->m_pcClassID, 32);
            break;
        case 'MANA':
            pFile->ReadChunkData((void*)m_pLinkedObjectIDs->m_pcFactionID, 32);
            break;
        case 'MANB':
            pFile->ReadChunkData((void*)m_pLinkedObjectIDs->m_pcHeadID, 32);
            break;
        case 'MANK':
            pFile->ReadChunkData((void*)m_pLinkedObjectIDs->m_pcHairID, 32);
            break;
        case 'IRCS': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pScript) {
                    free(m_pScript);
                    m_pScript = 0;
                }
                m_pScript = (Script*)ReadText(pFile, uiSize);
            }
            break;
        }
        case 'TDPN':
            switch (pFile->m_kCurrentChunkHeader.m_uiSize) {
            case sizeof(OldAutoCalcNPCData): {
                OldAutoCalcNPCData kData;
                pFile->ReadChunkData(&kData, sizeof(kData));
                m_sLevel = ClampInt(kData.m_iLevel, 0, 0xFFFF);
                m_cBaseDisposition = ClampInt(kData.m_iDisposition, 0, 100);
                m_ucFactionRank = ClampInt(kData.m_iFactionRank, 0, 255);
                m_ucInitialReputation = ClampInt(kData.m_iReputation, 0, 255);
                m_iBarterGold = kData.m_iBarterGold;
                break;
            }
            case sizeof(AutoCalcNPCData): {
                AutoCalcNPCData kData;
                pFile->ReadChunkData(&kData, sizeof(kData));
                m_sLevel = kData.m_sLevel;
                m_cBaseDisposition = ClampInt(kData.m_ucDisposition, 0, 100);
                m_ucFactionRank = kData.m_ucFactionRank;
                m_ucInitialReputation = kData.m_ucReputation;
                m_iBarterGold = kData.m_iBarterGold;
                break;
            }
            case sizeof(OldNPCData): {
                OldNPCData kData;
                pFile->ReadChunkData(&kData, sizeof(kData));
                m_sLevel = ClampInt(kData.m_iLevel, 0, 0xFFFF);
                m_sHealth = ClampInt(kData.m_iHealth, 0, 0xFFFF);
                m_sMagicka = ClampInt(kData.m_iMagicka, 0, 0xFFFF);
                m_sFatigue = ClampInt(kData.m_iFatigue, 0, 0xFFFF);
                m_cBaseDisposition = ClampInt(kData.m_iDisposition, 0, 100);
                m_ucFactionRank = ClampInt(kData.m_iFactionRank, 0, 255);
                m_ucInitialReputation = ClampInt(kData.m_iReputation, 0, 255);
                m_iBarterGold = kData.m_iBarterGold;
                int i;
                for (i = 0; i < 8; i++) m_aucAttributes[i] = ClampInt(kData.m_aiAttributes[i], 0, 255);
                for (i = 0; i < 27; i++) m_aucSkills[i] = ClampInt(kData.m_aiSkills[i], 0, 255);
                break;
            }
            case 52:
                pFile->ReadChunkData(&m_sLevel, 52);
                m_cBaseDisposition = ClampInt((unsigned char)m_cBaseDisposition, 0, 100);
                break;
            default:
                ReportWarning("Unrecognized NPC data struct for NPC '%s' in file '%s'!\r\n", PhysicalObject::GetObjectID(), pFile->m_szFileName);
                break;
            }
            break;
        case 'GALF':
            pFile->ReadChunkData(&m_uiActorFlags, 4);
            if (bPlayer) m_uiActorFlags &= ~0x10;   // the player's stats are never calculated
            break;
        case 'XDNI':
            pFile->ReadChunkData(&m_iCloneCount, 0);
            break;
        case 'OCPN': {   // an item
            ContainerItemData kItem;
            pFile->ReadChunkData(&kItem, 0);
            ItemStack* pStack = new ItemStack;
            pStack->m_pVariables = 0;
            pStack->m_iCount = kItem.m_iCount;
            pStack->m_pObject = (BaseObject*)malloc(strlen(kItem.m_szID) + 1);
            strcpy((char*)pStack->m_pObject, kItem.m_szID);
            // The player's items do not restock.
            if (bPlayer && pStack->m_iCount < 0) pStack->m_iCount = -pStack->m_iCount;
            m_kInventory.m_kItemStacks.AddTail(pStack);
            break;
        }
        case 'SCPN': {   // a spell
            char* pcSpell = new char[32];
            pFile->ReadChunkData(pcSpell, 0);
            m_kSpellList.m_kList.AddTail(pcSpell);
            break;
        }
        case 'TDIA': {
            AIDataSubrecord kAI;
            pFile->ReadChunkData(&kAI, 0);
            ((AIConfig*)GetAIConfig())->m_ucAlarm = kAI.m_ucAlarm;
            ((AIConfig*)GetAIConfig())->m_ucFight = kAI.m_ucFight;
            ((AIConfig*)GetAIConfig())->m_ucFlee = kAI.m_ucFlee;
            ((AIConfig*)GetAIConfig())->m_sHello = kAI.m_sHello;
            ((AIConfig*)GetAIConfig())->m_uiMerchantFlags = kAI.m_uiMerchantFlags;
            break;
        }
        case 'TDOD': {   // a travel destination, and its cell if indoors
            SavedPlace kPlace;
            pFile->ReadChunkData(&kPlace, 0);
            TravelDestination* pDestination = CreateTravelMarker(&kPlace.m_kPosition, &kPlace.m_kOrientation);
            pDestination->m_pcCellName = 0;
            bool bMore = pFile->HasNextSubrecord();
            if (bMore) {
                if (pFile->GetNextSubrecord() == 'MAND') {
                    unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
                    pDestination->m_pcCellName = (char*)calloc(1, uiSize + 1);
                    pFile->ReadChunkData(pDestination->m_pcCellName, 0);
                } else {
                    bHaveTag = true;
                }
            }
            if (!((AIConfig*)GetAIConfig())->m_pTravelDestinations) {
                ((AIConfig*)GetAIConfig())->m_pTravelDestinations = new IteratedList;
            }
            ((AIConfig*)GetAIConfig())->m_pTravelDestinations->AddTail(pDestination);
            if (!bMore) goto done;   // a return here changes where edi is saved
            break;
        }
        case 'A_IA': {   // activate package
            pFollow = 0;
            AIActivateConfig* pActivate = new AIActivateConfig;
            SavedActivatePackage kSaved;
            memset(&kSaved, 0, sizeof(kSaved));
            pFile->ReadChunkData(&kSaved, 0);
            pActivate->m_iType = AI_CONFIG_ACTIVATE;
            pActivate->m_bReset = true;
            pActivate->m_pcTargetID = (char*)malloc(32);
            strcpy(pActivate->m_pcTargetID, kSaved.m_szTarget);
            ((IteratedList*)GetAIConfigsList())->AddTail(pActivate);
            break;
        }
        case 'E_IA': READ_FOLLOW_PACKAGE(AI_CONFIG_ESCORT)
        case 'F_IA': READ_FOLLOW_PACKAGE(AI_CONFIG_FOLLOW)
        case 'TDNC': {   // the cell of the escort or follow package before it
            char* pcBuffer = g_kThreadSafeStringBuffer.Get();
            pFile->ReadChunkData(pcBuffer, 0);
            int iLength = strlen(pcBuffer);
            if (pFollow && iLength && pFollow->m_iType >= AI_CONFIG_ESCORT && pFollow->m_iType <= AI_CONFIG_FOLLOW) {
                char* pcCell = (char*)malloc(iLength + 1);
                strcpy(pcCell, pcBuffer);
                // Both arms are in the original.
                if (pFollow->m_iType == AI_CONFIG_ESCORT) pFollow->m_pcCellName = pcCell;
                else pFollow->m_pcCellName = pcCell;
            }
            break;
        }
        case 'T_IA': {   // travel package
            pFollow = 0;
            AITravelConfig* pTravel = new AITravelConfig;
            SavedTravelPackage kSaved;
            memset(&kSaved, 0, sizeof(kSaved));
            pFile->ReadChunkData(&kSaved, 0);
            pTravel->m_iType = AI_CONFIG_TRAVEL;
            pTravel->m_kDestination = kSaved.m_kDestination;
            pTravel->m_bReset = true;
            ((IteratedList*)GetAIConfigsList())->AddTail(pTravel);
            break;
        }
        case 'W_IA': {   // wander package
            pFollow = 0;
            AIWanderConfig* pWander = new AIWanderConfig;
            SavedWanderPackage kSaved;
            memset(&kSaved, 0, sizeof(kSaved));
            pFile->ReadChunkData(&kSaved, 0);
            pWander->m_iType = AI_CONFIG_WANDER;
            pWander->m_sDistance = kSaved.m_sDistance;
            if (kSaved.m_usDuration > 24) kSaved.m_usDuration = kSaved.m_usDuration / 100;
            pWander->m_ucDuration = ClampInt(kSaved.m_usDuration, 0, 24);
            pWander->m_ucTimeOfDay = kSaved.m_ucTimeOfDay;
            pWander->m_bReset = true;
            memcpy(pWander->m_aucIdles, kSaved.m_aucIdles, 8);
            ((IteratedList*)GetAIConfigsList())->AddTail(pWander);
            break;
        }
        }
        if (!bHaveTag && !pFile->HasNextSubrecord()) break;
    }
done:
    return true;
}