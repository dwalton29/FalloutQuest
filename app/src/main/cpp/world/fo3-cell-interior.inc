// Q16.0 generic interior CELL placement loader.
//
// Included into the Q7.4 transition translation unit immediately after the
// proven fo3-cell-spawn.cpp parser, so it reuses that TU's compressed-record,
// subrecord and endian helpers. Unlike the original MegatonPlayerHouse loader,
// the target CELL FormID is supplied at runtime and there are no house-specific
// model-path/spawn hacks.

#include "fo3-esm-reader.h"
#include "world/fo3-reference-model.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Q1700Interior {

struct Frame {
    uint64_t end = 0u;
    uint32_t label = 0u;
    uint32_t type = 0u;
};

struct RawPlacement {
    uint32_t refFormId = 0u;
    uint32_t baseFormId = 0u;
    uint32_t recordFlags = 0u;
    uint32_t enableParentFormId = 0u;
    uint8_t enableParentFlags = 0u;
    bool hasEnableParent = false;
    bool radio = false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float rx = 0.0f, ry = 0.0f, rz = 0.0f;
    float scale = 1.0f;
    bool hasTransform = false;
};

struct BaseRecord {
    Fo3ActivatorPlacementData activator;
    uint32_t formId = 0u;
    uint32_t script = 0u;
    std::string recordType;
    std::string editorId;
    std::string modelPath;
};

constexpr uint32_t Q1700_INITIALLY_DISABLED = 0x00000800u;
constexpr uint8_t Q1700_ENABLE_PARENT_OPPOSITE = 0x01u;

bool InCellChildren(const std::vector<Frame>& groups, uint32_t cellFormId) {
    for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
        if (it->label == cellFormId &&
            (it->type == 6u || it->type == 8u || it->type == 9u || it->type == 10u)) {
            return true;
        }
    }
    return false;
}

bool ParsePlacementPayload(const std::vector<uint8_t>& payload, RawPlacement& out) {
    bool haveBase = false;
    fo3esm::WalkSubrecords(payload.data(), payload.size(),
                   [&](const char* type, const uint8_t* bytes, uint32_t size) {
        if (std::memcmp(type, "NAME", 4u) == 0 && size >= 4u) {
            out.baseFormId = fo3esm::ReadU32(bytes);
            haveBase = out.baseFormId != 0u;
        } else if (std::memcmp(type, "DATA", 4u) == 0 && size >= 24u) {
            out.x = fo3esm::ReadF32(bytes + 0u);
            out.y = fo3esm::ReadF32(bytes + 4u);
            out.z = fo3esm::ReadF32(bytes + 8u);
            out.rx = fo3esm::ReadF32(bytes + 12u);
            out.ry = fo3esm::ReadF32(bytes + 16u);
            out.rz = fo3esm::ReadF32(bytes + 20u);
            out.hasTransform = true;
        } else if (std::memcmp(type, "XSCL", 4u) == 0 && size >= 4u) {
            out.scale = fo3esm::ReadF32(bytes);
            if (!(out.scale > 0.0001f && out.scale < 1000.0f)) out.scale = 1.0f;
        } else if (std::memcmp(type, "XRDO", 4u) == 0 && size == 16u) {
            out.radio = true;
        } else if (std::memcmp(type, "XESP", 4u) == 0 && size >= 4u) {
            out.hasEnableParent = true;
            out.enableParentFormId = fo3esm::ReadU32(bytes);
            if (size >= 5u) out.enableParentFlags = bytes[4u];
        }
    });
    return haveBase && out.hasTransform;
}

