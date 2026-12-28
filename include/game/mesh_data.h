// The model loader: meshes and animations loaded from files, shared by path.
#ifndef GAME_MESH_DATA_H
#define GAME_MESH_DATA_H

#include <game/string_map.h>
#include <ni/NiNode.h>

struct KeyframeDefinition;

// A loaded mesh and how often it is in use (working name).
class MeshHolder {
public:
    // Loads the file, or the error marker in its place.
    MeshHolder(const char* pcPath);         // 0x004ed6c0
    ~MeshHolder();                          // 0x004edb70

    char* m_pcPath;                         // +0x00: what was loaded
    NiPointer<NiNode> m_spMesh;             // +0x04
    unsigned short m_usReferenceCount;      // +0x08
};

// Loaded meshes and animations, shared by path. The game's messages call it
// the ModelLoader and the ModelList.
class MeshData {
public:
    MeshData();                             // 0x004edd20
    // Lists whatever was never given back in Warnings.txt.
    ~MeshData();                            // 0x004ede40
    NiNode* LoadMesh(const char* pcPath);   // 0x004ee0a0
    // Working names: give back what was loaded.
    bool ReleaseMesh(NiNode* pNode);        // 0x004ee5b0: false if it is not from here
    // Whichever of the two was loaded from pcPath.
    bool ReleasePath(const char* pcPath);   // 0x004ee350
    KeyframeDefinition* LoadKeyframes(const char* pcPath, const char* pcName);   // 0x004ee200
    bool ReleaseKeyframes(KeyframeDefinition* pKeyframes);   // 0x004ee720: false for null
    // Takes them off the list only. SceneObject::LoadMesh shows that it is a
    // function of its own; false if they are not on it.
    bool ForgetKeyframes(const char* pcPath);

    StringMap<MeshHolder*>* m_pMeshes;             // +0x00
    StringMap<KeyframeDefinition*>* m_pKeyframes;  // +0x04: of .kf files
};

#endif // GAME_MESH_DATA_H
