#include "roblox.h"
#include <cmath>
#include <algorithm>

Roblox::Roblox() = default;

bool Roblox::Init(Memory* mem) {
    m_mem = mem;
    if (!m_mem || !m_mem->IsAttached()) return false;

    m_baseAddress = m_mem->GetBaseAddress();
    m_dataModel = ResolveDataModel();
    if (!m_dataModel) return false;

    m_initialized = true;
    return true;
}

void Roblox::Update() {
    if (!m_initialized) return;

    static bool firstUpdate = true;
    if (firstUpdate) {
        firstUpdate = false;
        printf("\n========== FIRST UPDATE ==========\n");
        printf("[Update] base=0x%llX\n", (unsigned long long)m_baseAddress);
    }

    uintptr_t dm = m_mem->Read<uintptr_t>(m_baseAddress + Offsets::FakeDataModel::Pointer);
    if (dm) {
        uintptr_t real = m_mem->Read<uintptr_t>(dm + Offsets::FakeDataModel::RealDataModel);
        if (real) m_dataModel = real;
    }

    m_workspace = m_mem->Read<uintptr_t>(m_dataModel + Offsets::DataModel::Workspace);
    if (!m_workspace) {
        m_initialized = false;
        return;
    }

    m_camera = m_mem->Read<uintptr_t>(m_workspace + Offsets::Workspace::CurrentCamera);

    UpdateCamera();
    UpdatePlayers();
    UpdateLighting();
}

bool Roblox::IsInitialized() const { return m_initialized; }
uintptr_t Roblox::GetDataModel() const { return m_dataModel; }
uintptr_t Roblox::GetWorkspace() const { return m_workspace; }
uintptr_t Roblox::GetLocalPlayer() const { return m_localPlayer; }
const CameraData& Roblox::GetCamera() const { return m_cameraData; }
const LightingData& Roblox::GetLighting() const { return m_lightingData; }
const std::vector<PlayerData>& Roblox::GetPlayers() const { return m_players; }

const PlayerData* Roblox::GetLocalPlayerData() const {
    for (auto& p : m_players)
        if (p.isLocalPlayer) return &p;
    return nullptr;
}

uintptr_t Roblox::ResolveDataModel() {
    uintptr_t fakeDm = m_mem->Read<uintptr_t>(m_baseAddress + Offsets::FakeDataModel::Pointer);
    if (!fakeDm) return 0;
    return m_mem->Read<uintptr_t>(fakeDm + Offsets::FakeDataModel::RealDataModel);
}

std::string Roblox::ReadInstanceName(uintptr_t instance) {
    if (!instance) return "";
    
    uintptr_t strObj = instance + Offsets::Instance::Name;
    int nameLen = m_mem->Read<int>(strObj + Offsets::Misc::StringLength);
    
    if (nameLen <= 0 || nameLen > 256) return "";
    
    if (nameLen <= 15) {
        return m_mem->ReadString(strObj, nameLen);
    } else {
        uintptr_t strPtr = m_mem->Read<uintptr_t>(strObj);
        if (!strPtr) return "";
        return m_mem->ReadString(strPtr, nameLen);
    }
}

std::string Roblox::ReadInstanceClassName(uintptr_t instance) {
    if (!instance) return "";
    uintptr_t desc = m_mem->Read<uintptr_t>(instance + Offsets::Instance::ClassDescriptor);
    if (!desc) return "";
    uintptr_t namePtr = m_mem->Read<uintptr_t>(desc + Offsets::Instance::ClassName);
    if (!namePtr) return "";
    return m_mem->ReadString(namePtr, 64);
}

