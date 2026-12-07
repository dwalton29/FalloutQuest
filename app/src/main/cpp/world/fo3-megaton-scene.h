#pragma once

#include <array>
#include <cctype>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>

// Scripted effect activators can provide a usable surface even when their
// particle system has no renderable triangles.
struct Fo3ActivatorPlacementData {
    bool scripted = false;
    std::array<int16_t,6> bounds{};
    void Read(const std::string& record, const char* field, const uint8_t* data, uint32_t size) {
        if (record != "ACTI") return;
        if (!std::memcmp(field,"SCRI",4) && size == 4)
            scripted = data[0] || data[1] || data[2] || data[3];
        if (!std::memcmp(field,"OBND",4) && size == 12)
            for (size_t i=0;i<bounds.size();++i)
                bounds[i]=static_cast<int16_t>(data[2*i] | (uint16_t(data[2*i+1]) << 8));
    }
    bool HasVolume() const {
        return bounds[0]<bounds[3] && bounds[1]<bounds[4] && bounds[2]<bounds[5];
    }
};

inline bool Fo3EffectModel(const std::string& model) {
    constexpr char prefix[]="effects";
    if (model.size()<8 || (model[7]!='/' && model[7]!='\\')) return false;
    for (size_t i=0;i<7;++i)
        if (std::tolower(static_cast<unsigned char>(model[i]))!=prefix[i]) return false;
    return true;
}

struct Fo3WorldPlacement {
    uint32_t refFormId = 0;
    uint32_t baseFormId = 0;
    // Q20.25: retain authored record flags so renderer-side handoff can
    // distinguish true VWD references/statics from detail-only geometry.
    uint32_t referenceRecordFlags = 0;
    uint32_t baseRecordFlags = 0;
    std::string baseRecordType;
    std::string editorId;
    std::string modelPath;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float rx = 0.0f;
    float ry = 0.0f;
    float rz = 0.0f;
    float scale = 1.0f;

    // Q16.17 streaming ownership. Interior placements leave these defaults.
    // Exterior placements retain their authored CELL owner; persistent-CELL
    // refs additionally receive the spatial XCLC grid derived from their DATA
    // position so they can enter/leave the same moving window as local refs.
    uint32_t owningCellFormId = 0;
    int32_t gridX = 0;
    int32_t gridY = 0;
    bool hasExteriorGrid = false;
    bool persistentExteriorRef = false;
    bool retainedSwitch = false;
    int modelStage=-1;
    Fo3ActivatorPlacementData activator;
};

struct Fo3CellArrival {
    uint32_t sourceDoorRefFormId = 0;
    uint32_t destinationDoorRefFormId = 0;
    uint32_t flags = 0;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float rx = 0.0f;
    float ry = 0.0f;
    float rz = 0.0f;
    bool valid = false;
};

// Reads REFR records from MegatonPlayerHouse (CELL 000151E3), resolves their
// base records, and returns only placed objects with a real MODL path.
bool LoadMegatonPlayerHousePlacements(std::vector<Fo3WorldPlacement>& outPlacements);

// Reads the paired load-door XTEL authored by Bethesda and returns the exact
// destination marker used by the original game when entering MegatonPlayerHouse.
bool LoadMegatonPlayerHouseArrival(Fo3CellArrival& outArrival);

// Q7.1 diagnostic only. Lazily scans XTEL-bearing REFRs inside
// MegatonPlayerHouse on the first activation attempt and ray-tests them in the
// exact Q6K VR coordinate frame. It performs no CELL lookup, scene reload or
// player teleport; a hit is logged only.
bool ProbeMegatonPlayerHouseDoorQ71(float originX, float originY, float originZ,
                                    float dirX, float dirY, float dirZ);
