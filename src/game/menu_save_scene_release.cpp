// Releasing the scene objects a menu built. Function names are working names.
#include <ni/NiNode.h>

extern NiPointer<NiAVObject> g_spMenuSceneRoot;     // 0x007d5854
extern NiPointer<NiAVObject> g_spUnknown7D5860;     // 0x007d5860
extern NiPointer<NiAVObject> g_spUnknown7D57A0;     // 0x007d57a0
extern NiPointer<NiAVObject> g_spUnknown7D5800;     // 0x007d5800
extern NiPointer<NiAVObject> g_spUnknown7D57D0;     // 0x007d57d0
extern NiPointer<NiAVObject> g_spUnknown7D58F4;     // 0x007d58f4
struct UI_SceneEntries {
    void Clear();                                   // 0x004048f0: working name
};
extern UI_SceneEntries g_kUnknownList7D5838;        // 0x007d5838

// The part of a scene object used here.
struct UI_SceneObject {
    char m_pad00[0x18];
    NiNode* m_pParent;                              // +0x18
};

void UI_RaceSexFreeParts();                               // 0x0060b130


// NOT MATCHING YET (0x0060ad80): 263 of 303 bytes. For five of the globals the
// original counts down through the address of the count (mov, lea, dec, cmp, mov),
// as for the temporary of DetachChild; ours has one dec. UI_RaceSexReleaseHead
// (0x0060b5a0) does the same with its globals. Tried: about 250 forms of the count
// down, the release and the assignment, explicit destructor calls, and the
// compiler's processor and optimisation options.
void __cdecl UI_ReleaseMenuScene(int iCreated) {   // 0x0060ad80
    if (iCreated) {
        ((UI_SceneObject*)(NiAVObject*)g_spMenuSceneRoot)->m_pParent->DetachChild(g_spMenuSceneRoot);
        g_spUnknown7D5860 = 0;
        g_spUnknown7D57A0 = 0;
        g_spMenuSceneRoot = 0;
        g_spUnknown7D5800 = 0;
        g_spUnknown7D57D0 = 0;
        g_spUnknown7D58F4 = 0;
        g_kUnknownList7D5838.Clear();
        UI_RaceSexFreeParts();
    }
}
