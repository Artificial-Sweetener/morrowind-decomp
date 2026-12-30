// AnimationData: the pose of the spine when aiming, and of the head when looking at someone.
#include <float.h>
#include <math.h>
#include <game/animation_timing.h>
#include <game/node_transform.h>
#include <game/world_controller.h>

// The head keeps still this close to where it looks.
const double HEAD_TURN_MIN_ANGLE = 0.01f;
// How much of the way the head turns in a tick (see GetLightFlickerSimTicks).
const float HEAD_TURN_SPEED = 0.2f;

void AnimationData::UpdatePose(bool bUpdateControllers) {   // 0x0046e970
    if (!m_pActorNode) return;
    m_pActorNode->Update(m_afTiming[ANIM_PART_LOWER_BODY], bUpdateControllers, true);
    if (m_uiFlags != ANIM_FLAG_ALL) return;

    // The spine turns to the target while a bow is drawn, and back after the shot.
    float fAim;
    switch ((unsigned char)m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY]) {
    case ANIM_GROUP_BOW_AND_ARROW:
        if (!m_pSpine1Node || !m_pSpine2Node) break;
        if (GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_START) <= m_afTiming[ANIM_PART_UPPER_BODY] &&
            GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_RELEASE) > m_afTiming[ANIM_PART_UPPER_BODY]) {
            float fStart = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_ATTACH);
            float fEnd = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_MIN_ATTACK);
            fAim = (m_afTiming[ANIM_PART_UPPER_BODY] - fStart) / (fEnd - fStart);
            if (fAim > 1.0f) fAim = 1.0f;
        } else if (GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_FOLLOW_STOP) > m_afTiming[ANIM_PART_UPPER_BODY]) {
            float fStart = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_RELEASE);
            float fEnd = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_FOLLOW_STOP);
            fAim = (fEnd - m_afTiming[ANIM_PART_UPPER_BODY]) / (fEnd - fStart);
        } else {
            break;
        }
        if (fAim > 0.0f && fAim <= 1.0f) {
            NiMatrix3 kLowerTurn;
            NiMatrix3 kLowerBend;
            NiMatrix3 kUpperTurn;
            NiMatrix3 kUpperBend;
            kLowerTurn.MakeZRotation(fAim * m_fSpineAngle * 0.75f);
            kLowerBend.MakeYRotation(fAim * m_fSpineAngle * 0.25f);
            kUpperTurn.MakeZRotation(fAim * m_fSpineAngle * 0.5f);
            kUpperBend.MakeYRotation(fAim * m_fSpineAngle * 0.5f);
            NODE_TRANSFORM(m_pSpine1Node)->SetLocalRotation(NODE_TRANSFORM(m_pSpine1Node)->GetLocalRotation() * kLowerTurn * kLowerBend);
            NODE_TRANSFORM(m_pSpine2Node)->SetLocalRotation(NODE_TRANSFORM(m_pSpine2Node)->GetLocalRotation() * kUpperTurn * kUpperBend);
            if (m_afTiming[ANIM_PART_LOWER_BODY] != m_afTiming[ANIM_PART_UPPER_BODY]) m_pSpine1Node->Update(m_afTiming[ANIM_PART_UPPER_BODY], true, true);
            else m_pSpine1Node->Update(m_afTiming[ANIM_PART_UPPER_BODY], bUpdateControllers, true);
        }
        break;
    case ANIM_GROUP_CROSSBOW:
    case ANIM_GROUP_THROW_WEAPON:
        if (!m_pSpine1Node || !m_pSpine2Node) break;
        if (GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_START) <= m_afTiming[ANIM_PART_UPPER_BODY] &&
            GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_RELEASE) > m_afTiming[ANIM_PART_UPPER_BODY]) {
            float fStart = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_START);
            float fEnd = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_MIN_ATTACK);
            fAim = (m_afTiming[ANIM_PART_UPPER_BODY] - fStart) / (fEnd - fStart);
            if (fAim > 1.0f) fAim = 1.0f;
        } else if (GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_FOLLOW_START) > m_afTiming[ANIM_PART_UPPER_BODY]) {
            float fStart = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_RELEASE);
            float fEnd = GetGroupActionTiming(this, m_acCurrentAnimGroup[ANIM_PART_UPPER_BODY], ANIM_ACTION_SHOOT_FOLLOW_START);
            fAim = (fEnd - m_afTiming[ANIM_PART_UPPER_BODY]) / (fEnd - fStart);
        } else {
            break;
        }
        if (fAim > 0.0f && fAim <= 1.0f) {
            NiMatrix3 kLowerTurn;
            NiMatrix3 kLowerBend;
            NiMatrix3 kUpperTurn;
            NiMatrix3 kUpperBend;
            kLowerTurn.MakeZRotation(fAim * m_fSpineAngle * 0.75f);
            kLowerBend.MakeYRotation(fAim * m_fSpineAngle * -0.25f);
            kUpperTurn.MakeZRotation(fAim * m_fSpineAngle * 0.5f);
            kUpperBend.MakeYRotation(fAim * m_fSpineAngle * -0.5f);
            NODE_TRANSFORM(m_pSpine1Node)->SetLocalRotation(NODE_TRANSFORM(m_pSpine1Node)->GetLocalRotation() * kLowerTurn * kLowerBend);
            NODE_TRANSFORM(m_pSpine2Node)->SetLocalRotation(NODE_TRANSFORM(m_pSpine2Node)->GetLocalRotation() * kUpperTurn * kUpperBend);
            if (m_afTiming[ANIM_PART_LOWER_BODY] != m_afTiming[ANIM_PART_UPPER_BODY]) m_pSpine1Node->Update(m_afTiming[ANIM_PART_UPPER_BODY], true, true);
            else m_pSpine1Node->Update(m_afTiming[ANIM_PART_UPPER_BODY], bUpdateControllers, true);
        }
        break;
    }

    if (m_pHeadNode && (m_kHeadLookAngle.x != 0.0f || m_kHeadLookAngle.y != 0.0f ||
                        m_kHeadLookTargetAngle.x != 0.0f || m_kHeadLookTargetAngle.y != 0.0f)) {
        NiMatrix3 kPitch;
        NiMatrix3 kYaw;
        kPitch.MakeXRotation(m_kHeadLookAngle.x);
        kYaw.MakeZRotation(m_kHeadLookAngle.y);
        NODE_TRANSFORM(m_pHeadNode)->SetLocalRotation(NODE_TRANSFORM(m_pHeadNode)->GetLocalRotation() * kPitch * kYaw);
        m_pHeadNode->Update(m_afTiming[ANIM_PART_UPPER_BODY], bUpdateControllers, true);
        if (!g_pWorldController->m_bFlagMenuMode) {
            NiPoint2 kLeft;
            kLeft.x = m_kHeadLookTargetAngle.x;
            kLeft.y = m_kHeadLookTargetAngle.y;
            kLeft -= m_kHeadLookAngle;
            if (fabs(kLeft.x) < HEAD_TURN_MIN_ANGLE) m_kHeadLookAngle.x = m_kHeadLookTargetAngle.x;
            else m_kHeadLookAngle.x += g_pWorldController->GetLightFlickerSimTicks() * kLeft.x * HEAD_TURN_SPEED;
            if (fabs(kLeft.y) < HEAD_TURN_MIN_ANGLE) m_kHeadLookAngle.y = m_kHeadLookTargetAngle.y;
            else m_kHeadLookAngle.y += g_pWorldController->GetLightFlickerSimTicks() * kLeft.y * HEAD_TURN_SPEED;
            m_kHeadLookTargetAngle = NiPoint2::ZERO;
        }
    }
    m_fHeadLookClosestDistance = FLT_MAX;
    m_uiFlags = 0;
}
