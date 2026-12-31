// Splitting a script's source into command lines and naming their commands.
#include <ctype.h>
#include <string.h>
#include <game/script.h>

static inline void AppendCommandCharacter(int& iLength, char* pcOutput, char c) {
    pcOutput[iLength] = c;
    ++iLength;
}

bool ScriptCompiler::ReadLine() {
    char* pcBuffer = m_acCommandBuffer;
    m_pcCommandIterator = m_pcCommand;
    m_iCommandIndex = 0;
    m_iUnknown068 = 0;
    memset(pcBuffer, 0, sizeof(m_acCommandBuffer));
    bool bLeading = true;
    m_iCurrentLine++;
    char c;
    for (;;) {
        const char* pcNext;
        while (pcNext = m_pcCommand,
               c = *pcNext++,
               m_pcCommand = pcNext,
               c && c != '\r') {
            if (c == ';') {
                while (c && c != '\n') {
                    c = *pcNext++;
                    m_pcCommand = pcNext;
                }
                break;
            }
            if (m_iUnknown068 + 1 >= 0x200) {
                ReportScriptError(this, "Script %s\nLine %d too long in script", &m_kScriptHeader, m_iCurrentLine);
            }
            if (isalnum(c) ? true : c == '"') {
                bLeading = false;
            } else if (bLeading) {
                continue;
            }
            AppendCommandCharacter(m_iUnknown068, m_acCommandBuffer, c);
        }
        if (c && *m_pcCommand == '\n') m_pcCommand++;
        if (!bLeading) {
            while (m_iUnknown068) {
                if (m_acCommandBuffer[m_iUnknown068 - 1] == ' ') {
                    m_iUnknown068--;
                    pcBuffer[m_iUnknown068] = 0;
                } else if (m_acCommandBuffer[m_iUnknown068 - 1] == '\t') {
                    m_iUnknown068--;
                    pcBuffer[m_iUnknown068] = 0;
                } else break;
            }
            if (m_iUnknown068) return true;
        } else if (!c) {
            return false;
        }
        int& iLine = m_iCurrentLine;
        ++iLine;
        m_pcCommandIterator = m_pcCommand;
        m_iUnknown068 = 0;
        memset(pcBuffer, 0, sizeof(m_acCommandBuffer));
    }
}
