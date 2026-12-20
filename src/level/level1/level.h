#ifndef LEVEL_H
#define LEVEL_H

#include "raylib.h"
#include <btBulletDynamicsCommon.h>
#include <vector>
#include <string>
#include "raymath.h"

class Level {
public:
    Level(btDiscreteDynamicsWorld* world);
    ~Level();

    void Load();
    void Update(float dt);
    void RenderSky(Vector3 cameraPosition) const;
    void Render();
    void Unload();

    void AddBox(const Vector3 &pos, const Vector3 &size, const std::string &modelPath = "");
    void AddGround(const Vector3 &pos, const Vector3 &size, const std::string &modelPath = "");

private:
    btDiscreteDynamicsWorld* dynamicsWorld;

    struct PhysObject {
        btCollisionShape* shape = nullptr;
        btDefaultMotionState* motion = nullptr;
        btRigidBody* body = nullptr;
        Model model;
        bool modelLoaded = false;
        Vector3 modelScale = {1,1,1};
        Matrix modelTransform = MatrixIdentity();
    };

    std::vector<PhysObject> objects;
    Texture2D skyTexture = {};
    Mesh skyMesh = {};
    Material skyMaterial = {};
    bool skyLoaded = false;

    static Matrix BtTransformToMatrix(const btTransform &t);
};

#endif
