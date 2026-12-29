// WeatherController and thunder weather: small accessors and sound handling.
#include <game/sound.h>
#include <game/weather_controller.h>

int WeatherController::GetNextWeatherIndex() {
    if (m_pNextWeather) return m_pNextWeather->m_iIndex;
    return -1;
}

void WeatherController::UpdateMoons(int iArg) {
    m_pMoonSecunda->Update(iArg);
    m_pMoonMasser->Update(iArg);
}

void WeatherRain::StopAmbientSound() {
    m_bSoundPlaying = false;
    m_bRainSoundPlaying = false;
    if (m_pSound) {
        m_pSound->Stop();
        m_pSound->Release(0);
    }
    if (m_pRainSound) {
        m_pRainSound->Stop();
        m_pRainSound->Release(0);
    }
}
