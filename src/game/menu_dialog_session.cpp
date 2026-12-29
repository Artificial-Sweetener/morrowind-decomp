// Opening the dialogue menu on an actor, answering and saying goodbye
// (0x005be3d0, 0x005c0410, 0x005bf7c0). Function names are working names.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <game/debug.h>
#include <game/menu_dialog.h>
#include <game/string_buffer.h>

void UI_HideWindows();                              // 0x005964b0
void UI_PrintConsoleLine(const char* pcText, bool bDefaultColour);   // 0x005b2c20

// What is left over when only whole lines are shown.
static inline int GetSpare(int iInner, int iLine) {
    return iInner - iInner / iLine * iLine;
}

// NOT MATCHING YET (0x005be3d0): the size is right, but the actor is in edi and
// the menu in esi, and the original has them the other way round (38 bytes).
// With the first TimingUpdate only for a new menu the registers are right, but
// the original calls it always. Tried: helpers for getting the menu and
// setting the actor, early return, and other locals.
void UI_OpenDialogueMenu(MobileActor* pActor) {
    Element* pOpen = UI_FindMenu(g_idMenuDialog);
    if (pOpen) UI_SetIntegerOf(pOpen, g_idMenuDialog_answer, -1);
    if (pActor) {
        g_pDialogueActor = pActor;
        Element* pMenu = UI_FindMenu(g_idMenuDialog);
        if (!pMenu) {
            pMenu = UI_CreateMenu(g_idMenuDialog);
            UI_SetupDialogMenu(pMenu);
        }
        pMenu->TimingUpdate();
        UI_RequestMenuModeOn(g_idMenuDialog);
        UI_HideWindows();
        LoadMenuPosition(pMenu, 0);
        pMenu->SetText(pActor->m_pReference->m_pBaseObject->GetName());
        pMenu->SetProperty((Property)(unsigned short)g_idPartHyperText_actor, (int)pActor, 8);
        UI_SetIntegerOf(pMenu, g_idMenuDialog_start_disposition, pActor->GetDispositionRaw());
        Element* pDisposition = pMenu->FindChild(g_idMenuDialog_disposition);
        if (pDisposition && pActor->m_cActorType != ACTOR_TYPE_NPC) pDisposition->SetVisible(false);
        pMenu->PerformLayout(1);
        pMenu->TimingUpdate();
        // Borders take up what is left over, so that only whole lines show.
        Element* pFrame = pMenu->FindChild(g_idMenuDialog_scroll_pane);
        pFrame = pFrame->FindChild(g_idPartScrollPane_outer_frame);
        int iHeight = pFrame->m_pParent && pFrame->m_iHeight == (int)UI_PROPERTY_INHERIT ? pFrame->m_pParent->GetResolvedHeight()
                                                                                         : abs(pFrame->m_iHeight);
        int iBottom = pFrame->m_iPaddingBottom > 0 ? pFrame->m_iPaddingBottom : pFrame->m_iPaddingAllSides;
        int iTop = pFrame->m_iPaddingTop > 0 ? pFrame->m_iPaddingTop : pFrame->m_iPaddingAllSides;
        int iInner = iHeight - iTop - iBottom;
        int iLine = (int)UI_LineHeight();
        int iHalf = GetSpare(iInner, iLine) / 2;
        pFrame->m_iBorderTop = iHalf;
        pFrame->m_iBorderLeft = iHalf;
        pFrame->m_iBorderRight = iHalf;
        pFrame->m_iBorderBottom = iHalf + (iHalf * 2 != GetSpare(iInner, iLine));
        pMenu->PerformLayout(1);
        g_bGoodbyeChoice = false;
    }
}

static inline void ResetAnswer() {
    Element* pAnswered = UI_FindMenu(g_idMenuDialog);
    if (pAnswered) UI_SetIntegerOf(pAnswered, g_idMenuDialog_answer, -1);
}

