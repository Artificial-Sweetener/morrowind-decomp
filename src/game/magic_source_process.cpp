// One cast from the gesture to the end of its last effect.
//
// Every frame a cast is in one of these states:
//   PRE_CAST  the caster is making the gesture. On the first frame the cost is
//             taken; at the end of the gesture the chance to succeed is rolled.
//   CAST      the effects set off: on the caster, by touch, or as a projectile.
//   WORKING   the effects do their work, until each has run out.
//   ENDING    nothing is left but effects that are ending.
//   RETIRED   finished; the controller deletes it.
#include <stdlib.h>
#include <windows.h>
#include <game/actor.h>
#include <game/audio_controller.h>
#include <game/combat_session.h>
#include <game/data_handler.h>
#include <game/game.h>
#include <game/item_data.h>
#include <game/light_color.h>
#include <game/magic_effect.h>
#include <game/magic_effect_map.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mobile_active.h>
#include <game/object_type.h>
#include <game/power_map.h>
#include <game/projectile_manager.h>
#include <game/skill.h>
#include <game/sound.h>
#include <game/spell_effects.h>
#include <game/statistic.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>

void UpdateActiveMagicEffectIcons();   // 0x005e2480
void UI_FadeMagicEntry(MagicEffect* pEffect, MagicSourceInstance* pSource, float fTimeLeft);   // 0x005e5f60
// Makes the projectile of a cast, or adds an effect to the one it has: effect
// iIndex of the iCount that fly. Working name.
void CreateMagicProjectile(MagicSourceInstance* pSource, int iEffectID, int iIndex, int iCount);   // 0x005165b0

extern int g_aiSchoolSkills[];   // 0x007926b8: the skill of each magic school

// What each effect does while it lasts, by effect id. Working names.
typedef void (*MagicEffectHandler)(MagicSourceInstance* pSource, float fDeltaTime, MagicEffectInstance* pInstance, int iEffectIndex);
extern MagicEffectHandler g_apfnMagicEffectHandlers[];   // 0x007884b0

const int MAGIC_EFFECT_STATE_PRE_CAST = 0;
const int MAGIC_EFFECT_STATE_WORKING = 5;

const short EFFECT_ID_LOCK = 12;
const short EFFECT_ID_OPEN = 13;

const signed char EFFECT_RANGE_TOUCH = 1;
const signed char EFFECT_RANGE_TARGET = 2;

// CalculateCastChance gives the school of the spell; this is what it leaves
// when there is none.
const int NO_MAGIC_SCHOOL = 6;

// The actions that exercise a skill (Skill::m_afProgressActions).
const int MAGIC_ACTION_SUCCESSFUL_CAST = 0;
const int ENCHANT_ACTION_USE_ITEM = 1;
const int ENCHANT_ACTION_CAST_ON_STRIKE = 3;

// A touch lands this far up the caster's height.
#define CASTING_HEIGHT 0.7f

// How far an actor's width reaches: it is kept in 1/32 units.
const int ACTOR_WIDTH_SCALE = 32;

static inline bool IsNearZero(float f) { return f > 0.0f ? f < 0.001f : -f < 0.001f; }

static inline bool IsPlayer(MobileObject* pMobile) {
    if (pMobile == g_pWorldController->GetMobilePlayer()) return true;
    return false;
}

static inline int SourceType(MagicSourceCombo* pCombo) { return pCombo->m_ucSourceType; }
static inline int ObjectType(BaseObject* pObject) { return pObject->m_kObjectType.Get(); }

static inline void UpdateMagickaBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_magic_fillbar, fCurrent, fBase); }

static inline bool RemoveActiveEffect(MobileActor* pActor, unsigned int uiSerial, int iEffectIndex) {
    return pActor->m_kActiveMagicEffects.RemoveBySerial(uiSerial, iEffectIndex);
}

