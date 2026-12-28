// The dialogue menu's list of topics and services (0x005be6c0-0x005beef1).
#include <string>
#include <string.h>
#include <game/debug.h>
#include <game/iterated_list.h>
#include <game/menu_dialog.h>
#include <game/npc.h>
#include <game/script.h>

extern UI_ID g_idMenuDialog_a_topic;                // 0x007d3452
extern UI_ID g_idPartHyperText_link;                // 0x007d7c8c
extern UI_ID g_idPartHyperText_disabled;            // 0x007d7cf4

bool UI_ClickDialogTopic(const char* pcOwner, int iFirst, int iSecond, int iThird, Element* pSource);   // 0x005bfab0

// Ids at a multiple of four are read as a whole key.
#define WHOLE_KEY(id) (*(PropertyKey*)&(id))

static inline void ShowEntry(Element* pList, PropertyKey kId, bool bVisible) {
    Element* pEntry = pList->FindChild(kId);
    pEntry->SetVisible(bVisible);
}

static inline void ShowEntry(Element* pList, UI_ID id, bool bVisible) {
    PropertyKey kId;
    kId.m_id = id;
    Element* pEntry = pList->FindChild(kId);
    pEntry->SetVisible(bVisible);
}

// Whether the actor offers any of the services (SERVICE_*).
static inline bool Offers(MobileActor* pActor, int iServices) {
    return (int)(((AIConfig*)pActor->m_pReference->m_pBaseObject->GetAIConfig())->m_uiMerchantFlags & iServices) > 0;
}

static inline float GetRed(Element* pElement) { return pElement->m_fRed; }
static inline float GetGreen(Element* pElement) { return pElement->m_fGreen; }
static inline float GetBlue(Element* pElement) { return pElement->m_fBlue; }
static inline float GetAlpha(Element* pElement) { return pElement->m_fAlpha; }