bool CollectCellReferences(uint32_t cellFormId, std::vector<RawPlacement>& out,
                           const std::atomic<bool>* cancelled=nullptr) {
    out.clear();
    FILE* file = std::fopen(fo3assets::FalloutMasterPath().c_str(), "rb");
    if (!file) return false;
    const int64_t fileSize = fo3esm::FileSize(file);
    if (fileSize < static_cast<int64_t>(fo3esm::HEADER_SIZE)) {
        std::fclose(file);
        return false;
    }

    std::vector<Frame> groups;
    uint32_t matchingGroups = 0u;
    size_t scanned = 0u;
    while (true) {
        // The authored-door scan runs in parallel with scene preparation.
        // Cancel promptly on superseded transitions without changing legacy
        // noncancellable callers.
        if (cancelled && ((++scanned & 0x3ffu) == 0u) &&
            cancelled->load(std::memory_order_acquire)) {
            std::fclose(file);
            return false;
        }
        const off_t rawOffset = ftello(file);
        if (rawOffset < 0) break;
        const uint64_t offset = static_cast<uint64_t>(rawOffset);
        while (!groups.empty() && offset >= groups.back().end) groups.pop_back();
        if (offset + fo3esm::HEADER_SIZE > static_cast<uint64_t>(fileSize)) break;

        uint8_t header[fo3esm::HEADER_SIZE]{};
        if (!fo3esm::ReadExact(file, header, sizeof(header))) break;
        const uint32_t sizeField = fo3esm::ReadU32(header + 4u);
        if (std::memcmp(header, "GRUP", 4u) == 0) {
            if (sizeField < fo3esm::HEADER_SIZE || offset + sizeField > static_cast<uint64_t>(fileSize)) break;
            const uint32_t label = fo3esm::ReadU32(header + 8u);
            const uint32_t type = fo3esm::ReadU32(header + 12u);
            groups.push_back(Frame{offset + sizeField, label, type});
            if (label == cellFormId &&
                (type == 6u || type == 8u || type == 9u || type == 10u)) {
                ++matchingGroups;
            }
            continue;
        }

        const uint32_t flags = fo3esm::ReadU32(header + 8u);
        const uint32_t formId = fo3esm::ReadU32(header + 12u);
        const uint64_t payloadEnd = offset + fo3esm::HEADER_SIZE + sizeField;
        if (payloadEnd > static_cast<uint64_t>(fileSize)) break;
        if (!InCellChildren(groups, cellFormId) || std::memcmp(header, "REFR", 4u) != 0) {
            if (fseeko(file, static_cast<off_t>(payloadEnd), SEEK_SET) != 0) break;
            continue;
        }

        std::vector<uint8_t> payload;
        if (!fo3esm::ReadPayloadCurrent(file, sizeField, flags, payload)) break;
        RawPlacement placement;
        placement.refFormId = formId;
        placement.recordFlags = flags;
        if (ParsePlacementPayload(payload, placement)) out.push_back(placement);
    }

    std::fclose(file);
    Q71_LOGI("Q16.0 INTERIOR REFR COLLECT: cell=%08X groups=%u placements=%zu",
             cellFormId, matchingGroups, out.size());
    return matchingGroups > 0u && !out.empty();
}

BaseRecord ParseBase(uint32_t formId, const char* recordType,
                     const std::vector<uint8_t>& payload) {
    BaseRecord out;
    out.formId = formId;
    out.recordType.assign(recordType, 4u);
    fo3esm::WalkSubrecords(payload.data(), payload.size(),
                   [&](const char* type, const uint8_t* bytes, uint32_t size) {
        out.activator.Read(out.recordType,type,bytes,size);
        if (std::memcmp(type, "EDID", 4u) == 0 && out.editorId.empty()) {
            size_t n = 0u;
            while (n < size && bytes[n] != 0u) ++n;
            out.editorId.assign(reinterpret_cast<const char*>(bytes), n);
        } else if (std::memcmp(type, "SCRI", 4u) == 0 && size == 4u) {
            out.script = fo3esm::ReadU32(bytes);
        } else if (fo3world::PlacedModelField(recordType,type) && out.modelPath.empty()) {
            size_t n = 0u;
            while (n < size && bytes[n] != 0u) ++n;
            out.modelPath.assign(reinterpret_cast<const char*>(bytes), n);
        }
    });
    return out;
}

bool ResolveBases(const std::unordered_set<uint32_t>& wanted,
                  std::unordered_map<uint32_t, BaseRecord>& out) {
    out.clear();
    FILE* file = std::fopen(fo3assets::FalloutMasterPath().c_str(), "rb");
    if (!file) return false;
    const int64_t fileSize = fo3esm::FileSize(file);
    if (fileSize < static_cast<int64_t>(fo3esm::HEADER_SIZE)) {
        std::fclose(file);
        return false;
    }

    while (out.size() < wanted.size()) {
        const off_t rawOffset = ftello(file);
        if (rawOffset < 0) break;
        const uint64_t offset = static_cast<uint64_t>(rawOffset);
        if (offset + fo3esm::HEADER_SIZE > static_cast<uint64_t>(fileSize)) break;
        uint8_t header[fo3esm::HEADER_SIZE]{};
        if (!fo3esm::ReadExact(file, header, sizeof(header))) break;
        const uint32_t sizeField = fo3esm::ReadU32(header + 4u);
        if (std::memcmp(header, "GRUP", 4u) == 0) {
            if (sizeField < fo3esm::HEADER_SIZE || offset + sizeField > static_cast<uint64_t>(fileSize)) break;
            continue;
        }

        const uint32_t flags = fo3esm::ReadU32(header + 8u);
        const uint32_t formId = fo3esm::ReadU32(header + 12u);
        const uint64_t payloadEnd = offset + fo3esm::HEADER_SIZE + sizeField;
        if (payloadEnd > static_cast<uint64_t>(fileSize)) break;
        if (wanted.find(formId) == wanted.end()) {
            if (fseeko(file, static_cast<off_t>(payloadEnd), SEEK_SET) != 0) break;
            continue;
        }

        std::vector<uint8_t> payload;
        if (!fo3esm::ReadPayloadCurrent(file, sizeField, flags, payload)) break;
        out[formId] = ParseBase(formId, reinterpret_cast<const char*>(header), payload);
    }
    std::fclose(file);
    return !out.empty();
}

