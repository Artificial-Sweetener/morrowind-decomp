// WeatherController's constructor and destructor. The constructor makes the ten
// weathers, reads the [Weather] and [Water] settings of Morrowind.ini (with the
// settings the game shipped with as defaults) and builds the sky's scene.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <game/data_handler.h>
#include <game/empty_node.h>
#include <game/ni_pick.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/render_properties.h>
#include <game/sound.h>
#include <game/string_buffer.h>
#include <game/weather_controller.h>
#include <game/weather_particle.h>
#include <game/world_controller.h>
#include <ni/NiLight.h>
#include <ni/NiNode.h>

// The circles that raindrops and snowflakes leave on water. Working names.
extern int g_iRainRippleRadius;                 // 0x00785fbc
extern int g_iRainRipplesPerDrop;               // 0x00785fc0
extern float g_fRainRippleScale;                // 0x00785fc4
extern float g_fRainRippleSpeed;                // 0x00785fc8
extern int g_iSnowRippleRadius;                 // 0x00785fcc
extern int g_iSnowRipplesPerFlake;              // 0x00785fd0
extern float g_fSnowRippleScale;                // 0x00785fd4
extern float g_fSnowRippleSpeed;                // 0x00785fd8

extern const WeatherColor g_kPaletteWhite;      // 0x007de818

// A light that shines on everything alike (NiAmbientLight).
class SkyAmbientLight : public NiLight {
public:
    SkyAmbientLight();                          // 0x006d0520
    void SetName(const char* pcName);           // 0x006ea1a0
    void AttachAffectedNode(NiNode* pNode);     // 0x006f3790
    void SetAmbientColor(const WeatherColor& kColor) {
        *(WeatherColor*)&m_kAmbient = kColor;
        m_uiRevisionID++;
    }
};

// Into the buffer pcValue.
#define READ_SETTING(pcSection, pcKey, pcDefault) \
    GetPrivateProfileStringA(pcSection, pcKey, pcDefault, pcValue, 0x200, ".\\Morrowind.ini")

// A setting as a part of an expression.
#define FLOAT_SETTING(pcSection, pcKey, pcDefault) \
    (READ_SETTING(pcSection, pcKey, pcDefault), (float)atof(pcValue))

#define READ_FLOAT(pcSection, fSetting, pcKey, pcDefault) \
    READ_SETTING(pcSection, pcKey, pcDefault);            \
    fSetting = atof(pcValue)

#define READ_INT(pcSection, pcKey, iDefault) \
    GetPrivateProfileIntA(pcSection, pcKey, iDefault, ".\\Morrowind.ini")

// The file has colours as 0 to 255.
#define READ_COLOR(pcSection, kColor, pcKey, pcDefault)                   \
    READ_SETTING(pcSection, pcKey, pcDefault);                            \
    sscanf(pcValue, "%f,%f,%f", &kColor.r, &kColor.g, &kColor.b);         \
    kColor *= 1.0f / 255.0f

static inline void SetPickType(NiPick* pPick, NiPick::PickType eType) { pPick->m_ePickType = eType; }
static inline void SetIntersectType(NiPick* pPick, NiPick::IntersectType eType) { pPick->m_eIntersectType = eType; }
static inline void SetFrontOnly(NiPick* pPick, bool bFrontOnly) { pPick->m_bFrontOnly = bFrontOnly; }
static inline void SetObserveAppCullFlag(NiPick* pPick, bool bObserve) { pPick->m_bObserveAppCullFlag = bObserve; }
static inline void SetUnderwaterSound(WeatherController* pController, Sound* pSound) { pController->m_pSoundUnderwater = pSound; }

#define TWO_PI 6.2831855f
#define DEGREES_TO_RADIANS 0.017453292f

