// The scene destructor inlines the physical destructor and calls the keyframe destructor.
#include <game/bounding_box.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/keyframe_sequence.h>
#include <game/mesh_data.h>
#include <game/object.h>
#include <game/util.h>
#include <ni/NiTMapRemove.h>

PhysicalObject::~PhysicalObject() {   // 0x004eef50
    char** ppcID = &m_pcObjectID;
    TES3_SetStringSlot(ppcID, 0);
    if (m_pBoundingBox) {
        delete m_pBoundingBox;
        m_pBoundingBox = 0;
    }
}

static inline const char* GetKeyframeName(const KeyframeDefinition& kKeyframes) {
    return kKeyframes.m_pcName;
}

SceneObject::~SceneObject() {   // 0x004f0140
    MeshData* pMeshData = g_pDataHandler->GetNonDynamicData()->GetMeshData();
    KeyframeDefinition* pKeyframes = m_pKeyframes;
    if (pKeyframes) {
        pKeyframes->m_usReferenceCount--;
        if (pKeyframes->m_usReferenceCount == 0) {
            if (!pMeshData->m_pKeyframes->RemoveAt(GetKeyframeName(*pKeyframes))) {
                ReportWarning("File \"%s\" not released from the ModelLoader.\r\n", GetKeyframeName(*pKeyframes));
            }
            delete pKeyframes;
        }
    }
    m_pKeyframes = 0;
}
