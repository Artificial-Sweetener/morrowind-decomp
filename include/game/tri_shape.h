// A triangle mesh made by the game; include/ni declares no constructor for
// NiTriShape yet. Working name.
#ifndef GAME_TRI_SHAPE_H
#define GAME_TRI_SHAPE_H

#include <mw/common.h>
#include <ni/NiAVObject.h>
#include <ni/NiPoint3.h>

struct PackedColor;
struct TexturePoint;

// The arrays of a mesh, which several shapes may share (NiTriShapeData).
class TriShapeData : public NiRefObject {
public:
    // Takes over the arrays, as TriShape does.
    TriShapeData(unsigned short usVertices, NiPoint3* pVertices, NiPoint3* pNormals, PackedColor* pColors, TexturePoint* pTexture,
                 unsigned short usTriangles, unsigned short* pusTriangles, int iUnknown);   // 0x006e4690

    char m_pad08[0x48 - 8];
};
MW_ASSERT_SIZE(TriShapeData, 0x48);

class TriShape : public NiAVObject {
public:
    TriShape(TriShapeData* pData);   // 0x006e4e80
    // Takes over the arrays, which have to come from new. Any but the vertices
    // and triangles may be null.
    TriShape(unsigned short usVertices, NiPoint3* pVertices, NiPoint3* pNormals, PackedColor* pColors, TexturePoint* pTexture,
             unsigned short usTriangles, unsigned short* pusTriangles, int iUnknown);   // 0x006e4dd0

    char m_pad90[0xAC - 0x90];
};
MW_ASSERT_SIZE(TriShape, 0xAC);

#endif // GAME_TRI_SHAPE_H
