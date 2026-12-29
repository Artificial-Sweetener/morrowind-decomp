// Subrecords that several record types hold, as they are in the file.
// Working names.
#ifndef GAME_SAVED_RECORDS_H
#define GAME_SAVED_RECORDS_H

#include <mw/common.h>
#include <ni/NiPoint3.h>

struct SavedPlace {                    // DATA, DODT, STPR
    NiPoint3 m_kPosition;
    NiPoint3 m_kOrientation;
};

struct SavedActivatePackage {          // AI_A
    char m_szTarget[32];
    bool m_bReset;
};

#pragma pack(push, 1)
struct SavedFollowPackage {            // AI_E and AI_F
    NiPoint3 m_kDestination;
    unsigned short m_usDuration;       // in hours, or in hundredths if above 24
    char m_szTarget[32];
    bool m_bReset;
    unsigned char m_ucPad;
};

struct SavedWanderPackage {            // AI_W
    short m_sDistance;
    unsigned short m_usDuration;       // as above
    unsigned char m_ucTimeOfDay;
    unsigned char m_aucIdles[8];
    bool m_bReset;
};
#pragma pack(pop)

struct SavedTravelPackage {            // AI_T
    NiPoint3 m_kDestination;
    bool m_bReset;
};

// The NPCO chunk: one starting item.
struct ContainerItemData {
    int m_iCount;
    char m_szID[32];
};

#endif // GAME_SAVED_RECORDS_H
