// Animation sound keys and the actor's footstep sounds.
#include <game/actor.h>
#include <game/animation_data.h>
#include <game/armor.h>
#include <game/audio_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/footstep_sounds.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/sound_generator.h>
#include <game/water_controller.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>

void AnimationData::UpdateGroupSound(Reference* pReference, bool bPlaySounds, int iBodyPart) {
    int iInitialGroup = GetCurrentGroup(iBodyPart);
    // The lower body already handles a group shared with another part.
    if ((unsigned char)iInitialGroup == 0xFF ||
        (iBodyPart && (unsigned char)iInitialGroup == GetCurrentGroup(0))) return;
    unsigned int uiGroup = (unsigned char)iInitialGroup;
    while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[uiGroup]) {
        AnimationGroup::SoundGenKey* pKey = m_appAnimGroupSoundGens[uiGroup][m_aiCurrentSoundGenIndices[iBodyPart]];
        if (m_afTiming[iBodyPart] < pKey->m_fTime) return;
        Sound* pSound = pKey->m_pSound;
        if (pSound && bPlaySounds) {
            bool bLeft = false;
            bool bRight = false;
            bool bFootstep = false;
            if (pSound == g_apDefaultFootSounds[0]) {
                bLeft = true;
                bFootstep = true;
            } else if (pSound == g_apDefaultFootSounds[1]) {
                bRight = true;
                bFootstep = true;
            }

            MobileActor* pMobile = 0;
            if (pReference->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
                if (bFootstep) {
                    // NPC footstep keys require an attached mobile for the flying check.
                    pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
                    if (pMobile->GetMovementBit(MOVEMENT_BIT_FLYING)) goto nextKey;
                    if (pMobile && pMobile->GetBasePositionIsUnderwater()) {
                        if (bLeft) pSound = g_apFootSounds[FOOT_SOUND_WATER_LEFT];
                        else if (bRight) pSound = g_apFootSounds[FOOT_SOUND_WATER_RIGHT];
                    } else {
                        EquipmentStack* pBoots =
                            ((Actor*)pReference->m_pBaseObject)->GetEquippedArmorBySlot(ARMOR_SLOT_BOOTS);
                        int iClass = -1;  // Bare feet
                        if (pBoots) iClass = ((Armor*)pBoots->m_pObject)->GetWeightClass();
                        switch (iClass) {
                        case -1:
                            if (bLeft) pSound = g_apFootSounds[FOOT_SOUND_BARE_LEFT];
                            else if (bRight) pSound = g_apFootSounds[FOOT_SOUND_BARE_RIGHT];
                            break;
                        case 0:
                            if (bLeft) pSound = g_apFootSounds[FOOT_SOUND_LIGHT_LEFT];
                            else if (bRight) pSound = g_apFootSounds[FOOT_SOUND_LIGHT_RIGHT];
                            break;
                        case 1:
                            if (bLeft) pSound = g_apFootSounds[FOOT_SOUND_MEDIUM_LEFT];
                            else if (bRight) pSound = g_apFootSounds[FOOT_SOUND_MEDIUM_RIGHT];
                            break;
                        case 2:
                            if (bLeft) pSound = g_apFootSounds[FOOT_SOUND_HEAVY_LEFT];
                            else if (bRight) pSound = g_apFootSounds[FOOT_SOUND_HEAVY_RIGHT];
                            break;
                        }
                    }
                } else if (pSound == g_pDefaultMoanSound || pSound == g_pDefaultRoarSound ||
                           pSound == g_pDefaultScreamSound || pSound == g_pDefaultLandSound) {
                    pSound = 0;
                }
            } else {
                if (bFootstep) {
                    if (bLeft)
                        pSound = g_pDataHandler->GetNonDynamicData()->GetCreatureSound(
                            (Creature*)pReference->m_pBaseObject, SOUND_GENERATOR_LEFT_FOOT);
                    else
                        pSound = g_pDataHandler->GetNonDynamicData()->GetCreatureSound(
                            (Creature*)pReference->m_pBaseObject, SOUND_GENERATOR_RIGHT_FOOT);
                } else if (pSound == g_pDefaultMoanSound)
                    pSound = g_pDataHandler->GetNonDynamicData()->GetCreatureSound(
                            (Creature*)pReference->m_pBaseObject, SOUND_GENERATOR_MOAN);
                else if (pSound == g_pDefaultRoarSound)
                    pSound = g_pDataHandler->GetNonDynamicData()->GetCreatureSound(
                            (Creature*)pReference->m_pBaseObject, SOUND_GENERATOR_ROAR);
                else if (pSound == g_pDefaultScreamSound)
                    pSound = g_pDataHandler->GetNonDynamicData()->GetCreatureSound(
                            (Creature*)pReference->m_pBaseObject, SOUND_GENERATOR_SCREAM);
                else if (pSound == g_pDefaultLandSound)
                    pSound = g_pDataHandler->GetNonDynamicData()->GetCreatureSound(
                            (Creature*)pReference->m_pBaseObject, SOUND_GENERATOR_LAND);
            }
            if (pSound) {
                if (pMobile && pMobile->GetFlagWerewolf() && pMobile->GetMovementBit(MOVEMENT_BIT_RUNNING) &&
                    !pMobile->GetFlagWeaponDrawn()) goto nextKey;
                float fPitch = pKey->m_fPitch;
                if ((g_pDataHandler->GetCurrentCell()->m_uiCellFlags & 2) &&
                    g_pWorldController->m_pWeatherController->m_bUnderwaterPitchbendState) {
                    fPitch *= g_pDataHandler->m_pWaterController->GetUnderwaterFrequency();
                }
                AudioController* pAudio = g_pWorldController->m_pAudioController;
                unsigned short usVolume;
                if (bFootstep) {
                    usVolume = (unsigned char)(pAudio->m_ucVolumeFootsteps * pAudio->m_ucVolumeMaster / 250);
                    if (pMobile) {
                        if (pMobile->m_cActorType == ACTOR_TYPE_PLAYER)
                            usVolume = (unsigned char)(usVolume * g_fPCFootstepVolume);
                        if (pMobile->GetMovementBit(MOVEMENT_BIT_SNEAKING))
                            usVolume = (unsigned char)(usVolume * 0.95f);
                    }
                } else {
                    usVolume = (unsigned char)(pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250);
                }
                g_pDataHandler->AddSound(pSound, pReference, 0, (unsigned char)usVolume, fPitch, false, 0);
            }
        }
    nextKey:
        ++m_aiCurrentSoundGenIndices[iBodyPart];
        uiGroup = GetCurrentGroup(iBodyPart);
    }
}
