// TES3::Reference: rebuild an actor's body and sync its readied equipment.
#include <string.h>
#include <game/actor.h>
#include <game/anim_group.h>
#include <game/animation_data.h>
#include <game/armor.h>
#include <game/creature.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/weapon.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// Local view of NPCInstance for the body-part setup call.
class NPCBodyPartSetup {
public:
    bool SetupBodyParts(Reference* pReference);   // 0x004d9e10
};

// The two searches here inline Reference::GetAttachment.
static inline Attachment* FindAttachment(Reference* pReference, int iType) {
    for (Attachment* p = pReference->m_pAttachments; p; p = p->m_pNext) {
        if (p->m_iType == iType) return p;
    }
    return 0;
}

bool Reference::UpdateBipedParts() {
    Attachment* pActorData = GetAttachment(ATTACHMENT_ACTOR_DATA);
    MobileObject* pObject = !pActorData ? 0 : (MobileObject*)pActorData->m_pData;
    MobileActor* pMobile = 0;
    if (pObject && pObject->IsActor()) pMobile = (MobileActor*)pObject;
    Actor* pActor = (Actor*)m_pBaseObject;
    Attachment* pAnimation = FindAttachment(this, ATTACHMENT_ANIMATION);
    Attachment* pBodyParts = FindAttachment(this, ATTACHMENT_BODY_PART_MANAGER);
    BaseObject* pCreatureWeapon = 0;
    int iType = pActor->m_kObjectType.Get();
    bool bResult;
    switch (iType) {
    case OBJECT_TYPE_NPC: {
        if (!pBodyParts) break;
        bResult = ((NPCBodyPartSetup*)pActor)->SetupBodyParts(this);
        if (pMobile) {
            if (pMobile == g_pWorldController->GetMobilePlayer()) {
                pActor = (Actor*)g_pDataHandler->m_pNonDynamicData->m_pPlayerSaveGame->m_pBaseObject;
            }
            pMobile->m_pReadiedShield = pActor->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
            EquipmentStack* pWeapon = pActor->GetEquippedWeapon();
            pMobile->SetReadiedWeapon(pWeapon);
            if (pWeapon && ((Weapon*)pMobile->m_pReadiedWeapon->m_pObject)->m_cWeaponType < WEAPON_TYPE_THROWN) {
                pWeapon = pActor->GetEquippedAmmo();
            }
            pMobile->m_pReadiedAmmo = pWeapon;
            if (!pWeapon) pMobile->m_pReadiedAmmo = pActor->GetEquippedAmmo();
            pMobile->SetTorchSlot(pActor->GetEquippedLight());
            pWeapon = pActor->GetEquippedWeapon();
            if (pWeapon) {
                if (pWeapon->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                    int iWeaponType = ((Weapon*)pWeapon->m_pObject)->m_cWeaponType;
                    if (g_aiWeaponTypeSkills[iWeaponType] == SKILL_MARKSMAN) {
                        float fPhase = ((AnimationData*)pAnimation->m_pData)->GetActionTiming(
                            g_aucWeaponTypeAnimationGroups[iWeaponType], 0);
                        ((BodyPartManager*)pBodyParts->m_pData)->SetWeaponPhase(fPhase);
                    }
                }
                if (pMobile->GetFlagWeaponDrawn()) {
                    ((BodyPartManager*)pBodyParts->m_pData)->ShowWeapon(pWeapon->m_pObject);
                    pMobile->ResolveArrowBone();
                }
            }
            if (!_stricmp(m_pBaseObject->GetObjectID(), "Player1stPerson")
                || !_stricmp(m_pBaseObject->GetObjectID(), "PlayerSaveGame")
                || !_stricmp(m_pBaseObject->GetObjectID(), "Player")) {
                unsigned char ucGroup = ANIM_GROUP_HAND_TO_HAND;
                if (pWeapon) {
                    if (pWeapon->m_pObject->m_kObjectType.Get() != OBJECT_TYPE_WEAPON) {
                        ucGroup = ANIM_GROUP_PICK_PROBE;
                    } else {
                        ucGroup = g_aucWeaponTypeAnimationGroups[((Weapon*)pWeapon->m_pObject)->m_cWeaponType];
                    }
                }
                if ((g_pDataHandler->m_pNonDynamicData->m_bIsModifyingMasters
                     || g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading)
                    && pAnimation && ((AnimationData*)pAnimation->m_pData)->HasAnimGroupLayer(ucGroup)
                    && pMobile->GetFlagWeaponDrawn()) {
                    float fTiming = ((AnimationData*)pAnimation->m_pData)->GetActionTiming(ucGroup, 2);
                    ((AnimationData*)pAnimation->m_pData)->m_acCurrentAnimGroup[0] = ucGroup;
                    ((AnimationData*)pAnimation->m_pData)->m_acCurrentAnimGroup[1] = ucGroup;
                    ((AnimationData*)pAnimation->m_pData)->m_acCurrentAnimGroup[2] = ucGroup;
                    ((AnimationData*)pAnimation->m_pData)->m_afTiming[0] = fTiming;
                    ((AnimationData*)pAnimation->m_pData)->m_afTiming[1] = fTiming;
                    ((AnimationData*)pAnimation->m_pData)->m_afTiming[2] = fTiming;
                    ((AnimationData*)pAnimation->m_pData)->m_pActorNode->Update(fTiming, true, true);
                }
            }
            if ((!pMobile->m_pReadiedWeapon && pMobile->GetFlagWeaponDrawn()) || pMobile->GetFlagSpellReadied()) {
                UpdateShield();
                if (pMobile->m_cActorType == ACTOR_TYPE_PLAYER && ((MobilePlayer*)pMobile)->m_pFirstPersonReference) {
                    ((MobilePlayer*)pMobile)->m_pFirstPersonReference->UpdateShield();
                }
            }
            if (pMobile->m_cActorType != ACTOR_TYPE_PLAYER) {
                if (pMobile->GetFlagWeaponDrawn() && pMobile->m_pReadiedWeapon && pMobile->m_kActionData.m_pNockedProjectile) {
                    pMobile->LoadReadiedAmmo();
                }
                pMobile->UpdateOffhand();
            }
        }
        return bResult;
    }
    case OBJECT_TYPE_CREATURE:
        if (pActor->m_uiActorFlags & CREATURE_FLAG_BIPED) {
            bResult = pActor->ReloadBaseModel(pActor->GetModelPath());
            if (pMobile) {
                pMobile->m_pReadiedShield = pActor->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
                pMobile->m_pReadiedAmmo = pActor->GetEquippedAmmo();
                pMobile->SetTorchSlot(pActor->GetEquippedLight());
                EquipmentStack* pWeapon = pActor->GetEquippedWeapon();
                pMobile->SetReadiedWeapon(pWeapon);
                if (pWeapon) pCreatureWeapon = pWeapon->m_pObject;
                if ((!pMobile->m_pReadiedWeapon && pMobile->GetFlagWeaponDrawn()) || pMobile->GetFlagSpellReadied()) {
                    UpdateShield();
                }
                pMobile->UpdateOffhand();
                if (pCreatureWeapon) AttachWeaponNodes();
            }
            return bResult;
        }
        break;
    }
    return ((Reference*)m_pBaseObject)->ReloadModelFromBase();
}
