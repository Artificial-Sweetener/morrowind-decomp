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

// NOT MATCHING YET (0x005be3d0): 476 bytes against 478. The original keeps the
// actor in esi and the menu in edi (the other way round here) and works out the
// spare height in a register of its own. Tried about 60 forms: inline height
// helpers, "%", chained border assignments and reusing the locals.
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
        int iHeight = pFrame->m_pParent && pFrame->m_iHeight == (int)UI_PROPERTY_INHERIT ? pFrame->m_pParent->GetInheritedHeight()
                                                                                         : abs(pFrame->m_iHeight);
        int iBottom = pFrame->m_iPaddingBottom > 0 ? pFrame->m_iPaddingBottom : pFrame->m_iPaddingAllSides;
        int iTop = pFrame->m_iPaddingTop > 0 ? pFrame->m_iPaddingTop : pFrame->m_iPaddingAllSides;
        int iInner = iHeight - iTop - iBottom;
        int iLine = (int)UI_LineHeight();
        int iSpare = iInner - iInner / iLine * iLine;
        int iHalf = iSpare / 2;
        pFrame->m_iBorderTop = iHalf;
        pFrame->m_iBorderLeft = iHalf;
        pFrame->m_iBorderRight = iHalf;
        pFrame->m_iBorderBottom = iHalf + (iHalf * 2 != iSpare);
        pMenu->PerformLayout(1);
        g_bGoodbyeChoice = false;
    }
}

// NOT MATCHING YET (0x005c0410): 763 bytes against 803. The original calls
// vector::_Destroy in the erase and _Tidy in the string constructor, which are
// inline here; more inline helpers move both, but never together.
bool UI_DialogueAnswerClick(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    PropertyKey kActor;
    kActor.m_id = g_idPartHyperText_actor;
    MobileActor* pActor = (MobileActor*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
    Element* pScroll = pMenu->FindChild(g_idMenuDialog_scroll_pane);
    Element* pPane = pScroll->FindChild(g_idPartScrollPane_pane);
    bool bWaiting = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    PropertyKey kAnswer = *(PropertyKey*)&g_idMenuDialog_answer;
    int iAnswer = pElement->GetProperty(kAnswer, 1, 0, 0).m_iInteger;
    UI_SetIntegerOf(pMenu, g_idMenuDialog_answer, iAnswer);
    Element* pLast = 0;
    std::vector<Element*>::iterator it = pPane->m_vChildren.begin();
    while (it != pPane->m_vChildren.end()) {
        Element* pChild = *it;
        if (pChild->m_id == g_idMenuDialog_answer_block) {
            pPane->m_vChildren.erase(it);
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
        PropertyKey kTopic;
        kTopic.m_id = g_idPartHyperText_dialog;
        Dialogue* pTopic = (Dialogue*)pMenu->GetProperty(kTopic, 8, 0, 0).m_pPointer;
        if (pTopic) {
            Reference* pSpeaker = pActor->m_pReference;
            DialogueInfo* pInfo = pTopic->GetFilteredInfo(pSpeaker->m_pBaseObject, pSpeaker, true);
            if (pInfo) {
                std::string strText(pInfo->GetText());
                if (strText.size() > 0) {
                    UI_CreateResponseText(pMenu, strText.c_str(), RESPONSE_TEXT, 0);
                    pInfo->RunScript(pSpeaker);
                    Element* pAnswered = UI_FindMenu(g_idMenuDialog);
                    if (pAnswered) UI_SetIntegerOf(pAnswered, g_idMenuDialog_answer, -1);
                    UI_UpdateTopicsList();
                }
            }
        }
        if (!bWaiting) pMenu->PerformLayout(1);
    }
    return true;
}

// CloseDialogueMenu, inline.
static inline void CloseMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (pMenu) {
        UI_SaveMenuPosition(pMenu, 0);
        UI_RequestMenuModeOff(g_idMenuDialog);
        DebugTrace();
        DebugTrace(pMenu, UI_GetIDName(g_idMenuDialog));
        delete pMenu;
    }
}

// The message is passed a std::string for a %d, as in the original.
// NOT MATCHING YET (0x005bf7c0): the right size, but the original calls the
// string's _Tidy, _Grow, _Eos and append, which are partly inline here.
bool UI_DialogueByeClick(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    if (pMenu) {
        if (pMenu->m_id == g_idMenuDialog) {
            if (pMenu->FindChild(g_idMenuDialog_answer_block) && !g_bGoodbyeChoice) return true;
            UI_FindMenu(g_idMenuPersuasion);
        }
        PropertyKey kActor;
        kActor.m_id = g_idPartHyperText_actor;
        MobileNPC* pActor = (MobileNPC*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
        if (pActor && pActor->m_cActorType == ACTOR_TYPE_NPC) {
            // Only the lasting part of what the player did to the disposition stays.
            PropertyKey kPermanent = *(PropertyKey*)&g_idMenuDialog_perm_disposition;
            int iPermanent = pMenu->GetProperty(kPermanent, 1, 0, 0).m_iInteger;
            PropertyKey kStart;
            kStart.m_id = g_idMenuDialog_start_disposition;
            int iStart = pMenu->GetProperty(kStart, 1, 0, 0).m_iInteger;
            pActor->SetInstanceDisposition(iStart);
            pActor->ModInstanceDisposition(iPermanent);
            std::string strText((const char*)g_pWorldController->GetGameSettingValue(GMST_sDialogMenu1));
            strText += (char)pActor->GetDisposition();
            char* pcMessage = g_kThreadSafeStringBuffer.Get();
            sprintf(pcMessage, "goodbye %d %d %d", iStart, iPermanent, strText);
            DebugTrace(pcMessage);
            if (g_pWorldController->m_pMenuController->m_uiGameplayFlags & GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS) {
                UI_PrintConsoleLine(strText.c_str(), false);
            }
        }
        UI_SetIntegerOf(pMenu, g_idMenuDialog_perm_disposition, 0);
        CloseMenu();
        UI_RequestMenuModeOff(g_idMenuDialog);
    }
    return true;
}
