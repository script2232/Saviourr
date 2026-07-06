#pragma once
#include "memory.h"
#include "offsets.h"
#include "../utils/math.h"
#include <string>
#include <vector>
#include <array>

enum class RigType : uint8_t {
    R6 = 0,
    R15 = 1,
    Unknown = 255
};

struct BoneData {
    Vec3 position;
    bool valid;
};

struct PlayerData {
    uintptr_t playerAddr = 0;
    uintptr_t characterAddr = 0;
    uintptr_t humanoidAddr = 0;
    uintptr_t hrpAddr = 0;

    std::string name;
    std::string displayName;

    Vec3 position;
    Vec3 velocity;
    Vec3 headPosition;

    float health = 0.f;
    float maxHealth = 0.f;
    float walkSpeed = 16.f;
    float jumpPower = 50.f;

    int team = 0;
    RigType rigType = RigType::Unknown;
    bool isAlive = false;
    bool isLocalPlayer = false;

    std::array<BoneData, 20> bones{};
    Vec3 size{ 2.f, 5.f, 1.f };
};

struct CameraData {
    Vec3 position;
    Matrix3x3 rotationMatrix;
    Vec3 rotationEuler;
    float fov = 70.f;
    Vec2 viewportSize;
    Matrix4x4 viewMatrix;
    Matrix4x4 projectionMatrix;
    Matrix4x4 viewProjectionMatrix;
};

struct LightingData {
    uintptr_t addr = 0;
    float clockTime = 14.f;
    float fogStart = 0.f;
    float fogEnd = 100000.f;
    Vec3 fogColor;
};

class Roblox {
public:
    Roblox();

    bool Init(Memory* mem);
    void Update();
    void DebugLog();

    bool IsInitialized() const;

    uintptr_t GetDataModel() const;
    uintptr_t GetWorkspace() const;
    uintptr_t GetLocalPlayer() const;

    const CameraData& GetCamera() const;
    const LightingData& GetLighting() const;
    const std::vector<PlayerData>& GetPlayers() const;
    const PlayerData* GetLocalPlayerData() const;

    void WriteWalkSpeed(float speed);
    void WriteJumpPower(float power);
    void WriteCanCollide(uintptr_t partAddr, bool collide);
    void WriteNoclip(uintptr_t characterAddr, bool noclip);
    void WritePosition(uintptr_t partAddr, const Vec3& pos);
    void WriteVelocity(uintptr_t partAddr, const Vec3& vel);
    void WriteCameraRotation(const Vec3& euler);
    void WriteCameraRotationMatrix(const Matrix3x3& rot);
    void WriteFogStart(float start);
    void WriteFogEnd(float end);
    void WriteFogColor(const Vec3& color);
    void WriteClockTime(float time);
    void WriteMaxFPS(int fps);

    WorldToScreenResult WorldToScreen(const Vec3& world) const;

    std::vector<uintptr_t> GetChildren(uintptr_t parent);

private:
    uintptr_t ResolveDataModel();
    uintptr_t FindChildByName(uintptr_t parent, const std::string& name);
    uintptr_t FindChildByClassName(uintptr_t parent, const std::string& className);
    std::string ReadInstanceName(uintptr_t instance);
    std::string ReadInstanceClassName(uintptr_t instance);

    void UpdateCamera();
    void UpdatePlayers();
    void UpdateLighting();
    void ReadBones(PlayerData& player);

    Memory* m_mem = nullptr;
    uintptr_t m_baseAddress = 0;
    uintptr_t m_dataModel = 0;
    uintptr_t m_workspace = 0;
    uintptr_t m_localPlayer = 0;
    uintptr_t m_camera = 0;

    CameraData m_cameraData;
    LightingData m_lightingData;
    std::vector<PlayerData> m_players;
    bool m_initialized = false;
};
