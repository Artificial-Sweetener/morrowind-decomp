// AnimationData::Update: one frame of an actor's animations.
#include <float.h>
#include <stdio.h>
#include <string.h>
#include <game/animation_timing.h>
#include <game/keyframe_sequence.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/reference.h>
#include <game/string_buffer.h>

extern const char* g_aapcSequenceNames[ANIM_LAYER_COUNT][ANIM_PART_COUNT];   // 0x007889cc

static inline void AddTo(NiPoint3* pSum, const NiPoint3& kPoint) {
    pSum->x += kPoint.x;
    pSum->y += kPoint.y;
    pSum->z += kPoint.z;
}

// The time of an action of the group that a part of the body plays.
static inline float GetPartTiming(AnimationData* pData, int iBodyPart, int iAction) {
    return GetGroupActionTiming(pData, pData->m_acCurrentAnimGroup[iBodyPart], iAction);
}

// Whether a part has gone past the action it is waiting for.
static inline bool IsPastAction(AnimationData* pData, int iBodyPart) {
    return GetPartTiming(pData, iBodyPart, pData->m_aiCurrentActionIndices[iBodyPart]) < pData->m_afTiming[iBodyPart];
}

// Ends a part's group at the time of one of its actions.
static inline void StopAtAction(AnimationData* pData, int iBodyPart, int iAction) {
    pData->m_afTiming[iBodyPart] = GetPartTiming(pData, iBodyPart, iAction);
    pData->m_acCurrentAnimGroup[iBodyPart] = -1;
}

// Starts the group that waits on the lower body. The other parts that play the same
// one keep the time it starts with.
static inline void StartNextGroup(AnimationData* pData, int iBodyPart) {
    pData->m_acCurrentAnimGroup[iBodyPart] = pData->m_ucNextAnimGroup;
    pData->m_ucNextAnimGroup = ANIM_GROUP_NO_GROUP;
    pData->m_aiLoopCounts[iBodyPart] = pData->m_iNextLoopCounts;
    pData->StartCurrentGroup(ANIM_PART_LOWER_BODY, 1);
    if (pData->m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] == pData->m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY]) pData->m_uiFlags |= ANIM_FLAG_UPPER_BODY;
    if (pData->m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] == pData->m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM]) pData->m_uiFlags |= ANIM_FLAG_LEFT_ARM;
}

// A part whose group is over does what the lower body does.
static inline void FollowLowerBody(AnimationData* pData, int iBodyPart) {
    pData->m_aiCurrentActionIndices[iBodyPart] = pData->m_aiCurrentActionIndices[ANIM_PART_LOWER_BODY];
    pData->m_acCurrentAnimGroup[iBodyPart] = pData->m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY];
    pData->m_afTiming[iBodyPart] = pData->m_afTiming[ANIM_PART_LOWER_BODY];
}

