// The scene nodes of UI elements. An element without a node of its own (a
// layout block, say) leaves its children's nodes to the next node above it.
#ifndef GAME_UI_ELEMENT_NODES_H
#define GAME_UI_ELEMENT_NODES_H

#include <game/node_children.h>
#include <game/ui.h>

extern NiNode* g_pUISceneRoot;   // 0x007d1bac: working name; for elements with no node above them

// NiPointer with the assignment from another pointer, which ni/NiRefObject.h
// does not have yet.
struct ChildPointer {
    ChildPointer(NiAVObject* pObject) {
        m_pObject = pObject;
        if (m_pObject) m_pObject->IncRefCount();
    }
    ChildPointer(const ChildPointer& kOther) {
        m_pObject = kOther.m_pObject;
        if (m_pObject) m_pObject->IncRefCount();
    }
    ~ChildPointer() {
        if (m_pObject) m_pObject->DecRefCount();
    }
    ChildPointer& operator=(const ChildPointer& kOther) {
        if (m_pObject != kOther.m_pObject) {
            if (m_pObject) m_pObject->DecRefCount();
            m_pObject = kOther.m_pObject;
            if (m_pObject) m_pObject->IncRefCount();
        }
        return *this;
    }
    ChildPointer& operator=(NiAVObject* pObject) {
        if (m_pObject != pObject) {
            if (m_pObject) m_pObject->DecRefCount();
            m_pObject = pObject;
            if (m_pObject) m_pObject->IncRefCount();
        }
        return *this;
    }
    bool operator!=(const ChildPointer& kOther) const { return m_pObject != kOther.m_pObject; }

    NiAVObject* m_pObject;
};

// The children of a node (NiTArray). Working names.
struct CompactingArray {
    // Moves the children together, over the places of those taken out.
    void Compact() {                   // 0x0058c3d0 (out of line)
        if (m_uiCount == 0 || m_uiCount == m_uiSize) return;
        unsigned int uiTo = 0;
        for (unsigned int i = 0; i < m_uiSize; i++) {
            if (m_aspItems[i] != ChildPointer(0)) {
                if (m_aspItems[uiTo] != m_aspItems[i]) {
                    m_aspItems[uiTo] = m_aspItems[i];
                    m_aspItems[i] = 0;
                }
                uiTo++;
            }
        }
    }

    void* m_pVirtualTable;             // +0x00
    ChildPointer* m_aspItems;          // +0x04
    unsigned int m_uiMaxSize;          // +0x08
    unsigned int m_uiSize;             // +0x0C
    unsigned int m_uiCount;            // +0x10: the slots in use
};

struct CompactingNode {
    char m_pad00[0x90];
    CompactingArray m_kChildren;       // +0x90
};

static inline void CompactChildren(NiNode* pNode) {
    ((CompactingNode*)pNode)->m_kChildren.Compact();
}

// The scene node of an element, or else the next one above it; null for a null
// element.
static inline NiNode* GetNodeOrAbove(Element* pElement) {
    if (!pElement) return 0;
    NiNode* pNode = (NiNode*)pElement->m_pSceneNode;
    do {
        if (!pNode) pNode = (NiNode*)pElement->m_pSceneNode;
        if (pNode) return pNode;
        pElement = pElement->m_pParent;
    } while (pElement);
    return g_pUISceneRoot;
}

// The same for the parent of an element that may have none.
static inline NiNode* GetParentNode(Element* pElement) {
    if (!pElement->m_pParent) return 0;
    return GetNodeOrAbove(pElement->m_pParent);
}

#endif // GAME_UI_ELEMENT_NODES_H