std::vector<uintptr_t> Roblox::GetChildren(uintptr_t parent) {
    std::vector<uintptr_t> children;
    if (!parent) {
        printf("[GetChildren] Parent is null\n");
        return children;
    }

    uintptr_t start = m_mem->Read<uintptr_t>(parent + 0x70);
    int32_t size_7C = m_mem->Read<int32_t>(parent + 0x7C);
    
    if (size_7C > 0 && size_7C < 500) {
        printf("[GetChildren] Trying count-based read: %d children from 0x%llX\n", 
            size_7C, (unsigned long long)start);
        
        if (start > 0x10000) {
            size_t count = static_cast<size_t>(size_7C);
            children.resize(count);
            m_mem->ReadBytes(start, children.data(), count * sizeof(uintptr_t));
            
            size_t validCount = 0;
            for (size_t i = 0; i < children.size(); i++) {
                if (children[i] > 0x10000 && children[i] < 0x7FFFFFFFFFFF) {
                    validCount++;
                } else {
                    children[i] = 0;
                }
            }
            printf("[GetChildren] Count-based: %zu/%d valid\n", validCount, size_7C);
            if (validCount > 0) return children;
        }
    }
    
    uintptr_t ptr_70 = m_mem->Read<uintptr_t>(parent + 0x70);
    uintptr_t ptr_78 = m_mem->Read<uintptr_t>(parent + 0x78);
    
    if (ptr_70 > 0x10000 && ptr_78 > 0x10000) {
        uintptr_t s = (ptr_70 < ptr_78) ? ptr_70 : ptr_78;
        uintptr_t e = (ptr_70 < ptr_78) ? ptr_78 : ptr_70;
        size_t count = (e - s) / sizeof(uintptr_t);
        if (count > 0 && count < 500) {
            children.resize(count);
            m_mem->ReadBytes(s, children.data(), count * sizeof(uintptr_t));
            return children;
        }
    }
    
    return children;
}

uintptr_t Roblox::FindChildByName(uintptr_t parent, const std::string& name) {
    auto children = GetChildren(parent);
    for (auto child : children) {
        if (!child) continue;
        if (ReadInstanceName(child) == name) return child;
    }
    return 0;
}

uintptr_t Roblox::FindChildByClassName(uintptr_t parent, const std::string& className) {
    printf("[FindChildByClassName] Looking for '%s' in parent 0x%llX\n", 
        className.c_str(), (unsigned long long)parent);
    
    auto children = GetChildren(parent);
    printf("[FindChildByClassName] Got %zu children\n", children.size());
    
    for (size_t i = 0; i < children.size(); i++) {
        auto child = children[i];
        if (!child || child < 0x10000) {
            printf("[FindChildByClassName] Child[%zu]: 0x%llX (invalid, skipping)\n", i, (unsigned long long)child);
            continue;
        }
        
        std::string childName = ReadInstanceName(child);
        std::string childClass = ReadInstanceClassName(child);
        
        if (childClass == className) {
            printf("[FindChildByClassName] Found match by class!\n");
            return child;
        }
    }
    
    printf("[FindChildByClassName] No class match, trying by name\n");
    for (size_t i = 0; i < children.size(); i++) {
        auto child = children[i];
        if (!child || child < 0x10000) continue;
        
        std::string childName = ReadInstanceName(child);
        if (childName == className) {
            printf("[FindChildByClassName] Found match by name!\n");
            return child;
        }
    }
    
    printf("[FindChildByClassName] No match found\n");
    return 0;
}