WeatherController::WeatherController(int iWeather)   // 0x00439f60
    : m_kCurrentSkyColor(0.0f, 0.0f, 0.0f), m_kCurrentFogColor(0.0f, 0.0f, 0.0f),
      m_kUnderwaterColor(0.0f, 0.0f, 0.0f), m_kSunglareFaderColor(0.0f, 0.0f, 0.0f) {
    char* pcValue = g_kThreadSafeStringBuffer.Get();
    m_pDataHandler = g_pDataHandler;
    m_apWeathers[0] = new WeatherClear(this);
    m_apWeathers[1] = new WeatherCloudy(this);
    m_apWeathers[2] = new WeatherFoggy(this);
    m_apWeathers[3] = new WeatherOvercast(this);
    m_apWeathers[4] = new WeatherRain(this);
    m_apWeathers[5] = new WeatherThunderstorm(this);
    m_apWeathers[6] = new WeatherAshstorm(this);
    m_apWeathers[7] = new WeatherBlight(this);
    m_apWeathers[8] = new WeatherSnow(this);
    m_apWeathers[9] = new WeatherBlizzard(this);
    m_pCurrentWeather = m_apWeathers[iWeather];
    m_pNextWeather = 0;
    *(NiPoint3*)m_afSkyDomePosition = NiPoint3::ZERO;
    m_bTimescaleClouds = false;
    m_fSmoothedSunglareVis = 1.0f;

    READ_FLOAT("Weather", m_fSunglareFaderMax, "Sun Glare Fader Max", "0.8");
    if (m_fSunglareFaderMax < 0.0f) m_fSunglareFaderMax = 0.0f;
    if (m_fSunglareFaderMax > 1.0f) m_fSunglareFaderMax = 1.0f;
    READ_SETTING("Weather", "Sun Glare Fader Angle Max", "15.0");
    m_fSunglareFaderAngleMax = (float)atof(pcValue) * DEGREES_TO_RADIANS;
    while (m_fSunglareFaderAngleMax < 0.0f) m_fSunglareFaderAngleMax += TWO_PI;
    while (m_fSunglareFaderAngleMax > TWO_PI) m_fSunglareFaderAngleMax -= TWO_PI;
    if (READ_INT("Weather", "Timescale Clouds", 0)) m_bTimescaleClouds = true;
    READ_SETTING("Weather", "Precip Gravity", "300");
    m_fPrecipitationFallSpeed = (float)atof(pcValue) * -1.0f;
    READ_COLOR("Weather", m_kSunglareFaderColor, "Sun Glare Fader Color", "255,255,255");

    READ_FLOAT("Water", m_afUnderwaterFog[0], "UnderwaterSunriseFog", "5");
    READ_FLOAT("Water", m_afUnderwaterFog[1], "UnderwaterDayFog", "5");
    READ_FLOAT("Water", m_afUnderwaterFog[2], "UnderwaterSunsetFog", "5");
    READ_FLOAT("Water", m_afUnderwaterFog[3], "UnderwaterNightFog", "5");
    READ_FLOAT("Water", m_afUnderwaterFog[4], "UnderwaterIndoorFog", "5");
    READ_COLOR("Water", m_kUnderwaterColor, "UnderwaterColor", "100,175,250");
    READ_FLOAT("Water", m_fUnderwaterColorWeight, "UnderwaterColorWeight", "0.5");
    if (m_fUnderwaterColorWeight < 0.0f) m_fUnderwaterColorWeight = 0.0f;
    if (m_fUnderwaterColorWeight > 1.0f) m_fUnderwaterColorWeight = 1.0f;

    READ_FLOAT("Weather", m_fHoursBetweenWeatherChanges, "Hours Between Weather Changes", "12");
    READ_SETTING("Weather", "Rain Ripples", "0");
    m_bRainRipples = atoi(pcValue) != 0;
    g_iRainRippleRadius = READ_INT("Weather", "Rain Ripple Radius", 1000);
    g_iRainRipplesPerDrop = READ_INT("Weather", "Rain Ripples Per Drop", 3);
    READ_FLOAT("Weather", g_fRainRippleScale, "Rain Ripple Scale", "1.0");
    READ_FLOAT("Weather", g_fRainRippleSpeed, "Rain Ripple Speed", "1.0");
    READ_SETTING("Weather", "Snow Ripples", "0");
    int iSnowRipples = atoi(pcValue);
    m_bSnowRipples = iSnowRipples != 0;
    g_iSnowRippleRadius = READ_INT("Weather", "Snow Ripple Radius", 1000);
    g_iSnowRipplesPerFlake = READ_INT("Weather", "Snow Ripples Per Flake", 3);
    READ_FLOAT("Weather", g_fSnowRippleScale, "Snow Ripple Scale", "1.0");
    READ_FLOAT("Weather", g_fSnowRippleSpeed, "Snow Ripple Speed", "1.0");
    READ_FLOAT("Weather", m_fSnowFallSpeedScale, "Snow Gravity Scale", "0.25");
    READ_FLOAT("Weather", m_fSnowHighKill, "Snow High Kill", "700");
    READ_FLOAT("Weather", m_fSnowLowKill, "Snow Low Kill", "700");

    READ_FLOAT("Weather", m_fFogDepthChangeSpeed, "Fog Depth Change Speed", "1.0");
    READ_FLOAT("Weather", m_fSunriseHour, "Sunrise Time", "6");
    READ_FLOAT("Weather", m_fSunsetHour, "Sunset Time", "18");
    READ_FLOAT("Weather", m_fSunriseDuration, "Sunrise Duration", "2");
    READ_FLOAT("Weather", m_fSunsetDuration, "Sunset Duration", "2");
    // How long before and after sunrise and sunset each colour changes.
    READ_FLOAT("Weather", m_afTransitionTimes[0], "Ambient Pre-Sunrise Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[1], "Ambient Post-Sunrise Time", "2");
    READ_FLOAT("Weather", m_afTransitionTimes[2], "Ambient Pre-Sunset Time", "2");
    READ_FLOAT("Weather", m_afTransitionTimes[3], "Ambient Post-Sunset Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[4], "Fog Pre-Sunrise Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[5], "Fog Post-Sunrise Time", "2");
    READ_FLOAT("Weather", m_afTransitionTimes[6], "Fog Pre-Sunset Time", "2");
    READ_FLOAT("Weather", m_afTransitionTimes[7], "Fog Post-Sunset Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[8], "Sky Pre-Sunrise Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[9], "Sky Post-Sunrise Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[10], "Sky Pre-Sunset Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[11], "Sky Post-Sunset Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[12], "Sun Pre-Sunrise Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[13], "Sun Post-Sunrise Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[14], "Sun Pre-Sunset Time", "0");
    READ_FLOAT("Weather", m_afTransitionTimes[15], "Sun Post-Sunset Time", "0");
    m_fStarsPostSunsetStart = m_fSunsetHour + FLOAT_SETTING("Weather", "Stars Post-Sunset Start", "1");
    m_fStarsPreSunriseFinish = m_fSunriseHour - FLOAT_SETTING("Weather", "Stars Pre-Sunrise Finish", "2");
    READ_FLOAT("Weather", m_fStarsFadingDuration, "Stars Fading Duration", "2");

    m_afSunTransitConstants[0] = -400.0f;
    m_afSunTransitConstants[1] = 75.0f;
    m_afSunTransitConstants[2] = -100.0f;
    m_pMoonSecunda = 0;
    m_pMoonMasser = 0;
    *(NiPoint3*)m_afWindVelocityCurrWeather = NiPoint3::ZERO;
    *(NiPoint3*)m_afWindVelocityNextWeather = NiPoint3::ZERO;
    m_fActiveThunderFlashIntensity = 0.0f;
    m_bUnderwaterPitchbendState = false;
    m_pLastActiveRegion = 0;
    m_bInactivateWeather = true;
    m_bUnknown010 = false;
    m_fHoursRemaining = 0.0f;
    m_iDaysRemaining = 0;
    m_fTransitionScalar = 0.0f;

    m_spSkyRoot = new EmptyNode;
    AlphaProperty* pAlpha = new AlphaProperty;
    NODE_PROPERTIES(m_spSkyRoot)->SetName("skyRoot");
    pAlpha->SetName("sun alphaProperty");
    pAlpha->SetBlending(true);
    pAlpha->SetSourceBlend(AlphaProperty::BLEND_SRC_ALPHA);
    pAlpha->SetDestinationBlend(AlphaProperty::BLEND_INV_SRC_ALPHA);
    pAlpha->SetNoSorter(true);
    NODE_PROPERTIES(m_spSkyRoot)->AttachProperty(pAlpha);

    m_kCurrentSkyColor = GetSkyDayColor();
    m_kCurrentFogColor = GetFogDayColor();
    LoadAtmosphere();
    LoadNightSky();
    CreateSun();
    LoadMoons();
    LoadClouds();
    LoadPrecipitation();
    LoadStormClouds();
    NODE_TRANSFORM(m_spSkyRoot)->SetLocalPosition(NiPoint3::ZERO);
    SetSkyColors(m_kCurrentSkyColor, m_kCurrentFogColor);

    m_pPickSunglare = new NiPick;
    SetPickType(m_pPickSunglare, NiPick::FIND_FIRST);
    SetIntersectType(m_pPickSunglare, NiPick::TRIANGLE_INTERSECT);
    SetFrontOnly(m_pPickSunglare, true);
    SetObserveAppCullFlag(m_pPickSunglare, true);

    ZBufferProperty* pDepth = new ZBufferProperty;
    NODE_PROPERTIES(m_spSkyRoot)->AttachProperty(pDepth);
    NODE_PROPERTIES(m_spSunGlare)->AttachProperty(pDepth);
    NODE_PROPERTIES(m_spSunGlare)->AttachProperty(pAlpha);
    NiPointer<VertexColorProperty> spColors = new VertexColorProperty;
    spColors->SetSourceMode(VertexColorProperty::SOURCE_AMBIENT_DIFFUSE);
    NODE_PROPERTIES(m_spSkyRoot)->AttachProperty(spColors);
    NODE_PROPERTIES(m_spSunGlare)->AttachProperty(spColors);
    NiPointer<SkyAmbientLight> spLight = new SkyAmbientLight;
    pDepth->SetName("sun zBufferProperty");
    spColors->SetName("skyRoot vertexColorProperty");
    spLight->SetName("SkyNode ambientLight");
    spLight->SetAmbientColor(g_kPaletteWhite);
    spLight->AttachAffectedNode(m_spSkyClouds);
    spLight->AttachAffectedNode(m_spRainRoot);
    spLight->AttachAffectedNode(m_spSnowRoot);
    spLight->AttachAffectedNode(m_spSkyAtmosphere);
    spLight->AttachAffectedNode(m_spSkyNight);
    spLight->AttachAffectedNode(m_spSunVis);
    spLight->AttachAffectedNode(m_spSunGlare);
    spLight->AttachAffectedNode(m_pMoonSecunda->m_spRoot);
    spLight->AttachAffectedNode(m_pMoonMasser->m_spRoot);
    m_spSkyRoot->AttachChild(spLight, true);
    m_spSkyRoot->UpdateProperties();
    m_spSkyRoot->UpdateEffects();
    m_spSkyRoot->Update(0.0f, false, true);
    m_spSunGlare->UpdateProperties();
    SetUnderwaterSound(this, 0);
    m_iSunGlareRayTestLoadBalancer = 1;
    m_bUnknown1EC = false;
}

// As functions, these two compile to different code.
#define DETACH_FROM_PARENT(spNode) \
    if (NODE_TRANSFORM(spNode)->GetParent()) NODE_TRANSFORM(spNode)->GetParent()->DetachChild(spNode)

#define DELETE_PARTICLES(kParticles)                                                                \
    {                                                                                               \
        for (IteratedList::Node* pNode = kParticles.GetFirst(); pNode; pNode = kParticles.GetNext()) { \
            WeatherParticle* pParticle = (WeatherParticle*)pNode->m_pData;                          \
            if (pParticle) {                                                                        \
                delete pParticle;                                                                   \
                pParticle = 0;                                                                      \
            }                                                                                       \
        }                                                                                           \
        kParticles.RemoveAll();                                                                     \
    }

WeatherController::~WeatherController() {   // 0x0043b1c0
    NiPointer<TexturingProperty> spTexturing;
    if (m_pSoundUnderwater) {
        m_pSoundUnderwater->Stop();
        m_pSoundUnderwater = 0;
    }
    // Takes the textures off both cloud meshes.
    spTexturing = (TexturingProperty*)(NiProperty*)m_spCloudShape->GetProperty(PROPERTY_TEXTURING);
    spTexturing->SetBaseTexture(0);
    spTexturing = (TexturingProperty*)(NiProperty*)m_spNextCloudShape->GetProperty(PROPERTY_TEXTURING);
    spTexturing->SetBaseTexture(0);
    DETACH_FROM_PARENT(m_spSkyRoot);
    DETACH_FROM_PARENT(m_spSkyAtmosphere);
    DETACH_FROM_PARENT(m_spSkyClouds);
    DETACH_FROM_PARENT(m_spRainRoot);
    DETACH_FROM_PARENT(m_spSnowRoot);
    DETACH_FROM_PARENT(m_spSunVis);
    DETACH_FROM_PARENT(m_spSunGlare);
    DETACH_FROM_PARENT(m_spAshCloud);
    DETACH_FROM_PARENT(m_spBlightCloud);
    DETACH_FROM_PARENT(m_spBlizzard);
    WorldController::DetachAllChildren(m_spSkyRoot);
    WorldController::DetachAllChildren(m_spSkyClouds);
    WorldController::DetachAllChildren(m_spRainRoot);
    WorldController::DetachAllChildren(m_spSnowRoot);
    WorldController::DetachAllChildren(m_spStormRoot);
    WorldController::DetachAllChildren(m_spSkyAtmosphere);
    m_spSkyRoot = 0;
    m_spSkyClouds = 0;
    m_spRainRoot = 0;
    m_spSnowRoot = 0;
    m_spStormRoot = 0;
    m_spSkyAtmosphere = 0;
    m_spSunVis = 0;
    m_spSunBase = 0;
    m_spSunGlare = 0;
    m_spSunBaseShape = 0;
    m_spSunGlareShape = 0;
    m_spSkyLight = 0;
    m_spRaindrop = 0;
    m_spSnowflake = 0;
    m_spAshCloud = 0;
    m_spBlightCloud = 0;
    m_spBlizzard = 0;
    m_spCloudShape = 0;
    m_spNextCloudShape = 0;
    m_spAtmosphereShape = 0;
    m_spSkyNight = 0;
    if (m_pPickSunglare) delete m_pPickSunglare;
    if (m_pMoonSecunda) delete m_pMoonSecunda;
    if (m_pMoonMasser) delete m_pMoonMasser;
    for (int i = 0; i < 10; i++) {
        if (m_apWeathers[i]) delete m_apWeathers[i];
    }
    DELETE_PARTICLES(m_kActiveParticles)
    DELETE_PARTICLES(m_kInactiveParticles)
}
