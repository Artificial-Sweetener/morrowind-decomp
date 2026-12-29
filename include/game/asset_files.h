// Finding and opening the files of the game's data: loose ones, and those in
// archives. Working names.
#ifndef GAME_ASSET_FILES_H
#define GAME_ASSET_FILES_H

class ArchiveList;

extern ArchiveList* g_pArchives;   // 0x007c9f74

// What ResolveAssetPath finds.
enum AssetPlace {
    ASSET_NOT_FOUND = 0,
    ASSET_IN_FOLDER = 1,
    ASSET_IN_ARCHIVE = 2
};

// Finds a file by its path below Data Files, in the archives first. A .tga or
// .bmp file is also looked for as .dds. pcFound (or null) gets the path to open
// it by, or an empty string.
int ResolveAssetPath(const char* pcPath, char* pcFound);   // 0x0047a960

// Opens the archives that Morrowind.ini names, but for the files listed in
// ArchiveInvalidationList.txt.
void OpenArchives();    // 0x0047a600
void CloseArchives();   // 0x0047a7e0

// The path of one part of a split model: the file name gets an X in front and
// another extension.
void GetSplitModelPath(const char* pcModelPath, const char* pcExtension, char* pcResult, bool bWithDataFiles);   // 0x0047d870
// Whether a model has its animations in a file of their own; makes the split
// files if they are missing or old.
bool HasKeyframeFile(const char* pcModelPath);   // 0x0047d640

#endif // GAME_ASSET_FILES_H
