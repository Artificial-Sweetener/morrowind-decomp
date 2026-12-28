// Creatures and NPCs that take over what their record or saved game says:
// statistics, equipment and, for those that lie dead from the start, a pose.
#include <stdlib.h>
#include <game/actor.h>
#include <game/anim_group.h>
#include <game/animation_data.h>
#include <game/armor.h>
#include <game/attack_state.h>
#include <game/class.h>
#include <game/creature.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/util.h>
#include <game/weapon.h>
#include <game/world_controller.h>

// Working names. What a mobile can carry follows its Strength.
static inline void SetEncumbrance(MobileActor* pMobile, Inventory* pInventory) {
    Statistic& rkEncumbrance = pMobile->m_kEncumbrance;
    float fStrength = pMobile->m_akAttributes[ATTRIBUTE_STRENGTH].GetCurrent();
    rkEncumbrance.SetBase(fStrength * g_pWorldController->GetFloatGameSetting(GMST_fEncumbranceStrMult));
    rkEncumbrance.SetCurrentCapped(pInventory->CalculateContainedWeight(), false);
}

static inline bool HasAnimGroup(Reference* pReference, unsigned char ucGroup) {
    return pReference->GetAttachedAnimationData()->HasAnimGroupLayer(ucGroup);
}

// The actor lies there in one of the five death poses, the first when its model
// does not have the one picked.
static inline void PoseAsCorpse(MobileActor* pMobile) {
    pMobile->m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_DEAD;
    int iRoll = TES3_Rand(0) % 100;
    if (iRoll < 20) pMobile->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_DEATH_5;
    else if (iRoll < 40) pMobile->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_DEATH_4;
    else if (iRoll < 60) pMobile->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_DEATH_3;
    else if (iRoll < 80) pMobile->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_DEATH_2;
    else pMobile->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_DEATH_1;
    if (!pMobile->m_pReference->GetAttachedAnimationData() || !HasAnimGroup(pMobile->m_pReference, pMobile->m_kActionData.m_ucAnimGroupCurrentAction)) {
        pMobile->m_kActionData.m_ucAnimGroupCurrentAction = ANIM_GROUP_DEATH_1;
    }
}

void MobileCreature::SetReference(BaseObject* pObject) {   // 0x0055a510
    if (!pObject) return;
    MobileActor::SetReference(pObject);
    if (pObject->m_kObjectType.Get() == OBJECT_TYPE_REFERENCE) m_pCreatureInstance = (Actor*)((Reference*)pObject)->m_pBaseObject;
    else m_pCreatureInstance = (Actor*)pObject;

    if (!GetActorBit(MOBILE_BIT_STATS_LOADED)) {
        m_akSkillGroups[0].SetBaseAndCurrent((float)((CreatureInstance*)m_pCreatureInstance)->m_pCreature->m_kData.m_aiSkills[0]);
        m_akSkillGroups[1].SetBaseAndCurrent((float)((CreatureInstance*)m_pCreatureInstance)->m_pCreature->m_kData.m_aiSkills[1]);
        m_akSkillGroups[2].SetBaseAndCurrent((float)((CreatureInstance*)m_pCreatureInstance)->m_pCreature->m_kData.m_aiSkills[2]);
    }
    int* piAttributes = ((CreatureInstance*)m_pCreatureInstance)->m_pCreature->m_kData.m_aiAttributes;
    Inventory* pInventory = m_pCreatureInstance->GetInventory();
    if (piAttributes) {
        if (!GetActorBit(MOBILE_BIT_STATS_LOADED)) {
            m_kHealth.SetBaseAndCurrent((float)m_pCreatureInstance->GetDurability());
            m_kMagicka.SetBaseAndCurrent((float)m_pCreatureInstance->GetMagicka());
            m_kFatigue.SetBaseAndCurrent((float)m_pCreatureInstance->GetFatigue());
            for (int i = 0; i < 8; i++) m_akAttributes[i].SetBaseAndCurrent((float)piAttributes[i]);
            SetEncumbrance(this, pInventory);
        } else if (m_kEncumbrance.GetBase() == 0.0f) {
            SetEncumbrance(this, pInventory);
        }
    }
    if (m_pReference && m_pReference->m_spSceneNode) {
        CalculateNPCWidth();
        CalculateNPCHeight();
    }
    m_pReadiedAmmo = m_pCreatureInstance->GetEquippedAmmo();
    SetReadiedWeapon(m_pCreatureInstance->GetEquippedWeapon());
    m_pTorchSlot = m_pCreatureInstance->GetEquippedLight();
    m_pReadiedShield = m_pCreatureInstance->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
    if (m_pReadiedWeapon) m_uiActorFlags |= MOBILE_FLAG_WEAPON_DRAWN;
    if (m_kHealth.GetCurrent() == 0.0f && m_pCreatureInstance->GetPersistent() && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD) PoseAsCorpse(this);
}

