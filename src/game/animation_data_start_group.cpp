// AnimationData::StartCurrentGroup: starts the group that a part of the body has been given.
#include <game/animation_timing.h>
#include <game/keyframe_sequence.h>

// The time of the action that a part of the body is at.
static inline float GetPartTiming(AnimationData* pData, int iBodyPart) {
    return GetGroupActionTiming(pData, pData->m_acCurrentAnimGroup[iBodyPart], pData->m_aiCurrentActionIndices[iBodyPart]);
}

// A part that plays the same group as another one stays in step with it.
static inline void CopyPartState(AnimationData* pData, int iTo, int iFrom) {
    pData->m_afTiming[iTo] = pData->m_afTiming[iFrom];
    pData->m_aiCurrentActionIndices[iTo] = pData->m_aiCurrentActionIndices[iFrom];
    pData->m_aiLoopCounts[iTo] = pData->m_aiLoopCounts[iFrom];
}

static inline void SwitchLayer(AnimationData* pData, int iBodyPart, int iLayer) {
    if (pData->m_aiCurrentAnimGroupLayer[iBodyPart] != -1 &&
        pData->m_apKeyframeLayers[pData->m_aiCurrentAnimGroupLayer[iBodyPart]][iBodyPart]) {
        pData->m_pKeyframeManager->DeactivateSequence(
            pData->m_apKeyframeLayers[pData->m_aiCurrentAnimGroupLayer[iBodyPart]][iBodyPart]);
    }
    if (pData->m_apKeyframeLayers[iLayer][iBodyPart]) {
        pData->m_pKeyframeManager->ActivateSequence(pData->m_apKeyframeLayers[iLayer][iBodyPart]);
    }
}

