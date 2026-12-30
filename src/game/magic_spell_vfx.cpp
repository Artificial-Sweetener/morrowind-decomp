// PlaySpellVFX: the visual effect of a magic effect.
#include <stdio.h>
#include <string.h>
#include <game/bounding_volume.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/render_properties.h>
#include <game/spell_effects.h>
#include <game/static.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>

int ResolveAssetPath(const char* pcPath, char* pcFound);           // 0x0047a960
void NiSetAnimationNodesFlag10(NiAVObject* pObject, bool bSet);    // 0x006f21d0

// A DataHandler method that data_handler.h leaves out: with one more name in that
// header VC6 allocates registers differently in BodyPart::CreateNode (0x004a1760).
class SourceTextureLoader {
public:
    // The texture of a file, shared with whoever else uses it. Working name.
    Texture* LoadSourceTexture(const char* pcPath);   // 0x0048db60
};

// The size that the models of the effects are made for: a person's.
#define VFX_MODEL_WIDTH_SCALE 0.015625f     // 1 / 64
#define VFX_MODEL_HEIGHT_SCALE 0.0078125f   // 1 / 128
#define VFX_MODEL_HEIGHT 128.0f

static const float EPSILON = 0.001f;

static inline bool IsAboutZero(float f) {
    if (f > 0.0f) return f < EPSILON;
    return -f < EPSILON;
}

static inline const char* GetMagicEffectName(int iEffectID) {
    return (const char*)g_pWorldController->GetGameSettingValue(g_aiMagicEffectNameSettings[iEffectID]);
}

static inline unsigned int GetSerial(MagicSourceInstance* pSource) {
    return pSource->m_uiSerialNumber;
}

// Replaces a size of about zero with 1, and says so.
static inline void CheckScale(float& fSize, int iEffectID) {
    if (IsAboutZero(fSize)) {
        fSize = 1.0f;
        ReportWarning("Scale parameters for Magic Effect %s are bad.\n", GetMagicEffectName(iEffectID));
    }
}

// Gives the node's model another picture.
static inline void SetNodeTexture(NiNode* pNode, const char* pcPath) {
    TexturingProperty* pTexturing = (TexturingProperty*)(NiProperty*)pNode->GetProperty(PROPERTY_TEXTURING);
    if (pTexturing) {
        Texture* pTexture = ((SourceTextureLoader*)g_pDataHandler)->LoadSourceTexture(pcPath);
        if (pTexture) {
            pTexturing->SetBaseTexture(pTexture);
            pNode->UpdateProperties();
        }
    }
}

static inline bool IsPlayer(Reference* pReference) {
    return pReference && pReference->GetAttachedMobileObject() == g_pWorldController->GetMobilePlayer();
}

