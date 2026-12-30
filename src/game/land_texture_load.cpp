// LandTexture: loading its file and letting go of it.
#include <stdio.h>
#include <game/asset_files.h>
#include <game/node_cast.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/texture_file_map.h>
#include <ni/NiClasses.h>
#include <ni/NiTMapRemove.h>

static inline NiRefObject* AsSourceTexture(NiRefObject* pObject) {
    return ((KindOfObject*)pObject)->IsKindOf(&NiSourceTexture::m_RTTI) ? pObject : 0;
}

bool LandTexture::LoadTexture() {   // 0x004c9900
    TextureFileMap* pTextures = GetTextureFiles();
    if (!pTextures) return false;
    CountedReference spTexture;
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    char* pcFound = g_kThreadSafeStringBuffer.GetSecondary();
    sprintf(pcPath, g_szIconPathFormat, g_szTextures, m_szFilename);
    if (!pTextures->GetAt(pcPath, spTexture) && ResolveAssetPath(pcPath, pcFound)) {
        spTexture = CreateSourceTexture(pcFound, &g_kDefaultTexturePreferences);
        pTextures->SetAt(pcPath, spTexture);
        m_spTexture = spTexture ? AsSourceTexture(spTexture) : 0;
        return true;
    }
    if (!spTexture) {
        spTexture = CreateSourceTexture(pcPath, &g_kDefaultTexturePreferences);
        pTextures->SetAt(pcPath, spTexture);
        m_spTexture = spTexture ? AsSourceTexture(spTexture) : 0;
        return true;
    }
    m_spTexture = spTexture ? AsSourceTexture(spTexture) : 0;
    return false;
}

bool LandTexture::UnloadTexture() {   // 0x004c9ba0
    TextureFileMap* pTextures = GetTextureFiles();
    if (!pTextures) return false;
    CountedReference spTexture;
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    sprintf(pcPath, g_szIconPathFormat, g_szTextures, m_szFilename);
    // The table, this texture and the one here are the only ones that use it.
    if (pTextures->GetAt(pcPath, spTexture) && spTexture->m_uiRefCount == 3) {
        pTextures->RemoveAt(pcPath);
        m_spTexture = 0;
        return true;
    }
    return false;
}