void Roblox::UpdateCamera() {
    if (!m_camera) return;

    m_cameraData.position = m_mem->Read<Vec3>(m_camera + Offsets::Camera::Position);
    m_cameraData.rotationMatrix = m_mem->Read<Matrix3x3>(m_camera + Offsets::Camera::Rotation);
    m_cameraData.rotationMatrix.ToEuler(
        m_cameraData.rotationEuler.x,
        m_cameraData.rotationEuler.y,
        m_cameraData.rotationEuler.z
    );
    m_cameraData.fov = m_mem->Read<float>(m_camera + Offsets::Camera::FieldOfView);

    uintptr_t ve = m_mem->Read<uintptr_t>(m_baseAddress + Offsets::VisualEngine::Pointer);
    if (ve) {
        m_mem->ReadBytes(ve + Offsets::VisualEngine::ViewMatrix, &m_cameraData.viewMatrix, sizeof(Matrix4x4));
    }

    float aspect = 16.f / 9.f;
    float fovRad = m_cameraData.fov * Math::DEG2RAD;
    float tanHalfFov = tanf(fovRad * 0.5f);

    m_cameraData.projectionMatrix = Matrix4x4::Identity();
    m_cameraData.projectionMatrix.m[0][0] = 1.f / (aspect * tanHalfFov);
    m_cameraData.projectionMatrix.m[1][1] = 1.f / tanHalfFov;
    m_cameraData.projectionMatrix.m[2][2] = 10000.f / (10000.f - 0.1f);
    m_cameraData.projectionMatrix.m[2][3] = -(10000.f * 0.1f) / (10000.f - 0.1f);
    m_cameraData.projectionMatrix.m[3][2] = 1.f;
    m_cameraData.projectionMatrix.m[3][3] = 0.f;

    m_cameraData.viewProjectionMatrix = m_cameraData.viewMatrix * m_cameraData.projectionMatrix;

    m_cameraData.viewportSize = {
        static_cast<float>(GetSystemMetrics(SM_CXSCREEN)),
        static_cast<float>(GetSystemMetrics(SM_CYSCREEN))
    };

    static int scanFrame = 0;
    if (scanFrame < 5 && m_workspace && m_camera) {
        scanFrame++;
        printf("\n[SCAN %d] Workspace=0x%llX Camera=0x%llX\n",
            scanFrame, (unsigned long long)m_workspace, (unsigned long long)m_camera);
        for (uintptr_t off = 0x0; off < 0x10000; off += 8) {
            uintptr_t val = m_mem->Read<uintptr_t>(m_workspace + off);
            if (val == m_camera) {
                printf("[SCAN %d] *** CAMERA FOUND at Workspace + 0x%llX ***\n",
                    scanFrame, (unsigned long long)off);
            }
        }
        printf("[SCAN %d] done\n", scanFrame);
    }

    static bool nameScanned = false;
    if (!nameScanned && m_workspace) {
        nameScanned = true;
        printf("\n[NAME_SCAN] Scanning Workspace 0x%llX for 'Workspace' string\n",
            (unsigned long long)m_workspace);
        for (uintptr_t off = 0x0; off < 0x500; off += 8) {
            uintptr_t strObj = m_workspace + off;
            int nameLen = m_mem->Read<int>(strObj + 0x10);
            if (nameLen == 8 || nameLen == 9) {
                if (nameLen <= 15) {
                    std::string name = m_mem->ReadString(strObj, nameLen);
                    if (name == "Workspace" || name == "Players" || name == "Lighting") {
                        printf("[NAME_SCAN] *** FOUND '%s' at Workspace + 0x%llX (len=%d) ***\n",
                            name.c_str(), (unsigned long long)off, nameLen);
                    }
                } else {
                    uintptr_t strPtr = m_mem->Read<uintptr_t>(strObj);
                    if (strPtr > 0x10000 && strPtr < 0x7FFFFFFFFFFF) {
                        std::string name = m_mem->ReadString(strPtr, nameLen);
                        if (name == "Workspace" || name == "Players" || name == "Lighting") {
                            printf("[NAME_SCAN] *** FOUND '%s' at Workspace + 0x%llX (len=%d, strPtr=0x%llX) ***\n",
                                name.c_str(), (unsigned long long)off, nameLen, (unsigned long long)strPtr);
                        }
                    }
                }
            }
        }
        printf("[NAME_SCAN] complete\n");
    }
}

