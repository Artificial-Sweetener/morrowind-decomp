// A doubly linked list of pointers that allocates its nodes in blocks and
// recycles them. ProcessManager uses it. Working names, except where noted.
#ifndef GAME_POOLED_LIST_H
#define GAME_POOLED_LIST_H

class PooledList {
public:
    struct Node {
        void* m_pData;     // +0x00
        Node* m_pNext;     // +0x04: also links the free nodes
        Node* m_pPrev;     // +0x08
    };

    struct Block {
        Block(unsigned int uiCount) : m_pNext(0) {
            m_pNodes = new Node[uiCount];
            for (unsigned int ui = 0; ui < uiCount - 1; ui++) m_pNodes[ui].m_pNext = &m_pNodes[ui + 1];
            m_pNodes[uiCount - 1].m_pNext = 0;
        }
        ~Block() { delete m_pNodes; }

        Block* m_pNext;    // +0x00
        Node* m_pNodes;    // +0x04
    };

    ~PooledList() { FreeBlocks(); }                     // 0x005717f0

    void FreeBlocks();
    // Takes the node off the list and returns its data; leaves pNode at the
    // next one.
    void* Remove(Node*& pNode);                         // 0x00571830
    // The first node with this data, from pStart or the head.
    Node* Find(void* pData, Node* pStart);              // 0x00571910
    // Takes the data off the list, if it is there.
    void RemoveData(void* pData) {
        Node* pNode = Find(pData, 0);
        if (pNode) Remove(pNode);
    }
    // Returns the node's data and moves on to the next node.
    void* GetNextData(Node*& pNode);                    // 0x006b2da0
    void* RemoveHead();                                 // 0x00571b70
    void* RemoveTail();                                 // 0x00571bb0
    void NewNode(Node*& pNode);                         // 0x00571bf0

    // Puts the data at the front of the list.
    void AddHead(void* pData) {
        Node* pNode;
        NewNode(pNode);
        pNode->m_pData = pData;
        pNode->m_pPrev = 0;
        pNode->m_pNext = m_pHead;
        if (m_pHead) m_pHead->m_pPrev = pNode;
        else m_pTail = pNode;
        m_pHead = pNode;
        m_iCount++;
    }

    // Returns the node to the pool.
    void RecycleNode(Node* pNode) {                     // 0x006bbea0
        pNode->m_pData = 0;
        pNode->m_pNext = m_pFree;
        m_pFree = pNode;
    }

    int m_iCount;              // +0x00
    Node* m_pHead;             // +0x04
    Node* m_pTail;             // +0x08
    Node* m_pFree;             // +0x0C
    Block* m_pBlocks;          // +0x10
    unsigned int m_uiBlockSize;   // +0x14
};

inline void PooledList::FreeBlocks() {
    Block* p = m_pBlocks;
    while (p) {
        Block* pBlock = p;
        p = p->m_pNext;
        delete pBlock;
    }
    m_iCount = 0;
    m_pHead = 0;
    m_pTail = 0;
    m_pFree = 0;
    m_pBlocks = 0;
}

inline void* PooledList::RemoveHead() {
    Node* pHead = m_pHead;
    m_pHead = m_pHead->m_pNext;
    if (m_pHead != 0) m_pHead->m_pPrev = 0;
    else m_pTail = 0;
    void* pData = pHead->m_pData;
    RecycleNode(pHead);
    m_iCount--;
    return pData;
}

inline void* PooledList::RemoveTail() {
    Node* pTail = m_pTail;
    m_pTail = m_pTail->m_pPrev;
    if (m_pTail != 0) m_pTail->m_pNext = 0;
    else m_pHead = 0;
    void* pData = pTail->m_pData;
    RecycleNode(pTail);
    m_iCount--;
    return pData;
}

inline void* PooledList::Remove(Node*& pNode) {
    if (pNode == m_pHead) {
        pNode = pNode->m_pNext;
        return RemoveHead();
    } else if (pNode == m_pTail) {
        pNode = 0;
        return RemoveTail();
    } else {
        Node* p = pNode;
        Node* pNext = p->m_pNext;
        Node* pPrev = p->m_pPrev;
        pNode = pNext;
        if (pPrev != 0) pPrev->m_pNext = pNext;
        if (pNext != 0) pNext->m_pPrev = pPrev;
        void* pData = p->m_pData;
        RecycleNode(p);
        m_iCount--;
        return pData;
    }
}

inline void* PooledList::GetNextData(Node*& pNode) {
    if (!pNode) return 0;
    void* pData = pNode->m_pData;
    pNode = pNode->m_pNext;
    return pData;
}

inline PooledList::Node* PooledList::Find(void* pData, Node* pStart) {
    if (!pStart) pStart = m_pHead;
    while (pStart) {
        Node* pNode = pStart;
        if (pData == GetNextData(pStart)) return pNode;
    }
    return 0;
}

#endif // GAME_POOLED_LIST_H
