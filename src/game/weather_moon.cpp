// Moon phases, visibility and position in the sky.
#include <math.h>
#include <stdio.h>
#include <game/asset_files.h>
#include <game/debug.h>
#include <game/global_variable.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/render_properties.h>
#include <game/screen_polygon.h>
#include <game/sky_shape.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

extern WeatherColor g_kMoonScriptColor;

static inline WeatherColor SampleSkyColor() { return g_pWorldController->m_pWeatherController->m_kCurrentSkyColor; }

static inline bool IsTransparent(float fOpacity, float fThreshold) {
    return fOpacity > 0.0f ? fOpacity < fThreshold : -fOpacity < fThreshold;
}

// The small wrappers keep the map constructor and release out of line in VC6.
static inline TextureMap* NewMoonMap() { return new TextureMap; }
static inline TextureMap* EnsureMoonBaseMap(TexturingProperty* pTexturing) {
    TextureMap* pMap = pTexturing->GetMaps().m_ppMaps[TexturingProperty::MAP_BASE];
    if (!pMap) {
        pMap = NewMoonMap();
        pTexturing->GetMaps().SetAt(TexturingProperty::MAP_BASE, pMap);
    }
    return pMap;
}

static inline void ReleaseMoonTexture(NiRefObject* pObject) { pObject->DecRefCount(); }

static inline void AssignMoonMapTexture(TextureMap* pMap, Texture* pTexture) {
    NiPointer<Texture>& spTexture = pMap->m_spTexture;
    if (spTexture.m_pObject != pTexture) {
        if (spTexture.m_pObject) ReleaseMoonTexture(spTexture.m_pObject);
        spTexture.m_pObject = pTexture;
        if (pTexture) pTexture->IncRefCount();
    }
}

Moon::~Moon() {   // 0x00444d00
    m_spNode04 = 0;
    m_spNode08 = 0;
    m_spRoot = 0;
}

