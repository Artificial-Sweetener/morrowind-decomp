// Debug output. The release build's debug functions have empty bodies, and
// the linker folded every empty function into one "ret" at 0x006e9a00; calls
// to it still evaluate their arguments, so they remain in the code.
#ifndef GAME_DEBUG_H
#define GAME_DEBUG_H

void DebugTrace(...);   // 0x006e9a00
class Element;
// A menu that is about to be deleted, and its name. Not a "..." function: the
// callers clean up the stack once for all their calls.
void DebugTrace(Element* pMenu, const char* pcName);   // 0x006e9a00

// Writes the message to Warnings.txt, saves the game if it can, shows the message
// and ends the program.
void ReportError(const char* pcFormat, ...);   // 0x00476e20

// Appends the message to Warnings.txt and, unless Morrowind.ini's
// AllowYesToAll says otherwise, shows it in a Yes / Yes to All box.
void ReportWarning(const char* pcFormat, ...);   // 0x00477400

// Shows a question with "Yes" and "No" in the game's own box: IDYES or IDNO.
int AskWarning(const char* pcText, ...);       // 0x00477b50

// While set, ReportWarning only writes Warnings.txt (no message box).
extern bool g_bSuppressWarningDialog;           // 0x007c8f71

#endif // GAME_DEBUG_H
