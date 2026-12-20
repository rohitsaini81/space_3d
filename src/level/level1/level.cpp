#include "level/level1/level.h"
#include "rlgl.h"
#include <cmath>
#include <cstring>
#include <stdexcept>
// #include <iostream>

Level::Level(btDiscreteDynamicsWorld* world)
    : dynamicsWorld(world)
{
}

Level::~Level()
{
    Unload();
}

void Level::Load()
{
    if (!skyLoaded) {
        const std::string hdrPath = std::string(GetApplicationDirectory()) +
            "assets/worlds/citrus_orchard_road_puresky_1k.hdr";
        Image hdr = LoadImage(hdrPath.c_str());
        if (hdr.data != nullptr) {
            TraceLog(LOG_INFO, "LEVEL 1: Loaded HDRI %s (%i x %i)",
                hdrPath.c_str(), hdr.width, hdr.height);

            // Convert the floating point HDR pixels to an 8-bit, tone-mapped
            // panorama. This avoids requiring floating-point texture support
            // from the GPU while preserving the HDR image's bright sky detail.
            const int pixelCount = hdr.width*hdr.height;
            const int channels = (hdr.format == PIXELFORMAT_UNCOMPRESSED_R32G32B32A32) ? 4 : 3;
            const float *hdrPixels = static_cast<const float *>(hdr.data);
            unsigned char *ldrPixels = static_cast<unsigned char *>(MemAlloc(pixelCount*4));
            for (int i = 0; i < pixelCount; ++i) {
                for (int channel = 0; channel < 3; ++channel) {
                    const float value = fmaxf(0.0f, hdrPixels[i*channels + channel]);
                    const float toneMapped = value/(value + 1.0f);
                    ldrPixels[i*4 + channel] = static_cast<unsigned char>(toneMapped*255.0f);
                }
                ldrPixels[i*4 + 3] = 255;
            }
            Image ldr = {ldrPixels, hdr.width, hdr.height, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            skyTexture = LoadTextureFromImage(ldr);
            UnloadImage(ldr);
            UnloadImage(hdr);

            static const char *skyVertexShader = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
uniform mat4 mvp;
out vec2 fragTexCoord;
void main() {
    fragTexCoord = vertexTexCoord;
    gl_Position = mvp*vec4(vertexPosition, 1.0);
}
)";
            static const char *skyFragmentShader = R"(
#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
out vec4 finalColor;
void main() {
    vec3 hdrColor = texture(texture0, fragTexCoord).rgb;
    finalColor = vec4(pow(hdrColor, vec3(1.0/2.2)), 1.0)*colDiffuse;
}
)";

            skyMesh = GenMeshSphere(500.0f, 32, 64);
            skyMaterial = LoadMaterialDefault();
            skyMaterial.shader = LoadShaderFromMemory(skyVertexShader, skyFragmentShader);
            skyMaterial.maps[MATERIAL_MAP_ALBEDO].texture = skyTexture;
            skyLoaded = skyMaterial.shader.id != 0 && skyTexture.id != 0;
            if (!skyLoaded) TraceLog(LOG_WARNING, "LEVEL 1: HDRI shader or texture failed to initialize");
        } else {
            TraceLog(LOG_WARNING, "LEVEL 1: Could not load HDRI world background: %s", hdrPath.c_str());
        }
    }

    // A finite floor lets the player fall once they leave its 50 x 50 surface.
    // Its top stays at y = 0, matching the previous world floor height.
    AddGround({0.0f, -0.5f, 0.0f}, {50.0f, 1.0f, 50.0f});
    AddBox({0.0f, 2.0f, 0.0f}, {1.0f, 1.0f, 1.0f});
    AddBox({2.0f, 4.0f, 0.0f}, {0.6f, 0.6f, 0.6f});
}

void Level::Update(float dt)
{
    for (auto &o : objects) {
        if (!o.body) continue;
        btTransform trans;
        o.body->getMotionState()->getWorldTransform(trans);
        o.modelTransform = BtTransformToMatrix(trans);
    }
}

void Level::Render()
{
    // std::cout<<"rendering"<<std::endl;
    for (auto &o : objects) {
        if (!o.modelLoaded) continue;

        Matrix &m = o.modelTransform;
        Vector3 pos = { m.m12, m.m13, m.m14 };

        float m00 = m.m0, m01 = m.m4, m02 = m.m8;
        float m10 = m.m1, m11 = m.m5, m12 = m.m9;
        float m20 = m.m2, m21 = m.m6, m22 = m.m10;

        float trace = m00 + m11 + m22;
        float qw, qx, qy, qz;
        if (trace > 0.0f) {
            float s = sqrtf(trace + 1.0f) * 2.0f;
            qw = 0.25f * s;
            qx = (m21 - m12) / s;
            qy = (m02 - m20) / s;
            qz = (m10 - m01) / s;
        } else if ((m00 > m11) && (m00 > m22)) {
            float s = sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
            qw = (m21 - m12) / s;
            qx = 0.25f * s;
            qy = (m01 + m10) / s;
            qz = (m02 + m20) / s;
        } else if (m11 > m22) {
            float s = sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
            qw = (m02 - m20) / s;
            qx = (m01 + m10) / s;
            qy = 0.25f * s;
            qz = (m12 + m21) / s;
        } else {
            float s = sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
            qw = (m10 - m01) / s;
            qx = (m02 + m20) / s;
            qy = (m12 + m21) / s;
            qz = 0.25f * s;
        }

        float qlen = sqrtf(qw*qw + qx*qx + qy*qy + qz*qz);
        if (qlen < 1e-6f) { qw = 1; qx = qy = qz = 0; qlen = 1.0f; }
        qw /= qlen; qx /= qlen; qy /= qlen; qz /= qlen;

        float angle = 2.0f * acosf(qw) * (180.0f/PI);
        float sinHalf = sqrtf(1.0f - qw*qw);

        Vector3 axis = {1,0,0};
        if (sinHalf > 0.0001f) {
            axis.x = qx / sinHalf;
            axis.y = qy / sinHalf;
            axis.z = qz / sinHalf;
        }

        float scale = o.modelScale.x;
        DrawModelEx(o.model, pos, axis, angle, {scale, scale, scale}, WHITE);
    }

  
}

