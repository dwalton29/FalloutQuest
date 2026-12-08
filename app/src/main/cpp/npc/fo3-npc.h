#pragma once

#include <array>
#include <functional>
#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>
#include "fo3-character-appearance.h"

struct Fo3NpcArmorPart { std::string model; uint32_t slots; };
struct Fo3NpcVisualItemQ230 {
    uint32_t formId = 0u;
    int32_t count = 0;
    std::string recordType;
    std::string editorId;
    std::string fullName;
    std::string modelPath;
    uint32_t bipedMask = 0u;
    std::vector<Fo3NpcArmorPart> addons{};
};

struct Fo3PlacedRagdollBone {
    uint8_t bodyPart=0;
    std::array<float,3> translation{},angles{};
};
struct Fo3NpcActorQ230 {
    std::vector<Fo3PlacedRagdollBone> placedBones;
    std::array<float,3> ragdollRotation{};
    uint32_t refFormId = 0u;
    uint32_t baseFormId = 0u;
    uint32_t referenceFlags = 0u;
    uint32_t actorBaseFlags = 0u;
    uint32_t raceFormId = 0u;
    uint32_t hairFormId = 0u;
    uint32_t eyesFormId = 0u;

    std::string editorId;
    std::string fullName;
    std::string skeletonModel;
    std::string raceEditorId;
    std::string raceHeadModel;
    std::vector<std::string> raceHeadModels;
    std::vector<std::string> raceHeadTextures;
    std::vector<std::string> raceBodyModels;
    std::vector<std::string> raceBodyTextures;
    std::string raceBodyTextureModel;
    std::string hairModel;
    std::string hairTexturePath;
    std::string eyeTexturePath;

    std::vector<uint32_t> headPartFormIds;
    std::vector<std::string> headPartModels;
    std::unordered_map<std::string,std::string> headPartDiffuse;
    std::vector<Fo3NpcVisualItemQ230> inventory;
    std::vector<float> faceGenGeometrySymmetric;
    std::vector<float> faceGenGeometryAsymmetric;
    std::vector<float> faceGenTextureSymmetric;
    std::vector<float> raceFaceGenGeometrySymmetric;
    std::vector<float> raceFaceGenGeometryAsymmetric;
    std::vector<float> raceFaceGenTextureSymmetric;
    uint8_t hairColor[4]{0u, 0u, 0u, 0u};

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float rx = 0.0f;
    float ry = 0.0f;
    float rz = 0.0f;
    float scale = 1.0f;

    bool creature = false;
    std::vector<std::string> creatureModels;
    bool female = false;
    bool hasFaceGenGeometry = false;
};

bool LoadFo3CellActors(uint32_t cellFormId,
    std::vector<Fo3NpcActorQ230>& outActors,
    const std::string& esmPath = {},
    const std::unordered_set<uint32_t>* relocatedRefs = nullptr,
    const std::function<uint32_t(uint32_t,uint32_t)>& selector = {});

bool LoadFo3MegatonExteriorActorsQ230(
    std::vector<Fo3NpcActorQ230>& outActors);

bool LoadFo3CharacterHead(const fo3character::Appearance& appearance,bool female,
    const fo3character::Race& race,const std::vector<fo3character::Control>& controls,
    Fo3NpcActorQ230& out,const std::string& esmPath={});

struct Fo3NpcNavTriangleQ240 {
    uint16_t vertex[3]{0u,0u,0u};
    // Local triangle index, or NVEX index when the corresponding low flag bit
    // (1 << edge) is set. 0xffff is no connection.
    int16_t neighbor[3]{-1,-1,-1};
    uint16_t flags=0u,coverFlags=0u;
};
struct Fo3NpcNavExternalQ240 {
    uint32_t navMeshFormId=0u;
    uint16_t triangle=0u;
};
struct Fo3NpcNavMeshQ240 {
    uint32_t formId=0u;
    uint32_t cellFormId=0u;
    std::vector<std::array<float,3>> vertices;
    std::vector<Fo3NpcNavTriangleQ240> triangles;
    std::vector<Fo3NpcNavExternalQ240> external;
};
bool LoadFo3NpcNavigationQ240(
    uint32_t cellFormId,
    uint32_t worldspaceFormId,
    std::vector<Fo3NpcNavMeshQ240>& outNavigation,
    const std::string& esmPath = {},
    const std::unordered_set<uint32_t>* cells = nullptr);


struct Fo3FaceGenMorphQ233 {
    std::string egmPath;
    uint32_t vertexCount = 0u;
    uint32_t symmetricModes = 0u;
    uint32_t asymmetricModes = 0u;
    uint32_t geometryBasisVersion = 0u;
    std::vector<float> deltaXYZ;
};

// Resolve the exact companion .egm from Fallout - Meshes.bsa and evaluate the
// NPC's authored FGGS/FGGA coefficients into one XYZ delta per source vertex.
bool LoadFo3FaceGenMorphQ233(
    const std::string& nifPath,
    const std::vector<float>& symmetric,
    const std::vector<float>& asymmetric,
    Fo3FaceGenMorphQ233& out);


struct Fo3FaceGenTextureQ234 {
    std::string egtPath;
    std::string baseTexturePath;
    uint32_t rows = 0u;
    uint32_t columns = 0u;
    uint32_t symmetricModes = 0u;
    uint32_t asymmetricModes = 0u;
    uint32_t textureBasisVersion = 0u;
    int width = 0;
    int height = 0;
    std::vector<uint8_t> rgba;
};

// Evaluate the authored FaceGen EGT colour basis over the decoded Fallout DDS.
// This mirrors FaceGen's SCM operation in the same 0..255 colour domain:
// base colour + sum(mode * coefficient), preserving authored alpha.
bool LoadFo3FaceGenTextureQ234(
    const std::string& nifPath,
    const std::string& baseTexturePath,
    const std::vector<float>& symmetric,
    Fo3FaceGenTextureQ234& out);
