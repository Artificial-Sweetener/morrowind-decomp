// Loading the saved place of a menu. Kept out of ui.h: one more declaration there
// changes the code of functions that match (docs/vc6-idioms.md).
#ifndef GAME_MENU_POSITION_H
#define GAME_MENU_POSITION_H

#include <game/ui.h>

bool LoadMenuPosition(Element* pElement, UI_ID idOverride);   // 0x005972c0

#endif // GAME_MENU_POSITION_H