void Moon::Update(float fGameHour) {   // 0x00444e20
    enum Phase {
        NEW_MOON, WAXING_CRESCENT, FIRST_QUARTER, WAXING_GIBBOUS,
        FULL_MOON, WANING_GIBBOUS, LAST_QUARTER, WANING_CRESCENT, UNINITIALIZED_PHASE
    };
    const int DAYS_PER_CYCLE = 24;
    const int PHASE_OFFSET = 16;
    const float DEG_TO_RAD = 0.017453292f;
    const float MIN_VISIBLE_OPACITY = 0.001f;
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    char* pcFound = g_kThreadSafeStringBuffer.GetSecondary();

    const int& riPhase = m_iPhase;
    if (riPhase == UNINITIALIZED_PHASE) {
        m_uiDay = (int)g_pWorldController->m_pGvarDaysPassed->m_fValue + PHASE_OFFSET;
        float fRiseHour = m_uiDay * m_fDailyIncrement;
        double dRiseHour = fmod(fRiseHour, 24.0);
        if (fGameHour < dRiseHour) --m_uiDay;
    }

    int iPhase = FULL_MOON;
    unsigned int uiDay = (unsigned int)((int)g_pWorldController->m_pGvarDaysPassed->m_fValue + PHASE_OFFSET) % DAYS_PER_CYCLE;
    if (uiDay != m_uiDay) m_bDayChanged = true;
    if ((m_bDayChanged && m_bReadyForNewPhase) || m_iPhase == UNINITIALIZED_PHASE) {
        if (m_bDayChanged && m_bReadyForNewPhase) {
            m_bReadyForNewPhase = false;
            m_bDayChanged = false;
        }
        m_uiDay = uiDay % DAYS_PER_CYCLE;

        switch (m_uiDay) {
        case 0: case 1: case 2: iPhase = WANING_CRESCENT; break;
        case 3: case 4: case 5: iPhase = NEW_MOON; break;
        case 6: case 7: case 8: iPhase = WAXING_CRESCENT; break;
        case 9: case 10: case 11: iPhase = FIRST_QUARTER; break;
        case 12: case 13: case 14: iPhase = WAXING_GIBBOUS; break;
        case 15: case 16: case 17: iPhase = FULL_MOON; break;
        case 18: case 19: case 20: iPhase = WANING_GIBBOUS; break;
        case 21: case 22: case 23: iPhase = LAST_QUARTER; break;
        }

        if (m_iPhase != iPhase) {
            m_iPhase = iPhase;
            switch (iPhase) {
            case NEW_MOON:
                sprintf(pcPath, "%s_new.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-new texture \"%s\" not found.", pcPath);
                break;
            case WAXING_CRESCENT:
                sprintf(pcPath, "%s_one_wax.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-onequarter texture \"%s\" not found.", pcPath);
                break;
            case FIRST_QUARTER:
                sprintf(pcPath, "%s_half_wax.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-half texture \"%s\" not found.", pcPath);
                break;
            case WAXING_GIBBOUS:
                sprintf(pcPath, "%s_three_wax.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-threequarter texture \"%s\" not found.", pcPath);
                break;
            case FULL_MOON:
                sprintf(pcPath, "%s_full.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-full texture \"%s\" not found.", pcPath);
                break;
            case WANING_GIBBOUS:
                sprintf(pcPath, "%s_three_wan.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-threequarter texture \"%s\" not found.", pcPath);
                break;
            case LAST_QUARTER:
                sprintf(pcPath, "%s_half_wan.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-half texture \"%s\" not found.", pcPath);
                break;
            case WANING_CRESCENT:
                sprintf(pcPath, "%s_one_wan.tga", m_acTextureBase);
                if (!ResolveAssetPath(pcPath, pcFound)) ReportError("Moon-onequarter texture \"%s\" not found.", pcPath);
                break;
            }

            NiPointer<TexturingProperty> spTexturing = (TexturingProperty*)(NiProperty*)m_spNode0C->GetProperty(PROPERTY_TEXTURING);
            if (!spTexturing) ReportError("Couldn't find the moon%d's texturing property", m_iMoon);
            Texture* pTexture = CreateSourceTexture(pcFound, &g_kDefaultTexturePreferences);
            TexturingProperty* pTexturing = spTexturing;
            AssignMoonMapTexture(EnsureMoonBaseMap(pTexturing), pTexture);
            spTexturing = 0;
        }
    }

    float fPathAngle = GetPathPosition(m_uiDay, fGameHour) * 180.0f;
    NiMatrix3 kPathRotation;
    kPathRotation.MakeXRotation(fPathAngle * -DEG_TO_RAD);
    NiMatrix3 kAxisRotation;
    kAxisRotation.MakeZRotation(m_fAxisOffset * DEG_TO_RAD);
    NODE_TRANSFORM(m_spRoot)->SetLocalRotation(kAxisRotation * kPathRotation);

    float fDiscOpacity = GetDiscOpacity(m_uiDay, fPathAngle, fGameHour);
    float fShadowOpacity = GetShadowOpacity(m_uiDay, fPathAngle, fGameHour);
    float fFade = GetShadowFade(m_uiDay, fPathAngle, fGameHour) * 0.6f;
    if (fFade >= fDiscOpacity) fFade = fDiscOpacity;

    if (IsTransparent(fDiscOpacity, MIN_VISIBLE_OPACITY) && IsTransparent(fShadowOpacity, MIN_VISIBLE_OPACITY) &&
        IsTransparent(fFade, MIN_VISIBLE_OPACITY)) {
        m_spRoot->SetAppCulled(true);
        if (m_bDayChanged == true && !m_bReadyForNewPhase) {
            float fNextPathAngle = GetPathPosition(uiDay, fGameHour) * 180.0f;
            float fNextDiscOpacity = GetDiscOpacity(uiDay, fNextPathAngle, fGameHour);
            float fNextShadowOpacity = GetShadowOpacity(uiDay, fNextPathAngle, fGameHour);
            float fNextFade = GetShadowFade(uiDay, fNextPathAngle, fGameHour);
            if (!IsTransparent(fNextDiscOpacity, MIN_VISIBLE_OPACITY)) return;
            if (!IsTransparent(fNextShadowOpacity, MIN_VISIBLE_OPACITY)) return;
            if (!IsTransparent(fNextFade, MIN_VISIBLE_OPACITY)) return;
            m_bReadyForNewPhase = true;
        }
        return;
    }

    m_spRoot->SetAppCulled(false);
    m_bReadyForNewPhase = false;
    if (IsTransparent(fDiscOpacity, MIN_VISIBLE_OPACITY)) {
        m_spNode04->SetAppCulled(true);
    } else {
        PackedColor kDiscColor;
        SkyVertexColor& kChannels = (SkyVertexColor&)kDiscColor;
        if (m_bRed) {
            kChannels.SetRed(g_kMoonScriptColor.r);
            kChannels.SetGreen(g_kMoonScriptColor.g);
            kChannels.SetBlue(g_kMoonScriptColor.b);
        } else {
            kChannels.SetRed(1.0f);
            kChannels.SetGreen(1.0f);
            kChannels.SetBlue(1.0f);
        }
        kChannels.SetAlpha(fDiscOpacity);
        m_spNode04->SetAppCulled(false);
        g_pWorldController->SetVertexColors(m_spNode04, kDiscColor, true, true, false);
    }

    if (IsTransparent(fShadowOpacity, MIN_VISIBLE_OPACITY)) {
        m_spNode08->SetAppCulled(true);
    } else {
        m_spNode08->SetAppCulled(false);
        // The original rounds these components before constructing the color passed by value.
        const float fBlue = SampleSkyColor().b;
        const float fGreen = SampleSkyColor().g;
        const float fRed = SampleSkyColor().r;
        PackedColor kSkyTint(fRed, fGreen, fBlue, fShadowOpacity);
        g_pWorldController->SetVertexColors(m_spNode08,
            PackedColor(g_pWorldController->m_pWeatherController->GetCurrentSkyColor().r,
                        g_pWorldController->m_pWeatherController->GetCurrentSkyColor().g,
                        g_pWorldController->m_pWeatherController->GetCurrentSkyColor().b,
                        fShadowOpacity), true, true, false);
    }
}

float Moon::GetPathPosition(unsigned int uiDay, float fGameHour) {   // 0x00446050
    float fPosition = 0.0f;
    float fRise = fmodf(uiDay * m_fDailyIncrement, 24.0f);
    float fHoursUp = (m_pController->m_fSunsetHour - m_pController->m_fSunriseHour) / m_fSpeed;
    if (fHoursUp > 23.0f) fHoursUp = 23.0f;
    float fSet = (float)fmod(fRise + fHoursUp, 24.0);
    if (fRise < fSet && fGameHour > fRise && fGameHour <= fSet) fPosition = (fGameHour - fRise) / fHoursUp;
    else if (fRise >= fSet && fGameHour > fRise) fPosition = (fGameHour - fRise) / fHoursUp;
    else if (fRise >= fSet && fGameHour <= fSet) fPosition = (24.0f - fRise + fGameHour) / fHoursUp;   // past midnight
    return fPosition;
}
