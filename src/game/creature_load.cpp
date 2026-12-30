// TES3::Creature: reading a creature record.
#include <stdlib.h>
#include <string.h>
#include <game/ai_config.h>
#include <game/creature.h>
#include <game/reference.h>
#include <game/saved_records.h>
#include <game/spell_list.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/util.h>

static inline char* ReadText(TES3File* pFile, unsigned int uiSize) {
    char* pcText = (char*)malloc(uiSize + 1);
    pFile->ReadChunkData(pcText, uiSize);
    pcText[uiSize] = 0;
    return pcText;
}

// A macro, because VC6 lays out an inline function differently here.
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
            m_pAIPackageList->AddTail(pFollow); \
            break; \
        }

// Until ResolveInternalIDs the script, the sound generator, the items, the
// spells and the packages' targets and cells are kept by name.
bool Creature::LoadObjectSpecific(TES3File* pFile) {   // 0x0049c680
    int iTag = pFile->GetFirstSubrecord();
    AIFollowConfig* pFollow = 0;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    if (iTag != 'AERC') return false;
    char szID[32];
    // The local decides which scratch registers the cases below get.
    unsigned int uiFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    m_uiObjectFlags = uiFlags;
    SetSharedStrings(false);
    for (iTag = pFile->GetNextSubrecord(); iTag; iTag = pFile->GetNextSubrecord()) {
        bool bHaveTag = false;
        switch (iTag) {
        case 'EMAN':
            pFile->ReadChunkData(szID, sizeof(szID));
            PhysicalObject::SetID(szID);
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'LDOM':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetModelPath(szID);
            break;
        case 'MANC': {   // the creature whose sounds it uses
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pSoundGen) {
                    free(m_pSoundGen);
                    m_pSoundGen = 0;
                }
                m_pSoundGen = (Creature*)ReadText(pFile, uiSize);
            }
            break;
        }
        case 'MANF':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetName(szID);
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
            pFile->ReadChunkData(&m_kData, sizeof(m_kData));
            break;
        case 'GALF':
            pFile->ReadChunkData(&m_uiActorFlags, 4);
            // A biped moves like an NPC.
            if (m_uiActorFlags & CREATURE_FLAG_BIPED) {
                m_uiActorFlags &= ~(CREATURE_FLAG_SWIMS | CREATURE_FLAG_FLIES | CREATURE_FLAG_WALKS);
            }
            break;
        case 'XDNI':
            pFile->ReadChunkData(&m_iCloneCount, 0);
            break;
        case 'LCSX': {
            float fScale;
            pFile->ReadChunkData(&fScale, 0);
            SetScale(fScale, true);
            break;
        }
        case 'OCPN': {   // an item
            ContainerItemData kItem;
            pFile->ReadChunkData(&kItem, 0);
            ItemStack* pStack = new ItemStack;
            pStack->m_pVariables = 0;
            pStack->m_iCount = kItem.m_iCount;
            char* pcID = (char*)malloc(strlen(kItem.m_szID) + 1);
            pStack->m_pObject = (BaseObject*)pcID;
            strcpy(pcID, kItem.m_szID);
            m_kInventory.m_kItemStacks.AddTail(pStack);
            break;
        }
        case 'SCPN': {   // a spell
            char* pcSpell = new char[32];
            pFile->ReadChunkData(pcSpell, 0);
            m_pSpellList->m_kList.AddTail(pcSpell);
            break;
        }
        case 'TDIA': {
            AIDataSubrecord kAI;
            pFile->ReadChunkData(&kAI, 0);
            m_pAIConfig->m_ucAlarm = kAI.m_ucAlarm;
            m_pAIConfig->m_ucFight = kAI.m_ucFight;
            m_pAIConfig->m_ucFlee = kAI.m_ucFlee;
            m_pAIConfig->m_sHello = kAI.m_sHello;
            m_pAIConfig->m_uiMerchantFlags = kAI.m_uiMerchantFlags;
            break;
        }
        case 'TDOD': {   // a travel destination, and its cell if indoors
            SavedPlace kPlace;
            pFile->ReadChunkData(&kPlace, 0);
            TravelDestination* pDestination = CreateTravelDestination(0, &kPlace.m_kPosition, &kPlace.m_kOrientation);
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
            if (!m_pAIConfig->m_pTravelDestinations) m_pAIConfig->m_pTravelDestinations = new IteratedList;
            m_pAIConfig->m_pTravelDestinations->AddTail(pDestination);
            if (!bMore) return true;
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
            m_pAIPackageList->AddTail(pActivate);
            break;
        }
        case 'E_IA': READ_FOLLOW_PACKAGE(AI_CONFIG_ESCORT)
        case 'F_IA': READ_FOLLOW_PACKAGE(AI_CONFIG_FOLLOW)
        case 'TDNC': {   // the cell of the escort or follow package before it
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
            m_pAIPackageList->AddTail(pTravel);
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
            m_pAIPackageList->AddTail(pWander);
            break;
        }
        }
        if (!bHaveTag && !pFile->HasNextSubrecord()) break;
    }
    return true;
}