void Roblox::UpdatePlayers() {
    m_players.clear();
    if (!m_workspace) {
        printf("[UpdatePlayers] Workspace is null\n");
        return;
    }

    printf("[UpdatePlayers] === Testing Workspace children (known valid) ===\n");
    auto workspaceKids = GetChildren(m_workspace);
    printf("[UpdatePlayers] Workspace has %zu valid children\n", workspaceKids.size());

    printf("[UpdatePlayers] === Looking for Players service ===\n");
    uintptr_t playersService = FindChildByClassName(m_dataModel, "Players");
    if (!playersService) {
        printf("[UpdatePlayers] Players service not found by class\n");
        
        printf("[UpdatePlayers] === Trying DataModel children dump ===\n");
        auto dataModelKids = GetChildren(m_dataModel);
        printf("[UpdatePlayers] DataModel has %zu valid children:\n", dataModelKids.size());
        for (size_t i = 0; i < dataModelKids.size() && i < 20; i++) {
            if (dataModelKids[i]) {
                std::string name = ReadInstanceName(dataModelKids[i]);
                printf("[UpdatePlayers]   [%zu] 0x%llX name='%s'\n", 
                    i, (unsigned long long)dataModelKids[i], name.c_str());
            }
        }
        return;
    }
    printf("[UpdatePlayers] Players service: 0x%llX\n", (unsigned long long)playersService);

    static bool searchedForPlayers = false;
    if (!searchedForPlayers) {
        searchedForPlayers = true;
        printf("[UpdatePlayers] Scanning DataModel region for 'Players' string...\n");
        for (uintptr_t off = 0; off < 0x1000; off += 8) {
            uintptr_t ptr = m_mem->Read<uintptr_t>(m_dataModel + off);
            if (ptr > 0x10000 && ptr < 0x7FFFFFFFFFFF) {
                std::string name = ReadInstanceName(ptr);
                if (name == "Players") {
                    printf("[UpdatePlayers] FOUND 'Players' at DataModel + 0x%llX (addr=0x%llX)\n",
                        (unsigned long long)off, (unsigned long long)ptr);
                }
            }
        }
    }

    uintptr_t localPlayerPtr = m_mem->Read<uintptr_t>(playersService + Offsets::Player::LocalPlayer);
    m_localPlayer = localPlayerPtr;
    printf("[UpdatePlayers] LocalPlayer: 0x%llX\n", (unsigned long long)localPlayerPtr);

    auto playerChildren = GetChildren(playersService);
    printf("[UpdatePlayers] Children count: %zu\n", playerChildren.size());
    
    for (size_t i = 0; i < playerChildren.size(); i++) {
        auto child = playerChildren[i];
        if (!child) {
            printf("[UpdatePlayers] Child[%zu] is null\n", i);
            continue;
        }
        
        uintptr_t playerAddr = child;
        std::string className = ReadInstanceClassName(playerAddr);
        std::string instanceName = ReadInstanceName(playerAddr);
        
        printf("[UpdatePlayers] Child[%zu]: addr=0x%llX, class='%s', name='%s'\n", 
            i, (unsigned long long)playerAddr, className.c_str(), instanceName.c_str());
        
        if (className != "Player") continue;

        PlayerData pd;
        pd.playerAddr = playerAddr;
        pd.isLocalPlayer = (playerAddr == localPlayerPtr);

        pd.name = instanceName;
        uintptr_t dispNamePtr = m_mem->Read<uintptr_t>(playerAddr + Offsets::Player::DisplayName);
        if (dispNamePtr) {
            int len = m_mem->Read<int>(dispNamePtr + Offsets::Misc::StringLength);
            if (len > 15) {
                uintptr_t strPtr = m_mem->Read<uintptr_t>(dispNamePtr);
                pd.displayName = m_mem->ReadString(strPtr, len);
            } else {
                pd.displayName = m_mem->ReadString(dispNamePtr, len > 0 ? len : 64);
            }
        }
        if (pd.displayName.empty()) pd.displayName = pd.name;

        pd.team = m_mem->Read<int>(playerAddr + Offsets::Player::Team);

        pd.characterAddr = m_mem->Read<uintptr_t>(playerAddr + Offsets::Player::ModelInstance);
        if (!pd.characterAddr) {
            printf("[UpdatePlayers] Player '%s' has no character\n", pd.name.c_str());
            continue;
        }

        pd.humanoidAddr = FindChildByClassName(pd.characterAddr, "Humanoid");
        if (!pd.humanoidAddr) {
            printf("[UpdatePlayers] Player '%s' has no humanoid\n", pd.name.c_str());
            continue;
        }

        pd.health = m_mem->Read<float>(pd.humanoidAddr + Offsets::Humanoid::Health);
        pd.maxHealth = m_mem->Read<float>(pd.humanoidAddr + Offsets::Humanoid::MaxHealth);
        pd.walkSpeed = m_mem->Read<float>(pd.humanoidAddr + Offsets::Humanoid::Walkspeed);
        pd.jumpPower = m_mem->Read<float>(pd.humanoidAddr + Offsets::Humanoid::JumpPower);
        pd.isAlive = pd.health > 0.f;

        uint8_t rig = m_mem->Read<uint8_t>(pd.humanoidAddr + Offsets::Humanoid::RigType);
        pd.rigType = rig == 0 ? RigType::R6 : (rig == 1 ? RigType::R15 : RigType::Unknown);

        pd.hrpAddr = m_mem->Read<uintptr_t>(pd.humanoidAddr + Offsets::Humanoid::HumanoidRootPart);
        if (!pd.hrpAddr) {
            pd.hrpAddr = FindChildByName(pd.characterAddr, "HumanoidRootPart");
        }

        if (pd.hrpAddr) {
            uintptr_t prim = pd.hrpAddr + Offsets::BasePart::Primitive;
            pd.position = m_mem->Read<Vec3>(prim + Offsets::Primitive::Position);
            pd.velocity = m_mem->Read<Vec3>(prim + Offsets::Primitive::AssemblyLinearVelocity);
            pd.size = m_mem->Read<Vec3>(prim + Offsets::Primitive::Size);
        }

        uintptr_t head = FindChildByName(pd.characterAddr, "Head");
        if (head) {
            uintptr_t headPrim = head + Offsets::BasePart::Primitive;
            pd.headPosition = m_mem->Read<Vec3>(headPrim + Offsets::Primitive::Position);
        } else {
            pd.headPosition = pd.position + Vec3{ 0.f, 2.5f, 0.f };
        }

        if (pd.isAlive) ReadBones(pd);

        printf("[UpdatePlayers] Added player '%s' (local=%d, alive=%d, pos=(%.1f,%.1f,%.1f))\n",
            pd.name.c_str(), pd.isLocalPlayer, pd.isAlive,
            pd.position.x, pd.position.y, pd.position.z);
        
        m_players.push_back(pd);
    }
}

