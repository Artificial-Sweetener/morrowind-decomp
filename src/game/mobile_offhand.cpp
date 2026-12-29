// MobileActor::UpdateOffhand.
#include <float.h>
#include <game/anim_group.h>
#include <game/actor.h>
#include <game/armor.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/weapon.h>

static inline Actor* GetOwnActor(Reference* pReference) {
    return !pReference ? 0 : (Actor*)pReference->m_pBaseObject;
}

static inline void ReadyShield(MobileActor* pMobile) {
    pMobile->m_pReadiedShield = GetOwnActor(pMobile->m_pReference)->GetEquippedArmorBySlot(ARMOR_SLOT_SHIELD);
    if (pMobile->m_pReadiedShield) pMobile->m_pReference->UpdateEquippedModel();
}

static inline void ReadyLight(MobileActor* pMobile) {
    EquipmentStack* pLight = GetOwnActor(pMobile->m_pReference)->GetEquippedLight();
    pMobile->m_afPositionAtLastLightUpdate[0] = FLT_MAX;
    pMobile->m_afPositionAtLastLightUpdate[1] = FLT_MAX;
    pMobile->m_afPositionAtLastLightUpdate[2] = FLT_MAX;
    pMobile->m_pTorchSlot = pLight;
    if (pLight) pMobile->m_pReference->UpdateEquippedModel();
}

static inline bool TakesShield(EquipmentStack* pWeapon) {
    unsigned char ucGroup = g_aucWeaponTypeAnimationGroups[((Weapon*)pWeapon->m_pObject)->m_cWeaponType];
    return ucGroup >= ANIM_GROUP_THROW_WEAPON && ucGroup <= ANIM_GROUP_WEAPON_ONE_HAND;
}

static inline void ClearShield(MobileActor* pMobile) {
    pMobile->m_pReadiedShield = 0;
    pMobile->m_pReference->UpdateShield();
}

void MobileActor::UpdateOffhand() {
    if (GetFlagWeaponDrawn()) {
        // Keeping the null test separate lets VC6 share the first shield reset
        // with the incompatible weapon and readied spell paths.
        if (!m_pReadiedWeapon) {
            ClearShield(this);
        } else if (TakesShield(m_pReadiedWeapon)) {
            if (!m_pReadiedShield) {
                ReadyShield(this);
                if (!m_pReadiedShield && !m_pTorchSlot) ReadyLight(this);
            }
        } else {
            ClearShield(this);
        }
    } else if (GetFlagSpellReadied()) {
        ClearShield(this);
    } else if (!m_pTorchSlot) {
        ReadyLight(this);
        if (!m_pTorchSlot && !m_pReadiedShield) ReadyShield(this);
    }
}
