// The shadow manager (working name; MWSE does not cover it): the shadows
// it keeps and whether they are drawn in real time.
#ifndef GAME_SHADOW_MANAGER_H
#define GAME_SHADOW_MANAGER_H

#include <game/iterated_list.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

class NiCamera;

class TriShape;

// The volume that the shadow of one mesh fills. Working names.
class ShadowVolume {
public:
    ShadowVolume(NiNode* pNode, NiAVObject* pSource, NiNode* pParent, int iUnknown);   // 0x00436170
    ~ShadowVolume();                    // 0x00436220
    void SetSource(NiAVObject* pSource, NiNode* pParent, TriShape* pShape, int iUnknown);   // 0x00436310
    // Forgets the source and the meshes made from it; bKeep leaves the
    // buffers to their other owner.
    void Reset(bool bKeep);             // 0x00436500
    void CreateMesh(int iUnknown);      // 0x00436de0
    void FillMesh(int iUnknown);        // 0x00436f80

    bool m_bMirrored;                   // +0x00: the source is in a BSMirroredNode
    NiNode* m_pParent;                  // +0x04: of m_pShape
    NiPointer<NiAVObject> m_spSource;   // +0x08: what casts the shadow
    NiNode* m_pNode;                    // +0x0C: the part of the model the source belongs to
    bool m_bTriangleStrips;             // +0x10
    char m_pad11[3];
    NiPoint3 m_kLightDirection;          // +0x14: direction for extruding the volume
    int m_iUnknown20;                   // +0x20
    bool m_bMarked;                     // +0x24: found in the model by the last update
    char m_pad25[3];
    unsigned int m_uiSilhouetteEdges;   // +0x28
    TriShape* m_pShape;                 // +0x2C
    short m_sUnknown30;                 // +0x30
    NiPoint3* m_pSourceVertices;        // +0x34
    unsigned short m_usTriangles;       // +0x38: of the source
    unsigned short* m_pusSourceIndices; // +0x3C
    unsigned short* m_pusSilhouetteEdges; // +0x40: pairs of source vertex indices
    bool m_bOwnsBuffers;                // +0x44: m_pSourceVertices and m_pcUnknown48
    char* m_pcUnknown48;                // +0x48
    IteratedList* m_pUnknown4C;         // +0x4C
    unsigned char* m_pucFacingTriangles; // +0x50: which source faces close the volume
    NiPointer<NiNode> m_spOldParent;    // +0x54: where the part was before the shadows took it
};
MW_ASSERT_OFFSET(ShadowVolume, m_kLightDirection, 0x14);
MW_ASSERT_OFFSET(ShadowVolume, m_uiSilhouetteEdges, 0x28);
MW_ASSERT_OFFSET(ShadowVolume, m_usTriangles, 0x38);
MW_ASSERT_OFFSET(ShadowVolume, m_pucFacingTriangles, 0x50);
MW_ASSERT_SIZE(ShadowVolume, 0x58);

// The shadow of one model: a volume for each of its meshes. Working names.
class ShadowEntry {
public:
    ~ShadowEntry();                                // 0x00438370
    NiPointer<NiNode> GetCaster();                 // 0x00439790 (folded)
    // The parts of the model that have volumes, one after another; null after
    // the last one.
    NiNode* NextNode(bool bRestart);               // 0x00438f40
    void MarkVolumes(bool bMarked);                // 0x00438ed0
    IteratedList::Node* FindVolume(ShadowVolume* pVolume);   // 0x00438f00
    // Makes volumes for new meshes below pNode and removes those of meshes
    // that are gone.
    void UpdateNode(NiNode* pNode);                // 0x00438df0
    // Null for pParent is m_pRoot, and null for pPart is pNode. Unless bUpdate
    // is set, a part that has volumes is only marked.
    void AddVolumes(NiNode* pNode, NiNode* pParent, NiNode* pPart, bool bUpdate);   // 0x004384d0
    void AddVolume(NiAVObject* pSource, NiNode* pParent, NiNode* pPart);            // 0x00438670
    NiNode* GetRoot() { return m_pRoot; }
    IteratedList::Node* FindVolumeOf(NiAVObject* pSource) {
        for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
            ShadowVolume* pVolume = (ShadowVolume*)p->m_pData;
            if (pVolume && pVolume->m_spSource == pSource) return p;
        }
        return 0;
    }
    ShadowVolume* FindVolumeAt(NiNode* pNode) {
        for (IteratedList::Node* p = m_pVolumes->GetFirst(); p; p = m_pVolumes->GetNext()) {
            if (((ShadowVolume*)p->m_pData)->m_pNode == pNode) return (ShadowVolume*)p->m_pData;
        }
        return 0;
    }
    void RemoveVolume(ShadowVolume* pVolume) {
        IteratedList::Node* pNode = FindVolume(pVolume);
        ShadowVolume* pFound = (ShadowVolume*)pNode->m_pData;
        if (pFound) delete pFound;
        m_pVolumes->RemoveNode(pNode);
    }

    IteratedList::Node* m_pNextNode;   // +0x00: where NextNode goes on
    int m_iUnknown04;                  // +0x04
    IteratedList* m_pVolumes;          // +0x08: ShadowVolume*
    NiPointer<NiNode> m_spCaster;      // +0x0C
    NiNode* m_pRoot;                   // +0x10: of the volumes' meshes
    bool m_bEnabled;                   // +0x14
    char m_pad15[0x1C - 0x15];
    NiPointer<NiNode> m_spUnknown1C;   // +0x1C
    char m_pad20;
    bool m_bMarked;                    // +0x21
};
MW_ASSERT_OFFSET(ShadowEntry, m_bEnabled, 0x14);
MW_ASSERT_OFFSET(ShadowEntry, m_bMarked, 0x21);