void Roblox::ReadBones(PlayerData& player) {
    for (auto& b : player.bones) { b.valid = false; b.position = {}; }

    auto readPartPos = [&](const std::string& name) -> BoneData {
        uintptr_t part = FindChildByName(player.characterAddr, name);
        if (!part) return { {}, false };
        uintptr_t prim = part + Offsets::BasePart::Primitive;
        Vec3 pos = m_mem->Read<Vec3>(prim + Offsets::Primitive::Position);
        return { pos, true };
    };

    if (player.rigType == RigType::R6) {
        player.bones[0] = readPartPos("Head");
        player.bones[1] = readPartPos("Torso");
        player.bones[2] = readPartPos("Left Arm");
        player.bones[3] = readPartPos("Right Arm");
        player.bones[4] = readPartPos("Left Leg");
        player.bones[5] = readPartPos("Right Leg");
        player.bones[6] = player.bones[1];
    } else if (player.rigType == RigType::R15) {
        player.bones[0] = readPartPos("Head");
        player.bones[1] = readPartPos("UpperTorso");
        player.bones[2] = readPartPos("LowerTorso");
        player.bones[3] = readPartPos("LeftUpperArm");
        player.bones[4] = readPartPos("LeftLowerArm");
        player.bones[5] = readPartPos("LeftHand");
        player.bones[6] = readPartPos("RightUpperArm");
        player.bones[7] = readPartPos("RightLowerArm");
        player.bones[8] = readPartPos("RightHand");
        player.bones[9] = readPartPos("LeftUpperLeg");
        player.bones[10] = readPartPos("LeftLowerLeg");
        player.bones[11] = readPartPos("LeftFoot");
        player.bones[12] = readPartPos("RightUpperLeg");
        player.bones[13] = readPartPos("RightLowerLeg");
        player.bones[14] = readPartPos("RightFoot");
        player.bones[15] = readPartPos("HumanoidRootPart");
    }
}

void Roblox::UpdateLighting() {
    m_lightingData.addr = FindChildByClassName(m_dataModel, "Lighting");
    if (!m_lightingData.addr) {
        printf("[UpdateLighting] Lighting not found\n");
        return;
    }
    printf("[UpdateLighting] Lighting at 0x%llX\n", (unsigned long long)m_lightingData.addr);

    m_lightingData.clockTime = m_mem->Read<float>(m_lightingData.addr + Offsets::Lighting::ClockTime);
    m_lightingData.fogStart = m_mem->Read<float>(m_lightingData.addr + Offsets::Lighting::FogStart);
    m_lightingData.fogEnd = m_mem->Read<float>(m_lightingData.addr + Offsets::Lighting::FogEnd);
    m_lightingData.fogColor = m_mem->Read<Vec3>(m_lightingData.addr + Offsets::Lighting::FogColor);
}

