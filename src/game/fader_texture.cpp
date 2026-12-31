#include <game/asset_files.h>
#include <game/debug.h>
#include <game/fader.h>
#include <game/node_properties.h>
#include <game/pointer_assign.h>
#include <game/render_properties.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <stdio.h>

// Sharing the lookup gives VC6 the original calls when it inlines both operations.
static inline TextureMap* EnsureBaseMap(TexturingProperty* pTexturing) {
    TextureMap* pMap = pTexturing->GetMaps().m_ppMaps[TexturingProperty::MAP_BASE];
    if (!pMap) {
        pMap = new TextureMap;
        pTexturing->GetMaps().SetAt(TexturingProperty::MAP_BASE, pMap);
    }
    return pMap;
}

static inline void SetBaseTexture(TexturingProperty* pTexturing, Texture* pTexture) {
    TextureMap* pMap = EnsureBaseMap(pTexturing);
    (ObjectPointer&)pMap->m_spTexture = pTexture;
}

static inline void SetBaseFilterMode(TexturingProperty* pTexturing, TextureMap::FilterMode eMode) {
    EnsureBaseMap(pTexturing)->m_eFilterMode = eMode;
}

void Fader::SetTexture(const char* pcPath) {
    char acFound[260];
    if (ResolveAssetPath(pcPath, acFound)) {
        TextureFormatPreferences kPreferences = {1, 0, 0};
        Texture* pTexture = CreateSourceTexture(acFound, &kPreferences);
        if (pTexture) {
            TexturingProperty* pTexturing = new TexturingProperty;
            SetBaseTexture(pTexturing, pTexture);
            SetBaseFilterMode(pTexturing, TextureMap::FILTER_BILINEAR);
            NiAVObject* pGeometry = m_spGeometry;
            NODE_PROPERTIES(pGeometry)->m_kProperties.Add(pTexturing);
        }
    } else {
        sprintf(g_kThreadSafeStringBuffer.GetSecondary(), "Unable to load texture file %s", pcPath);
        ReportWarning(g_kThreadSafeStringBuffer.GetSecondary());
    }
}
