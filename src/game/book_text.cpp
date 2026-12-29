// The text of the book and journal menus: turning a book's markup into lines and
// pictures, splitting those into pages and showing a page. Names are working
// names unless noted.
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/font.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiColor.h>

// A line of text or a picture.
struct BookItem {
    BookItem() { m_kColour.r = 0.0f; m_kColour.g = 0.0f; m_kColour.b = 0.0f; }
    int m_iFont;                                    // +0x00: -1 for a picture
    char* m_pcText;                                 // +0x04: the picture's path; may be null for an empty line
    int m_iOffset;                                  // +0x08: where the line starts in the wrapped text
    NiColor m_kColour;                              // +0x0C
    int m_iWidth;                                   // +0x18: pictures only
    unsigned int m_uiHeight;                        // +0x1C
    int m_iAlignment;                               // +0x20: a UI_PROPERTY_* value
};
MW_ASSERT_SIZE(BookItem, 0x24);

extern UI_ID g_idMenuBook_button_prev;              // 0x007d29da
extern UI_ID g_idMenuBook_button_next;              // 0x007d29f6
extern UI_ID g_idMenuBook_page_1;                   // 0x007d2a4a
extern UI_ID g_idMenuBook_page_2;                   // 0x007d2a4c
extern UI_ID g_idMenuBook_page_number_1;            // 0x007d2aea
extern UI_ID g_idMenuBook_page_number_2;            // 0x007d2a74
extern UI_ID g_idMenuBook_hypertext;                // 0x007d2ae8
extern IteratedList* g_pMagicIndex;                 // 0x007d2b10: the book's items
extern IteratedList* g_pMagicEntries;               // 0x007d2b14: its pages, each a list of items
extern int g_iBookPageWidth;                        // 0x007d2b18
extern int g_iBookPageHeight;                       // 0x007d2b1c
extern int g_iBookPage;                             // 0x007d2b20
extern const NiColor g_kPaletteBlack;               // 0x007de804

// What the tags read so far ask for.
extern int g_iBookAlignment;                        // 0x007b50a8: a UI_PROPERTY_* value
extern int g_iBookImageWidth;                       // 0x007b50ac
extern int g_iBookImageHeight;                      // 0x007b50b0
extern const char* g_apcBookTags[15];               // 0x007b50b4
extern NiColor g_kBookColour;                       // 0x007d2a08
extern int g_iBookFont;                             // 0x007d2b2c
extern char* g_pcBookImage;                         // 0x007d2b30
extern unsigned char g_ucBookLineBreaks;            // 0x007d2b34
extern bool g_bBookBold;                            // 0x007d2b35
extern bool g_bBookFontEnds;                        // 0x007d2b36
extern bool g_bBookBoldEnds;                        // 0x007d2b37

void ReportWarning(const char* pcFormat, ...);      // 0x00477400
void UI_ClearMagicLists();                          // 0x005ad630
int ResolveAssetPath(const char* pcName, char* pcPath);   // 0x0047a960
void UI_HypertextFactory(Element* pElement);        // 0x00640970: MWSE factoryHypertext

static inline bool IsSameColour(const NiColor& kFirst, const NiColor& kSecond) {
    return kFirst.r == kSecond.r && kFirst.g == kSecond.g && kFirst.b == kSecond.b;
}

#define GetFont(iFont) ((Font*)g_pWorldController->m_apFonts[iFont])

static inline void SetRed(Element* pElement, float fRed) { pElement->m_bFlagColourChanged = true; pElement->m_fRed = fRed; }
static inline void SetGreen(Element* pElement, float fGreen) { pElement->m_bFlagColourChanged = true; pElement->m_fGreen = fGreen; }
static inline void SetBlue(Element* pElement, float fBlue) { pElement->m_bFlagColourChanged = true; pElement->m_fBlue = fBlue; }

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

int UI_ParseBookTag(char* pcTag);

