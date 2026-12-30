// The parts menus are built from: each function turns a new element into one kind of
// part. They are for Element::CreateWidget, and work on an element that exists too.
#ifndef GAME_UI_PARTS_H
#define GAME_UI_PARTS_H

#include <game/ui.h>

void UI_CreatePartButton(Element* pElement);                 // 0x00639420
void UI_CreatePartDragMenu(Element* pElement);               // 0x0063b5e0: a menu that can be moved and resized
void UI_CreatePartFillbar(Element* pElement);                // 0x0063e640
void UI_HypertextFactory(Element* pElement);                 // 0x00640970: text with links
void UI_CreatePartNonDragMenu(Element* pElement);            // 0x00642550: a menu that stays where it is
void UI_CreatePartParagraphInput(Element* pElement);         // 0x00643130
void UI_CreatePartVerticalScrollPane(Element* pElement);     // 0x006486a0
void UI_CreatePartHorizontalScrollPane(Element* pElement);   // 0x00648fd0
void UI_CreatePartTextInput(Element* pElement);              // 0x0064a8e0
void UI_CreatePartTextSelect(Element* pElement);             // 0x0064c180: text that can be clicked

#endif // GAME_UI_PARTS_H