void Roblox::DebugLog() {
    printf("\n=== Debug Log ===\n");
    printf("[Roblox] DataModel: 0x%llX\n", (unsigned long long)m_dataModel);
    printf("[Roblox] Workspace: 0x%llX\n", (unsigned long long)m_workspace);
    printf("[Roblox] Camera: 0x%llX\n", (unsigned long long)m_camera);
    printf("[Roblox] LocalPlayer: 0x%llX\n", (unsigned long long)m_localPlayer);
    printf("[Roblox] Player count: %zu\n", m_players.size());

    if (m_workspace && m_camera) {
        printf("\n[SCAN] Scanning Workspace 0x%llX for camera 0x%llX\n",
            (unsigned long long)m_workspace, (unsigned long long)m_camera);
        for (uintptr_t off = 0x50; off < 0x200; off += 8) {
            uintptr_t val = m_mem->Read<uintptr_t>(m_workspace + off);
            if (val == m_camera) {
                printf("[SCAN] *** FOUND camera at Workspace + 0x%llX ***\n", (unsigned long long)off);
            }
        }
        printf("[SCAN] Workspace scan complete\n");
    }

    if (m_dataModel) {
        printf("\n[SCAN] Scanning DataModel 0x%llX for service names\n",
            (unsigned long long)m_dataModel);
        const char* serviceNames[] = {
            "Players", "Lighting", "Workspace", "ReplicatedStorage",
            "ServerScriptService", "StarterGui", "StarterPack",
            "StarterPlayer", "SoundService", "Teams", "Chat",
            "PolicyService", "LocalizationService"
        };
        for (uintptr_t off = 0x0; off < 0x10000; off += 8) {
            uintptr_t ptr = m_mem->Read<uintptr_t>(m_dataModel + off);
            if (ptr > 0x10000 && ptr < 0x7FFFFFFFFFFF) {
                uintptr_t strObj = ptr + Offsets::Instance::Name;
                int nameLen = m_mem->Read<int>(strObj + Offsets::Misc::StringLength);
                if (nameLen > 0 && nameLen < 100) {
                    std::string name;
                    if (nameLen <= 15) {
                        name = m_mem->ReadString(strObj, nameLen);
                    } else {
                        uintptr_t strPtr = m_mem->Read<uintptr_t>(strObj);
                        if (strPtr) {
                            name = m_mem->ReadString(strPtr, nameLen);
                        }
                    }
                    for (int s = 0; s < 13; s++) {
                        if (name == serviceNames[s]) {
                            printf("[SCAN] *** FOUND '%s' at DataModel + 0x%llX (ptr=0x%llX) ***\n",
                                name.c_str(), (unsigned long long)off, (unsigned long long)ptr);
                        }
                    }
                }
            }
        }
        printf("[SCAN] DataModel scan complete\n");
    }

    if (m_camera) {
        printf("[Roblox] Camera Pos: (%.2f, %.2f, %.2f)\n",
            m_cameraData.position.x, m_cameraData.position.y, m_cameraData.position.z);
        printf("[Roblox] Camera Euler: (%.2f, %.2f, %.2f)\n",
            m_cameraData.rotationEuler.x, m_cameraData.rotationEuler.y, m_cameraData.rotationEuler.z);
        printf("[Roblox] ViewMatrix[0]: %.2f %.2f %.2f %.2f\n",
            m_cameraData.viewMatrix.m[0][0], m_cameraData.viewMatrix.m[0][1],
            m_cameraData.viewMatrix.m[0][2], m_cameraData.viewMatrix.m[0][3]);
    }

    if (!m_players.empty()) {
        const auto& first = m_players[0];
        printf("[Roblox] First player: %s (local=%d, alive=%d)\n",
            first.name.c_str(), first.isLocalPlayer, first.isAlive);
        printf("[Roblox] First player pos: (%.2f, %.2f, %.2f)\n",
            first.position.x, first.position.y, first.position.z);
    }
    printf("================\n\n");
}