// Splits the text at its tags into g_pMagicIndex. The tags' brackets are cut and
// put back. bLines makes every wrapped line its own item; the journal keeps each
// paragraph whole instead.
void UI_LayOutBookText(char* pcText, bool bLines) {   // 0x005aca60
    UI_ClearMagicLists();
    if (pcText && strlen(pcText)) {
        g_pMagicIndex = new IteratedList;
        unsigned int uiLength = strlen(pcText);
        char* pcLine = 0;
        int iFirstTag = 0;
        g_iBookFont = 0;
        g_kBookColour = g_kPaletteBlack;
        g_bBookFontEnds = false;
        for (unsigned int i = 0; i < uiLength; i++) {
            if (pcText[i] != '\n' && pcText[i] != '\r') {
                if (pcText[i] != '<') {
                    if (!pcLine) pcLine = &pcText[i];
                } else {
                    int iTag;
                    if (pcLine && !iFirstTag) {
                        iFirstTag = i;
                        iTag = -1;
                    } else {
                        iTag = i;
                    }
                    pcText[i++] = 0;
                    i += UI_ParseBookTag(&pcText[i]);
                    if (iTag != -1) pcText[iTag] = '<';
                }
            }
            if (g_ucBookLineBreaks) {
                int iLines = 0;
                int iOffset = 0;
                if (pcLine) {
                    Actor* pActor = g_pWorldController->GetMobilePlayer()->GetNPCInstance();
                    GetFont(g_iBookFont)->SubstituteTextMacros(pActor, pcLine);
                    char* pcTag = strchr(g_pcSubstitutedText, '<');
                    while (pcTag) {
                        *pcTag = 0;
                        pcTag = strchr(pcTag + 1, '<');
                    }
                    if (bLines) {
                        iLines = GetFont(g_iBookFont)->WrapTextInPlace(g_pcSubstitutedText, g_iBookPageWidth, true, 0) - 1;
                        g_ucBookLineBreaks += iLines;
                    } else {
                        iLines = GetFont(g_iBookFont)->WrapTextInPlace(g_pcSubstitutedText, g_iBookPageWidth, true, '\n');
                    }
                }
                while (g_ucBookLineBreaks) {
                    BookItem* pItem = new BookItem;
                    pItem->m_pcText = pcLine;
                    pItem->m_iOffset = iOffset;
                    pItem->m_iFont = g_iBookFont;
                    pItem->m_iAlignment = g_iBookAlignment;
                    pItem->m_kColour.r = g_kBookColour.r;
                    pItem->m_kColour.g = g_kBookColour.g;
                    pItem->m_kColour.b = g_kBookColour.b;
                    if (!bLines && iLines > 0) {
                        pItem->m_uiHeight = (int)GetFont(g_iBookFont)->m_pData->m_fFontSize * iLines;
                        iLines = 0;
                    } else {
                        pItem->m_uiHeight = (int)GetFont(g_iBookFont)->m_pData->m_fFontSize;
                    }
                    g_pMagicIndex->AddTail(pItem);
                    if (pcLine && g_pcSubstitutedText && iLines--) {
                        iOffset += strlen(g_pcSubstitutedText + iOffset) + 1;
                    } else {
                        pcLine = 0;
                    }
                    g_ucBookLineBreaks--;
                }
                pcLine = 0;
                if (iFirstTag) {
                    pcText[iFirstTag] = '<';
                    iFirstTag = 0;
                }
                if (g_bBookFontEnds) {
                    g_iBookFont = 0;
                    g_kBookColour = g_kPaletteBlack;
                    g_bBookFontEnds = false;
                }
                if (g_bBookBoldEnds) {
                    g_bBookBold = false;
                    g_bBookBoldEnds = false;
                }
            } else if (g_pcBookImage) {
                BookItem* pItem = new BookItem;
                pItem->m_iFont = -1;
                pItem->m_iAlignment = g_iBookAlignment;
                pItem->m_pcText = new char[strlen(g_pcBookImage) + 1];
                strcpy(pItem->m_pcText, g_pcBookImage);
                pItem->m_iWidth = g_iBookImageWidth;
                pItem->m_uiHeight = g_iBookImageHeight;
                g_pMagicIndex->AddTail(pItem);
                g_pcBookImage = 0;
            }
        }
    }
}

// The value of a hexadecimal digit, and the same added to a variable.
#define HEX_DIGIT(c) (isalpha(c) ? (short)(toupper(c) - 'A' + 10) : (short)((c) - '0'))
#define ADD_HEX_DIGIT(sValue, c) \
    if (isalpha(c)) sValue += toupper(c) - 'A' + 10; \
    else sValue += (c) - '0'

