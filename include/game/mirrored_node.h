// The model of a body part as seen in a mirror, for the left side of the body.
#ifndef GAME_MIRRORED_NODE_H
#define GAME_MIRRORED_NODE_H

#include <game/empty_node.h>
#include <game/node_properties.h>
#include <game/render_properties.h>

// NetImmerse knows it as BSMirroredNode; include/ni has only a stand-in of that name.
class MirroredNode : public EmptyNode {
public:
    MirroredNode() {   // as AttachStencil, which would change what CreateClone inlines
        if (!GetProperty(PROPERTY_STENCIL)) {
            if (!ms_spStencil) {
                ms_spStencil = new StencilProperty;
                ms_spStencil->SetDrawMode(StencilProperty::DRAW_CLOCKWISE);
                ms_spStencil->SetEnabled(false);
            }
            NODE_PROPERTIES(this)->AttachProperty(ms_spStencil);
        }
    }
    MirroredNode(NiNode* pModel);                       // 0x00476010: takes a copy of the model
    virtual ~MirroredNode();

    virtual const NiRTTI* GetRTTI() const;              // 0x00476920
    virtual NiObject* CreateClone();                    // 0x00476490
    virtual void AddViewerStrings(void* pStrings);      // 0x004766d0
    virtual void UpdateWorldData();                     // 0x004762e0: turns the model inside out

private:
    // Draws the back of the triangles, as the mirror turns them around. All mirrored
    // nodes share the property; one that has its own keeps it.
    void AttachStencil() {
        if (!GetProperty(PROPERTY_STENCIL)) {
            if (!ms_spStencil) {
                ms_spStencil = new StencilProperty;
                ms_spStencil->SetDrawMode(StencilProperty::DRAW_CLOCKWISE);
                ms_spStencil->SetEnabled(false);
            }
            NODE_PROPERTIES(this)->AttachProperty(ms_spStencil);
        }
    }

    void DropStencil() { NODE_PROPERTIES(this)->Detach(PROPERTY_STENCIL); }

    // Takes over copies of a node's children and properties.
    void CopyModel(NiNode* pModel);

    static NiPointer<StencilProperty> ms_spStencil;     // 0x007c8b00
};
MW_ASSERT_SIZE(MirroredNode, 0xB0);

#endif // GAME_MIRRORED_NODE_H