WorldToScreenResult Roblox::WorldToScreen(const Vec3& world) const {
    return Math::WorldToScreen(world, m_cameraData.viewProjectionMatrix, m_cameraData.viewportSize);
}

void Roblox::WriteWalkSpeed(float speed) {
    auto* local = GetLocalPlayerData();
    if (!local || !local->humanoidAddr) return;
    m_mem->Write<float>(local->humanoidAddr + Offsets::Humanoid::Walkspeed, speed);
    m_mem->Write<float>(local->humanoidAddr + Offsets::Humanoid::WalkspeedCheck, speed);
}

void Roblox::WriteJumpPower(float power) {
    auto* local = GetLocalPlayerData();
    if (!local || !local->humanoidAddr) return;
    m_mem->Write<float>(local->humanoidAddr + Offsets::Humanoid::JumpPower, power);
    m_mem->Write<float>(local->humanoidAddr + Offsets::Humanoid::JumpHeight, power * 0.7f);
    m_mem->Write<bool>(local->humanoidAddr + Offsets::Humanoid::UseJumpPower, true);
}

void Roblox::WriteCanCollide(uintptr_t partAddr, bool collide) {
    if (!partAddr) return;
    uintptr_t prim = partAddr + Offsets::BasePart::Primitive;
    uint8_t flags = m_mem->Read<uint8_t>(prim + Offsets::Primitive::Flags);
    if (collide)
        flags |= (1 << 3);
    else
        flags &= ~(1 << 3);
    m_mem->Write<uint8_t>(prim + Offsets::Primitive::Flags, flags);
}

void Roblox::WriteNoclip(uintptr_t characterAddr, bool noclip) {
    if (!characterAddr) return;
    auto children = GetChildren(characterAddr);
    for (auto child : children) {
        if (!child) continue;
        std::string className = ReadInstanceClassName(child);
        if (className == "Part" || className == "MeshPart" || className == "UnionOperation") {
            WriteCanCollide(child, !noclip);
        }
    }
}

void Roblox::WritePosition(uintptr_t partAddr, const Vec3& pos) {
    if (!partAddr) return;
    uintptr_t prim = partAddr + Offsets::BasePart::Primitive;
    m_mem->Write<Vec3>(prim + Offsets::Primitive::Position, pos);
}

void Roblox::WriteVelocity(uintptr_t partAddr, const Vec3& vel) {
    if (!partAddr) return;
    uintptr_t prim = partAddr + Offsets::BasePart::Primitive;
    m_mem->Write<Vec3>(prim + Offsets::Primitive::AssemblyLinearVelocity, vel);
}

void Roblox::WriteCameraRotation(const Vec3& euler) {
    if (!m_camera) return;
    Matrix3x3 rot = Matrix3x3::FromEuler(euler.x, euler.y, euler.z);
    m_mem->Write<Matrix3x3>(m_camera + Offsets::Camera::Rotation, rot);
}

void Roblox::WriteCameraRotationMatrix(const Matrix3x3& rot) {
    if (!m_camera) return;
    m_mem->Write<Matrix3x3>(m_camera + Offsets::Camera::Rotation, rot);
}

void Roblox::WriteFogStart(float start) {
    if (!m_lightingData.addr) return;
    m_mem->Write<float>(m_lightingData.addr + Offsets::Lighting::FogStart, start);
}

void Roblox::WriteFogEnd(float end) {
    if (!m_lightingData.addr) return;
    m_mem->Write<float>(m_lightingData.addr + Offsets::Lighting::FogEnd, end);
}

void Roblox::WriteFogColor(const Vec3& color) {
    if (!m_lightingData.addr) return;
    m_mem->Write<Vec3>(m_lightingData.addr + Offsets::Lighting::FogColor, color);
}

void Roblox::WriteClockTime(float time) {
    if (!m_lightingData.addr) return;
    m_mem->Write<float>(m_lightingData.addr + Offsets::Lighting::ClockTime, time);
}

void Roblox::WriteMaxFPS(int fps) {
    uintptr_t ts = m_mem->Read<uintptr_t>(m_baseAddress + Offsets::TaskScheduler::Pointer);
    if (!ts) return;
    m_mem->Write<float>(ts + Offsets::TaskScheduler::MaxFPS, static_cast<float>(fps));
}
