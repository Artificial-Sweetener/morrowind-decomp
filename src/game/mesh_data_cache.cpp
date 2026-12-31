// The model loader: meshes and animations by path. What gives animations back is
// in object_models.cpp, whose functions inline it.
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/keyframe_sequence.h>
#include <game/mesh_data.h>
#include <ni/NiTMapRemove.h>

MeshData::~MeshData() {   // 0x004ede40
    bool bSuppressed = g_bSuppressWarningDialog;
    g_bSuppressWarningDialog = true;
    if (m_pMeshes->m_uiCount) {
        ReportWarning("ModelList still has %d NIF files.\r\n", m_pMeshes->m_uiCount);
        NiTMapItem<const char*, MeshHolder*>* pItem = GetFirstMapItem(*m_pMeshes);
        while (pItem) {
            const char* pcPath;
            MeshHolder* pMesh;
            GetNextMapItem(*m_pMeshes, pItem, pcPath, pMesh);
            ReportWarning("  %d - %s\r\n", pMesh->m_usReferenceCount, pcPath);
        }
        m_pMeshes->RemoveAll();
    }
    if (m_pKeyframes->m_uiCount) {
        ReportWarning("ModelList still has %d KF files.\r\n", m_pKeyframes->m_uiCount);
        NiTMapItem<const char*, KeyframeDefinition*>* pItem = GetFirstMapItem(*m_pKeyframes);
        while (pItem) {
            const char* pcPath;
            KeyframeDefinition* pKeyframes;
            GetNextMapItem(*m_pKeyframes, pItem, pcPath, pKeyframes);
            if (pKeyframes) {
                ReportWarning("  %d - %s\r\n", pKeyframes->m_usReferenceCount, pcPath);
            } else {
                ReportWarning("  NULL entry");
            }
        }
        m_pKeyframes->RemoveAll();
    }
    delete m_pMeshes;
    delete m_pKeyframes;
    g_bSuppressWarningDialog = bSuppressed;
}

MeshData::MeshData() {   // 0x004edd20
    m_pMeshes = new StringMap<MeshHolder*>(101);
    m_pKeyframes = new StringMap<KeyframeDefinition*>(101);
}

NiNode* MeshData::LoadMesh(const char* pcPath) {   // 0x004ee0a0
    MeshHolder* pMesh;
    if (m_pMeshes->GetAt(pcPath, pMesh)) {
        pMesh->m_usReferenceCount++;
        return pMesh->m_spMesh;
    }
    pMesh = new MeshHolder(pcPath);
    if (pMesh && pMesh->m_spMesh) {
        m_pMeshes->SetAt(pcPath, pMesh);
        return pMesh->m_spMesh;
    }
    return 0;
}

KeyframeDefinition* MeshData::LoadKeyframes(const char* pcPath, const char* pcName) {   // 0x004ee200
    KeyframeDefinition* pKeyframes;
    if (m_pKeyframes->GetAt(pcPath, pKeyframes) && pKeyframes) {
        pKeyframes->m_usReferenceCount++;
    } else {
        pKeyframes = new KeyframeDefinition(pcPath, pcName);
        if (pKeyframes && pKeyframes->m_apSequences[0]) m_pKeyframes->SetAt(pcPath, pKeyframes);
    }
    return pKeyframes;
}

bool MeshData::ReleaseMesh(NiNode* pNode) {   // 0x004ee5b0
    if (pNode) {
        NiTMapItem<const char*, MeshHolder*>* pItem = GetFirstMapItem(*m_pMeshes);
        while (pItem) {
            const char* pcPath;
            MeshHolder* pMesh;
            GetNextMapItem(*m_pMeshes, pItem, pcPath, pMesh);
            if (pMesh->m_spMesh == pNode) {
                pMesh->m_usReferenceCount--;
                if (pMesh->m_usReferenceCount == 0) {
                    if (!m_pMeshes->RemoveAt(pcPath)) {
                        ReportWarning("File \"%s\" not released from the ModelLoader.\r\n", pcPath);
                    }
                    delete pMesh;
                }
                return true;
            }
        }
    }
    return false;
}