bool ResolveEnabled(uint32_t refFormId,
                    const std::unordered_map<uint32_t, const RawPlacement*>& refs,
                    std::unordered_map<uint32_t, bool>& memo,
                    std::unordered_set<uint32_t>& visiting) {
    const auto memoIt = memo.find(refFormId);
    if (memoIt != memo.end()) return memoIt->second;
    const auto refIt = refs.find(refFormId);
    if (refIt == refs.end()) return true;
    if (!visiting.insert(refFormId).second) return true;

    const RawPlacement& p = *refIt->second;
    bool enabled = true;
    if (p.hasEnableParent && p.enableParentFormId != 0u) {
        enabled = ResolveEnabled(p.enableParentFormId, refs, memo, visiting);
        if ((p.enableParentFlags & Q1700_ENABLE_PARENT_OPPOSITE) != 0u) enabled = !enabled;
    } else {
        enabled = (p.recordFlags & Q1700_INITIALLY_DISABLED) == 0u;
    }
    visiting.erase(refFormId);
    memo[refFormId] = enabled;
    return enabled;
}

bool EndsInNif(const std::string& path) {
    if (path.size() < 4u) return false;
    const size_t n = path.size();
    return path[n - 4u] == '.' &&
           std::tolower(static_cast<unsigned char>(path[n - 3u])) == 'n' &&
           std::tolower(static_cast<unsigned char>(path[n - 2u])) == 'i' &&
           std::tolower(static_cast<unsigned char>(path[n - 1u])) == 'f';
}

void ConvertBethesdaRotation(float rx, float ry, float rz,
                             float& outRx, float& outRy, float& outRz) {
    const float sx = std::sin(rx), cx = std::cos(rx);
    const float sy = std::sin(ry), cy = std::cos(ry);
    const float sz = std::sin(rz), cz = std::cos(rz);
    const float m00 = cy * cz;
    const float m01 = sz * cy;
    const float m10 = sx * sy * cz - sz * cx;
    const float m11 = sx * sy * sz + cx * cz;
    const float m20 = sx * sz + sy * cx * cz;
    const float m21 = -sx * cz + sy * sz * cx;
    const float m22 = cx * cy;
    outRy = std::asin(std::clamp(-m20, -1.0f, 1.0f));
    const float cosY = std::cos(outRy);
    if (std::fabs(cosY) > 1e-5f) {
        outRx = std::atan2(m21, m22);
        outRz = std::atan2(m10, m00);
    } else {
        outRx = 0.0f;
        outRz = std::atan2(-m01, m11);
    }
}

} // namespace Q1700Interior

