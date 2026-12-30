// Setting up the copies of an actor that are placed in the world.
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/string_buffer.h>

// The copy's ID is its base's, cut to 23 characters, and its number: an ID has
// room for 31.
void Actor::SetCloneID(Actor* pBase) {   // 0x00494db0
    if (pBase) {
        char* pcID = g_kThreadSafeStringBuffer.Get();
        char* pcNumber = g_kThreadSafeStringBuffer.GetSecondary();
        strcpy(pcID, pBase->GetObjectID());
        if (strlen(pcID) > 23) memset(pcID + 23, 0, 8);
        sprintf(pcNumber, "%08X", m_iCloneCount);
        strcat(pcID, pcNumber);
        SetID(pcID);
    }
}

void Actor::CopyFromBaseActor(Actor* pBase, bool bKeepInventory) {   // 0x00494c70
    m_uiActorFlags = pBase->m_uiActorFlags & ~8;   // no longer a base record
    m_iCloneCount = pBase->m_iCloneCount;
    if (!bKeepInventory) m_kInventory.CopyFrom(&pBase->m_kInventory);
    SetCloneID(pBase);
    SetFlag400(pBase->GetPersistent());
    if (pBase->VirtualSlotC4()) m_uiActorFlags |= 0x200;
    else m_uiActorFlags &= ~0x200;
    SetScale(pBase->GetScale(), true);
}
