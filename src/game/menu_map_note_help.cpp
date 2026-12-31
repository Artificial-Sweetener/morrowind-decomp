// The map's tooltip over a travel destination: the cell's notes.
#include <string.h>
#include <game/cell.h>
#include <game/iterated_list.h>
#include <game/string_buffer.h>
#include <game/ui.h>

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

void __cdecl UI_AddTravelMarkerHelp(Cell* pCell, Element* pMain) {   // 0x005f0da0
    IteratedList* pNotes = pCell->m_pMapNotes;
    if (pNotes) {
        for (IteratedList::Node* p = pNotes->GetFirst(); p; p = pNotes->GetNext()) {
            MapNote* pNote = (MapNote*)p->m_pData;
            Element* pRow = pMain->CreateBlock((UI_ID)UI_PROPERTY_NULL, false);
            pRow->SetAutoWidth(true);
            pRow->m_fWidthProportional = 1.0f;
            pRow->SetAutoHeight(true);
            pRow->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
            Element* pMarker = pRow->CreateImage((UI_ID)UI_PROPERTY_NULL, "icons\\map_marker_red.tga", false);
            pMarker->SetHeight(15);
            pMarker->SetWidth(15);
            char* pcText = g_kThreadSafeStringBuffer.Get();
            memset(pcText, 0, 0x46);
            strncpy(pcText, pNote->m_pcText, 0x40);
            // Only the first line, and no more than fits.
            char* pcBreak = strchr(pcText, '\n');
            if (pcBreak) {
                *pcBreak = 0;
                strcat(pcText, " ...");
            }
            if (strlen(pcText) >= 0x40) {
                *strrchr(pcText, ' ') = 0;
                strcat(pcText, " ...");
            }
            pRow->CreateLabel((UI_ID)UI_PROPERTY_NULL, pcText, false, false);
        }
    }
}
