// Setters that TES3File has as well. They are not in tes3_file.h because
// more names there change the code of functions that never use them.
#ifndef GAME_ACTIVE_FILE_H
#define GAME_ACTIVE_FILE_H

#include <game/tes3_file.h>

// Cast a TES3File to this.
struct ActiveFile : public TES3File {
    bool Create(bool bUnknown);     // 0x004b42b0: the file on the disk; working name
    int WriteHeader();              // 0x004b54a0: working name
    void SetFlag01(bool bSet);      // 0x004b61a0: m_uiFlags bit 0, a master file
    void SetFlag20(bool bSet);   // 0x004b6210: m_uiFlags bit 5
    // The one file that is being saved or loaded over the others.
    void SetActive(bool bActive);   // 0x004b62c0: m_uiFlags bit 3
    void SetLoadIndex(int iIndex) { m_iLoadIndex = iIndex; }
};

#endif // GAME_ACTIVE_FILE_H
