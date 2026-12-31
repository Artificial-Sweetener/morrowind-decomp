// TES3::CreatureInstance: reading the saved record of a creature in the world.
#include <stdlib.h>
#include <string.h>
#include <game/ai_config.h>
#include <game/creature.h>
#include <game/statistic.h>   // VC6's subrecord dispatch reload order
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/object_type.h>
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

bool CreatureInstance::LoadObjectSpecific(TES3File* pFile) {   // 0x0049d6e0
    int iTag = pFile->GetFirstSubrecord();
    ItemStack* pStack = 0;
    ItemData* pItemData = 0;
    AIFollowConfig* pFollow = 0;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    if (iTag != 'CERC') return false;
    // The local decides which registers the whole function gets.
    unsigned int uiFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    m_uiObjectFlags = uiFlags;
    iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':   // the base creature
            pFile->ReadChunkData(pcBuffer, 32);
            m_pCreature = (Creature*)g_pDataHandler->GetNonDynamicData()->ResolveObject(pcBuffer);
            if (!m_pCreature || m_pCreature->m_kObjectType.Get() != OBJECT_TYPE_CREATURE) {
                ReportWarning("Unable to find base object '%s' for cloning.\r\n", pcBuffer);
                return false;
            }
            m_uiActorFlags = m_pCreature->m_uiActorFlags & ~8;
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'XDNI':
            pFile->ReadChunkData(&m_iCloneCount, 0);
            SetCloneID(m_pCreature);
            if (m_pCreature && (unsigned int)m_pCreature->m_iCloneCount <= (unsigned int)m_iCloneCount) {
                m_pCreature->m_iCloneCount = m_iCloneCount + 1;
            }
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
                if (pStack->m_iCount < 0) iNewCount = -iNewCount;
                pStack->m_iCount = iNewCount;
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
        case 'ITCA':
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
            if (kCounts.m_uiShorts != pHeader->m_uiShortCount || kCounts.m_uiLongs != pHeader->m_uiLongCount ||
                kCounts.m_uiFloats != pHeader->m_uiFloatCount) {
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
