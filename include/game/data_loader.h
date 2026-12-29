// Filling TES3::NonDynamicData from the game's files, and emptying it.
//
// These are methods of NonDynamicData. They have a class of their own because
// more names in data_handler.h change the code of functions that never use
// them (BodyPart::CreateNode, SpellEffectOpen). Cast a NonDynamicData to this.
// Working names, unless noted.
#ifndef GAME_DATA_LOADER_H
#define GAME_DATA_LOADER_H

#include <game/data_handler.h>
#include <game/light_color.h>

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

// Drawing on the world map, also methods of NonDynamicData. Working names.
class MapPainter : public NonDynamicData {
public:
    // Copies the picture of a cell's local map onto the world map, except over
    // the sea, and marks the cell if it has a name.
    void DrawCellMapImage(Cell* pCell);                     // 0x004c81c0
    // Draws the line of a travel service between two cells, if Morrowind.ini
    // asks for them ([Map] Show Travel Lines).
    void DrawTravelLine(Cell* pFrom, Cell* pTo, int iKind); // 0x004c8750
    void SetMapPixel(int iX, int iY, LightColor kColor);    // 0x004c8a80
};

// What loading a save game does with the references, also methods of
// NonDynamicData. Working names.
class ReferenceLoader : public NonDynamicData {
public:
    // Resolves the ids in the references that the save game changed. With
    // bShown, those of a cell around the player get their models and mobiles.
    void InitializeReferences(ReferenceList* pList, Cell* pCell, bool bShown);   // 0x004c6690
    // Loads the changed references from their plugins again, and deletes those
    // that only the save game has.
    void ReloadReferences(ReferenceList* pList);            // 0x004c6af0
};

#endif // GAME_DATA_LOADER_H
