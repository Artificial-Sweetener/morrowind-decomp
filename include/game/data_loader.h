// Filling TES3::NonDynamicData from the game's files, and emptying it.
//
// These are methods of NonDynamicData. They have a class of their own because
// more names in data_handler.h change the code of functions that never use
// them (BodyPart::CreateNode, SpellEffectOpen). Cast a NonDynamicData to this.
// Working names, unless noted.
#ifndef GAME_DATA_LOADER_H
#define GAME_DATA_LOADER_H

#include <game/data_handler.h>

class DataLoader : public NonDynamicData {
public:
    // Unloads every record; always 1.
    int Clear();                                    // 0x004b8270
    // Loads every master, plugin and save game that is to be loaded; 0 when
    // the masters cannot be put in order.
    int LoadActiveFiles();                          // 0x004bb1d0
    // Constructs everything in one file, and in the .MAP file of the same name,
    // and moves the loading bar along; 0 if there was a record it did not know.
    int LoadRecords(TES3File* pFile, bool bCheck, IteratedList* pLoadedList);   // 0x004bd3b0
    // Makes the markers, gold piles, soul gems, default effects and loot bag
    // that no file has.
    void CreateBuiltInObjects();                    // 0x004c1c00
    // Loads the skeletons and animations that the actors share.
    void LoadBaseAnimations();                      // 0x004c27c0
    // Loads a save game over the one being played, or from the main menu. The
    // names are MWSE's.
    bool LoadGameInGame(const char* pcFileName);    // 0x004c4800
    bool LoadGameMainMenu(const char* pcFileName);  // 0x004c4eb0
    // The steps of the two.
    void LoadSaveGameRecords(bool bUnknown);        // 0x004c54c0: from m_pSaveGameDuringLoadSave
    // Undoes what the game that is being left changed. The name is the game's.
    void ResetAlteredStuff(bool bUnknown);          // 0x004c6dc0
    // Draws the lands of the files that the save game does not know on the
    // world map.
    void DrawUnsavedMapParts(TES3File* pSaveGame);  // 0x004c8b50
};

#endif // GAME_DATA_LOADER_H
