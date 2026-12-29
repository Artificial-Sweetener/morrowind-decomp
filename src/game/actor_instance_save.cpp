// Writing an actor's own copy of its record to a saved game.
#include <windows.h>
#include <string.h>
#include <game/ai_config.h>
#include <game/creature.h>
#include <game/debug.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/reference.h>
#include <game/tes3_file.h>
#include <game/world_controller.h>

// Sorts the stacks of an inventory by name. Working name.
void SortItemStacks(IteratedList* pStacks);   // 0x005dfc40

// The NPDT subrecord of an NPC instance.
struct NPCInstanceData {
    short m_sDisposition;              // +0x00
    unsigned char m_ucReputation;      // +0x02
    int m_iCloneCount;                 // +0x04
};
MW_ASSERT_SIZE(NPCInstanceData, 0x08);

// The functions with a __try block keep a stack slot for what each inlined
// getter returns, so the sizes of their frames show how many there were.
static inline Reference* GetReference(Actor* pActor) { return (Reference*)pActor->m_pReferenceToThis; }
static inline short GetOwnDisposition(NPCInstance* pNPC) { return pNPC->m_sDisposition; }
static inline unsigned char GetOwnReputation(NPCInstance* pNPC) { return pNPC->m_ucReputation; }

// The player is saved under the name PlayerSaveGame, and the actor for the
// first-person view not at all. An AI package whose target is gone is left out:
// asking the target for its id crashes, and the handler reports it.
bool NPCInstance::SaveRecordSpecific(TES3File* pFile) {
    if (!_stricmp(m_pNPC->GetObjectID(), "Player1stPerson")) return false;
    if (!GetReference(this)) return false;
    m_kObjectType.m_iType = 'CCPN';
    WriteFileHeader(pFile);
    m_kObjectType.m_iType = '_CPN';
    if (_stricmp(m_pNPC->GetObjectID(), "Player")) {
        pFile->WriteChunkData('EMAN', m_pNPC->GetObjectID(), lstrlenA(m_pNPC->GetObjectID()) + 1);
    } else {
        pFile->WriteChunkData('EMAN', "PlayerSaveGame", lstrlenA("PlayerSaveGame") + 1);
    }
    NPCInstanceData kData;
    kData.m_iCloneCount = m_iCloneCount;
    kData.m_sDisposition = GetOwnDisposition(this);
    kData.m_ucReputation = GetOwnReputation(this);
    pFile->WriteChunkData('TDPN', &kData, sizeof(kData));
    if (m_pAIData) {
        bool bValid = true;
        __try {
            switch (((AIPackageConfig*)m_pAIData)->m_iType) {
            case AI_CONFIG_FOLLOW: {
                AIFollowConfig* pFollow = (AIFollowConfig*)m_pAIData;
                pFollow->m_pTarget->GetObjectID();
                break;
            }
            case AI_CONFIG_ESCORT: {
                AIFollowConfig* pEscort = (AIFollowConfig*)m_pAIData;
                pEscort->m_pTarget->GetObjectID();
                break;
            }
            case AI_CONFIG_ACTIVATE: {
                AIActivateConfig* pActivate = (AIActivateConfig*)m_pAIData;
                pActivate->m_pTarget->GetObjectID();
                break;
            }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ReportWarning("Exception encountered saving AI Pack on '%s'.", GetObjectID());
            bValid = false;
        }
        if (bValid) SaveAIPackage((AIPackageConfig*)m_pAIData, pFile);
    }
    if (g_pWorldController->GetMobilePlayer()->GetNPCInstance() == this) SortItemStacks(&m_kInventory.m_kItemStacks);
    m_kInventory.Save(pFile, 1);
    SaveWornList(pFile);
    pFile->EndRecord();
    return true;
}

bool CreatureInstance::SaveRecordSpecific(TES3File* pFile) {
    if (!GetReference(this)) return false;
    m_kObjectType.m_iType = 'CERC';
    WriteFileHeader(pFile);
    m_kObjectType.m_iType = 'AERC';
    pFile->WriteChunkData('EMAN', m_pCreature->GetObjectID(), lstrlenA(m_pCreature->GetObjectID()) + 1);
    pFile->WriteChunkData('XDNI', &m_iCloneCount, 4);
    if (GetScale() != 1.0f) {
        float fScale = GetScale();
        pFile->WriteChunkData('LCSX', &fScale, 4);
    }
    if (m_pAIData) {
        bool bValid = true;
        __try {
            switch (((AIPackageConfig*)m_pAIData)->m_iType) {
            case AI_CONFIG_FOLLOW: {
                AIFollowConfig* pFollow = (AIFollowConfig*)m_pAIData;
                pFollow->m_pTarget->GetObjectID();
                break;
            }
            case AI_CONFIG_ESCORT: {
                AIFollowConfig* pEscort = (AIFollowConfig*)m_pAIData;
                pEscort->m_pTarget->GetObjectID();
                break;
            }
            case AI_CONFIG_ACTIVATE: {
                AIActivateConfig* pActivate = (AIActivateConfig*)m_pAIData;
                pActivate->m_pTarget->GetObjectID();
                break;
            }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ReportWarning("Exception encountered saving AI Pack on '%s'.", GetObjectID());
            bValid = false;
        }
        if (bValid) SaveAIPackage((AIPackageConfig*)m_pAIData, pFile);
    }
    m_kInventory.Save(pFile, 1);
    SaveWornList(pFile);
    pFile->EndRecord();
    return true;
}