void Level::RenderSky(Vector3 cameraPosition) const
{
    if (!skyLoaded) return;

    static bool skyDrawLogged = false;
    if (!skyDrawLogged) {
        TraceLog(LOG_INFO, "LEVEL 1: Drawing HDRI sky with texture %i", skyTexture.id);
        skyDrawLogged = true;
    }

    // Draw the sphere before the level so its depth leaves nearby objects visible.
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    DrawMesh(skyMesh, skyMaterial, MatrixTranslate(cameraPosition.x, cameraPosition.y, cameraPosition.z));
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}

void Level::Unload()
{
    for (auto &o : objects) {
        if (o.body && dynamicsWorld) dynamicsWorld->removeRigidBody(o.body);
        delete o.body;
        delete o.motion;
        delete o.shape;
        if (o.modelLoaded) UnloadModel(o.model);
    }
    objects.clear();

    if (skyLoaded) {
        UnloadMaterial(skyMaterial);
        UnloadMesh(skyMesh);
        skyLoaded = false;
    }
}

void Level::AddBox(const Vector3 &pos, const Vector3 &size, const std::string &modelPath)
{
    PhysObject o;

    btVector3 half(size.x*0.5f, size.y*0.5f, size.z*0.5f);
    o.shape = new btBoxShape(half);

    btTransform t;
    t.setIdentity();
    t.setOrigin({pos.x, pos.y, pos.z});

    btScalar mass = 1.0f;
    btVector3 inertia(0,0,0);
    o.shape->calculateLocalInertia(mass, inertia);

    o.motion = new btDefaultMotionState(t);
    btRigidBody::btRigidBodyConstructionInfo info(mass, o.motion, o.shape, inertia);
    o.body = new btRigidBody(info);

    dynamicsWorld->addRigidBody(o.body);

    if (!modelPath.empty()) {
        o.model = LoadModel(modelPath.c_str());
        o.modelLoaded = true;
    } else {
        Mesh cube = GenMeshCube(size.x, size.y, size.z);
        o.model = LoadModelFromMesh(cube);
        o.modelLoaded = true;
    }

    o.modelTransform = BtTransformToMatrix(t);
    objects.push_back(o);
}

void Level::AddGround(const Vector3 &pos, const Vector3 &size, const std::string &modelPath)
{
    PhysObject o;

    btVector3 half(size.x*0.5f, size.y*0.5f, size.z*0.5f);
    o.shape = new btBoxShape(half);

    btTransform t;
    t.setIdentity();
    t.setOrigin({pos.x, pos.y, pos.z});

    btScalar mass = 0.0f;
    btVector3 inertia(0,0,0);

    o.motion = new btDefaultMotionState(t);
    btRigidBody::btRigidBodyConstructionInfo info(mass, o.motion, o.shape, inertia);
    o.body = new btRigidBody(info);

    dynamicsWorld->addRigidBody(o.body);

    if (!modelPath.empty()) {
        o.model = LoadModel(modelPath.c_str());
        o.modelLoaded = true;
    } else {
        Mesh cube = GenMeshCube(size.x, size.y, size.z);
        o.model = LoadModelFromMesh(cube);
        o.modelLoaded = true;
    }

    o.modelTransform = BtTransformToMatrix(t);
    objects.push_back(o);
}

Matrix Level::BtTransformToMatrix(const btTransform &t)
{
    Matrix m = MatrixIdentity();

    btQuaternion q = t.getRotation();
    btVector3 o = t.getOrigin();

    float x = q.getX(), y = q.getY(), z = q.getZ(), w = q.getW();
    float xx = x*x, yy = y*y, zz = z*z;
    float xy = x*y, xz = x*z, yz = y*z;
    float wx = w*x, wy = w*y, wz = w*z;

    m.m0 = 1 - 2*(yy + zz);
    m.m1 = 2*(xy + wz);
    m.m2 = 2*(xz - wy);
    m.m3 = 0;

    m.m4 = 2*(xy - wz);
    m.m5 = 1 - 2*(xx + zz);
    m.m6 = 2*(yz + wx);
    m.m7 = 0;

    m.m8  = 2*(xz + wy);
    m.m9  = 2*(yz - wx);
    m.m10 = 1 - 2*(xx + yy);
    m.m11 = 0;

    m.m12 = o.getX();
    m.m13 = o.getY();
    m.m14 = o.getZ();
    m.m15 = 1;

    return m;
}
