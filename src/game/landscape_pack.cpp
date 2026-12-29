// Packing the vertices and normals of a landscape.
#include <game/vector3.h>
#include <ni/NiPoint3.h>

SignedByte3 PackByteVector(Vector3 kVector) {   // 0x004ce6d0
    SignedByte3 kPacked;
    kPacked.x = kVector.x * 127.0f;
    kPacked.y = kVector.y * 127.0f;
    kPacked.z = kVector.z * 127.0f;
    return kPacked;
}

Short3 PackShortVector(Vector3 kVector) {   // 0x004ce760
    Short3 kPacked;
    kPacked.x = kVector.x + (kVector.x >= 0.0f ? 0.5f : -0.5f);
    kPacked.y = kVector.y + (kVector.y >= 0.0f ? 0.5f : -0.5f);
    kPacked.z = kVector.z + (kVector.z >= 0.0f ? 0.5f : -0.5f);
    return kPacked;
}
