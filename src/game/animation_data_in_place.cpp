// AnimationData: taking the movement over the ground out of an animation.
#include <string.h>
#include <game/animation_data.h>
#include <game/debug.h>
#include <game/empty_node.h>
#include <game/keyframe_sequence.h>
#include <game/node_controllers.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/position_keys.h>

static inline KeyframeController* FindController(KeyframeSequence* pSequence, const char* pcBone) {
    for (unsigned int i = 0; i < pSequence->m_kBoneNames.m_uiSize; i++) {
        if (_stricmp(pcBone, pSequence->m_kBoneNames.m_pItems[i]) == 0) return (KeyframeController*)pSequence->m_kControllers.m_pItems[i];
    }
    return 0;
}

static inline NiPoint3 OnlyHeight(const NiPoint3& kPoint) {
    return NiPoint3(0.0f, 0.0f, kPoint.z);
}

// The root bone keeps only its height; the "MRT" node gets a copy of all its movement.
void AnimationData::MakeInPlace(KeyframeSequence* pSequence) {   // 0x0046bd50
    if (!pSequence) return;
    KeyframeController* pRoot = FindController(pSequence, "Bip01");
    if (!pRoot) pRoot = FindController(pSequence, "Root Bone");
    if (!pRoot) return;

    unsigned int uiKeys = 0;
    KeyframeData* pData = pRoot->m_spKeys;
    if (pData) {
        uiKeys = pData->m_uiPositionKeys;
        AnimationKey::KeyType eType = pData->m_ePositionKeyType;
        PositionKey* pKeys = pData->m_pPositionKeys;
        if (uiKeys) {
            if (!m_pActorNode->GetObjectByName("MRT")) {
                m_spMovementRootNode = new EmptyNode;
                NODE_PROPERTIES(m_spMovementRootNode)->SetName("MRT");
                m_pActorNode->AttachChild(m_spMovementRootNode, true);
            }
            if (FindController(pSequence, "MRT")) return;

            KeyframeController* pMovement = new KeyframeController(0);
            pMovement->SetData(new KeyframeData);
            PositionKey* pCopy = 0;
            unsigned int i;
            switch (eType) {
            case AnimationKey::KEY_LINEAR: {
                PositionKey* pNew = new PositionKey[uiKeys];
                pCopy = pNew;
                const PositionKey* pFrom = pKeys;
                for (i = 0; i < uiKeys; i++, pFrom++, pNew++) {
                    pNew->SetTime(pFrom->GetTime());
                    pNew->SetValue(pFrom->GetValue());
                }
                break;
            }
            case AnimationKey::KEY_BEZIER: {
                BezierPositionKey* pNew = new BezierPositionKey[uiKeys];
                pCopy = pNew;
                const BezierPositionKey* pFrom = (BezierPositionKey*)pKeys;
                for (i = 0; i < uiKeys; i++, pFrom++, pNew++) {
                    pNew->SetTime(pFrom->GetTime());
                    pNew->SetValue(pFrom->GetValue());
                    pNew->SetInTangent(pFrom->GetInTangent());
                    pNew->SetOutTangent(pFrom->GetOutTangent());
                }
                break;
            }
            case AnimationKey::KEY_TCB: {
                TcbPositionKey* pNew = new TcbPositionKey[uiKeys];
                pCopy = pNew;
                const TcbPositionKey* pFrom = (TcbPositionKey*)pKeys;
                for (i = 0; i < uiKeys; i++, pFrom++, pNew++) {
                    pNew->SetTime(pFrom->GetTime());
                    pNew->SetValue(pFrom->GetValue());
                    pNew->SetTension(pFrom->GetTension());
                    pNew->SetContinuity(pFrom->GetContinuity());
                    pNew->SetBias(pFrom->GetBias());
                }
                break;
            }
            default:
                ReportWarning("Have Craig add position data type (%d) for Animation::MakeInPlace routine!\r\n", eType);
                delete pMovement;
                pMovement = 0;
                break;
            }
            PositionKey::FillDerivedValues(pCopy, uiKeys, eType);
            if (pMovement) {
                float fBegin = pRoot->GetBeginKeyTime();
                float fEnd = pRoot->GetEndKeyTime();
                bool bNoTimes = fBegin == NI_INFINITY || -NI_INFINITY == fEnd;
                pMovement->SetPositionKeys(pCopy, uiKeys, eType, bNoTimes);
                if (!bNoTimes) {
                    pMovement->SetBeginKeyTime(fBegin);
                    pMovement->SetEndKeyTime(fEnd);
                }
                pSequence->AddController("MRT", (NiKeyframeController*)pMovement);
            }

            switch (eType) {
            case AnimationKey::KEY_LINEAR:
                for (i = 0; i < uiKeys; i++) pKeys[i].SetValue(OnlyHeight(pKeys[i].GetValue()));
                break;
            case AnimationKey::KEY_BEZIER: {
                BezierPositionKey* pBezier = (BezierPositionKey*)pKeys;
                for (i = 0; i < uiKeys; i++) {
                    pBezier[i].SetValue(OnlyHeight(pBezier[i].GetValue()));
                    pBezier[i].SetInTangent(OnlyHeight(pBezier[i].GetInTangent()));
                    pBezier[i].SetOutTangent(OnlyHeight(pBezier[i].GetOutTangent()));
                }
                break;
            }
            case AnimationKey::KEY_TCB: {
                TcbPositionKey* pTcb = (TcbPositionKey*)pKeys;
                for (i = 0; i < uiKeys; i++) pTcb[i].SetValue(OnlyHeight(pTcb[i].GetValue()));
                break;
            }
            default:
                // Always the first key.
                for (i = 0; i < uiKeys; i++) pKeys->SetValue(OnlyHeight(pKeys->GetValue()));
                break;
            }
            PositionKey::FillDerivedValues(pKeys, uiKeys, eType);
            return;
        }
    }
    NODE_TRANSFORM(m_pActorNode)->SetLocalPosition(OnlyHeight(NODE_TRANSFORM(m_pActorNode)->GetLocalPosition()));
}