void MobileNPC::InitializeFromInstance() {   // 0x0054ccc0
    NPCStats* pStats = (NPCStats*)&((NPCInstance*)m_pNPCInstance)->m_pNPC->m_sLevel;
    int* piClassSkills = m_pNPCInstance->GetClass()->m_aiSkills;
    if (!GetActorBit(MOBILE_BIT_STATS_LOADED)) {
        for (int i = 0; i < 27; i++) m_akSkills[i].SetBaseAndCurrent((float)pStats->m_aucSkills[i]);
    }
    for (int i = 0; i < 5; i++) {
        m_akSkills[piClassSkills[2 * i + 1]].SetSkillType(0);
        m_akSkills[piClassSkills[2 * i]].SetSkillType(1);
    }
    unsigned char* pucAttributes = ((NPCInstance*)m_pNPCInstance)->m_pNPC->m_aucAttributes;
    Inventory* pInventory = m_pNPCInstance->GetInventory();
    if (pucAttributes) {
        if (!GetActorBit(MOBILE_BIT_STATS_LOADED)) {
            m_kHealth.SetBaseAndCurrent((float)m_pNPCInstance->GetDurability());
            m_kMagicka.SetBaseAndCurrent((float)m_pNPCInstance->GetMagicka());
            m_kFatigue.SetBaseAndCurrent((float)m_pNPCInstance->GetFatigue());
            for (int i = 0; i < 8; i++) m_akAttributes[i].SetBaseAndCurrent((float)pucAttributes[i]);
            SetEncumbrance(this, pInventory);
        } else if (m_kEncumbrance.GetBase() == 0.0f) {
            SetEncumbrance(this, pInventory);
        }
    }
    if (m_pReference && m_pReference->m_spSceneNode) {
        CalculateNPCWidth();
        CalculateNPCHeight();
    }
    m_uiActorFlags |= 0x2000000;   // bit 25: not known
    m_pReadiedWeapon = m_pNPCInstance->GetEquippedWeapon();
    if (m_pReadiedWeapon && ((Weapon*)m_pReadiedWeapon->m_pObject)->m_cWeaponType >= WEAPON_TYPE_THROWN && !GetActorBit(MOBILE_BIT_STATS_LOADED)) {
        ItemStack* pStack = m_pNPCInstance->GetInventory()->FindItemStack(m_pReadiedWeapon->m_pObject);
        if (pStack) m_sReadiedAmmoCount = (short)abs(pStack->m_iCount);
    }
    m_pReadiedAmmo = m_pNPCInstance->GetEquippedAmmo();
    if (m_cActorType != ACTOR_TYPE_PLAYER && !m_pReadiedAmmo && m_pReadiedWeapon) {
        Weapon* pWeapon = (Weapon*)m_pReadiedWeapon->m_pObject;
        if (pWeapon->m_cWeaponType == WEAPON_TYPE_BOW || pWeapon->m_cWeaponType == WEAPON_TYPE_CROSSBOW) {
            ItemStack* pStack = m_pNPCInstance->GetInventory()->FindBestAmmo(pWeapon);
            if (pStack) {
                EquipmentStack* pAmmo = new EquipmentStack;
                pAmmo->m_pObject = pStack->m_pObject;
                pAmmo->m_pItemData = 0;
                m_pReadiedAmmo = pAmmo;
                if (!GetActorBit(MOBILE_BIT_STATS_LOADED)) m_sReadiedAmmoCount = (short)abs(pStack->m_iCount);
                GetActorBase()->m_kEquipment.AddTail(pAmmo);
                m_pReadiedAmmo = pAmmo;   // set twice in the original
                m_sReadiedAmmoCount = (short)pStack->m_iCount;
            }
        }
    }
    m_pTorchSlot = m_pNPCInstance->GetEquippedLight();
    m_pReadiedShield = m_pNPCInstance->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
    if (m_kHealth.GetCurrent() == 0.0f && m_pNPCInstance->GetPersistent() && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD) PoseAsCorpse(this);
}