class ShadowManager {
public:
    ShadowManager();                         // 0x00434020
    ~ShadowManager();                        // 0x00434190
    // Makes the nodes that the shadows are drawn from. Working name.
    void Initialize(NiNode* pSceneRoot, NiCamera* pCamera, NiNode* pWorldRoot);   // 0x00434260
    // Makes the shadows of a scene node again after its shapes changed. Working name.
    bool UsesRealtimeShadows() const { return m_bUseRealtimeShadows; }
    void UpdateCaster(NiNode* pCaster);      // 0x00434fe0
    ShadowEntry* Find(NiNode* pCaster);      // 0x00435020
    // Null removes all shadows. Working name.
    void Remove(NiNode* pCaster);            // 0x00434f60
    // Hides the shapes of a model that only cast a shadow. False if there are
    // none. Working name.
    bool HideShadowShapes(NiNode* pNode);    // 0x004356b0
    NiPointer<NiAVObject> GetWeaponShadow(int iWeaponType);   // 0x00439760
    NiPointer<NiAVObject> GetShieldShadow();                  // 0x00473910
    NiPointer<NiAVObject> GetLightShadow();                   // 0x00473c60
    // Clears the marks of all shadows and of what they hold. Working name.
    void Unmark();                           // 0x004350a0
    // Working name, as are its arguments.
    void UpdateShadows(int iUnknown1, void* pSkyLight, int iUnknown2);   // 0x00435de0
    // Unmarks the shadows and brings them up to date every few frames. Working name.
    void Update();                           // 0x00435110
    void SetUseRealtimeShadows(bool bUse);   // 0x004360f0
    // Makes a hidden quad, for darkening what a shadow falls on. Working name.
    NiNode* CreateOverlay();                 // 0x004357a0

    bool m_bUnknown00;                 // +0x00: volumes come from the meshes themselves, not from shapes made for it
    IteratedList* m_pShadows;          // +0x04: ShadowEntry*
    int m_iUnknown08;                  // +0x08
    bool m_bUseRealtimeShadows;        // +0x0C
    char m_pad0D[0x10 - 0x0D];
    int m_iUnknown10;                  // +0x10
    short m_sUnknown14;                // +0x14: set from the shadows slider
    char m_pad16[0x1A - 0x16];
    unsigned short m_usFrames;         // +0x1A: since the last update
    unsigned short m_usUpdateFrames;   // +0x1C: how many to wait for
    char m_pad1E[0x20 - 0x1E];
    // Shapes that cast the shadow of a model that has none of its own.
    NiPointer<NiAVObject> m_aspWeaponShadows[14];   // +0x20: by weapon type
    NiPointer<NiAVObject> m_spShieldShadow;         // +0x58
    NiPointer<NiAVObject> m_spLightShadow;          // +0x5C
    char m_pad60[4];
    NiNode* m_pOverlayRoot;            // +0x64: working name
    NiNode* m_pUnknown68;              // +0x68: gets the parts that have a shadow
    bool m_bRefresh;                   // +0x6C: look for casters at the next update; working name
};
MW_ASSERT_OFFSET(ShadowManager, m_bUseRealtimeShadows, 0x0C);
MW_ASSERT_OFFSET(ShadowManager, m_spShieldShadow, 0x58);
MW_ASSERT_OFFSET(ShadowManager, m_pOverlayRoot, 0x64);
MW_ASSERT_OFFSET(ShadowManager, m_bRefresh, 0x6C);

#endif // GAME_SHADOW_MANAGER_H
