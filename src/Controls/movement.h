#ifndef SPACE3D_MOVEMENT_H
#define SPACE3D_MOVEMENT_H

#include "raylib.h"
#include "raymath.h"
#include <btBulletDynamicsCommon.h>

inline void SetSmoothedHorizontalVelocity(btRigidBody *body, Vector3 direction,
                                          float speed, float deltaTime, bool sprinting)
{
    const btVector3 current = body->getLinearVelocity();
    const Vector3 currentHorizontal = {current.x(), 0.0f, current.z()};
    const bool hasInput = Vector3LengthSqr(direction) > 0.0001f;
    const Vector3 desired = hasInput
        ? Vector3Scale(Vector3Normalize(direction), speed)
        : Vector3Zero();

    const float acceleration = hasInput ? (sprinting ? 80.0f : 40.0f) : 70.0f;
    const Vector3 smoothed = Vector3MoveTowards(
        currentHorizontal, desired, acceleration*deltaTime);

    body->setLinearVelocity(btVector3(smoothed.x, current.y(), smoothed.z));
}

#endif
