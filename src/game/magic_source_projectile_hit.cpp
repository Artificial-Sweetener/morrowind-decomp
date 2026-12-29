// A spell or on-strike enchantment reaching its target.
#include <game/spell_effects.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/magic_effect.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/quaternion.h>
#include <game/sound.h>
#include <game/world_controller.h>

void UpdateActiveMagicEffectIcons();   // 0x005e2480

const int MAGIC_EFFECT_STATE_WORKING = 5;

const short EFFECT_ID_LOCK = 12;
const short EFFECT_ID_OPEN = 13;

static inline SoundBuffer* GetBuffer(Sound* pSound) {
    return pSound->m_pSoundBuffer;
}

void MagicSourceInstance::ProjectileHit(Collision* pCollision) {
    // Bind the field before the loops so SpellHit can be followed by a fresh read of the target.
    Reference* const& pHit = pCollision->m_pColliderRef;
    bool bHitPlayer = false;
    IteratedList kActors;
    for (int i = 0; i < 8; i++) {
        if (m_apSoundEffects[i] && m_apSoundEffects[i]->IsPlaying()) m_apSoundEffects[i]->Stop();
    }

    Effect* pEffects = m_kSourceCombo.GetSourceEffects();
    bool bOnStrike = false;
    if (m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT
        && m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ON_STRIKE) bOnStrike = true;

    for (int iEffect = 0; iEffect < 8; iEffect++) {
        Effect* pEffect = &pEffects[iEffect];
        if (pEffect->m_sEffectID == -1 || (pEffect->m_cRangeType != 2 && !bOnStrike)) continue;

        int bLockOrOpen = pEffect->m_sEffectID == EFFECT_ID_LOCK || pEffect->m_sEffectID == EFFECT_ID_OPEN;
        // The game converts the rotation even though it never uses the quaternion.
        Quaternion kRotation;
        kRotation.FromRotation(NODE_TRANSFORM(m_pMagicProjectile->GetReference()->GetSceneNode())->GetLocalRotation());
        MagicEffect* pMagicEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffect->m_sEffectID);

        if (pEffect->m_iRadius > 0) {
            NonDynamicData* pData = g_pDataHandler->GetNonDynamicData();
            Sound* pSound = pData->FindSound(pData->GetMagicEffect(pEffect->m_sEffectID)->GetAreaSoundID());
            PlaySpellVFX(this, 2.0f * pEffect->m_iRadius, *m_pMagicProjectile->GetReferencePosition(), 0, 0,
                         (Static*)pMagicEffect->GetAreaEffect(), iEffect, 0);
            if (pSound) {
                pSound->LoadBuffer(true);
                NiPoint3 kPosition;
                kPosition = NODE_TRANSFORM(m_pMagicProjectile->GetReference()->GetSceneNode())->m_kLocalPosition;
                if (GetBuffer(pSound)) {
                    g_pWorldController->m_pAudioController->SetSoundBufferPosition(GetBuffer(pSound), kPosition);
                    AudioController* pAudio = g_pWorldController->m_pAudioController;
                    pAudio->SetSoundBufferVolume(GetBuffer(pSound),
                        ((unsigned char)(pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250) + pSound->m_ucVolume) / 2);
                    g_pWorldController->m_pAudioController->PlaySoundBuffer(GetBuffer(pSound), 0);
                }
            }

            kActors.RemoveAll();
            ProcessManager* pProcess = g_pWorldController->m_pMobManager->m_pProcessManager;
            pProcess->FindActorsInProximity(&pCollision->m_kPoint, pEffect->m_iRadius * 22.1f, &kActors);
            for (IteratedList::Node* pNode = kActors.GetFirst(); pNode; pNode = kActors.GetNext()) {
                Reference* pTarget = ((MobileActor*)pNode->GetData())->m_pReference;
                if (m_pCaster && pTarget == m_pCaster) continue;
                if (pTarget == pHit) continue;
                if (!SpellHit(pTarget, iEffect)) {
                    OnAbsorbedMagic((MobileActor*)pNode->GetData());
                    kActors.RemoveNode(pNode);
                } else if (pTarget->GetAttachedMobileObject() == g_pWorldController->GetMobilePlayer()) {
                    bHitPlayer = true;
                }
            }

            // Area hits set the state in the handled cases and again after the switch.
            if (pHit) {
                switch (pHit->GetBaseObject()->m_kObjectType.Get()) {
                case OBJECT_TYPE_CREATURE:
                case OBJECT_TYPE_CREATURE_CLONE:
                case OBJECT_TYPE_NPC:
                case OBJECT_TYPE_NPC_CLONE:
                    if (!SpellHit(pHit, iEffect)) {
                        OnAbsorbedMagic((MobileActor*)pHit->GetAttachedMobileObject());
                    } else if (pHit->GetAttachedMobileObject() == g_pWorldController->GetMobilePlayer()) {
                        bHitPlayer = true;
                    }
                    m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
                    break;
                case OBJECT_TYPE_DOOR:
                case OBJECT_TYPE_CONTAINER:
                    if (bLockOrOpen) {
                        if (pHit->GetBaseObject()->m_kObjectType.Get() == OBJECT_TYPE_CONTAINER
                            && ((Actor*)pHit->GetBaseObject())->IsOrganic()) break;
                        SpellHit(pHit, iEffect);
                        m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
                    }
                    break;
                }
            }
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
        } else {
            if (!pHit) {
                PlaySpellVFX(this, 0.5f, NODE_TRANSFORM(m_pMagicProjectile->GetReference()->GetSceneNode())->GetWorldPosition(),
                             0, 0, (Static*)pMagicEffect->GetAreaEffect(), iEffect, 0);
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
                return;
            }
            if (pCollision->m_ucCollisionType != COLLISION_TYPE_ACTOR && bLockOrOpen
                && pCollision->m_ucCollisionType != COLLISION_TYPE_ACTIVATOR && pCollision->m_ucCollisionType != COLLISION_TYPE_OBJECT) {
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
                return;
            }
            switch (pHit->GetBaseObject()->m_kObjectType.Get()) {
            default:
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
                PlaySpellVFX(this, 0.5f, NODE_TRANSFORM(m_pMagicProjectile->GetReference()->GetSceneNode())->GetWorldPosition(),
                             0, 0, (Static*)pMagicEffect->GetAreaEffect(), iEffect, 0);
                break;
            case OBJECT_TYPE_CREATURE:
            case OBJECT_TYPE_CREATURE_CLONE:
            case OBJECT_TYPE_NPC:
            case OBJECT_TYPE_NPC_CLONE:
                if (!SpellHit(pHit, iEffect)) {
                    OnAbsorbedMagic((MobileActor*)pHit->GetAttachedMobileObject());
                } else if (pHit->GetAttachedMobileObject() == g_pWorldController->GetMobilePlayer()) {
                    bHitPlayer = true;
                }
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
                break;
            case OBJECT_TYPE_DOOR:
            case OBJECT_TYPE_CONTAINER:
                if (bLockOrOpen) {
                    SpellHit(pHit, iEffect);
                    m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
                }
                break;
            }
        }
    }
    if (bHitPlayer) UpdateActiveMagicEffectIcons();
}