// Reads the tag or attribute at pcTag into the globals above. Returns its length.
int UI_ParseBookTag(char* pcTag) {                  // 0x005acea0
    int iLength = 0;
    char cEnd = '>';
    char* pcEnd = strchr(pcTag, '>');
    char* pcQuote = 0;
    if (!pcEnd) {
        // An attribute: it ends at the first space outside its quotes.
        char* pcFrom = strchr(pcTag, '"');
        if (pcFrom) pcFrom = strchr(pcFrom + 1, '"');
        if (!pcFrom) pcFrom = pcTag;
        cEnd = ' ';
        pcEnd = strchr(pcFrom, ' ');
    }
    if (pcEnd) {
        iLength = pcEnd - pcTag;
        *pcEnd = 0;
    }
    for (int i = 0; i < 15; i++) {
        if (!_strnicmp(pcTag, g_apcBookTags[i], strlen(g_apcBookTags[i]))) {
            int iName = strlen(g_apcBookTags[i]);
            switch (i) {
            case 0:
                g_ucBookLineBreaks = 1;
                break;
            case 1:
                g_ucBookLineBreaks = 2;
                break;
            case 2:
            case 4:
            case 5: {
                int iRead = UI_ParseBookTag(pcTag + iName);
                while (iRead) {
                    iName += iRead + 1;
                    iRead = UI_ParseBookTag(pcTag + iName);
                }
                break;
            }
            case 3:
                g_bBookFontEnds = true;
                break;
            case 6:
                g_bBookBold = true;
                break;
            case 7:
                g_bBookBoldEnds = true;
                break;
            case 8: {
                short sRed = HEX_DIGIT(pcTag[iName + 1]) << 4;
                ADD_HEX_DIGIT(sRed, pcTag[iName + 2]);
                short sGreen = HEX_DIGIT(pcTag[iName + 3]) << 4;
                ADD_HEX_DIGIT(sGreen, pcTag[iName + 4]);
                short sBlue = HEX_DIGIT(pcTag[iName + 5]) << 4;
                ADD_HEX_DIGIT(sBlue, pcTag[iName + 6]);
                g_kBookColour = g_kPaletteBlack;
                if (sRed) g_kBookColour.r = sRed * (1.0f / 255.0f);
                if (sGreen) g_kBookColour.g = sGreen * (1.0f / 255.0f);
                if (sBlue) g_kBookColour.b = sBlue * (1.0f / 255.0f);
                break;
            }
            case 9:
                break;
            case 10: {
                char* pcFace = pcTag + iName + 1;
                if (!_strnicmp(pcFace, "Daedric", strlen("Daedric"))) g_iBookFont = 2;
                else if (!_strnicmp(pcFace, "Century Gothic", strlen("Century Gothic"))) g_iBookFont = 1;
                else g_iBookFont = 0;
                break;
            }
            case 11: {
                char* pcPath = pcTag + iName + 1;
                pcQuote = strchr(pcPath, '"');
                if (pcQuote) {
                    g_pcBookImage = pcPath;
                    *pcQuote = 0;
                }
                break;
            }
            case 12:
                g_iBookImageWidth = atoi(pcTag + iName + 1);
                break;
            case 13:
                g_iBookImageHeight = atoi(pcTag + iName + 1);
                break;
            case 14:
                switch (pcTag[iName + 1]) {
                case 'L':
                case 'l':
                    g_iBookAlignment = UI_PROPERTY_LEFT;
                    break;
                case 'R':
                case 'r':
                    g_iBookAlignment = UI_PROPERTY_RIGHT;
                    break;
                case 'C':
                case 'c':
                    g_iBookAlignment = UI_PROPERTY_CENTER;
                    break;
                }
                break;
            default:
                // Passes a character where the format wants a string.
                ReportWarning("HTML Block Not Found: \"%s\".", pcTag[iName]);
                break;
            }
            break;
        }
    }
    if (pcEnd) *pcEnd = cEnd;
    if (pcQuote) *pcQuote = '"';
    return iLength;
}

#undef HEX_DIGIT
#undef ADD_HEX_DIGIT

