// The window ShowScenegraph opens: a tree of the scene graphs' nodes.
// Working names, except those in the original's own titles.
#ifndef GAME_TREE_WINDOW_H
#define GAME_TREE_WINDOW_H

#include <mw/common.h>

class NiNode;

class TreeWindow {
public:
    TreeWindow(void* hInstance, void* hOwner, NiNode* pRoot, const char* pcTitle, int iX, int iY, int iWidth, int iHeight);   // 0x0047f750
    ~TreeWindow() { Destroy(); }
    void Destroy();                             // 0x0047f830
    void AddTree(NiNode* pRoot, const char* pcTitle);   // 0x0047f9a0

    void* m_hInstance;                          // +0x00
    void* m_hOwner;                             // +0x04
    void* m_hParent;                            // +0x08
    void* m_hTree;                              // +0x0C
    int m_iField10;
    void* m_hImages;                            // +0x14
    NiNode* m_pRoot;                            // +0x18
    char* m_pcTitle;                            // +0x1C
};
MW_ASSERT_SIZE(TreeWindow, 0x20);

// Called with the commands chosen in the window. Working name.
typedef int (*TreeWindowCommand)(int iEvent, NiNode* pNode, int iUnknown, int iCommand);
extern TreeWindowCommand g_pfnTreeWindowCommand;   // 0x007c9794
int OnSceneGraphCommand(int iEvent, NiNode* pNode, int iUnknown, int iCommand);   // 0x0041d8a0

#endif // GAME_TREE_WINDOW_H