// Whether an effect on target can set off as a projectile: a swimmer can't throw
// one, and anyone but the player needs something to aim at.
static inline bool CanThrow(MagicSourceInstance* pSource, MobileObject* pMobile, MobileActor* pActor) {
    if (!pSource->m_pCaster) return false;
    if (!pSource->m_pTarget && !(pMobile && (IsPlayer(pMobile) || pActor->m_kActionData.m_pTarget))) return false;
    if (pMobile && pMobile->GetPrimaryMovementFlag(pMobile->m_usMovementFlags) == MOVEMENT_SWIMMING) return false;
    return true;
}

// The sound of the school of a spell's first effect.
static inline Sound* GetFailureSound(Spell* pSpell) {
    return g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pSpell->m_akEffects[0].m_sEffectID)->GetSpellFailureSound();
}

// Plays one of the cast's sounds at the effects volume, after warning when it is
// to be heard from something that is not a reference.
#define PLAY_SPELL_SOUND(pSound, pReference, iPlaybackFlags, pcInvalid) \
    if ((pReference) && ObjectType(pReference) != OBJECT_TYPE_REFERENCE) { \
        ReportWarning("Spell '%s' adding sound '%s' for invalid " pcInvalid "!", m_acMagicID, (pSound)->m_szID); \
    } \
    g_pDataHandler->AddSound(pSound, pReference, iPlaybackFlags, \
        g_pWorldController->m_pAudioController->m_ucVolumeEffects * g_pWorldController->m_pAudioController->m_ucVolumeMaster / 250, 1.0f, false, 0);