// Fills pages with items until the next one no longer fits. bKeepHeadings keeps
// a coloured line on the page of the line after it.
void UI_SplitBookPages(bool bKeepHeadings) {        // 0x005ad340
    g_iBookPage = 0;
    if (g_pMagicIndex && g_pMagicIndex->m_uiCount) {
        g_pMagicEntries = new IteratedList;
        IteratedList* pPage = new IteratedList;
        unsigned int uiHeight = 0;
        g_pMagicEntries->AddTail(pPage);
        for (IteratedList::Node* pNode = g_pMagicIndex->GetFirst(); pNode; pNode = g_pMagicIndex->GetNext()) {
            BookItem* pItem = (BookItem*)pNode->m_pData;
            BookItem* pNext = 0;
            if (bKeepHeadings && pNode->m_pNext) pNext = (BookItem*)pNode->m_pNext->m_pData;
            if (pItem->m_uiHeight >= g_iBookPageHeight) {
                char* pcMessage = g_kThreadSafeStringBuffer.Get();
                char* pcDetail = g_kThreadSafeStringBuffer.GetSecondary();
                sprintf(pcMessage, "An item in your book is too tall. Max height is %d your item was %d.\r\n", g_iBookPageHeight, pItem->m_uiHeight);
                if (pItem->m_iFont == -1) {
                    sprintf(pcDetail, "Your item was this image: %s\r\n\r\n", pItem->m_pcText);
                    strcat(pcMessage, pcDetail);
                } else {
                    char cSaved = 0;
                    if (strlen(pItem->m_pcText) > 101) {
                        cSaved = pItem->m_pcText[100];
                        pItem->m_pcText[100] = 0;
                    }
                    sprintf(pcDetail, "Your text started with: %s\r\n\r\n", pItem->m_pcText);
                    strcat(pcMessage, pcDetail);
                    // Written back even when nothing was cut.
                    pItem->m_pcText[100] = cSaved;
                }
                ReportWarning(pcMessage);
            }
            if (uiHeight && (pItem->m_uiHeight + uiHeight > g_iBookPageHeight
                || (bKeepHeadings && pNext && !IsSameColour(pItem->m_kColour, g_kPaletteBlack)
                    && pNext->m_uiHeight + pItem->m_uiHeight + uiHeight > g_iBookPageHeight))) {
                pPage = new IteratedList;
                uiHeight = 0;
                g_pMagicEntries->AddTail(pPage);
            }
            if (pPage->m_uiCount || pItem->m_pcText) {
                uiHeight += pItem->m_uiHeight;
                pPage->AddTail(pItem);
            }
        }
        if (!pPage->m_uiCount) {
            g_pMagicEntries->RemoveData(pPage);
            delete pPage;
        }
    }
}

