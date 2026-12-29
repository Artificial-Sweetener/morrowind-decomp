// Naming a new save file.
#ifndef GAME_SAVE_FILE_NAME_H
#define GAME_SAVE_FILE_NAME_H

// Puts a file name nothing in Saves has yet in pcFileName: the first eight
// letters and digits of pcName ("SaveGame" without any), a number and ".ess".
// Working name.
void CreateSaveFileName(const char* pcName, char* pcFileName);   // 0x004c4130

#endif // GAME_SAVE_FILE_NAME_H
