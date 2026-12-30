// The button clicked in a message box with buttons.
#ifndef GAME_MESSAGE_BOX_H
#define GAME_MESSAGE_BOX_H

extern int g_iMessageBoxButton;      // 0x007b88c0: -1 until one is clicked (MWSE)

int UI_GetMessageBoxButton();        // 0x005f2160: g_iMessageBoxButton
void UI_ForgetMessageBoxButton();    // 0x005f2170: back to -1; working name

#endif // GAME_MESSAGE_BOX_H
