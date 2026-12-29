// The GMDT part of a save game's GAME record: where the player is, and the
// weather.
#ifndef GAME_SAVE_GAME_DATA_H
#define GAME_SAVE_GAME_DATA_H

struct SaveGameData {
    char m_szCellName[64];
    int m_iGridX;
    int m_iGridY;
    int m_iCurrentWeather;
    int m_iNextWeather;
    signed char m_cTransition;     // percent
    float m_fHoursRemaining;
    int m_iDaysRemaining;
    bool m_bSecundaRed;
};

#endif // GAME_SAVE_GAME_DATA_H
