// Stops the flames under a light's model and makes its materials black.
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_controllers.h>
#include <game/render_properties.h>
#include <ni/NiNode.h>

extern const NiPoint3 g_kPaletteBlack;    // 0x007de804

// A particle controller, as far as how fast it makes particles.
struct FlameController : public NodeController {
    static const NiRTTI m_RTTI;           // 0x007def64: NiParticleSystemController

    char m_padBase[0x70 - sizeof(NodeController)];
    float m_fBirthRate;                   // +0x70
};
MW_ASSERT_OFFSET(FlameController, m_fBirthRate, 0x70);

void ExtinguishLightModel(NiNode* pNode) {   // 0x004d26d0
    for (unsigned int i = 0; i < NODE_CHILDREN(pNode)->GetSize(); i++) {
        NiAVObject* pChild = NODE_CHILDREN(pNode)->GetAt(i);
        if (pChild) {
            if (IsNode(pChild)) {
                ExtinguishLightModel((NiNode*)pChild);
            } else {
                NodeController* pController = ((ControlledObject*)pChild)->GetControllers();
                if (pController && IsKindOf(pController, &FlameController::m_RTTI)) {
                    ((FlameController*)pController)->m_fBirthRate = 0.0f;
                }
                MaterialProperty* pMaterial = (MaterialProperty*)pChild->GetProperty(2).m_pObject;
                if (pMaterial) pMaterial->SetEmittance(g_kPaletteBlack);
            }
        }
    }
}
