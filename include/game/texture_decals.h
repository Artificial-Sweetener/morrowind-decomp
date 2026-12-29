// The decal textures of a TexturingProperty: the maps from number 6 on, for
// which its array grows as needed. render_properties.h does not declare this
// part yet. Working names.
#ifndef GAME_TEXTURE_DECALS_H
#define GAME_TEXTURE_DECALS_H

#include <game/render_properties.h>

enum { FIRST_DECAL_MAP = 6 };

struct GrowingMapArray : public TextureMapArray {
    unsigned int GetSize() { return m_uiSize; }
    void SetSize(unsigned int uiSize);                                        // 0x0047c5a0
    void SetAtGrow(unsigned int uiIndex, TextureMap* const& rpMap);           // 0x004cf0b0

    // The same as SetAtGrow, for callers that have its code in them.
    void GrowAndSetAt(unsigned int uiIndex, TextureMap* const& rpMap) {
        if (uiIndex >= m_uiMaxSize) SetSize(uiIndex + m_uiGrowBy);
        SetAt(uiIndex, rpMap);
    }

    unsigned int m_uiGrowBy;           // +0x14
};

// Cast a TexturingProperty to this.
struct DecalProperty : public FlagProperty {
    // The map that was there goes.
    void SetDecalMap(unsigned int uiDecal, TextureMap* pMap) {
        unsigned int uiMap = FIRST_DECAL_MAP + uiDecal;
        if (uiMap < m_kMaps.GetSize()) {
            TextureMap* pOld = m_kMaps.m_ppMaps[uiMap];
            if (pMap) {
                if (!pOld) m_uiDecalCount++;
            } else if (pOld) {
                m_uiDecalCount--;
            }
            m_kMaps.SetAt(uiMap, pMap);
            delete pOld;
        } else {
            m_kMaps.GrowAndSetAt(uiMap, pMap);
            if (pMap) m_uiDecalCount++;
        }
    }

    void RemoveDecalMap(unsigned int uiDecal) {
        TextureMap* pNone = 0;
        unsigned int uiMap = FIRST_DECAL_MAP + uiDecal;
        if (uiMap < m_kMaps.GetSize()) {
            TextureMap* pOld = m_kMaps.m_ppMaps[uiMap];
            if (pOld) m_uiDecalCount--;
            m_kMaps.SetAt(uiMap, pNone);
            delete pOld;
        } else {
            m_kMaps.SetAtGrow(uiMap, pNone);
            if (pNone) m_uiDecalCount++;
        }
    }

    TexturingProperty::ApplyMode m_eApplyMode;   // +0x18
    GrowingMapArray m_kMaps;           // +0x1C
    unsigned int m_uiDecalCount;       // +0x34
};
MW_ASSERT_SIZE(DecalProperty, 0x38);

// Takes the place of the base map, which goes. Unlike SetBaseTexture this does
// not keep the settings of the old one.
static inline void SetBaseMap(TexturingProperty* pProperty, TextureMap* pMap) {
    TextureMap* pOld = pProperty->GetMaps().m_ppMaps[TexturingProperty::MAP_BASE];
    if (pMap != pOld) {
        delete pOld;
        pProperty->GetMaps().SetAt(TexturingProperty::MAP_BASE, pMap);
    }
}

#endif // GAME_TEXTURE_DECALS_H
