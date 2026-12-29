// Making the camera of a WorldControllerRenderCamera.
#ifndef GAME_CAMERA_SETUP_H
#define GAME_CAMERA_SETUP_H

#include <game/world_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiRenderer.h>

struct SetupCamera : public WorldControllerRenderCamera::CameraData {
    void Reset();                            // 0x00404640
    // Uses the camera given, or makes one when it is null.
    void Create(NiPointer<NiCamera> spCamera, NiPointer<NiRenderer> spRenderer, int iWidth, int iHeight);   // 0x004046b0
};

#endif // GAME_CAMERA_SETUP_H
