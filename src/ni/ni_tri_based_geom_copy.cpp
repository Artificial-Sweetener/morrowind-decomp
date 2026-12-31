// NiTriBasedGeom adds nothing to copy when it is cloned. Kept apart from its
// callers so that the compiler does not expand it into them. Built with VC7.0:
// VC6 does not turn a call with an argument into the original's jmp.
class NiObject;

class NiGeometry {
public:
    void CopyMembers(NiObject* pClone);   // 0x006f45c0
};

class NiTriBasedGeom : public NiGeometry {
public:
    void CopyMembers(NiObject* pClone);   // 0x006f15b0
};

void NiTriBasedGeom::CopyMembers(NiObject* pClone) {   // 0x006f15b0
    NiGeometry::CopyMembers(pClone);
}
