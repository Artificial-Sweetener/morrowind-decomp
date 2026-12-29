// LandTexture: the properties that show it.
#include <game/land_texture.h>
#include <game/texture_decals.h>

// render_properties.h does not declare this constructor yet.
class LandTextureMap : public TextureMap {
public:
    LandTextureMap(NiRefObject* pTexture, unsigned int uiTextureCoords, ClampMode eClampMode, FilterMode eFilterMode);   // 0x004ceec0
};

static inline TexturingProperty* AsTexturing(NiRefObject* pProperty) { return (TexturingProperty*)pProperty; }

NiPointer<NiProperty> LandTexture::GetProperty(LandTexture* pBlended) {   // 0x004c9d50
    for (IteratedList::Node* pNode = m_pUsers->GetFirst(); pNode; pNode = m_pUsers->GetNext()) {
        LandTextureUser* pUser = (LandTextureUser*)pNode->m_pData;
        if (pUser->m_pBlended == pBlended) return (NiProperty*)(NiRefObject*)pUser->m_spProperty;
    }
    LandTextureUser* pUser = new LandTextureUser;
    m_pUsers->AddTail(pUser);
    pUser->m_pBlended = pBlended;
    pUser->m_spProperty = new TexturingProperty;
    AsTexturing(pUser->m_spProperty)->m_eApplyMode = TexturingProperty::APPLY_MODULATE;
    LoadTexture();
    SetBaseMap(AsTexturing(pUser->m_spProperty), new LandTextureMap(m_spTexture, 0, TextureMap::CLAMP_WRAP_S_WRAP_T, TextureMap::FILTER_BILINEAR_MIP_NEAREST));
    if (pBlended) {
        pBlended->LoadTexture();
        ((DecalProperty*)(NiRefObject*)pUser->m_spProperty)->SetDecalMap(0, new LandTextureMap(pBlended->m_spTexture, 0, TextureMap::CLAMP_WRAP_S_WRAP_T, TextureMap::FILTER_BILINEAR_MIP_NEAREST));
    }
    return (NiProperty*)(NiRefObject*)pUser->m_spProperty;
}