bool LoadFo3InteriorCellPlacementsQ1700(uint32_t cellFormId,
                                        std::vector<Fo3WorldPlacement>& outPlacements,
                                        const fo3world::ReferenceStateSnapshot* referenceState,
                                        bool candidateSelection = false, bool retainSwitches = false,
                                        const std::unordered_set<uint32_t>* messageActivators = nullptr) {
    outPlacements.clear();
    std::vector<Q1700Interior::RawPlacement> raw;
    if (!Q1700Interior::CollectCellReferences(cellFormId, raw)) {
        Q71_LOGE("Q16.0 INTERIOR CELL FAILED: cell=%08X reason=no-REFR-children", cellFormId);
        return false;
    }

    std::unordered_map<uint32_t, const Q1700Interior::RawPlacement*> refs;
    refs.reserve(raw.size());
    for (const auto& p : raw) refs[p.refFormId] = &p;

    // Prepare both variants of a colocated inverse enable-parent switch. Only
    // pairs of scripted activators with placed models qualify after base lookup.
    std::vector<std::pair<const Q1700Interior::RawPlacement*,const Q1700Interior::RawPlacement*>> pairs;
    std::unordered_set<uint32_t> switchCandidates;
    if(retainSwitches)for(const auto& child:raw){
        if(!child.hasEnableParent||child.enableParentFlags!=Q1700Interior::Q1700_ENABLE_PARENT_OPPOSITE||
           (child.recordFlags&0x20u))continue;
        const auto parent=refs.find(child.enableParentFormId);
        if(parent==refs.end())continue;
        const auto& p=*parent->second;
        if(p.hasEnableParent||!(p.recordFlags&Q1700Interior::Q1700_INITIALLY_DISABLED)||(p.recordFlags&0x20u)||
           p.x!=child.x||p.y!=child.y||p.z!=child.z||p.rx!=child.rx||p.ry!=child.ry||p.rz!=child.rz||
           p.scale!=child.scale)continue;
        pairs.emplace_back(&p,&child);
        switchCandidates.insert(p.refFormId);
        switchCandidates.insert(child.refFormId);
    }
    const auto retainRadio=[retainSwitches](const auto& p){
        return retainSwitches&&p.radio&&!p.hasEnableParent&&(p.recordFlags&Q1700Interior::Q1700_INITIALLY_DISABLED);
    };
    const auto retainDisplay=[messageActivators](const auto& p){
        return messageActivators&&messageActivators->count(p.baseFormId)&&!p.hasEnableParent&&
            (p.recordFlags&Q1700Interior::Q1700_INITIALLY_DISABLED);
    };
    std::unordered_set<uint32_t> dormant;
    std::unordered_map<uint32_t, bool> enabledMemo;
    std::vector<const Q1700Interior::RawPlacement*> active;
    active.reserve(raw.size());
    for (const auto& p : raw) {
        std::unordered_set<uint32_t> visiting;
        const bool authored=Q1700Interior::ResolveEnabled(p.refFormId, refs, enabledMemo, visiting);
        const bool enabled=referenceState?referenceState->Enabled(p.refFormId,authored):authored;
        if (!(p.recordFlags & 0x20u) && (enabled||retainRadio(p)||retainDisplay(p)||switchCandidates.count(p.refFormId))) {
            active.push_back(&p);
            if(!enabled)dormant.insert(p.refFormId);
        }
    }

    if (active.empty()) {
        Q71_LOGI("INTERIOR PLACEMENT SELECTION EMPTY: cell=%08X candidateAllowed=%d",cellFormId,candidateSelection?1:0);
        return candidateSelection;
    }
    std::unordered_set<uint32_t> wanted;
    wanted.reserve(active.size());
    for (const auto* p : active) wanted.insert(p->baseFormId);
    std::unordered_map<uint32_t, Q1700Interior::BaseRecord> bases;
    if (!Q1700Interior::ResolveBases(wanted, bases) ||
        (candidateSelection && bases.size() != wanted.size())) {
        Q71_LOGE("Q16.0 INTERIOR CELL FAILED: cell=%08X reason=base-resolve", cellFormId);
        return false;
    }

    const auto scriptedActivator=[&](uint32_t id){
        const auto base=bases.find(id);
        return base!=bases.end()&&base->second.recordType=="ACTI"&&base->second.script&&
            Q1700Interior::EndsInNif(base->second.modelPath);
    };
    std::unordered_set<uint32_t> retainedPairs;
    for(const auto& pair:pairs)if(scriptedActivator(pair.first->baseFormId)&&scriptedActivator(pair.second->baseFormId)){
        retainedPairs.insert(pair.first->refFormId);
        retainedPairs.insert(pair.second->refFormId);
    }
    for (const auto* p : active) {
        const auto baseIt = bases.find(p->baseFormId);
        if (baseIt == bases.end()) continue;
        const auto& base = baseIt->second;
        if (base.modelPath.empty() || !Q1700Interior::EndsInNif(base.modelPath)) continue;
        const bool retained=(retainRadio(*p)&&base.recordType=="TACT")||
            (retainDisplay(*p)&&base.recordType=="ACTI")||retainedPairs.count(p->refFormId);
        if(!retained&&dormant.count(p->refFormId))continue;

        Fo3WorldPlacement world;
        world.refFormId = p->refFormId;
        world.owningCellFormId = cellFormId;
        world.baseFormId = p->baseFormId;
        world.baseRecordType = base.recordType;
        world.retainedSwitch = retained;
        world.editorId = base.editorId;
        world.activator = base.activator;
        world.modelPath = referenceState?referenceState->Model(p->refFormId,base.modelPath):base.modelPath;
        world.modelStage=referenceState?referenceState->ModelStage(p->refFormId):-1;
        world.x = p->x; world.y = p->y; world.z = p->z;
        Q1700Interior::ConvertBethesdaRotation(p->rx, p->ry, p->rz,
                                               world.rx, world.ry, world.rz);
        world.scale = p->scale;
        outPlacements.push_back(std::move(world));
    }

    Q71_LOGI("Q16.0 INTERIOR CELL READY: cell=%08X raw=%zu active=%zu modelPlacements=%zu source=Fallout3.esm",
             cellFormId, raw.size(), active.size(), outPlacements.size());
    return candidateSelection || !outPlacements.empty();
}
