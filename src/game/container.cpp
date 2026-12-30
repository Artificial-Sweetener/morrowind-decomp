// TES3::Container: construction and destruction.
#include <stdlib.h>
#include <string.h>
#include <game/activator.h>
#include <game/container.h>
#include <game/util.h>
#include <windows.h>
#include <game/tes3_file.h>
#include <game/saved_item_data.h>
#include <game/saved_records.h>
#include <game/script.h>
#include <game/record_script.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/string_buffer.h>
#include <game/reference.h>
#include <game/object_type.h>

Container::Container() {
    m_pcModel = 0;
    m_pcName = 0;
    m_pcScript = 0;
    TES3_SetStringSlot(&m_pcModel, 0);
    TES3_SetStringSlot(&m_pcName, 0);
    m_pcScript = 0;
    memset(&m_fCapacity, 0, sizeof(m_fCapacity));
    g_pcAnimGroupListName = "objCONT animGroup List";
    m_kObjectType.m_iType = OBJECT_TYPE_CONTAINER;
    SetSharedStrings(true);
}

Container::~Container() {
    TES3_SetStringSlot(&m_pcModel, 0);
    TES3_SetStringSlot(&m_pcName, 0);
    if (!GetSharedStrings() && m_pcScript) free(m_pcScript);
}

bool Container::SaveRecordSpecific(TES3File* pFile) {
    WriteFileHeader(pFile);
    pFile->WriteChunkData('EMAN', PhysicalObject::GetObjectID(), lstrlenA(PhysicalObject::GetObjectID()) + 1);
    pFile->WriteChunkData('LDOM', GetModelPath(), lstrlenA(GetModelPath()) + 1);
    if (strlen(GetName())) pFile->WriteChunkData('MANF', GetName(), lstrlenA(GetName()) + 1);
    pFile->WriteChunkData('TDNC', &m_fCapacity, 4);
    pFile->WriteChunkData('GALF', &m_uiActorFlags, 4);
    pFile->WriteChunkData('XDNI', &m_iCloneCount, 4);
    if (m_pcScript) pFile->WriteChunkData('IRCS', ((Script*)m_pcScript)->GetObjectID(), lstrlenA(((Script*)m_pcScript)->GetObjectID()) + 1);
    m_kInventory.Save(pFile, 0);
    pFile->EndRecord();
    return true;
}

void Container::Copy(BaseObject* pFrom, int iUnused) {
    if (pFrom->m_kObjectType.Get() == 'TNOC') {
        Container* p = (Container*)pFrom;
        PhysicalObject::SetID(pFrom->GetObjectID());
        SetName(pFrom->GetName());
        ReleaseModelAnimation();
        SetModelPath(pFrom->GetModelPath());
        CopyScriptSlot(m_pcScript, this, pFrom);
        m_kInventory.CopyFrom(&p->m_kInventory);
        m_fCapacity = p->m_fCapacity;
        m_uiActorFlags = p->m_uiActorFlags;
        SetFlag400((pFrom->m_uiObjectFlags >> 10) & 1);
        SetSharedStrings(pFrom->GetSharedStrings());
    }
}

// The CNDT chunk of older files, which holds the flags too.
struct OldContainerData {
    float m_fCapacity;
    unsigned int m_uiActorFlags;
};

