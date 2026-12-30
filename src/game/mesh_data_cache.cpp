// The model loader: meshes and animations by path. What gives animations back is
// in object_models.cpp, whose functions inline it.
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/keyframe_sequence.h>
#include <game/mesh_data.h>
#include <ni/NiTMapRemove.h>

// NOT MATCHING YET (0x004edd20): the constructor of the map's base class,
// NiTMapBase, belongs in ni/NiTMap.h. In GameMapBase it leaves one more unwinding
// step for each map; in NiTMapBase itself this function matches exactly.
MeshData::MeshData() {
    m_pMeshes = new StringMap<MeshHolder*>(101);
    m_pKeyframes = new StringMap<KeyframeDefinition*>(101);
}

MeshData::~MeshData() {   // 0x004ede40
    bool bSuppressed = g_bSuppressWarningDialog;
    g_bSuppressWarningDialog = true;
    if (m_pMeshes->GetCount()) {
        ReportWarning("ModelList still has %d NIF files.\r\n", m_pMeshes->GetCount());
        NiTMapItem<const char*, MeshHolder*>* pItem = m_pMeshes->GetFirstItem();
        while (pItem) {
            const char* pcPath;
            MeshHolder* pMesh;
            m_pMeshes->GetNextItem(pItem, pcPath, pMesh);
            ReportWarning("  %d - %s\r\n", pMesh->m_usReferenceCount, pcPath);
        }
        m_pMeshes->RemoveAll();
    }
    if (m_pKeyframes->GetCount()) {
        ReportWarning("ModelList still has %d KF files.\r\n", m_pKeyframes->GetCount());
        NiTMapItem<const char*, KeyframeDefinition*>* pItem = m_pKeyframes->GetFirstItem();
        while (pItem) {
            const char* pcPath;
            KeyframeDefinition* pKeyframes;
            m_pKeyframes->GetNextItem(pItem, pcPath, pKeyframes);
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
        NiTMapItem<const char*, MeshHolder*>* pItem = m_pMeshes->GetFirstItem();
        while (pItem) {
            const char* pcPath;
            MeshHolder* pMesh;
            m_pMeshes->GetNextItem(pItem, pcPath, pMesh);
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
