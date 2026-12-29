// The journal's text: a page of HTML kept in memory, in the saved game and in
// Journal.htm.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/font.h>
#include <game/game_setting_ids.h>
#include <game/global_variable.h>
#include <game/menu_dialog.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>
#include <game/world_controller.h>

// The game setting of each month's name. Working name.
extern int g_aiMonthNameSettings[12];   // 0x0079449c

void JournalHTML::Save(TES3File* pFile) {
    if (m_pcText && strlen(m_pcText)) {
        BaseObject kRecord;
        kRecord.m_kObjectType.Set('RUOJ');
        kRecord.WriteFileHeader(pFile);
        pFile->WriteChunkData('EMAN', m_pcText, m_uiTextBufferSize);
        pFile->EndRecord();
    }
}

// Unless the sizes agree, the buffer becomes one byte larger than the record.
// Save writes the whole buffer, so the record can grow each time.
void JournalHTML::Load(TES3File* pFile) {
    if (pFile->GetFirstSubrecord() != 'RUOJ') return;
    for (unsigned int uiTag = pFile->GetNextSubrecord(); uiTag; uiTag = pFile->GetNextSubrecord()) {
        if (uiTag == 'EMAN') {
            if (pFile->GetChunkSize() != m_uiTextBufferSize) {
                m_uiTextBufferSize = pFile->GetChunkSize() + 1;
                m_pcText = (char*)realloc(m_pcText, m_uiTextBufferSize);
                memset(m_pcText, 0, m_uiTextBufferSize);
            }
            if (m_pcText) pFile->ReadChunkData(m_pcText, m_uiTextBufferSize);
            DeleteFile("Journal.htm");
            HANDLE hFile = CreateFile("Journal.htm", GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
            if (hFile != INVALID_HANDLE_VALUE) {
                DWORD dwWritten;
                WriteFile(hFile, m_pcText, strlen(m_pcText), &dwWritten, 0);
                CloseHandle(hFile);
            }
        }
        if (!pFile->HasNextSubrecord()) break;
    }
}

// Adds a dated entry with the response's text to the page and the file, and
// tells the player when the dialogue menu is open.
void JournalHTML::UpdateJournal(DialogueInfo* pInfo, MobileActor* pActor) {
    char* pcDate = g_kThreadSafeStringBuffer.GetSecondary();
    float fDaysPassed = g_pWorldController->m_pGvarDaysPassed->GetFloatValue();
    float fMonth = g_pWorldController->m_pGvarMonth->GetFloatValue();
    float fDay = g_pWorldController->m_pGvarDay->GetFloatValue();
    sprintf(pcDate, "<FONT COLOR=\"9F0000\">%d %s (%s %d)</FONT><BR>\n", (int)fDay,
        (const char*)g_pWorldController->GetGameSettingValue(g_aiMonthNameSettings[(int)fMonth]),
        (const char*)g_pWorldController->GetGameSettingValue(GMST_sDay), (int)fDaysPassed);
    Reference* pReference = pActor->m_pReference;
    ((Font*)g_pWorldController->m_apFonts[0])->SubstituteTextMacros((Actor*)pReference->m_pBaseObject, pInfo->GetText());
    if (m_pcText) {
        unsigned int uiSize = strlen(m_pcText) + strlen(g_pcSubstitutedText) + strlen(pcDate) + strlen("<P>\n");
        if (uiSize >= m_uiTextBufferSize) {
            m_uiTextBufferSize += 0x400;
            m_pcText = (char*)realloc(m_pcText, m_uiTextBufferSize);
            if (!m_pcText) ReportWarning("Your journal could not grow to size %d.\r\n", m_uiTextBufferSize);
        }
        strcat(m_pcText, pcDate);
        strcat(m_pcText, g_pcSubstitutedText);
        strcat(m_pcText, "<P>\n");
    }
    HANDLE hFile = CreateFile("Journal.htm", GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (hFile != INVALID_HANDLE_VALUE) {
        DWORD dwWritten;
        SetFilePointer(hFile, 0, 0, FILE_END);
        WriteFile(hFile, pcDate, strlen(pcDate), &dwWritten, 0);
        WriteFile(hFile, g_pcSubstitutedText, strlen(g_pcSubstitutedText), &dwWritten, 0);
        WriteFile(hFile, "<P>\n", strlen("<P>\n"), &dwWritten, 0);
        WriteFile(hFile, "\r\n", strlen("\r\n"), &dwWritten, 0);
        CloseHandle(hFile);
    }
    StripHyperlinkMarks(g_pcSubstitutedText);
    if (UI_FindMenu(g_idMenuDialog)) {
        ShowDialogueMessage((const char*)g_pWorldController->GetGameSettingValue(GMST_sJournalEntry), RESPONSE_NOTIFY, 0);
    }
    m_bChangedSinceLastSync = true;
}
