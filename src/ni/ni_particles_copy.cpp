// NiParticles adds nothing to copy when it is cloned.
// Built with VC7.0, like ni_tri_based_geom_copy.cpp.
class NiObject;

class NiTriBasedGeom {
public:
    void CopyMembers(NiObject* pClone);   // 0x006f15b0
};

class NiParticles : public NiTriBasedGeom {
public:
    void CopyMembers(NiObject* pClone);   // 0x006d2b30
};

void NiParticles::CopyMembers(NiObject* pClone) {   // 0x006d2b30
    NiTriBasedGeom::CopyMembers(pClone);
}
