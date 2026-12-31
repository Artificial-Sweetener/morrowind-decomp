// Sorting the load and save menus' file lists, newest first. Function names are
// working names.
#include <game/tes3_file.h>
#include <game/ui.h>

extern UI_ID g_idMenuLoad;                          // 0x007d4080
extern UI_ID g_idMenuLoad_SaveScroll;               // 0x007d4070
extern UI_ID g_idMenuLoad_file;                     // 0x007d4090
extern UI_ID g_idMenuSave;                          // 0x007d5c20
extern UI_ID g_idMenuSave_SaveScroll;               // 0x007d5c0c
extern UI_ID g_idMenuSave_file;                     // 0x007d5bd2

struct UI_SortWords {
    unsigned short m_ausWord[8];
};

bool __cdecl UI_SortWordsLess(const UI_SortWords& kA, const UI_SortWords& kB);   // 0x005ddd40

static inline TES3File* UI_GetListFile(Element* pRow, PropertyKey kKey) {
    return (TES3File*)pRow->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline TES3File* UI_GetListFileByID(Element* pRow, const UI_ID& idProperty) {
    PropertyKey kKey;
    kKey.m_id = idProperty;
    return (TES3File*)pRow->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline Element* UI_GetLoadListPane(Element* pMenu) {
    PropertyKey kKey = *(PropertyKey*)&g_idMenuLoad_SaveScroll;
    PropertyValue kResult;
    kResult = pMenu->GetProperty(kKey, 8, 0, 0);
    return WidgetScrollPane_GetContentPane((Element*)kResult.m_pPointer);
}

#define SORT_SAVE_LIST(Name, menu, GetPane, GetFile, file) \
void Name() { \
    Element* pMenu = UI_FindMenu(menu); \
    UI_SortWords* pTime = new UI_SortWords; \
    UI_SortWords* pNextTime = new UI_SortWords; \
    if (pMenu) { \
        pMenu->TimingUpdate(); \
        Element* pPane = GetPane; \
        if (pPane) { \
            bool bSorted; \
            do { \
                bSorted = true; \
                Element** ppBegin = pPane->m_vChildren.begin(); \
                int iCount = ppBegin ? pPane->m_vChildren.end() - ppBegin : 0; \
                for (int i = 0; i < iCount; i++) { \
                    Element* pRow = pPane->m_vChildren[i]; \
                    TES3File* pFile = GetFile(pRow, file); \
                    if (pFile) { \
                        pFile->Reopen(0, false); \
                        pFile->GetModifiedTime((_SYSTEMTIME*)pTime); \
                        for (int j = i + 1; j < iCount; j++) { \
                            Element* pOther = pPane->m_vChildren.begin()[j]; \
                            TES3File* pNext = GetFile(pOther, file); \
                            if (pNext) { \
                                pNext->Reopen(0, false); \
                                pNext->GetModifiedTime((_SYSTEMTIME*)pNextTime); \
                                if (UI_SortWordsLess(*pTime, *pNextTime)) { \
                                    pOther->MoveTowardsFront(1); \
                                    bSorted = false; \
                                } \
                            } \
                        } \
                    } \
                } \
            } while (!bSorted); \
        } \
        delete pTime; \
        delete pNextTime; \
        pMenu->PerformLayout(1); \
    } \
}

SORT_SAVE_LIST(UI_SortLoadList, g_idMenuLoad,
               UI_GetLoadListPane(pMenu),
               UI_GetListFile, *(PropertyKey*)&g_idMenuLoad_file)   // 0x005ddb90
SORT_SAVE_LIST(UI_SortSaveList, g_idMenuSave,
               WidgetScrollPane_GetContentPane(pMenu->FindChild(g_idMenuSave_SaveScroll)),
               UI_GetListFileByID, g_idMenuSave_file)   // 0x006120f0
