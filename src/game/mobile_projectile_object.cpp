// TES3::MobileProjectile and MobileSpellProjectile: creation and destruction.
#include <game/actor.h>
#include <game/data_handler.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

MobileProjectile::MobileProjectile(Reference* pReference, MobileActor* pFiringActor)
    : MobileObject(pReference) {
    pReference->SetMobile(this);
    m_kObjectType.m_iType = OBJECT_TYPE_MOBILE_PROJECTILE;
    JumpingFalling(false);
    m_uiActorFlags = m_uiActorFlags & ~8 | 0x30;
    m_fDamage = 0.0f;
    m_fAttackSwing = 0.0f;
    m_fInitialSpeed = 0.0f;
    m_fUnknown94 = 0.0f;
    m_fAnimTime = 0.0f;
    m_ucFlagExpire = false;
    m_pFiringActor = pFiringActor;
    *(NiPoint3*)m_afPositionAtLastLightUpdate = NiPoint3::ZERO;
    if (pFiringActor && pFiringActor->m_pReadiedWeapon) {
        m_pFiringWeapon = (Weapon*)pFiringActor->m_pReadiedWeapon->m_pObject;
    } else {
        m_pFiringWeapon = 0;
    }
}

MobileProjectile::~MobileProjectile() {
    m_pReference->SetMobile(0);
    delete m_pReference;
    m_pReference = 0;
}

MobileSpellProjectile::~MobileSpellProjectile() {   // 0x005740a0
    if (g_pWorldController->m_pMagicInstanceController) {
        MagicSourceInstance* pInstance =
            g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(m_uiSpellInstanceSerial);
        if (pInstance) pInstance->ReleaseProjectile();
    }
    NiNode* pRoot = g_pDataHandler->m_pWorldObjectRoot;
    NODE_TRANSFORM(pRoot)->GetParent()->UpdateEffects();
}
