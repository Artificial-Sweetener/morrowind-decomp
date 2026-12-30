// TES3::NPCInstance: reading the saved record of an NPC in the world.
#include <stdlib.h>
#include <string.h>
#include <game/ai_config.h>
#include <game/npc.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/saved_item_data.h>
#include <game/saved_records.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/util.h>

#define READ_FOLLOW_PACKAGE(iPackageType) { \
            pFollow = new AIFollowConfig; \
            SavedFollowPackage kSaved; \
            memset(&kSaved, 0, sizeof(kSaved)); \
            pFile->ReadChunkData(&kSaved, 0); \
            pFollow->m_iType = iPackageType; \
            pFollow->m_kDestination = kSaved.m_kDestination; \
            if (kSaved.m_usDuration > 24) kSaved.m_usDuration = kSaved.m_usDuration / 100; \
            pFollow->m_ucDuration = ClampInt(kSaved.m_usDuration, 0, 24); \
            pFollow->m_bReset = kSaved.m_bReset; \
            pFollow->m_pcTargetID = (char*)malloc(32); \
            strcpy(pFollow->m_pcTargetID, kSaved.m_szTarget); \
            pFollow->m_pcCellName = 0; \
            SetAIPackage((int)pFollow, 0); \
            break; \
        }

// The NPDT subrecord, and DNAM in its place in older files. Working names.
struct NPCInstanceData {
    short m_sDisposition;
    unsigned char m_ucReputation;
    int m_iCloneCount;
};

struct OldNPCInstanceData {
    signed char m_cDisposition;
    unsigned short m_usReputation;
    int m_iCloneCount;
};

// The original has NPCInstance's SetDispositionClamped and SetReputationClamped
// inlined here; other files call them.
static inline void StoreDisposition(NPCInstance* pNPC, int iDisposition) {
    pNPC->m_sDisposition = ClampInt(iDisposition, -32768, 32767);
}

static inline void StoreReputation(NPCInstance* pNPC, int iReputation) {
    pNPC->m_ucReputation = ClampInt(iReputation, 0, 255);
}

static inline bool IsSameCount(LocalCounts& kCounts, ScriptHeader* pHeader) {
    return kCounts.m_uiShorts == pHeader->m_uiShortCount && kCounts.m_uiLongs == pHeader->m_uiLongCount
        && kCounts.m_uiFloats == pHeader->m_uiFloatCount;
}

// The player keeps an ID of its own.
#define SET_CLONE_ID { \
            if (_stricmp(m_pNPC->GetObjectID(), "Player")) { \
                SetCloneID(m_pNPC); \
                if (m_pNPC && (unsigned int)m_pNPC->m_iCloneCount <= (unsigned int)m_iCloneCount) { \
                    m_pNPC->m_iCloneCount = m_iCloneCount + 1; \
                } \
            } else { \
                SetID("PlayerSaveGame"); \
            } \
            break; \
        }

