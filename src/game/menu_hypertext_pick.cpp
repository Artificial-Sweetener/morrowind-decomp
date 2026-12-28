// A click on hypertext: if it hit a link that still works, ask about its topic.
#include <game/menu_dialog.h>

extern UI_ID g_idPartHyperText_plain_text;      // 0x007d7ce0
extern UI_ID g_idPartHyperText_disabled;        // 0x007d7cf4

bool UI_HyperTextPick(Element* pElement, int iB, int iC, int iD) {
    Element* pText = pElement->FindChild(g_idPartHyperText_plain_text);
    Element* pFound = pText->FindLinkAt(iC, iD);
    if (pFound) {
        PropertyKey kDisabled = *(PropertyKey*)&g_idPartHyperText_disabled;
        if (pFound->GetProperty(kDisabled, 0x10, 0, 0).m_eProperty != UI_PROPERTY_TRUE) {
            PropertyKey kActor = *(PropertyKey*)&g_idPartHyperText_actor;
            MobileActor* pActor = (MobileActor*)pElement->GetProperty(kActor, 8, (int)pElement, 0).m_pPointer;
            PropertyKey kDialog = *(PropertyKey*)&g_idPartHyperText_dialog;
            Dialogue* pTopic = (Dialogue*)pFound->GetProperty(kDialog, 8, 0, 0).m_pPointer;
            UI_SelectDialogueLink(pActor, pTopic);
        }
    }
    return true;
}
