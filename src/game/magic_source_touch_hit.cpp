// A touch spell reaching its target.
#include <game/spell_effects.h>
#include <game/data_handler.h>
#include <game/magic_effect.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/quaternion.h>
#include <game/world_controller.h>

const int MAGIC_EFFECT_STATE_WORKING = 5;

const short EFFECT_ID_LOCK = 12;
const short EFFECT_ID_OPEN = 13;

const int EFFECT_RANGE_TOUCH = 1;

// Units of the game world per foot of an effect's radius.
#define UNITS_PER_FOOT 22.1f

namespace {
// VC6 emits this helper before TouchHit, which lets both returns share an epilogue.
bool IsPlayer(MobileObject* pMobile) {
    if (pMobile == g_pWorldController->GetMobilePlayer()) return true;
    return false;
}
}

bool MagicSourceInstance::TouchHit(Collision* pCollision) {
    bool bHitPlayer = false;
    IteratedList kActors;
    Effect* pEffects = m_kSourceCombo.GetSourceEffects();
    for (int i = 0; i < 8; i++) {
        Effect* pEffect = &pEffects[i];
        if (pEffect->m_sEffectID == -1 || pEffect->m_cRangeType != EFFECT_RANGE_TOUCH) continue;
        // The game converts the rotation even though it never uses the quaternion.
        Quaternion kRotation;
        kRotation = Quaternion::IDENTITY;
        if (m_pCaster->GetSceneNode()) kRotation.FromRotation(NODE_TRANSFORM(m_pCaster->GetSceneNode())->GetLocalRotation());
        // VC6 reloads the effect record separately for the hit and area visuals.
        MagicEffect* volatile pMagicEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);
        if (!pEffect->m_iRadius && !pCollision->m_pColliderRef) {
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
            return false;
        }
        int bLockOrOpen = pEffect->m_sEffectID == EFFECT_ID_LOCK || pEffect->m_sEffectID == EFFECT_ID_OPEN;
        // An area spell that touched nothing has no reference here: the original
        // reads it all the same.
        switch (pCollision->m_pColliderRef->GetBaseObject()->m_kObjectType.Get()) {
        case OBJECT_TYPE_DOOR:
        case OBJECT_TYPE_CONTAINER:
            if (bLockOrOpen) {
                SpellHit(pCollision->m_pColliderRef, i);
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
            }
            break;
        default: {
            MagicEffect* pHitEffect = pMagicEffect;
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
            PlaySpellVFX(this, 1.0f, pCollision->m_kPoint, 0, 0, (Static*)pHitEffect->GetHitEffect(), i, 0);
            break;
        }
        case OBJECT_TYPE_CREATURE:
        case OBJECT_TYPE_NPC:
            // VC6 assigns registers before merging the three state stores.
            if (!SpellHit(pCollision->m_pColliderRef, i)) {
                OnAbsorbedMagic((MobileActor*)pCollision->m_pColliderRef->GetAttachedMobileObject());
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
            } else if (IsPlayer(pCollision->m_pColliderRef->GetAttachedMobileObject())) {
                bHitPlayer = true;
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
            } else {
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
            }
            break;
        }

        if (pEffect->m_iRadius > 0) {
            MagicEffect* pAreaEffect = pMagicEffect;
            // The visual uses the first effect's radius. Actor range uses the current one.
            PlaySpellVFX(this, 2.0f * pEffects[0].m_iRadius, pCollision->m_kPoint, 0, 0,
                         (Static*)pAreaEffect->GetAreaEffect(), i, 0);
            kActors.RemoveAll();
            float fRadius = pEffect->m_iRadius * UNITS_PER_FOOT;
            ProcessManager* pProcess = g_pWorldController->m_pMobManager->m_pProcessManager;
            pProcess->FindActorsInProximity(&pCollision->m_kPoint, fRadius, &kActors);
            for (IteratedList::Node* pNode = kActors.GetFirst(); pNode; pNode = kActors.GetNext()) {
                Reference* pTarget = ((MobileActor*)pNode->GetData())->m_pReference;
                if (pTarget == pCollision->m_pColliderRef) continue;
                if (m_pCaster && pTarget == m_pCaster) continue;
                if (!SpellHit(pTarget, i)) {
                    OnAbsorbedMagic((MobileActor*)pNode->GetData());
                    kActors.RemoveNode(pNode);
                } else if (IsPlayer(pTarget->GetAttachedMobileObject())) {
                    bHitPlayer = true;
                }
            }
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
        }
    }
    return bHitPlayer;
}
