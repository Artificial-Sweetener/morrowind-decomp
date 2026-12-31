// Install a solid color texture on the affected scene node properties.
#include <string.h>
#include <game/node_effects.h>
#include <game/source_texture.h>
#include <ni/NiNode.h>
#include <ni/NiTMapPointer.h>

typedef NiTMapBase<void*, void*> GlowPropertyMap;

template <>
inline NiTMapBase<void*, void*>::NiTMapBase(unsigned int uiHashSize) {
    m_uiHashSize = uiHashSize;
    m_uiCount = 0;
    m_ppkHashTable = new Item*[m_uiHashSize];
    memset(m_ppkHashTable, 0, m_uiHashSize * sizeof(Item*));
}

void ApplyNodeGlowTexture(NiNode* pNode, SourceTexture* pTexture, GlowPropertyMap* pCopies);   // 0x0047bce0
extern bool g_bPreloadTextures;
extern bool g_bDestroyTexturePixels;

bool SetNodeEffectColor(NiNode* pNode, const unsigned long* puiColor) {   // 0x0047bf50
    bool bChanged = false;
    if (pNode) {
        NiPointer<PixelData> spPixels = new PixelData(8, 8, PixelFormat(5), 1);
        if (spPixels) {
            unsigned long* pPixels = (unsigned long*)(spPixels->m_pucPixels + spPixels->m_puiOffsets[0]);
            if (pPixels) {
                // The offset after the last mipmap gives the total buffer size.
                unsigned int uiCount = spPixels->m_puiOffsets[spPixels->m_iUnknown3C] / sizeof(unsigned long);
                while (uiCount--) {
                    unsigned long uiColor = *puiColor;
                    *pPixels++ = uiColor;
                }

                bool bOldPreload = g_bPreloadTextures;
                bool bOldDestroy = g_bDestroyTexturePixels;
                g_bPreloadTextures = true;
                g_bDestroyTexturePixels = false;
                NiPointer<NiSourceTexture> spTexture = (NiSourceTexture*)CreateSourceTexture(spPixels, &g_kDefaultTexturePreferences);
                g_bPreloadTextures = bOldPreload;
                g_bDestroyTexturePixels = bOldDestroy;

                if (spTexture) {
                    GlowPropertyMap kCopies(37);
                    spTexture->m_bStatic = false;
                    ApplyNodeGlowTexture(pNode, spTexture, &kCopies);
                    if (kCopies.m_uiCount) {
                        pNode->UpdateProperties();
                        bChanged = true;
                    }
                }
            }
        }
    }
    return bChanged;
}