void MagicSourceInstance::Process(float fDeltaTime) {
    bool bAllRetired = true;
    bool bAllEnding = true;
    float fCost = 0.0f;
    MobileObject* pCasterMobile = 0;
    MobileActor* pCasterActor = 0;
    bool bHitSelf = false;
    bool bHasSelfEffect = false;
    if (m_pCaster) {
        pCasterMobile = m_pCaster->GetAttachedMobileObject();
        if (pCasterMobile && pCasterMobile->IsActor()) pCasterActor = (MobileActor*)pCasterMobile;
    }
    if (m_kStateBlock.m_iState == MAGIC_EFFECT_STATE_PRE_CAST || m_kStateBlock.m_iState == MAGIC_EFFECT_STATE_CAST) bAllRetired = false;
    Effect* pEffects = m_kSourceCombo.GetSourceEffects();

    switch (m_kStateBlock.m_iState) {
    case MAGIC_EFFECT_STATE_PRE_CAST: {
        if (m_pCaster && m_pCaster->GetAttachedMobileObject()
            && ((MobileActor*)m_pCaster->GetAttachedMobileObject())->IsDyingOrDeadAnim()) {
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
            break;
        }
        if (IsNearZero(m_kStateBlock.m_fTimeCastBegin)) {
            // The first frame. What pays for the cast is the caster's magicka or the
            // charge of the item.
            Statistic kCharge(0.0f);
            Statistic* pStatistic = &kCharge;
            m_kStateBlock.m_fTimeCastBegin = g_pWorldController->GetSimulationTimestamp();
            if (pCasterMobile) {
                if (pCasterMobile->IsActor() && SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL
                    && m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER) {
                    double dLastUsed;
                    if (GetPowers((MobileActor*)pCasterMobile)->GetAt(m_kSourceCombo.m_pSpell, dLastUsed)) {
                        m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;   // used too recently
                        return;
                    }
                }
                if (pCasterMobile->IsActor()
                    && (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT || SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ALCHEMY)) {
                    ((MobileActor*)pCasterMobile)->RemoveInvisibility();
                }
            }
            if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL
                && (m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER || m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL)
                && m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                for (int i = 0; i < 8; i++) {
                    if (pEffects[i].m_sEffectID != -1) {
                        MagicEffect* pEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffects[i].m_sEffectID);
                        if (m_pCaster->GetSceneNode() && m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                            PlaySpellVFX(this, 1.0f, NiPoint3::ZERO, m_pCaster, 0, (Static*)pEffect->GetCastEffect(), i, 0);
                            if (m_pCaster) ShowHandVFX(i);
                            if (!pCasterMobile) g_pWorldController->m_pVFXManager->CreateForSource(this, m_pCaster, 1.5f);
                        }
                        NonDynamicData* pData = g_pDataHandler->GetNonDynamicData();
                        Sound* pSound = pData->FindSound(pData->GetMagicEffect(pEffects[i].m_sEffectID)->GetCastSoundID());
                        if (pSound) {
                            pSound->LoadBuffer(true);
                            PLAY_SPELL_SOUND(pSound, m_pCaster, 0, "caster")
                        }
                    }
                }
            }
            if (m_pCaster && pCasterMobile
                && (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT
                    || (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL
                        && (m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER || m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL)))) {
                if (pCasterActor && pCasterActor->m_cActorType == ACTOR_TYPE_PLAYER
                    && (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_GOD_MODE)) {
                    m_fOverrideCastChance = 100.0f;
                }
                // A cast with a set chance to succeed is free.
                if (IsNearZero(m_fOverrideCastChance)) {
                    switch (SourceType(&m_kSourceCombo)) {
                    case MAGIC_SOURCE_ENCHANTMENT:
                        if (m_kSourceCombo.m_pEnchantment->m_ucCastType != ENCHANTMENT_CAST_CONSTANT) {
                            if (pCasterActor) {
                                fCost = m_kSourceCombo.m_pEnchantment->m_usChargeCost;
                                fCost = (110.0f - pCasterActor->GetSkillValue(SKILL_ENCHANT)) * fCost * 0.01f;
                                if (fCost < 1.0f) fCost = 1.0f;
                            } else fCost = 0.0f;
                            if (m_kCastingItem.m_pItemData) {
                                kCharge.SetBase(m_kCastingItem.m_pItemData->m_fCharge);
                                kCharge.SetCurrentToBase();
                                if (pCasterActor && pCasterActor->m_cActorType == ACTOR_TYPE_PLAYER) {
                                    Element* pMenu = UI_FindMenu(g_idMenuMulti);
                                    if (pMenu) {
                                        UI_UpdateCurrentMagicFillBar(FloatToInt(m_kCastingItem.m_pItemData->m_fCharge),
                                            m_kSourceCombo.m_pEnchantment->m_usMaxCharge, 0.5f, 1.0f, 0.5f);
                                    }
                                }
                            } else if (m_kCastingItem.m_pObject && m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_AMMO) {
                                // Ammunition carries no data of its own: it counts as fully
                                // charged. The new item data is never freed.
                                EquipmentStack* pStack = new EquipmentStack;
                                pStack->m_pItemData = CreateItemData(m_kCastingItem.m_pObject);
                                kCharge.SetBase(pStack->m_pItemData->m_fCharge);
                                kCharge.SetCurrentToBase();
                                delete pStack;
                            }
                            if (m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ONCE) {
                                // The item is used up instead.
                                fCost = 0.0f;
                                int iType = m_pCaster->m_pBaseObject->m_kObjectType.Get();
                                switch (iType) {
                                case OBJECT_TYPE_CREATURE:
                                case OBJECT_TYPE_CREATURE_CLONE:
                                case OBJECT_TYPE_NPC:
                                case OBJECT_TYPE_NPC_CLONE: {
                                    Actor* pActor = (Actor*)m_pCaster->GetBaseObject();
                                    if (pActor) {
                                        Reference* pReference = (Reference*)pActor->m_pReferenceToThis;
                                        pActor->m_kInventory.RemoveItemCount((MobileActor*)pReference->GetAttachedMobileObject(),
                                            m_kCastingItem.m_pObject, m_kCastingItem.m_pItemData, 1, false);
                                        EquipmentStack* pStack = pActor->GetEquippedItem(m_kCastingItem.m_pObject);
                                        if (pStack) {
                                            pActor->UnequipItem(pStack->m_pObject, true, (MobileActor*)m_pCaster->GetAttachedMobileObject(), true,
                                                pStack->m_pItemData);
                                        }
                                        if ((iType == OBJECT_TYPE_NPC_CLONE || iType == OBJECT_TYPE_NPC)
                                            && pActor == g_pWorldController->GetMobilePlayer()->m_pNPCInstance) {
                                            UI_ShowItemRemovedMessage(m_kCastingItem.m_pObject, m_kCastingItem.m_pItemData, 1);
                                            UI_UpdateInventoryWindowTitle();
                                            if (m_kCastingItem.m_pObject->GetEnchantment()) UI_UpdateContainerContents(0);
                                        }
                                    }
                                    break;
                                }
                                default:
                                    ReportWarning("Non- Creature/NPC object using an enchanted item. This is not supported.");
                                    break;
                                }
                            }
                        }
                        break;
                    case MAGIC_SOURCE_SPELL:
                        if ((m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL || m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER)
                            && pCasterActor) {
                            fCost = m_kSourceCombo.m_pSpell->m_usMagickaCost;
                            pStatistic = &pCasterActor->m_kMagicka;
                        } else fCost = 0.0f;
                        break;
                    default:
                        fCost = 0.0f;
                        break;
                    }
                }
                if (SourceType(&m_kSourceCombo) != MAGIC_SOURCE_ENCHANTMENT
                    || m_kSourceCombo.m_pEnchantment->m_ucCastType != ENCHANTMENT_CAST_CONSTANT) {
                    if ((int)fCost > (int)pStatistic->GetCurrent()) {
                        // The original looks at the spell's cast type here without asking whether
                        // the source is a spell; for an enchantment that is part of its charge.
                        m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
                        if (m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                            if (pCasterActor && pCasterActor->m_cActorType == ACTOR_TYPE_PLAYER) {
                                Sound* pSound = GetFailureSound(m_kSourceCombo.m_pSpell);
                                if (pSound) {
                                    PLAY_SPELL_SOUND(pSound, m_pCaster, 0, "caster")
                                }
                                if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT) {
                                    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sMagicInsufficientCharge), 0, true);
                                } else {
                                    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sMagicInsufficientSP), 0, true);
                                }
                            }
                            if (m_pCaster) RemoveHandVFX();
                        }
                        break;
                    }
                    pStatistic->ModCurrentWithCaps(-fCost, true, false, false);
                    if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT
                        && m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ON_USE
                        && UI_FindMenu(g_idMenuMulti) && m_kCastingItem.m_pItemData) {
                        UI_UpdateCurrentMagicFillBar(FloatToInt(m_kCastingItem.m_pItemData->m_fCharge - fCost),
                            m_kSourceCombo.m_pEnchantment->m_usMaxCharge, 0.5f, 1.0f, 0.5f);
                    }
                    if (IsPlayer(pCasterMobile) && pStatistic != &kCharge && UI_FindMenu(g_idMenuStat)) {
                        UpdateMagickaBar(pStatistic->GetCurrent(), pStatistic->GetBase());
                    }
                    if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT && pStatistic == &kCharge
                        && m_kCastingItem.m_pItemData && pStatistic->GetBase() != 0.0f) {
                        m_kCastingItem.m_pItemData->m_fCharge = pStatistic->GetCurrent();
                    }
                    if (pCasterActor && fCost > 0.0f && SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL
                        && (m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL || m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER)) {
                        // The more the caster carries, the more a spell tires them.
                        float fFatigue = -(g_pWorldController->GetFloatGameSetting(GMST_fFatigueSpellBase)
                            * (g_pWorldController->GetFloatGameSetting(GMST_fFatigueSpellMult) * pCasterActor->m_kEncumbrance.GetNormalized())
                            * fCost);
                        pCasterActor->ModFatigue(fFatigue, true);
                    }
                    if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT
                        && IsPlayer(m_pCaster->GetAttachedMobileObject())) {
                        Skill* pSkill = g_pDataHandler->GetNonDynamicData()->GetSkill(SKILL_ENCHANT);
                        if (m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ON_USE) {
                            g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_ENCHANT, pSkill->GetProgressAction(ENCHANT_ACTION_USE_ITEM));
                        } else if (m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ON_STRIKE) {
                            g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_ENCHANT, pSkill->GetProgressAction(ENCHANT_ACTION_CAST_ON_STRIKE));
                        }
                    }
                }
            }
        }
        if (pCasterMobile) {
            // Until the casting gesture is done a spell or power stays in this state. An
            // actor that stops casting halfway loses the spell.
            if ((!pCasterActor || pCasterActor->m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_CASTING_FOLLOW)
                && SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL
                && (m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL || m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER)) {
                if (m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL
                    && pCasterActor->m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_CASTING && IsNearZero(m_fOverrideCastChance)) {
                    m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_ENDING;
                    if (m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_ABILITY) {
                        Sound* pSound = GetFailureSound(m_kSourceCombo.m_pSpell);
                        if (pSound) {
                            PLAY_SPELL_SOUND(pSound, pCasterActor->m_pReference, 0, "reference")
                        }
                        if (m_pCaster) RemoveHandVFX();
                    }
                }
                break;
            }
            if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL && m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_ABILITY && m_pCaster) {
                RemoveHandVFX();
            }
            float fRoll = rand() * (100.0f / RAND_MAX);
            int iSchool = NO_MAGIC_SCHOOL;
            float fChance = SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL
                ? m_kSourceCombo.m_pSpell->CalculateCastChance(pCasterActor, false, &iSchool)
                : 100.0f;
            if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL && m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_SPELL
                && fRoll > fChance && fRoll > m_fOverrideCastChance) {
                Sound* pSound = GetFailureSound(m_kSourceCombo.m_pSpell);
                if (pSound) {
                    PLAY_SPELL_SOUND(pSound, m_pCaster, 0, "caster")
                }
                if (m_pCaster) RemoveHandVFX();
                if (pCasterActor->m_cActorType == ACTOR_TYPE_PLAYER) {
                    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sMagicSkillFail), 0, true);
                }
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
            } else {
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_CAST;
                if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL && m_kSourceCombo.m_pSpell->m_cCastType == SPELL_CAST_POWER) {
                    double dTime = g_pWorldController->GetSimulationTimestamp();
                    GetPowers(pCasterActor)->SetAt(m_kSourceCombo.m_pSpell, dTime);
                }
                if (pCasterActor->m_cActorType == ACTOR_TYPE_PLAYER && iSchool != NO_MAGIC_SCHOOL) {
                    Skill* pSkill = g_pDataHandler->GetNonDynamicData()->GetSkill(g_aiSchoolSkills[iSchool]);
                    g_pWorldController->GetMobilePlayer()->ExerciseSkill(pSkill->GetSkill(),
                        pSkill->GetProgressAction(MAGIC_ACTION_SUCCESSFUL_CAST));
                }
            }
        } else if (rand() * (100.0f / RAND_MAX) > m_fOverrideCastChance) {
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
        } else m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_CAST;
        break;
    }
    case MAGIC_EFFECT_STATE_CAST: {
        if ((m_pCaster && m_pCaster->GetAttachedMobileObject()
             && !IsPlayer(m_pCaster->GetAttachedMobileObject()) && !m_pCaster->GetSceneNode())
            || (m_pCaster && m_pCaster->GetAttachedMobileObject()
                && ((MobileActor*)m_pCaster->GetAttachedMobileObject())->IsDyingOrDeadAnim())) {
            m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
            if (m_pMagicProjectile) g_pWorldController->m_pMobManager->m_pProjectileManager->DisableProjectile(m_pMagicProjectile);
            break;
        }
        if (!m_pMagicProjectile) {
            int iTargetEffects = 0;
            float fSpeed = 0.0f;
            bool bTouch = false;
            bool bHitPlayer = false;
            m_iCountOnTargetVFX = 0;
            if (m_pTarget && pCasterActor) {
                pCasterActor->m_kActionData.SetTarget((MobileActor*)m_pTarget->GetAttachedMobileObject(), 0);
            }
            int i;
            for (i = 0; i < 8; i++) {
                if (pEffects[i].m_cRangeType == EFFECT_RANGE_TARGET && CanThrow(this, pCasterMobile, pCasterActor)) {
                    m_iCountOnTargetVFX++;
                }
            }
            for (i = 0; i < 8; i++) {
                if (pEffects[i].m_sEffectID == -1) continue;
                switch (pEffects[i].m_cRangeType) {
                case EFFECT_RANGE_TOUCH:
                    bTouch = true;
                    m_apSoundEffects[i] = 0;
                    break;
                case EFFECT_RANGE_TARGET: {
                    if (!CanThrow(this, pCasterMobile, pCasterActor)) break;
                    MagicEffect* pEffect = g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffects[i].m_sEffectID);
                    CreateMagicProjectile(this, pEffects[i].m_sEffectID, iTargetEffects, m_iCountOnTargetVFX);
                    fSpeed += pEffect->m_fSpeed;
                    iTargetEffects++;
                    if (pEffects[i].m_cRangeType == EFFECT_RANGE_TARGET && m_pMagicProjectile) {
                        Sound* pSound = g_pDataHandler->GetNonDynamicData()->FindSound(pEffect->GetBoltSoundID());
                        // Effects with the same sound play it once.
                        for (int j = 0; j < 8; j++) {
                            if (pSound && m_apSoundEffects[j] && m_apSoundEffects[j] == pSound) pSound = 0;
                        }
                        m_apSoundEffects[i] = pSound;
                    } else m_apSoundEffects[i] = 0;
                    break;
                }
                default:
                    if (!m_pCaster) break;
                    bHasSelfEffect = true;
                    if (m_pCaster->GetAttachedMobileObject() && SpellHit(m_pCaster, i)) {
                        bHitSelf = true;
                        if (IsPlayer(m_pCaster->GetAttachedMobileObject())) bHitPlayer = true;
                    }
                    m_apSoundEffects[i] = 0;
                    break;
                }
            }
            if (bTouch) {
                Collision* pCollision = new Collision;
                if (pCollision) {
                    if (pCasterMobile && !m_pTarget) {
                        MobileActor* pHit = CombatTouchMagicHitDetection(pCasterActor);
                        if (pHit && pHit->IsActiveInline() && !pHit->IsDyingOrDeadAnim()) {
                            // The width of a large creature reaches further than the setting.
                            float fRange = max(pCasterActor->m_usWidthRescaled * (1.0f / ACTOR_WIDTH_SCALE),
                                (float)g_pWorldController->GetGameSettingValue(GMST_iMaxActivateDist));
                            if (GetPointDistance(pHit->GetReferencePosition(), pCasterActor->GetReferencePosition()) <= fRange) {
                                NiPoint3 kPoint;
                                kPoint = *pHit->GetReferencePosition();
                                kPoint.z += pCasterActor->GetHeight() * CASTING_HEIGHT;
                                pCollision->m_pColliderRef = pHit->m_pReference;
                                pCollision->m_kPoint = kPoint;
                                if (TouchHit(pCollision)) bHitPlayer = true;
                            }
                        } else if (IsPlayer(pCasterMobile) && g_pGame->m_pTooltipTarget) {
                            NiPoint3 kPoint;
                            kPoint = g_pGame->m_pTooltipTarget->m_kPosition;
                            kPoint.z += pCasterActor->GetHeight() * CASTING_HEIGHT;
                            pCollision->m_pColliderRef = g_pGame->m_pTooltipTarget;
                            pCollision->m_kPoint = kPoint;
                            TouchHit(pCollision);
                        }
                    } else if (m_pCaster && m_pTarget) {
                        NiPoint3 kPoint;
                        kPoint = m_pTarget->m_kPosition;
                        pCollision->m_kPoint = kPoint;
                        pCollision->m_pColliderRef = m_pTarget;
                        if (TouchHit(pCollision)) bHitPlayer = true;
                    }
                    delete pCollision;
                }
            }
            if (bHitPlayer) UpdateActiveMagicEffectIcons();
            if (iTargetEffects && m_pMagicProjectile) {
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_CAST;
                m_pMagicProjectile->SetLightEffectDiffuseCol(m_pMagicProjectile->GetLightEffectDiffuseCol() / (float)iTargetEffects);
                ((MobileSpellProjectile*)m_pMagicProjectile)->LaunchProjectile(fSpeed / (float)iTargetEffects);
                for (int j = 0; j < 8; j++) {
                    if (m_apSoundEffects[j]) {
                        PLAY_SPELL_SOUND(m_apSoundEffects[j], m_pMagicProjectile->m_pReference, 1, "projectile")
                    }
                }
                m_pMagicProjectile->InitPhysics(0.5f, 0.1f);
            } else if (m_kStateBlock.m_iState != MAGIC_EFFECT_STATE_ENDING) {
                m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_WORKING;
            }
            if (bHasSelfEffect && !bHitSelf && m_pCaster && IsPlayer(m_pCaster->GetAttachedMobileObject())) {
                UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sMagicCannotRecast), 0, true);
            }
        }
        if (m_pCaster && !m_pCaster->GetAttachedMobileObject()) m_pCaster = 0;
        break;
    }
    }

    float fBlinkTime = g_pWorldController->GetFloatGameSetting(GMST_fMagicStartIconBlink);
    for (int i = 0; i < 8; i++) {
        if (pEffects[i].m_sEffectID == -1) continue;
        MagicEffectMap::Item* pItem = GetFirstItem(&m_aEffects[i]);
        while (pItem) {
            const char* pcTargetID;
            MagicEffectInstance kInstance;
            GetNextItem(&m_aEffects[i], pItem, pcTargetID, kInstance);
            // Constant effects run the whole frame, others only for the time they have left.
            float fStep;
            if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_SPELL && m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_SPELL
                && m_kSourceCombo.m_pSpell->m_cCastType != SPELL_CAST_POWER) fStep = fDeltaTime;
            else if (SourceType(&m_kSourceCombo) == MAGIC_SOURCE_ENCHANTMENT
                     && m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_CONSTANT) fStep = fDeltaTime;
            else fStep = max(min(fDeltaTime, pEffects[i].m_iDuration - kInstance.m_fTimeActive), 0.0f);
            if (kInstance.m_iState != MAGIC_EFFECT_STATE_RETIRED) {
                g_apfnMagicEffectHandlers[pEffects[i].m_sEffectID](this, fStep, &kInstance, i);
                // Lock and Open work on doors and containers, which have no list of effects.
                if (kInstance.m_iState == MAGIC_EFFECT_STATE_RETIRED && pEffects[i].m_sEffectID != EFFECT_ID_LOCK
                    && pEffects[i].m_sEffectID != EFFECT_ID_OPEN) {
                    if (RemoveActiveEffect((MobileActor*)kInstance.m_pTarget->GetAttachedMobileObject(), m_uiSerialNumber, i)
                        && IsPlayer(kInstance.m_pTarget->GetAttachedMobileObject())) UpdateActiveMagicEffectIcons();
                }
                kInstance.m_fTimeActive += fStep;
                m_aEffects[i].SetAt(pcTargetID, kInstance);
                // The icon of an effect about to run out starts to blink.
                if (pEffects[i].m_iDuration > fBlinkTime && pEffects[i].m_iDuration - kInstance.m_fTimeActive < fBlinkTime
                    && IsPlayer(kInstance.m_pTarget->GetAttachedMobileObject())) {
                    UI_FadeMagicEntry(g_pDataHandler->GetNonDynamicData()->GetMagicEffect(pEffects[i].m_sEffectID), this,
                        pEffects[i].m_iDuration - kInstance.m_fTimeActive);
                }
            }
            if (kInstance.m_iState != MAGIC_EFFECT_STATE_RETIRED) {
                bAllRetired = false;
                if (kInstance.m_iState != MAGIC_EFFECT_STATE_ENDING) bAllEnding = false;
            } else m_aEffects[i].RemoveAt(pcTargetID);
        }
    }
    if (bAllEnding && m_kStateBlock.m_iState == MAGIC_EFFECT_STATE_WORKING) m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_ENDING;
    if (bAllRetired) m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_RETIRED;
}
