// The functions that menus have called every frame, see MenuInputController::AddFrameCall.
// Each is a UIEventCallback whose element is the menu that asked for the calls.
#ifndef GAME_MENU_FRAME_CALLS_H
#define GAME_MENU_FRAME_CALLS_H

#include <game/ui.h>

bool UI_UpdateTimePass(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);       // 0x00634d40
// Waits for the key or button to give to a control.
bool UI_BindControlKey(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);       // 0x005bc900
bool UI_MagicMenuLimitSize(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005e2ca0
// Keeps the map menu and the small map on the player. MWSE: updateLocalPlayer.
bool UI_MapFrameUpdate(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);       // 0x005eb760
// Moves the map while it is dragged. Working name.
bool UI_MapDragStep(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);          // 0x005eefe0
// Hide the names shown on the main view once their time is over.
bool UI_WeaponNoticeTimer(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);    // 0x005f55f0
bool UI_MapNoticeTimer(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);       // 0x005f56d0
// Shows the help of the object in the world under the pointer while the inventory is
// open. The other two start and stop it. Working names.
bool UI_UpdateWorldTooltip(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005d2400
bool UI_StartWorldTooltip(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);    // 0x005d2560
bool UI_StopWorldTooltip(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);     // 0x005d25b0

#endif // GAME_MENU_FRAME_CALLS_H
