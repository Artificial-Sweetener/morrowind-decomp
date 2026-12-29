// The files of a split model: with its animations taken out into a .kf file.
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/string_buffer.h>

// Working names.
extern bool g_bAlwaysSplitModels;    // 0x007c93c8
extern int g_bOnlyFindSplitModels;   // 0x007c93cc
extern int g_iNewestSplitTime;       // 0x007c9390: split files older than this are made again

// Writes the split files of a model. Working name.
bool SplitModel(const char* pcModelPath, bool bUnknown);   // 0x0047d0c0

// NOT MATCHING YET (0x0047d640): all but one block is known. With one shared
// "split:" return that every "make the files" case goes to, everything is exact
// except the case of a missing file: the original has a copy of the return there
// (jne over it), ours jumps to the shared one. Tried: the flag set there instead,
// the return written there, switch and nested forms, the label in that block.
bool HasKeyframeFile(const char* pcModelPath) {   // 0x0047d640
    if (!pcModelPath || !strlen(pcModelPath)) return false;
    char* pcFullPath = g_kThreadSafeStringBuffer.Get();
    char* pcKeyframePath = g_kThreadSafeStringBuffer.GetSecondary();
    if (g_bOnlyFindSplitModels) {
        char* pcPath = g_kThreadSafeStringBuffer.GetSecondary();
        GetSplitModelPath(pcModelPath, "KF", pcPath, false);
        if (ResolveAssetPath(pcPath, 0) == ASSET_NOT_FOUND) return false;
        return true;
    }
    bool bSplit = false;
    struct _stat kKeyframes;
    struct _stat kModel;
    if (pcModelPath[1] == ':') {
        sprintf(pcFullPath, "%s", pcModelPath);
    } else {
        sprintf(pcFullPath, "%s\\%s", "Meshes", pcModelPath);
    }
    if (pcFullPath[strlen(pcFullPath) - 4] == '.') pcFullPath[strlen(pcFullPath) - 4] = 0;
    strcat(pcFullPath, ".nif");
    int iModelPlace = ResolveAssetPath(pcFullPath, pcFullPath);
    if (iModelPlace == ASSET_NOT_FOUND) return false;
    GetSplitModelPath(pcModelPath, "KF", pcKeyframePath, false);
    int iPlace = ResolveAssetPath(pcKeyframePath, pcKeyframePath);
    if (iPlace == ASSET_IN_ARCHIVE) {
        bSplit = g_bAlwaysSplitModels;
    } else if (iPlace == ASSET_NOT_FOUND) {
        return SplitModel(pcModelPath, true);
    } else if (iPlace == ASSET_IN_FOLDER) {
        if (_stat(pcKeyframePath, &kKeyframes) == -1) return iPlace != ASSET_NOT_FOUND;
        if (iModelPlace == ASSET_IN_FOLDER && _stat(pcFullPath, &kModel) != -1) {
            if (kModel.st_mtime > kKeyframes.st_mtime) return SplitModel(pcModelPath, true);
        } else if (kKeyframes.st_mtime <= g_iNewestSplitTime) {
            return SplitModel(pcModelPath, true);
        }
        return iPlace != ASSET_NOT_FOUND;
    }
    // The archive has the split file, but a loose model replaces the archive's.
    if ((iPlace == ASSET_IN_ARCHIVE && g_bAlwaysSplitModels) ||
        (iModelPlace == ASSET_IN_FOLDER && _stat(pcFullPath, &kModel) != -1) || bSplit) {
        return SplitModel(pcModelPath, true);
    }
    return iPlace != ASSET_NOT_FOUND;
}

void GetSplitModelPath(const char* pcModelPath, const char* pcExtension, char* pcResult, bool bWithDataFiles) {   // 0x0047d870
    const char* pcFolderEnd = strrchr(pcModelPath, '\\');
    const char* pcOldExtension = strrchr(pcModelPath, '.');
    if (pcFolderEnd) {
        if (pcModelPath[1] == ':') {
            sprintf(pcResult, "%s", pcModelPath);
        } else if (bWithDataFiles) {
            sprintf(pcResult, "%s\\%s", "Data Files\\Meshes", pcModelPath);
        } else {
            sprintf(pcResult, "%s\\%s", "Meshes", pcModelPath);
        }
        char* pcName = strrchr(pcResult, '\\');
        sprintf(pcName + 1, "X%s", pcFolderEnd + 1);
    } else if (bWithDataFiles) {
        sprintf(pcResult, "%s\\X%s", "Data Files\\Meshes", pcModelPath);
    } else {
        sprintf(pcResult, "%s\\X%s", "Meshes", pcModelPath);
    }
    if (pcOldExtension && _stricmp(pcOldExtension, ".1st")) *strrchr(pcResult, '.') = 0;
    strcat(pcResult, ".");
    strcat(pcResult, pcExtension);
}
