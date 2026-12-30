// AnimationData: measure the horizontal motion of a looping animation.
#include <float.h>
#include <math.h>
#include <game/animation_timing.h>
#include <game/keyframe_sequence.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/reference.h>
#include <game/world_controller.h>

enum { ANIM_ACTION_LOOP_START = 2 };

extern const char* g_aapcSequenceNames[ANIM_LAYER_COUNT][ANIM_PART_COUNT]; // 0x007889cc

// The inline getter lets VC6 load the virtual call's receiver directly into ECX.
static inline Reference* FirstPersonReference(MobilePlayer* pPlayer) {
    return pPlayer->m_pFirstPersonReference;
}

// VC6 loads these locals in declaration order before the dot product.
static inline float LengthSquared(const NiPoint3& kPoint) {
    float z = kPoint.z;
    float y = kPoint.y;
    float x = kPoint.x;
    return x * x + y * y + z * z;
}

void AnimationData::CalculateRootTravelDistance(unsigned char ucGroup) {   // 0x0046fd80
    if (!m_spMovementRootNode || !m_pKeyframeManager) return;

    if (g_aiAnimGroupAttackKind[ucGroup] != ATTACK_KIND_NONE ||
        m_acAnimGroupLayers[ucGroup] == -1 ||
        !m_apKeyframeLayers[m_acAnimGroupLayers[ucGroup]][ANIM_PART_LOWER_BODY] ||
        GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_START) ==
            GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_STOP)) {
        m_asApproxRootTravelDistances[ucGroup] = 0;
        return;
    }

    if (!m_pKeyframeManager->ActivateSequence(m_apKeyframeLayers[m_acAnimGroupLayers[ucGroup]][ANIM_PART_LOWER_BODY])) {
        ReportWarning("Unable to LayerActivate for AnimGroup \"%s\" for \"%s\".\r\n",
                      g_apcAnimationGroupNames[ucGroup], ((NamedObject*)m_pActorNode)->GetName());
        return;
    }

    m_pActorNode->Update(GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_STOP), true, true);
    m_kPositionDeltaMovementRoot = NODE_TRANSFORM(m_spMovementRootNode)->GetLocalPosition();
    if (_isnan(m_kPositionDeltaMovementRoot.x)) {
        ReportWarning("#QNAN movement delta x for time %f in %s anim \"%s\" group %s.\r\n",
                      GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_STOP),
                      g_aapcSequenceNames[m_acAnimGroupLayers[ucGroup]][ANIM_PART_LOWER_BODY],
                      ((NamedObject*)m_pActorNode)->GetName(), g_apcAnimationGroupNames[ucGroup]);
    }

    m_pActorNode->Update(GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_START), true, true);
    const NiPoint3& kStart = NODE_TRANSFORM(m_spMovementRootNode)->GetLocalPosition();
    m_kPositionDeltaMovementRoot.x -= kStart.x;
    m_kPositionDeltaMovementRoot.y -= kStart.y;
    m_kPositionDeltaMovementRoot.z -= kStart.z;

    if (!m_pKeyframeManager->DeactivateSequence(m_apKeyframeLayers[m_acAnimGroupLayers[ucGroup]][ANIM_PART_LOWER_BODY])) {
        ReportWarning("Unable to LayerDeactivate for AnimGroup \"%s\" for \"%s\".\r\n",
                      g_apcAnimationGroupNames[ucGroup], ((NamedObject*)m_pActorNode)->GetName());
        return;
    }

    m_apKeyframeLayers[m_acAnimGroupLayers[ucGroup]][ANIM_PART_LOWER_BODY]->m_fTimeOffset = 0.0f;
    m_kPositionDeltaMovementRoot.z = 0.0f;
    float fDistanceSquared = LengthSquared(m_kPositionDeltaMovementRoot);
    m_asApproxRootTravelDistances[ucGroup] = (short)(
        sqrt(fDistanceSquared) / (GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_STOP) -
                                  GetGroupActionTiming(this, ucGroup, ANIM_ACTION_LOOP_START)));
    m_kPositionDeltaMovementRoot = NiPoint3::ZERO;

    // Only directional movement groups need a warning for a stationary root.
    switch (ucGroup) {
    case 0x2B: case 0x2C: case 0x2D: case 0x2E: // SwimWalk
    case 0x2F: case 0x30: case 0x31: case 0x32: // SwimRun
    case 0x35: case 0x36: case 0x37: case 0x38: // Walk
    case 0x3B: case 0x3C: case 0x3D: case 0x3E: // Run
    case 0x3F: case 0x40: case 0x41: case 0x42: // Sneak
    case 0x44: case 0x45: case 0x46: case 0x47: // Walk, hand to hand
    case 0x4A: case 0x4B: case 0x4C: case 0x4D: // Run, hand to hand
    case 0x4E: case 0x4F: case 0x50: case 0x51: // Sneak, hand to hand
    case 0x53: case 0x54: case 0x55: case 0x56: // Walk, one handed
    case 0x59: case 0x5A: case 0x5B: case 0x5C: // Run, one handed
    case 0x5D: case 0x5E: case 0x5F: case 0x60: // Sneak, one handed
    case 0x62: case 0x63: case 0x64: case 0x65: // Walk, two handed close
    case 0x68: case 0x69: case 0x6A: case 0x6B: // Run, two handed close
    case 0x6C: case 0x6D: case 0x6E: case 0x6F: // Sneak, two handed close
    case 0x71: case 0x72: case 0x73: case 0x74: // Walk, two handed wide
    case 0x77: case 0x78: case 0x79: case 0x7A: // Run, two handed wide
    case 0x7B: case 0x7C: case 0x7D: case 0x7E: // Sneak, two handed wide
        if (!m_asApproxRootTravelDistances[ucGroup] &&
            FirstPersonReference(g_pWorldController->GetMobilePlayer()) &&
            m_pActorNode != FirstPersonReference(g_pWorldController->GetMobilePlayer())->GetSceneGraphNode()) {
            ReportWarning("AnimGroup \"%s\" for \"%s\" was exported with \"Animate in Place\" from MAX.\r\n",
                          g_apcAnimationGroupNames[ucGroup], ((NamedObject*)m_pActorNode)->GetName());
        }
        break;
    }
}
