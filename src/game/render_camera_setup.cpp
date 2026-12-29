// WorldControllerRenderCamera: the scene and the camera that looks at it.
#include <stdio.h>
#include <windows.h>
#include <game/camera_setup.h>
#include <game/empty_node.h>
#include <game/ni_matrix.h>
#include <game/node_cast.h>
#include <game/node_children.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/render_properties.h>
#include <game/screen_polygon.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiRenderer.h>

#define CAMERA_ROOT_HEIGHT 600.0f

static inline void SetScene(NiCamera* pCamera, NiNode* pScene) { ((DrawingCamera*)pCamera)->m_spScene = pScene; }
static inline void AttachCamera(NiNode* pRoot, NiCamera* pCamera) { pRoot->AttachChild(pCamera, false); }

// Takes everything out of a node, and out of the nodes in it.
void DetachScene(NiPointer<NiNode> spNode);   // 0x004334c0

WorldControllerRenderCamera::WorldControllerRenderCamera() {   // 0x00432e60
    m_spCameraRoot = 0;
    m_spRoot = 0;
    m_pRenderer = 0;
}

// NOT MATCHING YET (0x00432f10): the destructor. All it does is expand Release()
// in place. That gives 278 of 280 bytes; the original calls the pointer
// assignment (0x00471b00) for the scene root. One more small inline call after
// Release() makes it exact, but none that makes sense here was found. An inline
// CameraData destructor is not it.

void WorldControllerRenderCamera::Initialize(const RenderView* pView) {   // 0x00433030
    m_pRenderer = pView->m_pRenderer;
    if (pView->m_pSceneRoot) m_spRoot = pView->m_pSceneRoot;
    else CreateSceneRoot();
    NiPointer<DitherProperty> spDither = new DitherProperty;
    spDither->SetName("Scene Root Dither Property");
    spDither->SetDithering(true);
    NODE_PROPERTIES(m_spRoot)->AttachProperty((DitherProperty*)spDither);
    if (pView->m_pCamera) {
        m_spCameraRoot = NODE_TRANSFORM(pView->m_pCamera)->GetParent();
        ((SetupCamera*)&m_kCameraData)->Create(pView->m_pCamera, pView->m_pRenderer, pView->m_iWidth, pView->m_iHeight);
    } else if (pView->m_bCreateCamera) {
        CreateCameraRoot(pView);
    }
}

void WorldControllerRenderCamera::Release() {   // 0x004331b0
    if (m_spRoot) {
        int iBefore = NODE_CHILDREN(m_spRoot)->GetCount();
        DetachScene(m_spRoot.m_pObject);
        if (NODE_CHILDREN(m_spRoot)->GetCount()) {
            char acMessage[256];
            sprintf(acMessage, "%s Error: Not all objects removed. Before: %d After: %d\n",
                    NODE_PROPERTIES(m_spRoot)->GetName(), iBefore, NODE_CHILDREN(m_spRoot)->GetCount());
            OutputDebugStringA(acMessage);
        }
        m_spCameraRoot = 0;
        m_spRoot = 0;
        m_pRenderer = 0;
    }
}

void WorldControllerRenderCamera::CreateSceneRoot() {   // 0x00433260
    m_spRoot = new EmptyNode;
    NODE_PROPERTIES(m_spRoot)->SetName("Scene Root");
    NODE_TRANSFORM(m_spRoot)->SetLocalPosition(NiPoint3::ZERO);
    NODE_TRANSFORM(m_spRoot)->SetLocalRotation(g_kIdentityMatrix);
}

void WorldControllerRenderCamera::CreateCameraRoot(const RenderView* pView) {   // 0x00433320
    m_spCameraRoot = new EmptyNode;
    NODE_PROPERTIES(m_spCameraRoot)->SetName("Camera Root");
    NODE_TRANSFORM(m_spCameraRoot)->SetLocalPosition(NiPoint3(0.0f, 0.0f, CAMERA_ROOT_HEIGHT));
    m_spRoot->AttachChild(m_spCameraRoot, true);
    ((SetupCamera*)&m_kCameraData)->Create((NiCamera*)0, pView->m_pRenderer, pView->m_iWidth, pView->m_iHeight);
    SetScene(m_kCameraData.GetCamera(), m_spRoot);
    AttachCamera(m_spCameraRoot, m_kCameraData.GetCamera());
}

void DetachScene(NiPointer<NiNode> spNode) {   // 0x004334c0
    if (!spNode) return;
    for (unsigned int i = 0; i < NODE_CHILDREN(spNode)->GetSize(); i++) {
        NiPointer<NiAVObject> spChild = NODE_CHILDREN(spNode)->GetAt(i);
        if (spChild) {
            if (IsNode(spChild)) {
                NiNode* pChildNode = AsNode(spChild);
                DetachScene(pChildNode);
            }
            ((DetachingNode*)(NiNode*)spNode)->DetachChildAt(i);
        }
    }
}

void WorldControllerRenderCamera::MoveCameraRootToEnd() {   // 0x00433610
    int iCount = NODE_CHILDREN(m_spRoot)->GetCount();
    NiPointer<NiAVObject> spNext = NODE_CHILDREN(m_spRoot)->GetAt(iCount - 1);
    NiPointer<NiAVObject> spChild;
    int i = 0;
    do {
        spChild = NODE_CHILDREN(m_spRoot)->GetAt(i++);
    } while (spChild.m_pObject != m_spCameraRoot.m_pObject && i < iCount);
    if (spChild.m_pObject == m_spCameraRoot.m_pObject) {
        for (i--; i < iCount - 1; i++) {
            spChild = NODE_CHILDREN(m_spRoot)->GetAt(i);
            spNext = NODE_CHILDREN(m_spRoot)->GetAt(i + 1);
            m_spRoot->DetachChild(spNext);
            m_spRoot->DetachChild(spChild);
            m_spRoot->AttachChild(spNext, true);
            m_spRoot->AttachChild(spChild, true);
        }
    }
}
