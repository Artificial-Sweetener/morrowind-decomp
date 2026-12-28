// WorldController: the moving shine of enchanted items.
#include <math.h>
#include <stdio.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/magic.h>
#include <game/magic_instance.h>
#include <game/magic_effect.h>
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_effects.h>
#include <game/string_buffer.h>
#include <game/texture_effect.h>
#include <game/world_controller.h>

int ResolveAssetPath(const char* pcPath, char* pcOut);   // 0x0047a960: working name
extern char g_szTextures[];                      // 0x00775a58

enum { ENCHANTED_ITEM_FRAMES = 32 };

// The frame shown now, 14 per second. Working name.
extern float g_fEnchantedItemFrame;              // 0x007c67e4

void WorldController::AnimateEnchantedItemEffect() {   // 0x00410960
    g_fEnchantedItemFrame = fmod(m_fDeltaTime * 14.0f + g_fEnchantedItemFrame, (double)ENCHANTED_ITEM_FRAMES);
    if (g_fEnchantedItemFrame >= (float)ENCHANTED_ITEM_FRAMES) g_fEnchantedItemFrame = 0.0f;
    if (m_bEnchantedItemEffectCreated) {
        int iFrame = (int)g_fEnchantedItemFrame;
        if (m_pEnchantedItemEffectTextures[iFrame]) {
            m_spEnchantedItemEffect->m_spTexture = m_pEnchantedItemEffectTextures[iFrame];
            m_spEnchantedItemEffect->Update(GetDeltaTime(), true, true);
        }
    }
}

// The alpha is opaque.
static inline unsigned long PackColor(unsigned char ucRed, unsigned char ucGreen, unsigned char ucBlue, int iAlpha = -1) {
    return (((((iAlpha << 8) | ucRed) << 8) | ucGreen) << 8) | ucBlue;
}

static inline void SetGlowColor(NiNode* pNode, MagicEffect* pEffect) {
    int iRed = pEffect->m_iLightingRed;
    int iGreen = pEffect->m_iLightingGreen;
    int iBlue = pEffect->m_iLightingBlue;
    unsigned long uiColor = PackColor(iRed, iGreen, iBlue);
    SetNodeEffectColor(pNode, &uiColor);
}

// Adds the shine in the magic effect's colour, unless the node has it already.
static inline void AddShine(NiNode* pNode, const NiPointer<TextureEffect>& spShine, int iEffectID) {
    DynamicEffectLink* pLink = &((NodeEffects*)pNode)->m_kEffects;
    if (!pLink) return;
    if (!FindEffect(pLink, spShine)) {
        ((NodeEffects*)pNode)->AttachEffect(spShine);
        NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
        SetGlowColor(pNode, pData->GetMagicEffect(iEffectID));
    }
}

void WorldController::ApplyEffectTexture(NiNode* pNode, int iEffectID) {   // 0x00410a70
    AddShine(pNode, m_spEnchantedItemEffect, iEffectID);
}

void WorldController::AddEnchantmentGlow(NiNode* pNode, Enchantment* pEnchantment) {   // 0x00410b00
    int iEffectID = pEnchantment->m_akEffects[0].m_sEffectID;
    AddShine(pNode, m_spEnchantedItemEffect, iEffectID);
}

void WorldController::ApplySourceTexture(NiNode* pNode, MagicSourceInstance* pSource) {   // 0x00410b90
    int iEffectID = pSource->m_kSourceCombo.GetSourceEffects()[0].m_sEffectID;
    AddShine(pNode, m_spEnchantedItemEffect, iEffectID);
}

void WorldController::LoadEnchantedItemEffect() {   // 0x00410c60
    char* pcFound = new char[260];
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    TextureEffect* pEffect = new TextureEffect;
    pEffect->m_iFilter = TextureEffect::FILTER_BILERP;
    pEffect->m_iClamp = TextureEffect::WRAP_S_WRAP_T;
    pEffect->m_iTextureType = TextureEffect::ENVIRONMENT_MAP;
    pEffect->m_iCoordGen = TextureEffect::SPHERE_MAP;
    pEffect->UpdateProjection();
    pEffect->SetName("Enchanted Item Effect");
    m_spEnchantedItemEffect = pEffect;
    m_pEnchantedItemEffectTextures = new NiPointer<SourceTexture>[ENCHANTED_ITEM_FRAMES];
    for (int i = 0; i < ENCHANTED_ITEM_FRAMES; i++) {
        m_pEnchantedItemEffectTextures[i] = 0;
        sprintf(pcPath, "%s\\magicitem\\CAUST%02d.TGA", g_szTextures, i);
        if (ResolveAssetPath(pcPath, pcFound)) {
            m_pEnchantedItemEffectTextures[i] = CreateSourceTexture(pcFound, &g_kDefaultTexturePreferences);
        } else {
            ReportWarning("Magic effect texture \"%s\" not found.\r\n", pcPath);
        }
    }
    if (m_pEnchantedItemEffectTextures[0]) {
        m_spEnchantedItemEffect->m_spTexture = m_pEnchantedItemEffectTextures[0];
    }
    delete[] pcFound;
    m_bEnchantedItemEffectCreated = true;
}