static inline void* GetPointer(Element* pElement, UI_ID id) {
    PropertyKey kKey;
    kKey.m_id = id;
    return pElement->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

// 0x005c0410
bool UI_DialogueAnswerClick(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    MobileActor* pActor = (MobileActor*)GetPointer(pMenu, g_idPartHyperText_actor);
    Element* pScroll = pMenu->FindChild(g_idMenuDialog_scroll_pane);
    Element* pPane = pScroll->FindChild(g_idPartScrollPane_pane);
    bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    PropertyKey kAnswer = *(PropertyKey*)&g_idMenuDialog_answer;
    int iAnswer = pElement->GetProperty(kAnswer, 1, 0, 0).m_iInteger;
    UI_SetIntegerOf(pMenu, g_idMenuDialog_answer, iAnswer);
    Element* pLast = 0;
    // Naming begin() separately keeps the iterator in edi across erase.
    const std::vector<Element*>::iterator itFirst = pPane->m_vChildren.begin();
    std::vector<Element*>::iterator it = itFirst;
    while (it != pPane->m_vChildren.end()) {
        Element* pChild = *it;
        UI_ID id = pChild->m_id;
        if (id == g_idMenuDialog_answer_block) {
            it = pPane->m_vChildren.erase(it);
            delete pChild;
        } else {
            pLast = pChild;
            ++it;
        }
    }
    pLast->m_iBorderBottom = (int)UI_LineHeight();
    if (g_bGoodbyeChoice) {
        UI_DialogueByeClick(pMenu, iEvent, iData0, iData1, pScroll);
    } else {
        Element* pBar = pScroll->FindChild(g_idPartScrollPane_vert_scrollbar);
        UI_ScrollSetCurrent(pBar, 0x3FFFFFFF);   // to the end
        Dialogue* pTopic = (Dialogue*)GetPointer(pMenu, g_idPartHyperText_dialog);
        if (pTopic) {
            Reference* pSpeaker = pActor->m_pReference;
            DialogueInfo* pInfo = pTopic->GetFilteredInfo(pSpeaker->m_pBaseObject, pSpeaker, true);
            if (pInfo) {
                std::string strText(pInfo->GetText());
                if (strText.size() > 0) {
                    UI_CreateResponseText(pMenu, strText.c_str(), RESPONSE_TEXT, 0);
                    pInfo->RunScript(pSpeaker);
                    ResetAnswer();
                    UI_UpdateTopicsList();
                }
            }
        }
        if (!bWaiting) pMenu->PerformLayout(1);
    }
    return true;
}

static inline void LeaveDialogue() { UI_RequestMenuModeOff(g_idMenuDialog); }

static inline bool CanSayGoodbye(Element* pMenu) {
    UI_ID idMenu = pMenu->m_id;
    if (idMenu == g_idMenuDialog) {
        if (pMenu->FindChild(g_idMenuDialog_answer_block) && !g_bGoodbyeChoice) return false;
        UI_FindMenu(g_idMenuPersuasion);
    }
    return true;
}

// The message is passed a std::string for a %d, as in the original.
static inline void LogDisposition(int iStart, int iPermanent, const std::string& strText) {
    char* pcMessage = g_kThreadSafeStringBuffer.Get();
    sprintf(pcMessage, "goodbye %d %d %d", iStart, iPermanent, strText);
    DebugTrace(pcMessage);
}

// CloseDialogueMenu, inline.
static inline void CloseMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (pMenu) {
        UI_SaveMenuPosition(pMenu, 0);
        LeaveDialogue();
        DebugTrace();
        DebugTrace(pMenu, UI_GetIDName(g_idMenuDialog));
        delete pMenu;
    }
}

static inline int GetStartingDisposition(Element* pMenu) {
    PropertyKey kStart;
    kStart.m_id = g_idMenuDialog_start_disposition;
    int iStart = pMenu->GetProperty(kStart, 1, 0, 0).m_iInteger;
    return iStart;
}

// 0x005bf7c0
bool UI_DialogueByeClick(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (pMenu) {
        if (!CanSayGoodbye(pMenu)) return true;
        MobileNPC* pActor = (MobileNPC*)GetPointer(pMenu, g_idPartHyperText_actor);
        if (pActor && pActor->m_cActorType == ACTOR_TYPE_NPC) {
            // Only the lasting part of what the player did to the disposition stays.
            PropertyKey kPermanent = *(PropertyKey*)&g_idMenuDialog_perm_disposition;
            int iPermanent = pMenu->GetProperty(kPermanent, 1, 0, 0).m_iInteger;
            int iStart = GetStartingDisposition(pMenu);
            pActor->SetInstanceDisposition(iStart);
            pActor->ModInstanceDisposition(iPermanent);
            std::string strText((const char*)g_pWorldController->GetGameSettingValue(GMST_sDialogMenu1));
            strText += (char)pActor->GetDisposition();
            LogDisposition(iStart, iPermanent, strText);
            if (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS) {
                UI_PrintConsoleLine(strText.c_str(), false);
            }
        }
        UI_SetIntegerOf(pMenu, g_idMenuDialog_perm_disposition, 0);
        CloseMenu();
        LeaveDialogue();
    }
    return true;
}
