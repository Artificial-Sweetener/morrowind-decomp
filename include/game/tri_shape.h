// A triangle mesh made by the game; include/ni declares no constructor for
// NiTriShape yet. Working name.
#ifndef GAME_TRI_SHAPE_H
#define GAME_TRI_SHAPE_H

#include <mw/common.h>
#include <ni/NiAVObject.h>
#include <ni/NiPoint3.h>
#include <game/world_bound.h>

struct PackedColor;
struct TexturePoint;

// The arrays of a mesh, which several shapes may share (NiTriShapeData).
class TriShapeData : public NiRefObject {
public:
    // Takes over the arrays, as TriShape does.
    TriShapeData(unsigned short usVertices, NiPoint3* pVertices, NiPoint3* pNormals, PackedColor* pColors, TexturePoint* pTexture,
                 unsigned short usTriangles, unsigned short* pusTriangles, int iUnknown);   // 0x006e4690

    virtual const NiRTTI* GetRTTI() const;                     // 0x04
    virtual NiObject* CreateClone();                           // 0x08
    virtual void LoadBinary(void* pStream);                    // 0x0C
    virtual void LinkObject(void* pStream);                    // 0x10
    virtual bool RegisterStreamables(void* pStream);           // 0x14
    virtual void SaveBinary(void* pStream);                    // 0x18
    virtual bool IsEqual(NiObject* pObject);                    // 0x1C
    virtual void AddViewerStrings(void* pStrings);             // 0x20
    virtual void ProcessClone(void* pCloningProcess);          // 0x24
    virtual void VirtualSlot28();                             // 0x28
    virtual void SetActiveVertexCount(unsigned short usVertices);   // 0x2C
    virtual unsigned short GetActiveVertexCount() const;            // 0x30
    virtual void VirtualSlot34();                             // 0x34
    virtual void SetActiveTriangleCount(unsigned short usTriangles); // 0x38
    virtual unsigned short GetActiveTriangleCount() const;           // 0x3C
    virtual void VirtualSlot40();                             // 0x40
    virtual unsigned short* GetIndices();                     // 0x44: working name

    // Gives every vertex a colour of its own if there are none yet. Working name.
    void CreateColors(bool bUnknown);          // 0x006ef420
    // Tells the renderer that the arrays have changed; 0 is never used.
    void MarkChanged() {
        m_usRevision++;
        if (m_usRevision == 0) m_usRevision = 1;
    }

    unsigned short m_usVertices;               // +0x08
    char m_pad0A[2];
    WorldBound m_kBound;                        // +0x0C: in the mesh's local coordinates
    NiPoint3* m_pVertices;                     // +0x1C
    NiPoint3* m_pNormals;                      // +0x20
    PackedColor* m_pColors;                    // +0x24
    char m_pad28[0x30 - 0x28];
    unsigned short m_usRevision;               // +0x30: working name
    char m_pad32[0x48 - 0x32];
};
MW_ASSERT_OFFSET(TriShapeData, m_kBound, 0x0C);
MW_ASSERT_SIZE(TriShapeData, 0x48);

// The strip lengths in a NiTriStripsData object.
class TriStripsData : public NiRefObject {
public:
    char m_pad08[0x38 - 0x08];
    unsigned short m_usStrips;                 // +0x38
    unsigned short* m_pusStripLengths;         // +0x3C
};
MW_ASSERT_OFFSET(TriStripsData, m_pusStripLengths, 0x3C);

class TriShape : public NiAVObject {
public:
    TriShape(TriShapeData* pData);   // 0x006e4e80
    // Takes over the arrays, which have to come from new. Any but the vertices
    // and triangles may be null.
    TriShape(unsigned short usVertices, NiPoint3* pVertices, NiPoint3* pNormals, PackedColor* pColors, TexturePoint* pTexture,
             unsigned short usTriangles, unsigned short* pusTriangles, int iUnknown);   // 0x006e4dd0

    char m_pad90[0x98 - 0x90];
    TriShapeData* m_pData;                     // +0x98
    char m_pad9C[0xAC - 0x9C];
};
MW_ASSERT_SIZE(TriShape, 0xAC);

#endif // GAME_TRI_SHAPE_H
