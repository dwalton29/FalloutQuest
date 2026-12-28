#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct Fo3NifSkinBone {
    std::string name;
    // Column-major transform from raw NiGeometryData vertices to this bone.
    std::array<float,16> geometryToBone{};
    bool hasGeometryToBone = false;
    // Bind-pose bone origin in NIF model/game coordinates after the authored
    // NiNode hierarchy has been evaluated.
    float bindPosition[3]{0.0f, 0.0f, 0.0f};
};

struct Fo3StaticNifMesh {
    bool alphaPropertyPresent = false;
    std::vector<float> positions;    // xyz in NIF model space after NIF transforms
    std::vector<float> normals;      // xyz
    std::vector<float> tangents;     // xyz
    std::vector<float> bitangents;   // xyz
    std::vector<float> texcoords;    // uv
    std::vector<float> vertexColors; // rgba, if authored
    std::vector<uint32_t> indices;   // non-degenerate GL_TRIANGLES list

    // Linear transform from raw geometry/EGM delta coordinates into the
    // model-space coordinates stored in positions. Translation is excluded.
    float geometryOriginInModel[3]{};
    float parentOriginInModel[3]{}; // Rigid controls can span multiple shapes on one NiNode.
    float geometryDeltaToModel[9]{
        1.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,
        0.0f,0.0f,1.0f
    };

    uint32_t destructionBody = UINT32_MAX;
    uint32_t shapeBlock = UINT32_MAX; // original block ID for rigid UI animation
    std::string modelPath;
    std::string shapeName; // authored appearance variant selector
    std::string attachmentBone; // root NiStringExtraData Prn
    std::string diffuseTexturePath;
    std::string normalTexturePath;
    std::string glowTexturePath;
    // Fallout 3 BSShaderTextureSet slots recovered from the supplied Megaton NIFs:
    // 4 = EnvironmentCubeMap (e.g. textures\effects\Chrome_e.dds)
    // 5 = CustomEnvMask (material-specific *_m.dds).
    std::string environmentCubeTexturePath;
    std::string environmentMaskTexturePath;

    float specularColor[3]{1.0f, 1.0f, 1.0f};
    float emissiveColor[3]{0.0f, 0.0f, 0.0f};
    float glossiness = 10.0f;
    float alpha = 1.0f;
    float emissiveMult = 1.0f;
    float environmentMapScale = 1.0f;
    uint32_t shaderFlags1 = 0u;
    uint32_t shaderType = 0u;
    uint32_t shaderFlags2 = 0u;
    // Bethesda SF1 Refraction / Fire Refraction without SF2 Refraction Tint.
    bool RefractionOnly() const {return (shaderFlags1&0x18000u)&&!(shaderFlags2&0x10u);}
    bool noLighting = false;
    bool alphaBlend = false;
    bool alphaTest = false;
    float alphaThreshold = 0.5f;
    // Gamebryo NiAlphaProperty bits 1-4 / 5-8. Defaults preserve the old
    // conventional SRC_ALPHA / ONE_MINUS_SRC_ALPHA path when no property exists.
    uint8_t alphaSourceBlend = 6u;
    uint8_t alphaDestBlend = 7u;

    // Fallout 3 BSShaderNoLightingProperty carries four view-angle falloff
    // floats after File Name (Bethesda NIF version >= 27). These modulate alpha.
    bool noLightingFalloff = false;
    float noLightingFalloffParams[4]{0.0f, 1.0f, 1.0f, 1.0f};

    // NiStencilProperty draw mode controls face winding / two-sided rendering.
    // Full stencil-buffer actions are intentionally not required for this first
    // visual-fidelity path; draw mode alone is authored independently of enable.
    bool stencilDrawModePresent = false;
    uint8_t stencilDrawMode = 0u;

    // Q21.1: legacy Gamebryo actor skinning. Four packed influences per source
    // vertex, indexing skinBones in NiSkinInstance order.
    bool skinned = false;
    std::vector<Fo3NifSkinBone> skinBones;
    std::vector<uint16_t> skinBoneIndices; // 4 per vertex, 0xffff = unused
    std::vector<float> skinBoneWeights;     // 4 per vertex

    // Q21.15: Fallout BSDismember body-part id per rendered triangle,
    // parallel to indices/3. 0xffff means no partition mapping was recovered.
    bool dismemberSkin = false;
    std::vector<uint16_t> skinTriangleBodyParts;
};

// Keep cached/source geometry intact for future severing. Staging each intact
// body, worn outfit or placed apparel hides only authored wound-cap regions.
inline size_t Fo3SuppressIntactGoreCaps(Fo3StaticNifMesh& mesh){
 const auto count=mesh.indices.size()/3;if(!mesh.dismemberSkin||mesh.skinTriangleBodyParts.size()!=count)return 0;
 size_t kept=0;
 for(size_t t=0;t<count;++t){const auto part=mesh.skinTriangleBodyParts[t];
  if((part>=101&&part<=113)||(part>=201&&part<=213))continue;
  for(size_t k=0;k<3;++k)mesh.indices[kept*3+k]=mesh.indices[t*3+k];
  mesh.skinTriangleBodyParts[kept++]=part;
 }
 mesh.indices.resize(kept*3);mesh.skinTriangleBodyParts.resize(kept);return count-kept;
}

// NPC_ also identifies assembled player equipment. Its NIF root is part of
// the authored actor/bone coordinate system, not a standalone placed REFR.
inline bool Fo3UsesPlacedReferenceRoot(const std::string& recordType) {
    return recordType != "NPC_" && recordType != "CREA" && recordType != "DEBR";
}

// Loads every fully renderable NiTriStrips/NiTriShape geometry block in an
// arbitrary Fallout 3 NIF, preserving each shape as its own material draw.
// Unsupported shapes are skipped without discarding the rest of the model.
// referenceRoot replaces only the scene root with the REFR placement transform.
// Standalone/UI/actor mesh callers retain the authored root by default.
// Candidate resources require a validated scenegraph and every selected known
// geometry block to decode. Ordinary rendering preserves its permissive mode.
bool LoadFo3StaticNifMeshes(const std::string& modelPath,
                            std::vector<Fo3StaticNifMesh>& outMeshes,
                            bool requireComplete = false,
                            bool referenceRoot = false,
                            bool includeHidden = false,
                            bool includeEditor = false,int modelStage=-1);

// Compatibility helper used by earlier milestones: returns the first supported
// renderable shape from the same generalized loader.
bool LoadFo3StaticNif(const std::string& modelPath, Fo3StaticNifMesh& outMesh);


// Q21.0 actor-skin diagnostic. This exposes the authored hierarchy needed to
// bootstrap a VR body without pretending static-NIF decoding is skinning.
struct Fo3NifSkinProbe {
    bool loaded = false;
    uint32_t blocks = 0;
    uint32_t nodes = 0;
    uint32_t skinInstances = 0;
    uint32_t skinDataBlocks = 0;
    uint32_t skinPartitions = 0;
    uint32_t referencedBones = 0;
    std::vector<std::string> nodeNames;
    std::vector<std::string> boneNames;
};

bool ProbeFo3NifSkin(const std::string& modelPath, Fo3NifSkinProbe& outProbe);