bool Container::LoadObjectSpecific(TES3File* pFile) {
    if (pFile->GetFirstSubrecord() != 'TNOC') return false;
    char szID[32];
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    SetSharedStrings(false);
    int iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':
            pFile->ReadChunkData(szID, sizeof(szID));
            PhysicalObject::SetID(szID);
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'GALF':
            pFile->ReadChunkData(&m_uiActorFlags, 4);
            break;
        case 'IRCS': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pcScript) {
                    free(m_pcScript);
                    m_pcScript = 0;
                }
                char* pcText = (char*)malloc(uiSize + 1);
                pFile->ReadChunkData(pcText, uiSize);
                pcText[uiSize] = 0;
                m_pcScript = pcText;
            }
            break;
        }
        case 'LDOM':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetModelPath(szID);
            break;
        case 'OCPN': {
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
        case 'MANF':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetName(szID);
            break;
        case 'TDNC':
            if (pFile->m_kCurrentChunkHeader.m_uiSize == 8) {
                OldContainerData kOld;
                pFile->ReadChunkData(&kOld, sizeof(kOld));
                m_fCapacity = kOld.m_fCapacity;
                m_uiActorFlags = kOld.m_uiActorFlags;
            } else {
                pFile->ReadChunkData(&m_fCapacity, 4);
            }
            break;
        case 'XDNI':
            pFile->ReadChunkData(&m_iCloneCount, 0);
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}

ContainerInstance::ContainerInstance() {
    m_pContainer = 0;
    m_kObjectType.m_iType = 'TNOC';
}

bool ContainerInstance::LoadObjectSpecific(TES3File* pFile) {   // 0x004a46e0
    int iTag = pFile->GetFirstSubrecord();
    ItemStack* pStack = 0;
    ItemData* pItemData = 0;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    if (iTag != 'CTNC') return false;
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':   // the base container
            pFile->ReadChunkData(pcBuffer, 32);
            m_pContainer = (Container*)g_pDataHandler->GetNonDynamicData()->ResolveObject(pcBuffer);
            if (!m_pContainer || m_pContainer->m_kObjectType.Get() != 'TNOC') {
                ReportWarning("Unable to find base object '%s' for cloning.\r\n", pcBuffer);
                return false;
            }
            m_uiActorFlags = m_pContainer->m_uiActorFlags & ~8;
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'XDNI':
            pFile->ReadChunkData(&m_iCloneCount, 0);
            SetCloneID(m_pContainer);
            if (m_pContainer && (unsigned int)m_pContainer->m_iCloneCount <= (unsigned int)m_iCloneCount) {
                m_pContainer->m_iCloneCount = m_iCloneCount + 1;
            }
            break;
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
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}

// An empty clone is not saved: its reference goes back to the base record.
bool ContainerInstance::SaveRecordSpecific(TES3File* pFile) {
    if (!m_kInventory.m_kItemStacks.m_uiCount) {
        if (m_pReferenceToThis) {
            ((Reference*)m_pReferenceToThis)->SetEmptyInventory(true);
            Reference* pReference = (Reference*)m_pReferenceToThis;
            pReference->m_pBaseObject = (PhysicalObject*)GetBaseActor();
            m_pReferenceToThis = 0;
        }
        return true;
    }
    m_kObjectType.m_iType = 'CTNC';
    WriteFileHeader(pFile);
    m_kObjectType.m_iType = 'TNOC';
    pFile->WriteChunkData('EMAN', m_pContainer->GetObjectID(), lstrlenA(m_pContainer->GetObjectID()) + 1);
    pFile->WriteChunkData('XDNI', &m_iCloneCount, 4);
    m_kInventory.Save(pFile, 1);
    pFile->EndRecord();
    return true;
}

void ContainerInstance::Copy(BaseObject* pFrom, int iUnused) {
    if (pFrom->m_kObjectType.Get() == 'TNOC' || pFrom->m_kObjectType.Get() == 'CTNC') {
        ContainerInstance* p = (ContainerInstance*)pFrom;
        if (!p->GetCloneShared()) {
            ReportWarning("Copying ClonedContainer %s. Save game may contain invalid data.", PhysicalObject::GetObjectID());
            m_kInventory.CopyFrom(&p->m_kInventory);
            m_iCloneCount = p->m_iCloneCount;
            m_uiActorFlags = p->m_uiActorFlags;
            PhysicalObject::SetID(pFrom->GetObjectID());
            m_pReferenceToThis = p->m_pReferenceToThis;
            SetSharedStrings(pFrom->GetSharedStrings());
            SetDeleted(pFrom->GetDeleted());
        }
    }
}
