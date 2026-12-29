// NiScreenPolygon: a flat picture drawn over what a camera shows, and the
// camera's side of it. include/ni does not declare these yet.
#ifndef GAME_SCREEN_POLYGON_H
#define GAME_SCREEN_POLYGON_H

#include <game/property_state.h>
#include <game/util.h>
#include <ni/NiCamera.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

// Texture coordinates.
struct TexturePoint {
    void Set(float fU, float fV) {
        m_fU = fU;
        m_fV = fV;
    }

    float m_fU;
    float m_fV;
};

// A colour in four bytes, given as parts of 1 (NiPackedColor).
struct PackedColor {
    PackedColor(float fRed = 0.0f, float fGreen = 0.0f, float fBlue = 0.0f, float fAlpha = 0.0f) {   // 0x00405760 out of line
        unsigned int uiAlpha = FloatToInt(fAlpha * 255.0f);
        unsigned int uiRed = FloatToInt(fRed * 255.0f);
        unsigned int uiGreen = FloatToInt(fGreen * 255.0f);
        unsigned int uiBlue = FloatToInt(fBlue * 255.0f);
        m_uiColor = (((((uiAlpha << 8) | uiRed) << 8) | uiGreen) << 8) | uiBlue;
    }

    PackedColor(const PackedColor& kColor) { m_uiColor = kColor.m_uiColor; }   // 0x00411b00 out of line (folded)

    unsigned char GetAlpha() const { return (unsigned char)(m_uiColor >> 24); }
    unsigned char GetRed() const { return (unsigned char)(m_uiColor >> 16); }
    unsigned char GetGreen() const { return (unsigned char)(m_uiColor >> 8); }
    unsigned char GetBlue() const { return (unsigned char)m_uiColor; }
    // Working names.
    void SetRed(unsigned char ucRed);                      // 0x006ecff0
    void SetGreen(unsigned int uiGreen);                   // 0x006ed020
    void SetBlue(unsigned int uiBlue);                     // 0x006ed040
    void SetAlpha(unsigned int uiAlpha);                   // 0x006ed070

    PackedColor& operator=(const PackedColor& kColor) {
        m_uiColor = kColor.m_uiColor;
        return *this;
    }

    static const PackedColor BLACK;                        // 0x007de814: working name

    unsigned int m_uiColor;
};

class ScreenPolygon : public NiRefObject {
public:
    // Copies the arrays. Positions are parts of the screen.
    ScreenPolygon(unsigned short usVertices, const NiPoint3* pVertices, const TexturePoint* pTexture,
                  const PackedColor* pColors);             // 0x006cb320

    PropertyState* GetPropertyState() { return m_spPropertyState; }
    void SetProperty(NiProperty* pProperty) { GetPropertyState()->SetProperty(pProperty); }

    NiPointer<PropertyState> m_spPropertyState;            // +0x08
    unsigned short m_usVertices;                           // +0x0C
    NiPoint3* m_pVertices;                                 // +0x10
    TexturePoint* m_pTexture;                              // +0x14
    PackedColor* m_pColors;                                // +0x18
};
MW_ASSERT_SIZE(ScreenPolygon, 0x1C);

// NiTArray's smart pointers, with the array's own assignment.
struct ScreenPolygonPointer : public NiPointer<ScreenPolygon> {
    ScreenPolygonPointer(ScreenPolygon* pPolygon = 0) : NiPointer<ScreenPolygon>(pPolygon) {}
    ScreenPolygonPointer& operator=(const NiPointer<ScreenPolygon>& spOther);   // 0x00490bf0 (folded)
};

static inline bool operator==(const NiPointer<ScreenPolygon>& spLeft, const NiPointer<ScreenPolygon>& spRight) {
    return spLeft.m_pObject == spRight.m_pObject;
}

struct ScreenPolygonArray {
    int SetAtGrow(unsigned int uiIndex, const NiPointer<ScreenPolygon>& spPolygon);   // 0x00459e00 (folded)

    void* m_pVTable;                                       // +0x00
    ScreenPolygonPointer* m_pspPolygons;                   // +0x04
    unsigned int m_uiMaxSize;                              // +0x08
    unsigned int m_uiSize;                                 // +0x0C
    unsigned int m_uiCount;                                // +0x10
};

// The part of the screen a camera draws to, from 0 to 1 (NetImmerse's NiRect).
struct ViewPort {
    float m_fLeft, m_fRight, m_fTop, m_fBottom;
};

// Cast an NiCamera to this.
class DrawingCamera {
public:
    enum { CLEAR_ALL = 7 };                                // back buffer, z-buffer and stencil

    const NiFrustum& GetViewFrustum() const { return m_kViewFrustum; }
    // Keeps the near plane from being too close, by itself and for the far one.
    void SetViewFrustum(const NiFrustum& kFrustum) {       // 0x00404ce0 out of line
        float fNear = kFrustum.m_fNear;
        float fMinimum = kFrustum.m_fFar / ms_fMaxFarNearRatio;
        if (fNear < fMinimum) fNear = fMinimum;
        if (fNear < ms_fMinNearPlane) fNear = ms_fMinNearPlane;
        m_kViewFrustum.m_fLeft = kFrustum.m_fLeft;
        m_kViewFrustum.m_fRight = kFrustum.m_fRight;
        m_kViewFrustum.m_fTop = kFrustum.m_fTop;
        m_kViewFrustum.m_fBottom = kFrustum.m_fBottom;
        m_kViewFrustum.m_fNear = fNear;
        m_kViewFrustum.m_fFar = kFrustum.m_fFar;
    }

    void Clear(int iMode);                                 // 0x006cc780
    void Click(bool bUnknown);                             // 0x006cc7b0: draws the scene (NiCamera::Click)

    // The camera takes a counted reference before looking for a free slot.
    void AddScreenPolygon(ScreenPolygon* pPolygon) {
        NiPointer<ScreenPolygon> spPolygon(pPolygon);
        ScreenPolygonArray* pList = &m_kScreenPolygons;
        if (spPolygon == NiPointer<ScreenPolygon>(0)) return;
        for (unsigned int i = 0; i < pList->m_uiSize; i++) {
            if (pList->m_pspPolygons[i] == NiPointer<ScreenPolygon>(0)) {
                pList->m_pspPolygons[i] = spPolygon;
                pList->m_uiCount++;
                return;
            }
        }
        pList->SetAtGrow(pList->m_uiSize, spPolygon);
    }

    void RemoveScreenPolygon(ScreenPolygon* pPolygon);     // 0x006cdbe0

    static float ms_fMinNearPlane;                         // 0x007c47f8
    static float ms_fMaxFarNearRatio;                      // 0x007c47fc

    char m_pad000[0x100];
    NiFrustum m_kViewFrustum;                              // +0x100
    ViewPort m_kViewPort;                                  // +0x118
    NiPointer<NiNode> m_spScene;                           // +0x128: what Click draws
    ScreenPolygonArray m_kScreenPolygons;                  // +0x12C
};

#endif // GAME_SCREEN_POLYGON_H