void AnimationData::StartCurrentGroup(int iBodyPart, int iStep) {   // 0x00470df0
    int iLayer = -1;
    if (GetCurrentGroup(iBodyPart) != ANIM_GROUP_NO_GROUP) iLayer = m_acAnimGroupLayers[GetCurrentGroup(iBodyPart)];
    if (iLayer == -1) {
        if (m_aiCurrentAnimGroupLayer[iBodyPart] != -1 && m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[iBodyPart]][iBodyPart]) {
            m_pKeyframeManager->DeactivateSequence(m_apKeyframeLayers[m_aiCurrentAnimGroupLayer[iBodyPart]][iBodyPart]);
        }
        m_aiCurrentAnimGroupLayer[iBodyPart] = -1;
        return;
    }
    if (iLayer != m_aiCurrentAnimGroupLayer[iBodyPart]) {
        SwitchLayer(this, iBodyPart, iLayer);
        m_aiCurrentAnimGroupLayer[iBodyPart] = iLayer;
    }

    switch (g_aiAnimGroupAttackKind[GetCurrentGroup(iBodyPart)]) {
    case ATTACK_KIND_CREATURE:
        m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
        m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        break;
    case ATTACK_KIND_SHIELD:
        m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
        m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        break;
    case ATTACK_KIND_PROJECTILE:
        switch (iStep) {
        case ANIM_START_EQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
            break;
        case ANIM_START_UNEQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_UNEQUIP_START;
            break;
        default:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_SHOOT_START;
            break;
        }
        m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        if (iBodyPart == ANIM_PART_LOWER_BODY && m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY]) {
            m_afTiming[ANIM_PART_LOWER_BODY] = m_afTiming[ANIM_PART_UPPER_BODY];
        } else {
            m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        }
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime < m_afTiming[iBodyPart]) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        break;
    case ATTACK_KIND_PICK_PROBE:
        switch (iStep) {
        case ANIM_START_AT_ONCE:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_PICK_PROBE_START;
            break;
        case ANIM_START_EQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
            break;
        case ANIM_START_UNEQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_UNEQUIP_START;
            break;
        }
        m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        break;
    case ATTACK_KIND_SPELL:
        switch (iStep) {
        case ANIM_START_EQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
            break;
        case ANIM_START_UNEQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_UNEQUIP_START;
            break;
        case ANIM_START_SPELL_TOUCH:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_SPELL_TOUCH_START;
            break;
        case ANIM_START_SPELL_TARGET:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_SPELL_TARGET_START;
            break;
        case ANIM_START_AT_ONCE:
        case ANIM_START_SPELL_SELF:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_SPELL_SELF_START;
            break;
        }
        m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        break;
    case ATTACK_KIND_MELEE:
        switch (iStep) {
        case ANIM_START_EQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
            break;
        case ANIM_START_UNEQUIP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_UNEQUIP_START;
            break;
        case ANIM_START_CHOP:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_CHOP_START;
            break;
        case ANIM_START_THRUST:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_THRUST_START;
            break;
        case ANIM_START_SLASH:
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_SLASH_START;
            break;
        }
        m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
               GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
            m_aiCurrentSoundGenIndices[iBodyPart]++;
        }
        m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        break;
    case ATTACK_KIND_NONE_ONCE:
    case ATTACK_KIND_NONE:
        if (g_aiAnimGroupAttackKind[GetCurrentGroup(iBodyPart)] == ATTACK_KIND_NONE && iStep == ANIM_START_AT_ONCE_LOOP) {
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_LOOP_START;
            m_aiCurrentSoundGenIndices[iBodyPart] = 0;
            while (m_aiCurrentSoundGenIndices[iBodyPart] < m_aucAnimGroupSoundGenCounts[(unsigned char)m_acCurrentAnimGroup[iBodyPart]] &&
                   GetPartTiming(this, iBodyPart) > m_appAnimGroupSoundGens[(unsigned char)m_acCurrentAnimGroup[iBodyPart]][m_aiCurrentSoundGenIndices[iBodyPart]]->m_fTime) {
                m_aiCurrentSoundGenIndices[iBodyPart]++;
            }
        } else {
            m_aiCurrentActionIndices[iBodyPart] = ANIM_ACTION_START;
            m_aiCurrentSoundGenIndices[iBodyPart] = 0;
        }
        m_afTiming[iBodyPart] = GetPartTiming(this, iBodyPart);
        switch (iBodyPart) {
        case ANIM_PART_LOWER_BODY:
            // The other parts do what the lower body does if they have nothing else to do.
            if (m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == -1) {
                SwitchLayer(this, ANIM_PART_UPPER_BODY, iLayer);
                m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] = m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY];
                m_aiCurrentAnimGroupLayer[ANIM_PART_UPPER_BODY] = iLayer;
                CopyPartState(this, ANIM_PART_UPPER_BODY, iBodyPart);
            } else if (m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY]) {
                CopyPartState(this, ANIM_PART_UPPER_BODY, iBodyPart);
            }
            if (m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM] == -1) {
                SwitchLayer(this, ANIM_PART_LEFT_ARM, iLayer);
                m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM] = m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY];
                m_aiCurrentAnimGroupLayer[ANIM_PART_LEFT_ARM] = iLayer;
                CopyPartState(this, ANIM_PART_LEFT_ARM, iBodyPart);
            } else if (m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM] == m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY]) {
                CopyPartState(this, ANIM_PART_LEFT_ARM, iBodyPart);
            }
            break;
        case ANIM_PART_UPPER_BODY:
            if (m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] == m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY]) {
                CopyPartState(this, ANIM_PART_UPPER_BODY, ANIM_PART_LOWER_BODY);
            }
            if (m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM] == m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY]) {
                CopyPartState(this, ANIM_PART_LEFT_ARM, ANIM_PART_UPPER_BODY);
            }
            break;
        case ANIM_PART_LEFT_ARM:
            if (m_acCurrentAnimGroup[ANIM_PART_LOWER_BODY] == m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM]) {
                CopyPartState(this, ANIM_PART_LEFT_ARM, ANIM_PART_LOWER_BODY);
            }
            if (m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY] == m_acCurrentAnimGroup[ANIM_PART_LEFT_ARM]) {
                CopyPartState(this, ANIM_PART_UPPER_BODY, ANIM_PART_LEFT_ARM);
            }
            break;
        }
        break;
    }
}