// NOT MATCHING YET (0x005be6c0): 3 bytes, the vtable for the first GetScript()
// is loaded in eax in the original and edx here, and the marker's erase keeps an
// unused iterator at +0x30 instead of +0x34. Tried locals for the script, record
// and reference, the checks as one condition or nested, the loops' elements in
// shared locals, and inline getters (which move the inlining budget).
void UI_UpdateTopicsList() {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (!pMenu) return;
    bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    PropertyKey kActor;
    kActor.m_id = g_idPartHyperText_actor;
    MobileActor* pActor = (MobileActor*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
    Element* pList = pMenu->FindChild(g_idMenuDialog_topics_pane);
    Element* pPane = pList->FindChild(g_idPartScrollPane_pane);
    std::vector<Element*>::iterator it = pPane->m_vChildren.begin();
    std::vector<Element*>::iterator itEnd = pPane->m_vChildren.end();
    while (it != itEnd) (*it++)->SetVisible(false);

    // The services come first, above the divider.
    if (pActor->m_cActorType != ACTOR_TYPE_CREATURE) ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_persuasion), true);
    ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_divider), true);
    ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_service_barter), Offers(pActor, SERVICE_BARTER_MASK));
    ShowEntry(pList, g_idMenuDialog_service_repair, Offers(pActor, SERVICE_REPAIRS));
    ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_service_spells), Offers(pActor, SERVICE_SPELLS));
    ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_service_training), Offers(pActor, SERVICE_TRAINING));
    ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_service_travel),
              ((AIConfig*)pActor->m_pReference->m_pBaseObject->GetAIConfig())->m_pTravelDestinations != 0);
    ShowEntry(pList, g_idMenuDialog_service_spellmaking, Offers(pActor, SERVICE_SPELLMAKING));
    ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_service_enchanting), Offers(pActor, SERVICE_ENCHANTING));
    int iCompanion;
    if (pActor->m_pReference->m_pBaseObject->GetScript()) {
        // A companion's script has a short "Companion" above zero.
        if (pActor->m_pReference->m_pBaseObject->GetScript()->GetLocalVarIndexAndType("Companion", &iCompanion) == 's' &&
            pActor->m_pReference->GetScriptVariables()->m_psShortValues[iCompanion] > 0) {
            ShowEntry(pList, WHOLE_KEY(g_idMenuDialog_service_companion), true);
        }
    }

    // The topics in use move behind a marker, in order; whatever stays between
    // the divider and the marker is no longer known.
    IteratedList* pTopics = new IteratedList;
    CollectTopics(pActor, pTopics);
    pPane->CreateBlock(UI_PROPERTY_MAX, false);
    pTopics->GetFirst();
    for (IteratedList::Node* pNode = pTopics->GetFirst(); pNode; pNode = pTopics->GetNext()) {
        it = pPane->m_vChildren.begin();
        itEnd = pPane->m_vChildren.end();
        Dialogue* pTopic = (Dialogue*)pNode->m_pData;
        while (it != itEnd) {
            Element* pChild = *it++;
            if (pChild->m_id == g_idMenuDialog_divider) break;
        }
        while (it != itEnd && (*it)->m_id != UI_PROPERTY_MAX && (*it)->GetTextString() != pTopic->GetTopicName()) ++it;
        if ((*it)->m_id != UI_PROPERTY_MAX && it != itEnd) {
            Element* pElement = *it;
            pElement->SetVisible(true);
            UI_SetPropertyOf(pElement, g_idPartTextSelect_idle_color, UI_PROPERTY_NORMAL_COLOR);
            pPane->m_vChildren.erase(it);
            pPane->m_vChildren.push_back(pElement);
        } else {
            UI_AddDialogueTopic(pPane, g_idMenuDialog_a_topic, pTopic->GetTopicName(), pTopic, (UIEventCallback)UI_ClickDialogTopic);
        }
    }

    it = pPane->m_vChildren.begin();
    itEnd = pPane->m_vChildren.end();
    while (it != itEnd) {
        Element* pChild = *it++;
        if (pChild->m_id == g_idMenuDialog_divider) break;
    }
    if (it != itEnd) {
        while (true) {
            Element* pElement = *it;
            if (pElement->m_id == UI_PROPERTY_MAX) break;
            pPane->m_vChildren.erase(it);
            DebugTrace("@#$ Topic '%s' was deleted.", pElement->GetText());
            // Links to it in the text turn back into plain words.
            Element* pScroll = pMenu->FindChild(g_idMenuDialog_scroll_pane);
            Element* pLink = pScroll->FindChild(g_idPartHyperText_link);
            while (pLink) {
                PropertyKey kLinked;
                kLinked.m_id = g_idPartHyperText_dialog;
                void* pLinked = pLink->GetProperty(kLinked, 8, 0, 0).m_pPointer;
                PropertyKey kDeleted;
                kDeleted.m_id = g_idPartHyperText_dialog;
                if (pLinked == pElement->GetProperty(kDeleted, 8, 0, 0).m_pPointer) {
                    DebugTrace("@#$ Found link to topic '%s' in dialog.", pElement->GetText());
                    pLink->SetColourFloat(GetRed(pLink->m_pParent), GetGreen(pLink->m_pParent), GetBlue(pLink->m_pParent),
                                          GetAlpha(pLink->m_pParent));
                    UI_SetPropertyOf(pLink, g_idPartHyperText_disabled, UI_PROPERTY_TRUE);
                    g_pWorldController->m_pMenuController->m_pMenuInputController->InvalidateElementReferences(pLink);
                    g_pWorldController->m_pMenuController->m_pMenuInputController->InvalidateElementReferences(pLink->m_pParent);
                }
                pLink = pScroll->FindChildAfter(g_idPartHyperText_link, &pLink);
            }
            delete pElement;
        }
        Element* pMarker = *it;
        pPane->m_vChildren.erase(it);
        delete pMarker;
    }
    if (!bWaiting) pMenu->PerformLayout(1);
    delete pTopics;
}

void UI_AddDialogueTopic(Element* pPane, UI_ID idTopic, const char* pcName, Dialogue* pTopic, UIEventCallback pfnClick) {
    Element* pElement = 0;
    std::vector<Element*>::iterator it = pPane->m_vChildren.begin();
    std::vector<Element*>::iterator itEnd = pPane->m_vChildren.end();
    for (; it != itEnd; ++it) {
        if (strcmp((*it)->GetText(), pcName) == 0) break;
    }
    if (it == itEnd) {
        pElement = pPane->CreateWidget(idTopic, (int)UI_CreatePartTextSelect, 0);
        pElement->SetText(pcName);
        pElement->m_iBorderAllSides = 0;
        pElement->m_iBorderTop = 3;
        pElement->m_iBorderBottom = 3;
        pElement->SetProperty((Property)(unsigned short)g_idPartHyperText_dialog, (int)pTopic, 8);
        pElement->SetProperty(UI_PROPERTY_CLICK, (int)pfnClick, 0x20);
        UI_SetStandardProperty(pElement, UI_PROPERTY_USE_PARAGRAPH_HEIGHT, UI_PROPERTY_TRUE, UI_PROPERTY_TYPE_PROPERTY);
    } else {
        pElement = *it;
        pElement->SetVisible(true);
        pPane->m_vChildren.erase(it);
        pPane->m_vChildren.push_back(pElement);
    }
    UI_SetPropertyOf(pElement, g_idPartTextSelect_idle_color, UI_PROPERTY_NORMAL_COLOR);
}
