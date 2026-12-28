// TES3::Stream: the game's NiStream, with a buffer of its own.
#ifndef GAME_STREAM_H
#define GAME_STREAM_H

#include <ni/NiStream.h>

// Where NiStream keeps what it loaded; ni/NiStream.h does not declare it yet.
struct LoadedObjects {
    char m_pad00[0x64];
    NiObject** m_ppObjects;            // +0x64
    unsigned int m_uiUnknown68;        // +0x68
    unsigned int m_uiObjectCount;      // +0x6C
};

namespace TES3 {

class Stream : public NiStream {
public:
    Stream();                          // 0x0051ad20
    virtual ~Stream();                 // 0x0051ad60
    // NiStream's, which ni/NiStream.h does not declare yet.
    bool Load(const char* pcPath);     // 0x006c41d0
    // Textures already in pTextures (a hash map by name) are shared. Working name.
    void SetTextureMap(void* pTextures);   // 0x006c4d40
    NiObject* GetObjectAt(unsigned int i) const { return ((const LoadedObjects*)this)->m_ppObjects[i]; }
    unsigned int GetObjectCount() const { return ((const LoadedObjects*)this)->m_uiObjectCount; }

    char* m_pcBuffer;                  // +0xAC
};

}

#endif // GAME_STREAM_H