VisualEffect* PlaySpellVFX(MagicSourceInstance* pSource, float fScale, Vector3 kPosition, Reference* pReference,
                           NiAVObject* pObject, Static* pVFX, int iEffectIndex, bool bEndless) {   // 0x00515d60
    int iEffectID = pSource->m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    NiPointer<NiNode> spClone = 0;
    VisualEffect* pEffect;
    float fSize;
    if (pReference) {
        float fReferenceScale = (NODE_TRANSFORM(pReference->m_spSceneNode)->m_fLocalScale);
        float fOffset = 0.0f;
        float fModelScale;
        if (pReference->m_pBaseObject->m_kObjectType.Get() != OBJECT_TYPE_NPC && !pReference->GetAttachedBodyPartManager()) {
            NiPoint3 kExtents;
            NiBoundingVolume* pVolume = ((NodeCollision*)(NiNode*)pReference->m_spSceneNode)->m_pModelVolume;
            if (pVolume && pVolume->GetType() == 1) {
                NiBoxBV* pBox = (NiBoxBV*)pVolume;
                kExtents.x = pBox->m_afExtents[0];
                kExtents.y = pBox->m_afExtents[1];
                kExtents.z = pBox->m_afExtents[2];
            } else {
                NiPoint3 kMax;
                NiPoint3 kMin;
                pReference->m_pBaseObject->GetBoundingBoxMax(&kMax);
                pReference->m_pBaseObject->GetBoundingBoxMin(&kMin);
                kExtents = NiPoint3(kMax.x - kMin.x, kMax.y - kMin.y, kMax.z - kMin.z);
            }
            float fWidth = (kExtents.x > kExtents.y ? kExtents.x : kExtents.y) * VFX_MODEL_WIDTH_SCALE;
            float fHeight = kExtents.z * VFX_MODEL_HEIGHT_SCALE;
            float fFit = fWidth > fHeight ? fWidth : fHeight;
            fModelScale = fReferenceScale;
            fModelScale *= fFit;
            spClone = pVFX->CloneNewModelWithBodyParts(0);
            NiPoint3 kModelMax;
            NiPoint3 kModelMin;
            pVFX->GetBoundingBoxMax(&kModelMax);
            pVFX->GetBoundingBoxMin(&kModelMin);
            if (VFX_MODEL_HEIGHT > kExtents.z) {
                fOffset = (kExtents.z - VFX_MODEL_HEIGHT) * fModelScale;
            } else if ((kExtents.x + kExtents.y) * 0.5f > kExtents.z * 0.5f) {
                fOffset = (VFX_MODEL_HEIGHT - kExtents.z) * fModelScale;
            }
            if (pReference->GetAttachedMobileObject() && pReference->GetAttachedMobileObject()->GetMovementBit(MOVEMENT_BIT_FLYING)) {
                fOffset -= fOffset * 0.95;
            }
        } else {
            BaseObject* pBase = pReference->m_pBaseObject;
            fModelScale = pBase->GetRace()->GetHeight(pBase->IsFemale()) * fReferenceScale;
        }
        // Storing through the alias rounds the size to single precision before it is
        // checked; otherwise VC6 checks the value that is still on the FPU stack.
        volatile float& fStoredSize = fSize;
        if (fScale == 0.0f) fStoredSize = fModelScale;
        else fStoredSize = fModelScale * fScale;
        CheckScale(fSize, iEffectID);
        float fLifespan = 0.0f;
        Effect* pEffects = pSource->m_kSourceCombo.GetSourceEffects();
        if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT && pEffects[iEffectIndex].m_iDuration == 0) fLifespan = 1.0f;
        if (bEndless) {
            pEffect = g_pWorldController->m_pVFXManager->CreateForReference(GetSerial(pSource), pVFX, pReference, 0, fLifespan,
                                                                          fSize, fOffset);
        } else {
            pEffect = g_pWorldController->m_pVFXManager->CreateForReference(GetSerial(pSource), pVFX, pReference, 1, fLifespan,
                                                                          fSize, fOffset);
        }
    } else if (pObject) {
        if (fScale == 0.0f) fSize = 1.0f;
        else fSize = fScale;
        CheckScale(fSize, iEffectID);
        if (bEndless) {
            pEffect = g_pWorldController->m_pVFXManager->CreateForAVObject(GetSerial(pSource), pVFX, pObject, 0, 0.0f, fSize, 0.0f);
        } else {
            pEffect = g_pWorldController->m_pVFXManager->CreateForAVObject(GetSerial(pSource), pVFX, pObject, 1, 0.0f, fSize, 0.0f);
        }
    } else {
        if (fScale == 0.0f) fSize = 1.0f;
        else fSize = fScale;
        CheckScale(fSize, iEffectID);
        if (bEndless) {
            pEffect = g_pWorldController->m_pVFXManager->CreateAtPosition(GetSerial(pSource), pVFX, (NiPoint3*)&kPosition, 0, 0.0f, fSize, 0.0f);
        } else {
            pEffect = g_pWorldController->m_pVFXManager->CreateAtPosition(GetSerial(pSource), pVFX, (NiPoint3*)&kPosition, 1, 0.0f, fSize, 0.0f);
        }
    }
    if (spClone) {
        pVFX->ReleaseClone(0);
        spClone = 0;
    }
    if (!pEffect) {
        ReportWarning("Failed to load visual effect for Magic Effect %s.\n", GetMagicEffectName(iEffectID));
        return 0;
    }

    NiNode* pNode = pEffect->m_spNode;
    if (strlen(g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffectID)->m_szParticleTexture)) {
        char* pcPath = g_kThreadSafeStringBuffer.GetSecondary();
        sprintf(pcBuffer, "Textures\\%s", g_pDataHandler->GetNonDynamicData()->GetMagicEffect(iEffectID)->m_szParticleTexture);
        ResolveAssetPath(pcBuffer, pcPath);
        if (pNode && pcPath) SetNodeTexture(pNode, pcPath);
    }
    if (IsPlayer(pReference) || (pVFX == g_pVFXHands && IsPlayer(pSource->m_pCaster))) {
        NiSetAnimationNodesFlag10(pNode, true);
    }
    pNode->UpdateProperties();
    pNode->UpdateEffects();
    pNode->Update(0.0f, false, true);
    return pEffect;
}