void AnimationData::Update(Reference* pReference, float fDeltaTime, float fTiming, float fLeftArmOffset, bool bUpdateAll) {   // 0x0046c860
    if (!m_pActorNode) return;
    m_kPositionDeltaMovementRoot = NiPoint3::ZERO;
    // This frame is done already: only the pose is needed.
    if (m_uiFlags == ANIM_FLAG_ALL) {
        if (fTiming != -1.0f) {
            m_pActorNode->Update(fTiming, true, true);
        } else {
            m_pActorNode->Update(m_afTiming[ANIM_PART_LOWER_BODY], true, true);
        }
        UpdateHeadMorph();
        return;
    }

    signed char cOldGroup = m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY];
    NiPoint3 kPosition(0.0f, 0.0f, 0.0f);
    if (m_spMovementRootNode) kPosition = NODE_TRANSFORM(m_spMovementRootNode)->m_kLocalPosition;
    if (m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] == -1 && m_ucNextAnimGroup != ANIM_GROUP_NO_GROUP) {
        m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] = m_ucNextAnimGroup;
        m_ucNextAnimGroup = ANIM_GROUP_NO_GROUP;
        m_aiLoopCounts[ANIM_PART_LOWER_BODY] = m_iNextLoopCounts;
        StartCurrentGroup(ANIM_PART_LOWER_BODY, 1);
        UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_START), &kPosition, true);
    }

    // A time was asked for: pose the model at it, with nothing moving on.
    if (fTiming != -1.0f) {
        m_afTiming[ANIM_PART_LOWER_BODY] = fTiming;
        if (m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY] != -1 &&
        m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY]][ANIM_PART_UPPER_BODY]) {
            m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY]][ANIM_PART_UPPER_BODY]->m_fTimeOffset = 0.0f;
        }
        if (m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM] != -1 &&
        m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM]][ANIM_PART_LEFT_ARM]) {
            m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM]][ANIM_PART_LEFT_ARM]->m_fTimeOffset = fLeftArmOffset;
        }
        m_pActorNode->Update(m_afTiming[ANIM_PART_LOWER_BODY], true, true);
        return;
    }

    m_fDeltaTime = fDeltaTime;
    for (int iPart = 0; iPart < ANIM_PART_COUNT; iPart++) {
        if (m_acCurrentAnimGroup[iPart] == -1) continue;
        bool bAdvance = true;
        switch (iPart) {
        case ANIM_PART_LOWER_BODY:
            if (m_uiFlags & ANIM_FLAG_LOWER_BODY) bAdvance = false;
            break;
        case ANIM_PART_UPPER_BODY:
            if (m_uiFlags & ANIM_FLAG_UPPER_BODY) bAdvance = false;
            break;
        case ANIM_PART_LEFT_ARM:
            if (m_uiFlags & ANIM_FLAG_LEFT_ARM) bAdvance = false;
            break;
        }

        // Walking and fighting go at the actor's own speeds.
        if (bAdvance) {
            if ((unsigned char)m_acCurrentAnimGroup[iPart] >= ANIM_GROUP_SWIM_WALK_FORWARD &&
                (unsigned char)m_acCurrentAnimGroup[iPart] <= ANIM_GROUP_JUMP_TWO_WIDE) {
                m_afTiming[iPart] += m_fMovementSpeed * m_fDeltaTime;
            } else if ((unsigned char)m_acCurrentAnimGroup[iPart] >= ANIM_GROUP_CROSSBOW &&
                       (unsigned char)m_acCurrentAnimGroup[iPart] <= ANIM_GROUP_WEAPON_TWO_WIDE) {
                m_afTiming[iPart] += m_fWeaponSpeed * m_fDeltaTime;
            } else {
                m_afTiming[iPart] += m_fDeltaTime;
            }
        }

        // Goes on to the next action, the next loop or the next group.
        switch (g_aiAnimGroupAttackKind[(unsigned char)m_acCurrentAnimGroup[iPart]]) {
        case ATTACK_KIND_CREATURE:
            while (m_acCurrentAnimGroup[iPart] != -1 && m_aiCurrentActionIndices[iPart] <= ANIM_ACTION_CREATURE_STOP && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_CREATURE_STOP:
                    StopAtAction(this, iPart, ANIM_ACTION_CREATURE_STOP);
                    break;
                default:
                    m_aiCurrentActionIndices[iPart]++;
                    break;
                }
            }
            break;
        case ATTACK_KIND_PROJECTILE:
            if (m_acCurrentAnimGroup[iPart] != -1 && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_EQUIP_STOP:
                case ANIM_ACTION_UNEQUIP_STOP:
                case ANIM_ACTION_SHOOT_FOLLOW_STOP:
                    StopAtAction(this, iPart, m_aiCurrentActionIndices[iPart]);
                    break;
                default:
                    m_aiCurrentActionIndices[iPart]++;
                    break;
                }
            }
            bUpdateAll = true;
            break;
        case ATTACK_KIND_SHIELD:
            while (m_acCurrentAnimGroup[iPart] != -1 && m_aiCurrentActionIndices[iPart] <= ANIM_ACTION_BLOCK_STOP && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_BLOCK_STOP:
                    StopAtAction(this, iPart, ANIM_ACTION_BLOCK_STOP);
                    break;
                default:
                    m_aiCurrentActionIndices[iPart]++;
                    break;
                }
            }
            if (iPart == ANIM_PART_LOWER_BODY && m_ucNextAnimGroup != ANIM_GROUP_NO_GROUP) {
                if (m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] != -1 &&
                    GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_BLOCK_STOP) <= m_afTiming[ANIM_PART_LOWER_BODY]) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_BLOCK_STOP), &kPosition, false);
                    StartNextGroup(this, iPart);
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], m_aiCurrentActionIndices[iPart]), &kPosition, true);
                }
            } else if (m_acCurrentAnimGroup[iPart] != -1 &&
                GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_BLOCK_STOP) <= m_afTiming[iPart]) {
                if (iPart == ANIM_PART_LOWER_BODY) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_BLOCK_STOP), &kPosition, false);
                    m_aiCurrentActionIndices[iPart] = -1;
                    m_acCurrentAnimGroup[iPart] = -1;
                } else {
                    FollowLowerBody(this, iPart);
                }
            }
            break;
        case ATTACK_KIND_SPELL:
            if (m_acCurrentAnimGroup[iPart] != -1 && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_EQUIP_STOP:
                case ANIM_ACTION_UNEQUIP_STOP:
                case ANIM_ACTION_SPELL_SELF_STOP:
                case ANIM_ACTION_SPELL_TOUCH_STOP:
                case ANIM_ACTION_SPELL_TARGET_STOP:
                    StopAtAction(this, iPart, m_aiCurrentActionIndices[iPart]);
                    break;
                default:
                    m_aiCurrentActionIndices[iPart]++;
                    break;
                }
            }
            break;
        case ATTACK_KIND_PICK_PROBE:
            if (m_acCurrentAnimGroup[iPart] != -1 && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_EQUIP_STOP:
                case ANIM_ACTION_UNEQUIP_STOP:
                case ANIM_ACTION_PICK_PROBE_STOP:
                    StopAtAction(this, iPart, m_aiCurrentActionIndices[iPart]);
                    break;
                default:
                    m_aiCurrentActionIndices[iPart]++;
                    break;
                }
            }
            break;
        case ATTACK_KIND_MELEE:
            if (m_acCurrentAnimGroup[iPart] != -1 && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_EQUIP_STOP:
                case ANIM_ACTION_UNEQUIP_STOP:
                case ANIM_ACTION_SLASH_SMALL_FOLLOW_STOP:
                case ANIM_ACTION_SLASH_MEDIUM_FOLLOW_STOP:
                case ANIM_ACTION_SLASH_LARGE_FOLLOW_STOP:
                case ANIM_ACTION_CHOP_SMALL_FOLLOW_STOP:
                case ANIM_ACTION_CHOP_MEDIUM_FOLLOW_STOP:
                case ANIM_ACTION_CHOP_LARGE_FOLLOW_STOP:
                case ANIM_ACTION_THRUST_SMALL_FOLLOW_STOP:
                case ANIM_ACTION_THRUST_MEDIUM_FOLLOW_STOP:
                case ANIM_ACTION_THRUST_LARGE_FOLLOW_STOP:
                    StopAtAction(this, iPart, m_aiCurrentActionIndices[iPart]);
                    break;
                default:
                    m_aiCurrentActionIndices[iPart]++;
                    break;
                }
            }
            break;
        case ATTACK_KIND_NONE_ONCE:
            if (m_aiCurrentActionIndices[iPart] == ANIM_ACTION_START && m_acCurrentAnimGroup[iPart] != -1 &&
                GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_START) < m_afTiming[iPart]) {
                m_aiCurrentActionIndices[iPart] = ANIM_ACTION_STOP;
            }
            if (iPart == ANIM_PART_LOWER_BODY && m_ucNextAnimGroup != ANIM_GROUP_NO_GROUP) {
                if (m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] != -1 &&
                    GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP) <= m_afTiming[ANIM_PART_LOWER_BODY]) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP), &kPosition, false);
                    StartNextGroup(this, iPart);
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], m_aiCurrentActionIndices[iPart]), &kPosition, true);
                }
            } else if (m_acCurrentAnimGroup[iPart] != -1 &&
                GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_STOP) <= m_afTiming[iPart]) {
                if (iPart == ANIM_PART_LOWER_BODY) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP), &kPosition, false);
                    m_afTiming[iPart] = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP);
                    m_aiCurrentActionIndices[iPart] = -1;
                    m_acCurrentAnimGroup[iPart] = -1;
                } else {
                    FollowLowerBody(this, iPart);
                }
            }
            break;
        case ATTACK_KIND_NONE:
            while (m_aiCurrentActionIndices[iPart] < ANIM_ACTION_LOOP_STOP && m_acCurrentAnimGroup[iPart] != -1 && IsPastAction(this, iPart)) {
                switch (m_aiCurrentActionIndices[iPart]) {
                case ANIM_ACTION_START:
                    m_aiCurrentActionIndices[iPart] = ANIM_ACTION_LOOP_START;
                    break;
                case ANIM_ACTION_LOOP_START:
                    m_aiCurrentActionIndices[iPart] = ANIM_ACTION_LOOP_STOP;
                    break;
                case ANIM_ACTION_LOOP_STOP:
                    m_aiCurrentActionIndices[iPart] = ANIM_ACTION_STOP;
                    break;
                }
            }
            if (iPart == ANIM_PART_LOWER_BODY && m_ucNextAnimGroup != ANIM_GROUP_NO_GROUP) {
                if (m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] != -1 &&
                    GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP) <= m_afTiming[ANIM_PART_LOWER_BODY]) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP), &kPosition, false);
                    StartNextGroup(this, iPart);
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], m_aiCurrentActionIndices[iPart]), &kPosition, true);
                }
            } else if (m_acCurrentAnimGroup[iPart] != -1 &&
                GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_STOP) <= m_afTiming[iPart] &&
                m_aiLoopCounts[iPart] != 0) {
                if (iPart == ANIM_PART_LOWER_BODY) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_LOOP_STOP), &kPosition, false);
                }
                // Plays the sounds up to the end of the loop, then goes back to its start
                // with the time that is left over.
                m_afTiming[iPart] = GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_STOP);
                UpdateGroupSound(pReference, bAdvance, iPart);
                if (GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_START) ==
                    GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_STOP)) {
                    m_afTiming[iPart] = GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_START);
                } else {
                    m_afTiming[iPart] = GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_START) + m_afTiming[iPart] -
                                        GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_STOP);
                }
                while (GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_STOP) < m_afTiming[iPart]) {
                    m_afTiming[iPart] -= GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_STOP) -
                                         GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_LOOP_START);
                }
                if (iPart == ANIM_PART_LOWER_BODY) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_LOOP_START), &kPosition, true);
                }
                m_aiCurrentActionIndices[iPart] = ANIM_ACTION_LOOP_START;
                // The first sound after the start of the loop.
                m_aiCurrentSoundGenIndices[iPart] = 0;
                while (m_aiCurrentSoundGenIndices[iPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iPart]] &&
                       GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], m_aiCurrentActionIndices[iPart]) >
                           m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iPart]][m_aiCurrentSoundGenIndices[iPart]]->m_fTime) {
                    m_aiCurrentSoundGenIndices[iPart]++;
                }
                if (m_aiLoopCounts[iPart] != -1) {
                    m_aiLoopCounts[iPart]--;
                    if (m_aiLoopCounts[iPart] == 0 && pReference) {
                        MobileObject* pMobile = pReference->GetAttachedMobileObject();
                        if (pMobile && pMobile->IsActor()) pMobile->m_uiActorFlags &= ~(1 << MOBILE_BIT_IDLE_ANIM);
                    }
                }
            } else if (m_acCurrentAnimGroup[iPart] != -1 &&
                GetGroupActionTiming(this, m_acCurrentAnimGroup[iPart], ANIM_ACTION_STOP) <= m_afTiming[iPart]) {
                if (iPart == ANIM_PART_LOWER_BODY) {
                    UpdateMovementDelta(GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP), &kPosition, false);
                    m_afTiming[iPart] = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY], ANIM_ACTION_STOP);
                    m_aiCurrentActionIndices[iPart] = -1;
                    m_acCurrentAnimGroup[iPart] = -1;
                } else {
                    FollowLowerBody(this, iPart);
                }
            }
            break;
        }
        UpdateGroupSound(pReference, bAdvance, iPart);
    }

    // The model is posed at the time of the lower body; the other parts keep theirs
    // relative to it.
    if (pReference->GetAttachedMobileObject()) m_uiFlags = ANIM_FLAG_ALL;
    if (m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY] != -1 &&
        m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY]][ANIM_PART_UPPER_BODY] && m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] != -1) {
        m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY]][ANIM_PART_UPPER_BODY]->m_fTimeOffset =
            m_afTiming[ANIM_PART_UPPER_BODY] - m_afTiming[ANIM_PART_LOWER_BODY];
    }
    if (m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM] != -1 &&
        m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM]][ANIM_PART_LEFT_ARM] && m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM] != -1) {
        m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM]][ANIM_PART_LEFT_ARM]->m_fTimeOffset =
            m_afTiming[ANIM_PART_LEFT_ARM] - m_afTiming[ANIM_PART_LOWER_BODY];
    }
    if (bUpdateAll) {
        m_pActorNode->Update(m_afTiming[ANIM_PART_LOWER_BODY], true, true);
    } else {
        m_pActorNode->UpdateControllers(m_afTiming[ANIM_PART_LOWER_BODY]);
    }
    UpdateHeadMorph();

    // How far the root bone moved since the start, unless the group changed.
    if (m_spMovementRootNode && m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] == cOldGroup) {
        bool bWasNaN = false;
        if (_isnan(m_kPositionDeltaMovementRoot.x)) {
            ReportWarning("Pre-existing Animation::Update qnan %s", pReference->GetObjectID());
            bWasNaN = true;
        }
        const NiPoint3& kNow = NODE_TRANSFORM(m_spMovementRootNode)->m_kLocalPosition;
        NiPoint3 kMoved;
        kMoved.x = kNow.x - kPosition.x;
        kMoved.y = kNow.y - kPosition.y;
        kMoved.z = kNow.z - kPosition.z;
        AddTo(&m_kPositionDeltaMovementRoot, kMoved);
        if (!bWasNaN && _isnan(m_kPositionDeltaMovementRoot.x)) {
            char* pcMessage = g_kThreadSafeStringBuffer.Get();
            if (_isnan(NODE_TRANSFORM(m_spMovementRootNode)->m_kLocalPosition.x)) {
                sprintf(pcMessage, "Animation::Update movementroot qnan %s\r\n", pReference->GetObjectID());
            } else if (_isnan(kPosition.x)) {
                sprintf(pcMessage, "Animation::Update startingPos qnan %s\r\n", pReference->GetObjectID());
            } else {
                sprintf(pcMessage, "Animation::Update calced qnan %s\r\n", pReference->GetObjectID());
            }
            for (int iLine = 0; iLine < ANIM_PART_COUNT; iLine++) {
                char* pcLine = g_kThreadSafeStringBuffer.GetSecondary();
                if (m_acCurrentAnimGroup[iLine] == -1) {
                    sprintf(pcLine, "ANIM_GROUP_NONE\r\n");
                } else {
                    sprintf(pcLine, "%s\t\t%s (%i)\t\t%f\r\n", g_aapcSequenceNames[m_acAnimGroupLayers[(unsigned char)m_acCurrentAnimGroup[iLine]]][iLine],
                            g_apcAnimationGroupNames[(unsigned char)m_acCurrentAnimGroup[iLine]], (unsigned char)m_acCurrentAnimGroup[iLine], m_afTiming[iLine]);
                }
                strcat(pcMessage, pcLine);
            }
            ReportWarning(pcMessage);
        }
    }
}