bool NPCInstance::LoadObjectSpecific(TES3File* pFile) {   // 0x004d8430
    int iTag = pFile->GetFirstSubrecord();
    ItemStack* pStack = 0;
    ItemData* pItemData = 0;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    AIFollowConfig* pFollow = 0;
    if (iTag != 'CCPN') return false;
    // The local decides which registers the function gets.
    unsigned int uiFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    m_uiObjectFlags = uiFlags;
    iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':   // the base NPC
            pFile->ReadChunkData(pcBuffer, 32);
            if (_stricmp(pcBuffer, "PlayerSaveGame")) {
                m_pNPC = (NPC*)g_pDataHandler->GetNonDynamicData()->ResolveObject(pcBuffer);
            } else {
                m_pNPC = (NPC*)g_pDataHandler->GetNonDynamicData()->ResolveObject("Player");
            }
            if (!m_pNPC || m_pNPC->m_kObjectType.Get() != '_CPN') {
                ReportWarning("Unable to find base object '%s' for cloning.\r\n", pcBuffer);
                return false;
            }
            m_uiActorFlags = m_pNPC->m_uiActorFlags & ~8;
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'XDNI':
            pFile->ReadChunkData(&m_iCloneCount, 0);
            SET_CLONE_ID
        case 'MAND': {   // NPDT in older files
            OldNPCInstanceData kOld;
            pFile->ReadChunkData(&kOld, 0);
            m_iCloneCount = kOld.m_iCloneCount;
            StoreDisposition(this, kOld.m_cDisposition);
            StoreReputation(this, kOld.m_usReputation);
            SET_CLONE_ID
        }
        case 'TDPN': {
            NPCInstanceData kData;
            pFile->ReadChunkData(&kData, 0);
            m_iCloneCount = kData.m_iCloneCount;
            StoreDisposition(this, kData.m_sDisposition);
            StoreReputation(this, kData.m_ucReputation);
            SET_CLONE_ID
        }
        case 'OCPN': {   // an item
            ContainerItemData kItem;
            pFile->ReadChunkData(&kItem, 0);
            pStack = new ItemStack;
            pStack->m_pVariables = 0;
            pStack->m_iCount = kItem.m_iCount;
            pStack->m_pObject = (BaseObject*)malloc(strlen(kItem.m_szID) + 1);
            strcpy((char*)pStack->m_pObject, kItem.m_szID);
            m_kInventory.m_kItemStacks.AddTail(pStack);
            break;
        }
        case 'XDIX': {   // which of the stack's items the data after it is for
            if (!pStack) break;
            int iCount = abs(pStack->m_iCount);
            pItemData = 0;
            if (!pStack->m_pVariables) {
                pStack->m_pVariables = new ItemDataArray;
                pStack->m_pVariables->SetSize(iCount);
                for (int i = 0; i < iCount; i++) pStack->m_pVariables->RemoveAt(i);
            }
            unsigned int uiIndex;
            pFile->ReadChunkData(&uiIndex, 0);
            if (uiIndex >= iCount) {
                int iNewCount = uiIndex + 1;
                pStack->m_pVariables->SetSize(iNewCount);
                for (int i = iCount; i < iNewCount; i++) pStack->m_pVariables->RemoveAt(i);
                pItemData = new ItemData;
                pStack->m_pVariables->SetAt(uiIndex, pItemData);
                // Two stores: they put "this" in its place on the stack.
                if (pStack->m_iCount < 0) pStack->m_iCount = -iNewCount;
                else pStack->m_iCount = iNewCount;
            } else {
                pItemData = pStack->m_pVariables->m_pData[uiIndex];
                if (!pItemData) {
                    pItemData = new ItemData;
                    pStack->m_pVariables->SetAt(uiIndex, pItemData);
                }
            }
            break;
        }
        case 'XDIW': {   // something worn, by its position in the inventory
            EquipmentStack* pWorn = new EquipmentStack;
            pFile->ReadChunkData(pWorn, 0);
            m_kEquipment.AddTail(pWorn);
            break;
        }
        case 'IRCS':
            if (!HAS_ITEM_DATA) break;
            pFile->ReadChunkData(pcBuffer, 0);
            pItemData->m_pScript = g_pDataHandler->GetNonDynamicData()->FindScriptByName(pcBuffer);
            if (!pItemData->m_pScript) {
                ReportWarning("Could not locate script '%s' for object '%s' in inventory list of object '%s'.\r\n",
                    pcBuffer, (char*)pStack->m_pObject, PhysicalObject::GetObjectID());
            }
            break;
        case 'SCLS': {   // how many locals
            if (!HAS_ITEM_DATA || !pItemData->m_pScript) break;
            ScriptHeader* pHeader = &((Script*)pItemData->m_pScript)->m_kHeader;
            if (!pHeader) break;
            LocalCounts kCounts;
            memset(&kCounts, 0, sizeof(kCounts));
            if (!ReadLocalCounts(pFile, kCounts, this)) break;
            if (!IsSameCount(kCounts, pHeader)) {
                if (kCounts.m_uiShorts > pHeader->m_uiShortCount || kCounts.m_uiLongs > pHeader->m_uiLongCount ||
                    kCounts.m_uiFloats > pHeader->m_uiFloatCount) {
                    ReportWarning("Local count for script '%s' differs from local count for container item of '%s'. Variables will be reinitialized.\r\n",
                        ((Script*)pItemData->m_pScript)->GetObjectID(), PhysicalObject::GetObjectID());
                    break;
                }
                ReportWarning("Local count for script '%s' differs from local count for container item of '%s'.\r\n",
                    ((Script*)pItemData->m_pScript)->GetObjectID(), PhysicalObject::GetObjectID());
            }
            pItemData->m_pVariables = ((Script*)pItemData->m_pScript)->CopyVariables();
            break;
        }
        case 'DSLS': {
            if (!HAS_ITEM_DATA || !pItemData->m_pScript || !pItemData->m_pVariables || !pItemData->m_pVariables->m_psShortValues) break;
            ScriptHeader* pHeader = &((Script*)pItemData->m_pScript)->m_kHeader;
            if (pHeader) pFile->ReadChunkData(pItemData->m_pVariables->m_psShortValues, pHeader->m_uiShortCount * 2);
            break;
        }
        case 'DLLS': {
            if (!HAS_ITEM_DATA || !pItemData->m_pScript || !pItemData->m_pVariables || !pItemData->m_pVariables->m_plLongValues) break;
            ScriptHeader* pHeader = &((Script*)pItemData->m_pScript)->m_kHeader;
            if (pHeader) pFile->ReadChunkData(pItemData->m_pVariables->m_plLongValues, pHeader->m_uiLongCount * 4);
            break;
        }
        case 'DFLS': {
            if (!HAS_ITEM_DATA || !pItemData->m_pScript || !pItemData->m_pVariables || !pItemData->m_pVariables->m_pfFloatValues) break;
            ScriptHeader* pHeader = &((Script*)pItemData->m_pScript)->m_kHeader;
            if (pHeader) pFile->ReadChunkData(pItemData->m_pVariables->m_pfFloatValues, pHeader->m_uiFloatCount * 4);
            break;
        }
        case 'LOSX': {   // trapped soul
            if (!HAS_ITEM_DATA) break;
            pFile->ReadChunkData(pcBuffer, 0);
            BaseObject* pSoul = g_pDataHandler->GetNonDynamicData()->ResolveObject(pcBuffer);
            if (pSoul) {
                pItemData->m_iSoul = (int)pSoul;
            } else {
                ReportWarning("Unable to locate soul trapped creature '%s'.\r\n", pcBuffer);
                RemoveItemDataFromStack(pStack, pItemData, true);
                pItemData = 0;
            }
            break;
        }
        case 'GHCX':   // charge left
            if (HAS_ITEM_DATA) pFile->ReadChunkData(&pItemData->m_fCharge, 0);
            break;
        case 'TLHX':   // condition
            if (HAS_ITEM_DATA) pFile->ReadChunkData(&pItemData->m_iCondition, 0);
            break;
        case 'KNRX':   // rank needed to use it
            if (HAS_ITEM_DATA) pFile->ReadChunkData(&pItemData->m_pRequirement, 0);
            break;
        case 'BLGX':   // global variable that allows its use
            if (!HAS_ITEM_DATA) break;
            pFile->ReadChunkData(pcBuffer, 0);
            pItemData->m_pRequirement = g_pDataHandler->GetNonDynamicData()->FindGlobalVariable(pcBuffer);
            if (!pItemData->m_pRequirement) {
                ReportWarning("Could not locate global '%s' for object '%s' in inventory list of object '%s'.\r\n",
                    pcBuffer, (char*)pStack->m_pObject, PhysicalObject::GetObjectID());
            }
            break;
        case 'CPNX': READ_OWNER('N')
        case 'CAFX': READ_OWNER('F')
        case 'A_IA': {   // activate package
            AIActivateConfig* pActivate = new AIActivateConfig;
            SavedActivatePackage kSaved;
            memset(&kSaved, 0, sizeof(kSaved));
            pFile->ReadChunkData(&kSaved, 0);
            pActivate->m_iType = AI_CONFIG_ACTIVATE;
            pActivate->m_bReset = kSaved.m_bReset;
            pActivate->m_pcTargetID = (char*)malloc(32);
            strcpy(pActivate->m_pcTargetID, kSaved.m_szTarget);
            SetAIPackage((int)pActivate, 0);
            break;
        }
        case 'E_IA': READ_FOLLOW_PACKAGE(AI_CONFIG_ESCORT)
        case 'F_IA': READ_FOLLOW_PACKAGE(AI_CONFIG_FOLLOW)
        case 'TDNC': {   // the cell of the escort or follow package before it
            char* pcText = g_kThreadSafeStringBuffer.Get();
            pFile->ReadChunkData(pcText, 0);
            int iLength = strlen(pcText);
            if (pFollow && iLength && pFollow->m_iType >= AI_CONFIG_ESCORT && pFollow->m_iType <= AI_CONFIG_FOLLOW) {
                char* pcCell = (char*)malloc(iLength + 1);
                strcpy(pcCell, pcText);
                // Both arms are in the original.
                if (pFollow->m_iType == AI_CONFIG_ESCORT) pFollow->m_pcCellName = pcCell;
                else pFollow->m_pcCellName = pcCell;
            }
            break;
        }
        case 'T_IA': {   // travel package
            AITravelConfig* pTravel = new AITravelConfig;
            SavedTravelPackage kSaved;
            memset(&kSaved, 0, sizeof(kSaved));
            pFile->ReadChunkData(&kSaved, 0);
            pTravel->m_iType = AI_CONFIG_TRAVEL;
            pTravel->m_kDestination = kSaved.m_kDestination;
            pTravel->m_bReset = kSaved.m_bReset;
            SetAIPackage((int)pTravel, 0);
            break;
        }
        case 'W_IA': {   // wander package
            AIWanderConfig* pWander = new AIWanderConfig;
            SavedWanderPackage kSaved;
            memset(&kSaved, 0, sizeof(kSaved));
            pFile->ReadChunkData(&kSaved, 0);
            pWander->m_iType = AI_CONFIG_WANDER;
            pWander->m_sDistance = kSaved.m_sDistance;
            if (kSaved.m_usDuration > 24) kSaved.m_usDuration = kSaved.m_usDuration / 100;
            pWander->m_ucDuration = ClampInt(kSaved.m_usDuration, 0, 24);
            pWander->m_ucTimeOfDay = kSaved.m_ucTimeOfDay;
            pWander->m_bReset = kSaved.m_bReset;
            memcpy(pWander->m_aucIdles, kSaved.m_aucIdles, 8);
            SetAIPackage((int)pWander, 0);
            break;
        }
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}
