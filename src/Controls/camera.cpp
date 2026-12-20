#include "camera.h"
#include "raylib.h"
#include "raymath.h"
#include "../ETC/global_var.h"
#include <cmath>

Camera camera = {0};
float pitch = 15.0f;  // Slightly looking down
float cameraDistance = 10.0f;
static bool cameraInitialized = false;

void CAM_INIT(){
    camera.projection = CAMERA_PERSPECTIVE;
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 45.0f;
    cameraInitialized = false;
    DisableCursor();
}

void UPDATE_CAMERA(Vector3 targetPos, float deltaTime)
{
    const Vector2 mouseDelta = GetMouseDelta();
    yaw -= mouseDelta.x*0.1f;
    pitch = Clamp(pitch - mouseDelta.y*0.1f, minPitch, maxPitch);
    cameraDistance = Clamp(cameraDistance, 4.0f, 30.0f);

    const float pitchRadians = DEG2RAD*pitch;
    const float yawRadians = DEG2RAD*yaw;
    const Vector3 offset = {
        cameraDistance*cosf(pitchRadians)*sinf(yawRadians),
        cameraDistance*sinf(pitchRadians),
        cameraDistance*cosf(pitchRadians)*cosf(yawRadians)
    };
    const Vector3 desiredPosition = Vector3Add(targetPos, offset);

    if (!cameraInitialized) {
        camera.target = targetPos;
        camera.position = desiredPosition;
        cameraInitialized = true;
    } else {
        const float followAmount = 1.0f - expf(-8.0f*fmaxf(deltaTime, 0.0f));
        camera.target = Vector3Lerp(camera.target, targetPos, followAmount);
        camera.position = Vector3Lerp(camera.position, desiredPosition, followAmount);
    }

    camera.up = {0.0f, 1.0f, 0.0f};
    SetMousePosition(GetScreenWidth()/2, GetScreenHeight()/2);
}