// Shows a page in its half of the menu, and the buttons that still lead somewhere.
void ShowBookPage(Element* pMenu, int iPage, bool bHypertext) {   // 0x005ad6f0
    if (pMenu) {
        Element* pPage;
        Element* pNumber;
        if (iPage & 1) {
            pPage = pMenu->Get58(g_idMenuBook_page_2);
            pNumber = pMenu->Get58(g_idMenuBook_page_number_2);
        } else {
            pPage = pMenu->Get58(g_idMenuBook_page_1);
            pNumber = pMenu->Get58(g_idMenuBook_page_number_1);
        }
        pPage->DestroyChildren();
        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
        sprintf(pcBuffer, "%d", iPage + 1);
        pNumber->SetText(pcBuffer);
        if (g_pMagicIndex && g_pMagicEntries && iPage < g_pMagicEntries->m_uiCount) {
            IteratedList* pItems = (IteratedList*)g_pMagicEntries->GetAt(iPage)->m_pData;
            char* pcWrapped = 0;
            for (IteratedList::Node* pNode = pItems->GetFirst(); pNode; pNode = pItems->GetNext()) {
                BookItem* pItem = (BookItem*)pNode->m_pData;
                if (pItem->m_iFont == -1) {
                    char* pcQuote = strchr(pItem->m_pcText, '"');
                    if (pcQuote) {
                        *pcQuote = 0;
                        sprintf(pcBuffer, "BookArt\\%s", pItem->m_pcText);
                        *pcQuote = '"';
                        if (ResolveAssetPath(pcBuffer, pcBuffer)) {
                            Element* pImage = pPage->CreateImage(UI_RegisterID(""), pcBuffer, false);
                            pImage->SetProperty(UI_PROPERTY_BORDER, ValueOf(0), 1);
                            pImage->SetProperty(UI_PROPERTY_SCALE, ValueOf(UI_PROPERTY_TRUE), 0x10);
                            pImage->SetProperty(UI_PROPERTY_WIDTH, ValueOf(pItem->m_iWidth), 1);
                            pImage->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(pItem->m_uiHeight), 1);
                            if (pItem->m_iAlignment != UI_PROPERTY_LEFT) pImage->SetProperty(UI_PROPERTY_JUSTIFY, pItem->m_iAlignment, 0x10);
                        }
                    }
                } else {
                    Element* pText;
                    if (pItem->m_pcText) {
                        if (pItem->m_pcText != pcWrapped) {
                            Actor* pActor = g_pWorldController->GetMobilePlayer()->GetNPCInstance();
                            GetFont(pItem->m_iFont)->SubstituteTextMacros(pActor, pItem->m_pcText);
                            char* pcTag = strchr(g_pcSubstitutedText, '<');
                            while (pcTag) {
                                *pcTag = 0;
                                pcTag = strchr(pcTag + 1, '<');
                            }
                            if (bHypertext) {
                                GetFont(pItem->m_iFont)->WrapTextInPlace(g_pcSubstitutedText, g_iBookPageWidth, true, '\n');
                            } else {
                                GetFont(pItem->m_iFont)->WrapTextInPlace(g_pcSubstitutedText, g_iBookPageWidth, true, 0);
                            }
                            pcWrapped = pItem->m_pcText;
                        }
                        if (g_pcSubstitutedText && g_pcSubstitutedText[pItem->m_iOffset]) {
                            if (bHypertext) {
                                pText = pPage->CreateWidget(g_idMenuBook_hypertext, (int)UI_HypertextFactory, 0);
                                pText->SetText(g_pcSubstitutedText + pItem->m_iOffset);
                                pText->SetPaletteColour(UI_PROPERTY_BLACK_COLOR);
                                pText->SetProperty(UI_PROPERTY_USE_PARAGRAPH_HEIGHT, ValueOf(UI_PROPERTY_MIN), 0x10);
                            } else {
                                pText = pPage->CreateLabel(UI_PROPERTY_NULL, g_pcSubstitutedText + pItem->m_iOffset, false, false);
                                pText->SetPaletteColour(UI_PROPERTY_BLACK_COLOR);
                                pText->SetProperty(UI_PROPERTY_USE_PARAGRAPH_HEIGHT, ValueOf(UI_PROPERTY_MIN), 0x10);
                            }
                        } else {
                            pText = pPage->CreateLabel(UI_PROPERTY_NULL, " ", false, false);
                            pText->SetProperty(UI_PROPERTY_USE_PARAGRAPH_HEIGHT, ValueOf(UI_PROPERTY_MIN), 0x10);
                        }
                    } else {
                        pText = pPage->CreateLabel(UI_PROPERTY_NULL, " ", false, false);
                        pText->SetProperty(UI_PROPERTY_USE_PARAGRAPH_HEIGHT, ValueOf(UI_PROPERTY_MIN), 0x10);
                    }
                    if (pText) {
                        if (pItem->m_iAlignment != UI_PROPERTY_LEFT) pText->SetProperty(UI_PROPERTY_JUSTIFY, pItem->m_iAlignment, 0x10);
                        if (pItem->m_iFont) pText->SetProperty(UI_PROPERTY_FONT, pItem->m_iFont, 1);
                        if (!IsSameColour(pItem->m_kColour, g_kPaletteBlack)) {
                            SetRed(pText, pItem->m_kColour.r);
                            SetGreen(pText, pItem->m_kColour.g);
                            SetBlue(pText, pItem->m_kColour.b);
                        }
                    }
                }
            }
        } else if (iPage == 0) {
            pPage->CreateLabel(UI_RegisterID(""), " ", true, false);
        }
        Element* pPrevious = pMenu->Get58(g_idMenuBook_button_prev);
        if (pPrevious) {
            if (iPage < 2) pPrevious->SetVisible(false);
            else pPrevious->SetVisible(true);
            Element* pNext = pMenu->Get58(g_idMenuBook_button_next);
            if (g_pMagicEntries && iPage < g_pMagicEntries->m_uiCount - 1) pNext->SetVisible(true);
            else pNext->SetVisible(false);
        }
    }
}
