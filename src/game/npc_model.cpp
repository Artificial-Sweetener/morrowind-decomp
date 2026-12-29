// NPCs: the model of a reference placed in the world, and the body parts it shows.
#include <stdio.h>
#include <string.h>
#include <game/animation_data.h>
#include <game/armor.h>
#include <game/body_part_manager.h>
#include <game/clothing.h>
#include <game/debug.h>
#include <game/mobile.h>
#include <game/node_cast.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/vector3.h>
#include <game/world_controller.h>

enum { EFFECT_VAMPIRISM = 133 };

// Reference::GetPlacement, which is not inlined here.
struct PlacementSource {
    ReferencePlacement* GetPlacement();              // 0x0045e5c0
};

// The reference gets an instance of the NPC, and guards and those that respawn
// start where the editor placed them. Without an instance the model is the record's.
NiNode* NPC::CloneNewModelWithBodyParts(Reference* pReference) {   // 0x004d80c0
    Actor* pInstance = CreateInstance(pReference);
    if ((IsRespawn() && !pReference->GetLeveledBaseReference()) || IsGuard()) {
        PlacementSource* pSource = (PlacementSource*)pReference;
        pReference->SetAttachedPosition(pSource->GetPlacement()->m_kPosition);
        pReference->SetAttachedOrientation(pSource->GetPlacement()->m_kOrientation);
    }
    if (pInstance) return pInstance->CloneNewModelWithBodyParts(pReference);
    if (pReference->GetAttachedBodyPartManager()) {
        ReportWarning("This npc \"%s\" has already been used.\r\nOnly the first reference will be used.\r\n", PhysicalObject::GetObjectID());
        return 0;
    }
    NiNode* pNode = PhysicalObject::CloneModelForReference(pReference, false);
    if (pNode && pNode->GetObjectByName("Bip01")) {
        pReference->AttachBodyPartManager(new BodyPartManager(AsNode(pNode), pReference));
        pNode->UpdateProperties();
        pNode->UpdateEffects();
        pNode->Update(0.0f, false, true);
    }
    return pNode;
}

NiNode* NPCInstance::CloneNewModelWithBodyParts(Reference* pReference) {   // 0x004da0f0
    if (pReference->GetAttachedBodyPartManager()) {
        ReportWarning("This npc \"%s\" has already been used.\r\nOnly the first reference will be used.\r\n", PhysicalObject::GetObjectID());
        return 0;
    }
    NiNode* pNode = PhysicalObject::CloneModelForReference(pReference, false);
    if (pNode && pNode->GetObjectByName("Bip01")) {
        pReference->AttachBodyPartManager(new BodyPartManager(AsNode(pNode), pReference));
        pNode->UpdateProperties();
        pNode->UpdateEffects();
        pNode->Update(0.0f, false, true);
    }
    return pNode;
}

static inline Reference* GetReference(Actor* pActor) { return (Reference*)pActor->m_pReferenceToThis; }

static inline bool HasEffect(MobileActor* pMobile, short sEffectID) {
    ActiveMagicEffectList& kEffects = pMobile->m_kActiveMagicEffects;
    if (kEffects.m_uiCount) {
        for (ActiveMagicEffectNode* pNode = kEffects.m_pHead->m_pNext; pNode != kEffects.m_pHead; pNode = pNode->m_pNext) {
            if (pNode->m_kData.m_sMagicEffectID == sEffectID) return true;
        }
    }
    return false;
}

// Rebuilds the body from the race, head and hair, then adds what is worn. A
// werewolf has no race parts, and a vampire has a head of its own. The first
// person body wears what the player's own actor does.
bool NPCInstance::SetupBodyParts(Reference* pReference) {   // 0x004d9e10
    BodyPartManager* pManager = (BodyPartManager*)pReference->GetAttachedBodyPartManager();
    if (!pManager) return false;
    bool bFirstPerson = !_stricmp(PhysicalObject::GetObjectID(), "Player1stPerson");
    MobileActor* pMobile = (MobileActor*)GetReference(this)->GetAttachedMobileObject();
    if (pMobile && pMobile->GetFlagWerewolf()) pManager->RemoveAllLayers();
    else pManager->SetRaceBodyParts(m_pNPC->GetRace(), m_uiActorFlags & 1, bFirstPerson);

    if (pMobile) {
        pMobile->SetVampire(false);
        if (HasEffect(pMobile, EFFECT_VAMPIRISM)) pMobile->SetVampire(true);
    }
    if (pMobile && pMobile->GetVampire()) {
        char* pcHeadID = g_kThreadSafeStringBuffer.Get();
        Race* pRace = GetRace();
        sprintf(pcHeadID, "B_V_%s_%c_Head_01", pRace->m_szID, IsFemale() ? 'F' : 'M');
        pManager->SetBodyPartByIdForItem(0, BODY_PART_HEAD, pcHeadID, bFirstPerson);
    } else if (pMobile && pMobile->GetFlagWerewolf()) {
        pManager->SetBodyPartByIdForItem(0, BODY_PART_HEAD, "WerewolfHead", bFirstPerson);
    } else {
        pManager->SetBodyPartForItem(0, BODY_PART_HEAD, m_pNPC->m_pHead, bFirstPerson);
    }
    if (pMobile && pMobile->GetFlagWerewolf()) pManager->SetBodyPartByIdForItem(0, BODY_PART_HAIR, "WerewolfHair", bFirstPerson);
    else pManager->SetBodyPartForItem(0, BODY_PART_HAIR, m_pNPC->m_pHair, bFirstPerson);

    pManager->RemoveEquippedLayers();
    IteratedList* pEquipment = &m_kEquipment;
    if (bFirstPerson && g_pWorldController->GetMobilePlayer()) {
        pEquipment = &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kEquipment;
    }
    for (IteratedList::Node* pNode = pEquipment->GetFirst(); pNode; pNode = pEquipment->GetNext()) {
        EquipmentStack* pStack = (EquipmentStack*)pNode->m_pData;
        switch (pStack->m_pObject->m_kObjectType.Get()) {
        case OBJECT_TYPE_WEAPON:
            continue;
        case OBJECT_TYPE_ARMOR:
            ((Armor*)pStack->m_pObject)->SetupBodyParts(pManager, m_uiActorFlags & 1, bFirstPerson);
            break;
        case OBJECT_TYPE_LIGHT:
            pManager->SetCarriedLight(pStack->m_pObject);
            break;
        case OBJECT_TYPE_CLOTHING:
            ((Clothing*)pStack->m_pObject)->SetupBodyParts(pManager, m_uiActorFlags & 1, bFirstPerson);
            break;
        }
    }
    pManager->UpdateForReference(pReference);

    NiNode* pModel = pReference->GetSceneGraphNode();
    pModel->UpdateProperties();
    pModel->UpdateEffects();
    Reference* pOwnReference = (Reference*)m_pReferenceToThis;
    if (pOwnReference && pOwnReference->m_kObjectType.Get() == OBJECT_TYPE_REFERENCE) {
        pOwnReference->GetAttachedAnimationData()->SetHeadNode(pManager->GetActiveBodyPartBaseNode(BODY_LAYER_BASE, BODY_PART_HEAD));
    }
    pModel->Update(0.0f, false, true);
    return true;
}
