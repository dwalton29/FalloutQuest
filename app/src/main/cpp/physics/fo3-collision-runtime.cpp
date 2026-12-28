extern void PumpFo3AndroidEventsQ1860();
#include "fo3-collision-overlay.h"
#include "fo3-rigid-world.h"
#include "rendering/performance-capture.h"
#include "player/fo3-vr-height.h"
#include "fo3-nif-collision.h"
#include "fo3-transition.h"
#include "fo3-nif-metadata.h"
#include "rendering/terrain/fo3-terrain.h"
#include "world/interaction/fo3-interaction-ray.h"

#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {

constexpr const char* TAG = "FalloutQuest";
// Interior selection is bounded by the active CELL, not a historical REFR cap.
constexpr size_t MAX_EXTERIOR_COLLISION_PLACEMENTS_Q78A = 1024u;
constexpr size_t MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A = 250000u;
constexpr size_t MAX_LINE_VERTICES = 800000u;
constexpr bool SHOW_COLLISION_DEBUG_Q6G = false;

constexpr float PLAYER_BASE_RADIUS = 0.26f;
float PLAYER_RADIUS = PLAYER_BASE_RADIUS;
float gPlayerCollisionScale=1;
float PLAYER_HEIGHT = 1.70f; // Current calibrated standing/crouched capsule.
constexpr float PLAYER_SKIN = 0.003f;
constexpr float MAX_STEP_UP = 0.42f; // Quest interior policy; original shack risers reach 0.40 m.
constexpr float EXTERIOR_MAX_STEP_UP_Q78B = 0.30f;
constexpr float STEP_MIN_RISE_Q78B = 0.015f;
constexpr float EXTERIOR_CONTACT_SLOP_Q712 = 0.015f;
constexpr float EXTERIOR_WALKABLE_NORMAL_Y_Q713 = 0.70f;
constexpr float EXTERIOR_STAIRS_NORMAL_Y_Q714 = 0.55f;
constexpr size_t EXTERIOR_MAX_MANIFOLD_CONTACTS_Q714 = 3u;
constexpr float SPAWN_AUTHORED_BELOW_Q78B = 0.80f;
constexpr float SPAWN_AUTHORED_ABOVE_Q78B = 0.80f;
constexpr float MAX_GROUND_DROP = 0.80f;
constexpr float SAFE_SPAWN_VERTICAL_SEARCH = 8.0f;
constexpr int MAX_DEPENETRATION_PASSES = 6;

#define Q6F_LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define Q6F_LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define Q6F_LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)
#define Q6G_LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define Q6G_LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define Q6H_LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define Q6H_LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)
#define Q6I_LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define Q6I_LOGW(...) __android_log_print(ANDROID_LOG_WARN, TAG, __VA_ARGS__)

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct CollisionTriangle {
    Vec3 a, b, c;
    Vec3 normal;
    float minX = 0.0f, maxX = 0.0f;
    float minY = 0.0f, maxY = 0.0f;
    float minZ = 0.0f, maxZ = 0.0f;

    // Q7.14: preserve the authored packed-Havok identity instead of flattening
    // every triangle into one anonymous soup. Triangles from the same packed
    // subshape share a surface key and therefore contribute one manifold contact.
    uint64_t surfaceKeyQ714 = 0u;
    uint32_t animationTargetBlock = 0xffffffffu;
    uint8_t havokLayerQ714 = 0u;
    uint32_t havokMaterialQ714 = 0u;
    bool stairsQ714 = false;
    bool platformQ714 = false;
    bool walkableModuleQ723 = false;

    // Q8.1: packed Havok welding and exact source-mesh edge identity.
    uint16_t weldingInfoQ801 = 0u;
    uint64_t meshKeyQ801 = 0u;
    uint32_t vertexAQ801 = 0xffffffffu;
    uint32_t vertexBQ801 = 0xffffffffu;
    uint32_t vertexCQ801 = 0xffffffffu;
};

struct WallContactQ714 {
    uint64_t surfaceKey = 0u;
    float nx = 0.0f;
    float nz = 0.0f;
    float push = 0.0f;
};

GLuint gProgram = 0;
GLuint gVao = 0;
GLuint gVbo = 0;
GLint gMvpLocation = -1;
GLsizei gVertexCount = 0;
size_t gPlacementCount = 0;
size_t gCollisionShapeCount = 0;
size_t gTriangleCount = 0;
std::array<size_t, 5> gKindCounts{};
bool gLoggedVisible = false;

struct CollisionSurfaceSourceQ722 {
    uint32_t refFormId = 0u;
    std::string editorId;
    std::string modelPath;
};
std::vector<CollisionTriangle> gWorldTriangles;
std::unordered_set<uint32_t> gCollisionScopeRefs;
uint64_t gPipLocalMapRevision=0;
uint64_t gCollisionPublicationRevision = 1u;
bool gRigidFullDirty=true;
std::unordered_set<uint32_t> gRigidDirtyRefs;
void InvalidateAnimatedReferenceIndex();
void AdvanceFo3CollisionPublicationRevision(uint32_t changedRef=0) {
    if(!changedRef)InvalidateAnimatedReferenceIndex();
    if(changedRef)gRigidDirtyRefs.insert(changedRef);else gRigidFullDirty=true;
    if (++gCollisionPublicationRevision == 0u) ++gCollisionPublicationRevision;
}
std::unordered_map<uint64_t, CollisionSurfaceSourceQ722> gSurfaceSourcesQ722;

// Q16.27: collision is represented by transformed authored triangles rather than
// persistent physics-engine bodies. Cache the expensive per-REFR transform result;
// each rolling 3x3 rebuild can then memcpy the six overlapping cells and transform
// only the entering strip. The cache is scoped to one immutable exterior origin.
struct Q1990CachedCollisionPlacement {
    std::string modelPath;
    std::vector<CollisionTriangle> triangles;
    // One source record per authored Havok surface, not one per triangle.
    // Q18.2 uses this to rebuild the active source map without hashing every
    // triangle in the retained 3x3 on each CELL crossing.
    std::vector<uint64_t> surfaceKeys;
    size_t filteredNonSolid = 0u;
    size_t shapeCount = 0u;
    std::array<size_t, 5> kindCounts{};
    uint64_t lastUse = 0u;
};
std::unordered_map<uint32_t, Q1990CachedCollisionPlacement> gQ1990CollisionPlacementCache;
std::unordered_map<uint32_t,std::string> gQ1820NegativeCollisionPlacementCache;

// Immutable NIF collision assets are process-lifetime. Q18.2 needs the same
// caches both for active-world assembly and for budgeted prewarming.
std::unordered_map<std::string, std::vector<Fo3NifCollisionShapeQ6F>>
    gQ1820CollisionModelCache;
std::unordered_map<std::string, Fo3PackedMetadataMapQ714>
    gQ1820CollisionMetadataCache;
std::unordered_set<std::string> gQ1820NoCollisionModels;
uint64_t gQ1990CollisionCacheSerial = 0u;
bool gQ1990CollisionCacheContextValid = false;
float gQ1990CollisionCacheCenterX = 0.0f;
float gQ1990CollisionCacheCenterY = 0.0f;
float gQ1990CollisionCacheFloorZ = 0.0f;
float gQ1990CollisionCacheSceneForward = 0.0f;
float gQ1990CollisionCacheFloorY = 0.0f;
float gQ1990CollisionCacheUnitsPerMetre = 0.0f;
struct CollisionTransformContext {
    float x=0, y=0, z=0, forward=0, floor=0, units=0;
    bool valid=false;
    bool Matches(const CollisionTransformContext& other) const {
        return valid && other.valid && std::fabs(x-other.x)<0.01f &&
            std::fabs(y-other.y)<0.01f && std::fabs(z-other.z)<0.01f &&
            std::fabs(forward-other.forward)<0.0001f &&
            std::fabs(floor-other.floor)<0.0001f && std::fabs(units-other.units)<0.0001f;
    }
};
CollisionTransformContext gLiveCollisionContext;
float gCollisionFloorY = -1.55f;
bool gPlayerCollisionReady = false;
bool gSafeSpawnResolved = false;
bool gExteriorAllBhksQ78A = false;
int gNextCollisionExteriorOverrideQ1931 = -1;

uint64_t gResolveCounter = 0;
uint64_t gContactLogCount = 0;
uint64_t gTerrainGroundLogCountQ77 = 0;
uint64_t gStepUpLogCountQ78B = 0;
uint64_t gManifoldLogCountQ714 = 0;

// Q22.5 local broadphase for loose rigid bodies. This avoids scanning the
// entire Megaton collision triangle set for every awake prop/substep.
constexpr float Q225_DYNAMIC_GRID_CELL = 1.5f;
std::unordered_map<uint64_t, std::vector<uint32_t>> gQ225DynamicGrid;
std::vector<uint32_t> gQ225DynamicStamp;
std::vector<uint32_t> gInteractionLargeTriangles;
std::unordered_set<uint32_t> gCollectedCollisionRefs;
std::unordered_map<uint32_t,Fo3DoorCollisionPose> gDoorCollisionPoses;
uint32_t gQ225DynamicSerial = 1u;
uint64_t gQ226GroundIndexRevision = 0u;

int Q225CellCoord(float value) {
    return static_cast<int>(std::floor(value / Q225_DYNAMIC_GRID_CELL));
}

uint64_t Q225CellKey(int x, int z) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32u) |
           static_cast<uint32_t>(z);
}

// Shared by legacy live rebuilds and immutable mutation preparation. The latter
// performs every allocation on the serialized worker before a render-thread swap.
void Q225BuildDynamicGrid(
        const std::vector<CollisionTriangle>& triangles,
        std::unordered_map<uint64_t, std::vector<uint32_t>>& grid,
        std::vector<uint32_t>& large, std::vector<uint32_t>& stamps) {
    grid.clear();
    large.clear();
    stamps.assign(triangles.size(), 0u);
    for (uint32_t i = 0u; i < static_cast<uint32_t>(triangles.size()); ++i) {
        const CollisionTriangle& tri = triangles[i];
        const int minX = Q225CellCoord(tri.minX), maxX = Q225CellCoord(tri.maxX);
        const int minZ = Q225CellCoord(tri.minZ), maxZ = Q225CellCoord(tri.maxZ);
        const int64_t span =
            (static_cast<int64_t>(maxX) - minX + 1) *
            (static_cast<int64_t>(maxZ) - minZ + 1);
        if (span <= 0 || span > 64) {
            large.push_back(i);
            continue;
        }
        for (int x = minX; x <= maxX; ++x)
            for (int z = minZ; z <= maxZ; ++z)
                grid[Q225CellKey(x,z)].push_back(i);
    }
}
void Q225RebuildDynamicGrid() {
    Q225BuildDynamicGrid(gWorldTriangles, gQ225DynamicGrid,
                         gInteractionLargeTriangles, gQ225DynamicStamp);
    gQ225DynamicSerial = 1u;
    gQ226GroundIndexRevision = gCollisionPublicationRevision;
    Q6H_LOGI("Q22.5 DYNAMIC GRID: triangles=%zu cells=%zu cellSize=%.2fm",
             gWorldTriangles.size(), gQ225DynamicGrid.size(), Q225_DYNAMIC_GRID_CELL);
}

std::string NormalizeModelPathQ78A(const std::string& path) {
    std::string lower = path;
    for (char& ch : lower) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
        if (ch == '/') ch = '\\';
    }
    return lower;
}

bool IsWalkableModuleQ723(const Fo3WorldPlacement& placement) {
    std::string edid = placement.editorId;
    for (char& ch : edid) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    const std::string model = NormalizeModelPathQ78A(placement.modelPath);
    return edid.rfind("megatonramp", 0) == 0 ||
           edid.rfind("scrapgroundplate", 0) == 0 ||
           edid.rfind("woodplankgroup", 0) == 0 ||
           model.find("megatonramp") != std::string::npos ||
           model.find("scrapgroundplate") != std::string::npos ||
           model.find("woodplankgroup") != std::string::npos;
}

bool IsExteriorMegatonPlacementSetQ78A(const std::vector<Fo3WorldPlacement>& placements) {
    for (const Fo3WorldPlacement& placement : placements) {
        const std::string lower = NormalizeModelPathQ78A(placement.modelPath);
        const bool megatonArchitecture = lower.find("architecture\\megaton") != std::string::npos;
        const bool houseKit = lower.find("architecture\\megaton\\interior\\shackinteriors") != std::string::npos;
        if (megatonArchitecture && !houseKit) return true;
    }
    return false;
}

float StepHeightQ78B() {
    return (gExteriorAllBhksQ78A ? EXTERIOR_MAX_STEP_UP_Q78B : MAX_STEP_UP)*gPlayerCollisionScale;
}

float GroundNormalThresholdQ713() {
    return gExteriorAllBhksQ78A ? EXTERIOR_WALKABLE_NORMAL_Y_Q713 : 0.55f;
}

float WalkableNormalThresholdQ714(const CollisionTriangle& tri) {
    if (gExteriorAllBhksQ78A && tri.stairsQ714) {
        return std::min(GroundNormalThresholdQ713(), EXTERIOR_STAIRS_NORMAL_Y_Q714);
    }
    return GroundNormalThresholdQ713();
}

float CollisionRadiusQ712() {
    return gExteriorAllBhksQ78A
        ? std::max(0.05f, PLAYER_RADIUS - EXTERIOR_CONTACT_SLOP_Q712)
        : PLAYER_RADIUS;
}

uint64_t MakeSurfaceKeyQ714(uint32_t placementRef, uint32_t shapeBlock, uint16_t subShape) {
    // FNV-1a style combine; deterministic and sufficiently collision-resistant for
    // the few thousand collision surfaces present in one loaded scene.
    uint64_t key = 1469598103934665603ull;
    auto mix = [&](uint64_t value) {
        for (int i = 0; i < 8; ++i) {
            key ^= (value >> (i * 8)) & 0xffu;
            key *= 1099511628211ull;
        }
    };
    mix(placementRef);
    mix(shapeBlock);
    mix(subShape);
    return key;
}

Vec3 RotateX(Vec3 v, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {v.x, c*v.y - s*v.z, s*v.y + c*v.z};
}

Vec3 RotateY(Vec3 v, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {c*v.x + s*v.z, v.y, -s*v.x + c*v.z};
}

Vec3 RotateZ(Vec3 v, float radians) {
    const float c = std::cos(radians), s = std::sin(radians);
    return {c*v.x - s*v.y, s*v.x + c*v.y, v.z};
}

Vec3 ApplyPlacement(Vec3 v, const Fo3WorldPlacement& p) {
    v.x *= p.scale;
    v.y *= p.scale;
    v.z *= p.scale;
    v = RotateX(v, p.rx);
    v = RotateY(v, p.ry);
    v = RotateZ(v, p.rz);
    v.x += p.x;
    v.y += p.y;
    v.z += p.z;
    return v;
}

Vec3 ToVr(Vec3 game, float centerX, float centerY, float floorZ,
          float sceneForward, float floorY, float unitsPerMetre) {
    return {
        (game.x - centerX) / unitsPerMetre,
        floorY + (game.z - floorZ) / unitsPerMetre,
        sceneForward - (game.y - centerY) / unitsPerMetre,
    };
}

Vec3 Cross(Vec3 a, Vec3 b) {
    return {
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x,
    };
}

Vec3 Sub(Vec3 a, Vec3 b) {
    return {a.x-b.x, a.y-b.y, a.z-b.z};
}

float Length(Vec3 v) {
    return std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
}

bool BuildTriangle(const Vec3& a, const Vec3& b, const Vec3& c,
                   CollisionTriangle& out) {
    Vec3 n = Cross(Sub(b, a), Sub(c, a));
    const float length = Length(n);
    if (!(length > 1e-7f) || !std::isfinite(length)) return false;
    n.x /= length; n.y /= length; n.z /= length;
    out.a = a; out.b = b; out.c = c; out.normal = n;
    out.minX = std::min({a.x, b.x, c.x});
    out.maxX = std::max({a.x, b.x, c.x});
    out.minY = std::min({a.y, b.y, c.y});
    out.maxY = std::max({a.y, b.y, c.y});
    out.minZ = std::min({a.z, b.z, c.z});
    out.maxZ = std::max({a.z, b.z, c.z});
    return true;
}

Vec2 ClosestPointOnSegment2D(Vec2 p, Vec2 a, Vec2 b) {
    const float abx = b.x - a.x;
    const float aby = b.y - a.y;
    const float denom = abx*abx + aby*aby;
    if (denom <= 1e-10f) return a;
    float t = ((p.x-a.x)*abx + (p.y-a.y)*aby) / denom;
    t = std::clamp(t, 0.0f, 1.0f);
    return {a.x + abx*t, a.y + aby*t};
}

float Dist2(Vec2 a, Vec2 b) {
    const float dx = a.x-b.x;
    const float dy = a.y-b.y;
    return dx*dx + dy*dy;
}

bool BarycentricXZ(const CollisionTriangle& tri, float x, float z,
                   float& u, float& v, float& w) {
    const float x0 = tri.a.x, z0 = tri.a.z;
    const float x1 = tri.b.x, z1 = tri.b.z;
    const float x2 = tri.c.x, z2 = tri.c.z;
    const float denom = (z1-z2)*(x0-x2) + (x2-x1)*(z0-z2);
    if (std::fabs(denom) < 1e-8f) return false;
    u = ((z1-z2)*(x-x2) + (x2-x1)*(z-z2)) / denom;
    v = ((z2-z0)*(x-x2) + (x0-x2)*(z-z2)) / denom;
    w = 1.0f - u - v;
    constexpr float eps = -0.0005f;
    return u >= eps && v >= eps && w >= eps;
}

Vec2 ClosestPointTriangleXZ(const CollisionTriangle& tri, Vec2 p, bool& inside) {
    float u = 0.0f, v = 0.0f, w = 0.0f;
    inside = BarycentricXZ(tri, p.x, p.y, u, v, w);
    if (inside) return p;

    const Vec2 a{tri.a.x, tri.a.z};
    const Vec2 b{tri.b.x, tri.b.z};
    const Vec2 c{tri.c.x, tri.c.z};
    const Vec2 qab = ClosestPointOnSegment2D(p, a, b);
    const Vec2 qbc = ClosestPointOnSegment2D(p, b, c);
    const Vec2 qca = ClosestPointOnSegment2D(p, c, a);
    const float dab = Dist2(p, qab);
    const float dbc = Dist2(p, qbc);
    const float dca = Dist2(p, qca);
    if (dab <= dbc && dab <= dca) return qab;
    if (dbc <= dca) return qbc;
    return qca;
}

bool FindGround(float x, float z, float feetY, float& groundY) {
    bool found = false;
    float best = -1e30f;
    float bestDistance = std::numeric_limits<float>::max();
    const float maxStepUp = StepHeightQ78B();
    for (const CollisionTriangle& tri : gWorldTriangles) {
        if (std::fabs(tri.normal.y) < WalkableNormalThresholdQ714(tri)) continue;
        if (x < tri.minX - 0.02f || x > tri.maxX + 0.02f ||
            z < tri.minZ - 0.02f || z > tri.maxZ + 0.02f) continue;

        float u = 0.0f, v = 0.0f, w = 0.0f;
        if (!BarycentricXZ(tri, x, z, u, v, w)) continue;
        const float y = tri.a.y*u + tri.b.y*v + tri.c.y*w;
        if (y > feetY + maxStepUp || y < feetY - MAX_GROUND_DROP*gPlayerCollisionScale) continue;

        if (gExteriorAllBhksQ78A) {
            const float verticalDistance = std::fabs(y - feetY);
            if (!found || verticalDistance < bestDistance - 0.0001f ||
                (std::fabs(verticalDistance - bestDistance) <= 0.0001f && y > best)) {
                bestDistance = verticalDistance;
                best = y;
                found = true;
            }
        } else if (y > best) {
            best = y;
            found = true;
        }
    }
    if (found) groundY = best;
    return found;
}

bool FindStepGroundQ713(float x, float z, float feetY, float& groundY) {
    bool found = false;
    float lowest = std::numeric_limits<float>::max();
    const float maxStepUp = StepHeightQ78B();
    for (const CollisionTriangle& tri : gWorldTriangles) {
        if (std::fabs(tri.normal.y) < WalkableNormalThresholdQ714(tri)) continue;
        if (x < tri.minX - 0.02f || x > tri.maxX + 0.02f ||
            z < tri.minZ - 0.02f || z > tri.maxZ + 0.02f) continue;

        float u = 0.0f, v = 0.0f, w = 0.0f;
        if (!BarycentricXZ(tri, x, z, u, v, w)) continue;
        const float y = tri.a.y*u + tri.b.y*v + tri.c.y*w;
        const float rise = y - feetY;
        if (rise <= STEP_MIN_RISE_Q78B || rise > maxStepUp + PLAYER_SKIN) continue;
        if (y < lowest) {
            lowest = y;
            found = true;
        }
    }
    if (found) groundY = lowest;
    return found;
}

// Q22.6: Spatially index NPC standing-height queries without changing which
// authored Havok/LAND surface wins. Neighbouring cells cover the 0.02m bound
// tolerance and boundary points; large triangles are independently indexed.
bool FindGroundWide(float x, float z, float referenceY, float& groundY, size_t* triangleIndex=nullptr, bool actorQuery=false,float layerReach=-1.f) {
    bool found = false;
    float bestDistance = std::numeric_limits<float>::max();
    float bestY = referenceY;
    size_t bestIndex = std::numeric_limits<size_t>::max();
    auto consider = [&](size_t index) {
        if (index >= gWorldTriangles.size()) return;
        const CollisionTriangle& tri = gWorldTriangles[index];
        if (std::fabs(tri.normal.y) < WalkableNormalThresholdQ714(tri)) return;
        if (x < tri.minX - 0.02f || x > tri.maxX + 0.02f ||
            z < tri.minZ - 0.02f || z > tri.maxZ + 0.02f) return;
        float u = 0.0f, v = 0.0f, w = 0.0f;
        if (!BarycentricXZ(tri, x, z, u, v, w)) return;
        const float y = tri.a.y*u + tri.b.y*v + tri.c.y*w;
        const float distance = std::fabs(y - referenceY);
        if (distance > (layerReach>=0 ? layerReach : SAFE_SPAWN_VERTICAL_SEARCH)) return;
        // The former full-array scan broke ties by original triangle order.
        const bool better=layerReach>=0 ? y>bestY : distance<bestDistance;
        const bool tied=layerReach>=0 ? y==bestY : distance==bestDistance;
        if (!found || better || (tied && index < bestIndex)) {
            bestDistance = distance;
            bestY = y;
            bestIndex = index;
            found = true;
        }
    };
    const bool indexed = std::isfinite(x) && std::isfinite(z) &&
        gQ226GroundIndexRevision == gCollisionPublicationRevision &&
        gQ225DynamicStamp.size() == gWorldTriangles.size() &&
        (!gQ225DynamicGrid.empty() || !gInteractionLargeTriangles.empty());
    if (indexed) {
        const int cx = Q225CellCoord(x), cz = Q225CellCoord(z);
        for (int dx = -1; dx <= 1; ++dx)
            for (int dz = -1; dz <= 1; ++dz) {
                const auto bucket=gQ225DynamicGrid.find(Q225CellKey(cx+dx,cz+dz));
                if (bucket == gQ225DynamicGrid.end()) continue;
                for (uint32_t index:bucket->second) consider(index);
            }
        for (uint32_t index:gInteractionLargeTriangles) consider(index);
    } else {
        if(actorQuery&&fqperf::capture.recording&&!gWorldTriangles.empty()){
            ++fqperf::capture.current.npcGroundFullScans;
            fqperf::capture.current.npcGroundScannedTriangles+=gWorldTriangles.size();
        }
        // Safe original algorithm when the spatial index is absent/stale
        // during authored collision publication or a scene transition.
        for (size_t index=0;index<gWorldTriangles.size();++index)
            consider(index);
    }
    if (found) {groundY = bestY;if(triangleIndex)*triangleIndex=bestIndex;}
    return found;
}
bool FindAuthoredSpawnGroundQ78B(float x, float z, float referenceY, float& groundY) {
    bool found = false;
    float highest = -1e30f;
    for (const CollisionTriangle& tri : gWorldTriangles) {
        if (std::fabs(tri.normal.y) < WalkableNormalThresholdQ714(tri)) continue;
        if (x < tri.minX - 0.02f || x > tri.maxX + 0.02f ||
            z < tri.minZ - 0.02f || z > tri.maxZ + 0.02f) continue;
        float u = 0.0f, v = 0.0f, w = 0.0f;
        if (!BarycentricXZ(tri, x, z, u, v, w)) continue;
        const float y = tri.a.y*u + tri.b.y*v + tri.c.y*w;
        if (y < referenceY - SPAWN_AUTHORED_BELOW_Q78B ||
            y > referenceY + SPAWN_AUTHORED_ABOVE_Q78B) continue;
        if (!found || y > highest) {
            highest = y;
            found = true;
        }
    }
    if (found) groundY = highest;
    return found;
}

bool ComputeWallContactQ714(const CollisionTriangle& tri, float x, float z,
                            float feetY, float collisionRadius,
                            WallContactQ714& out) {
    const float topY = feetY + PLAYER_HEIGHT;
    const float stepHeight = StepHeightQ78B();
    const float radius2 = collisionRadius * collisionRadius;

    if (std::fabs(tri.normal.y) >= 0.75f) return false;
    if (gExteriorAllBhksQ78A && tri.maxY <= feetY + stepHeight + PLAYER_SKIN) return false;
    if (tri.maxY < feetY + 0.04f || tri.minY > topY) return false;
    if (x < tri.minX - collisionRadius || x > tri.maxX + collisionRadius ||
        z < tri.minZ - collisionRadius || z > tri.maxZ + collisionRadius) return false;

    const Vec2 p{x, z};
    bool inside = false;
    const Vec2 q = ClosestPointTriangleXZ(tri, p, inside);
    float dx = x - q.x;
    float dz = z - q.y;
    const float d2 = dx*dx + dz*dz;
    if (d2 >= radius2) return false;

    float distance = std::sqrt(std::max(d2, 0.0f));
    if (distance > 1e-5f) {
        dx /= distance;
        dz /= distance;
    } else {
        dx = tri.normal.x;
        dz = tri.normal.z;
        float horizontalLength = std::sqrt(dx*dx + dz*dz);
        if (horizontalLength < 1e-5f) return false;
        dx /= horizontalLength;
        dz /= horizontalLength;
        const float centroidX = (tri.a.x + tri.b.x + tri.c.x) / 3.0f;
        const float centroidZ = (tri.a.z + tri.b.z + tri.c.z) / 3.0f;
        if (dx*(x-centroidX) + dz*(z-centroidZ) < 0.0f) {
            dx = -dx;
            dz = -dz;
        }
        distance = 0.0f;
    }

    out.surfaceKey = tri.surfaceKeyQ714;
    out.nx = dx;
    out.nz = dz;
    out.push = (collisionRadius - distance) + PLAYER_SKIN;
    return out.push > 0.0f;
}

uint32_t ResolveWallPenetrations(float& x, float& z, float feetY) {
    const float collisionRadius = CollisionRadiusQ712();

    // Preserve the proven interior Q6G response exactly. Q7.14 is deliberately
    // exterior-only until the authored metadata/manifold behaviour is validated.
    if (!gExteriorAllBhksQ78A) {
        uint32_t contacts = 0;
        for (int pass = 0; pass < MAX_DEPENETRATION_PASSES; ++pass) {
            bool changed = false;
            for (const CollisionTriangle& tri : gWorldTriangles) {
                WallContactQ714 contact;
                if (!ComputeWallContactQ714(tri, x, z, feetY, collisionRadius, contact)) continue;
                x += contact.nx * contact.push;
                z += contact.nz * contact.push;
                ++contacts;
                changed = true;
            }
            if (!changed) break;
        }
        return contacts;
    }

    uint32_t contacts = 0;
    for (int pass = 0; pass < MAX_DEPENETRATION_PASSES; ++pass) {
        std::unordered_map<uint64_t, WallContactQ714> strongestBySurface;
        size_t rawCandidates = 0u;

        for (const CollisionTriangle& tri : gWorldTriangles) {
            WallContactQ714 contact;
            if (!ComputeWallContactQ714(tri, x, z, feetY, collisionRadius, contact)) continue;
            ++rawCandidates;

            auto found = strongestBySurface.find(contact.surfaceKey);
            if (found == strongestBySurface.end() || contact.push > found->second.push) {
                strongestBySurface[contact.surfaceKey] = contact;
            }
        }

        if (strongestBySurface.empty()) break;

        std::vector<WallContactQ714> manifold;
        manifold.reserve(strongestBySurface.size());
        for (const auto& entry : strongestBySurface) manifold.push_back(entry.second);
        std::sort(manifold.begin(), manifold.end(), [](const WallContactQ714& a, const WallContactQ714& b) {
            return a.push > b.push;
        });

        const size_t applied = std::min(EXTERIOR_MAX_MANIFOLD_CONTACTS_Q714, manifold.size());
        for (size_t i = 0u; i < applied; ++i) {
            x += manifold[i].nx * manifold[i].push;
            z += manifold[i].nz * manifold[i].push;
            ++contacts;
        }

        if (rawCandidates >= 8u &&
            (gManifoldLogCountQ714 < 20u || (gResolveCounter % 360u) == 0u)) {
            ++gManifoldLogCountQ714;
            Q6G_LOGI("Q7.14 MANIFOLD: pass=%d rawTriangles=%zu surfaces=%zu applied=%zu pos=(%.3f %.3f)",
                     pass, rawCandidates, manifold.size(), applied, x, z);
        }
    }
    return contacts;
}

bool HasOverheadBlock(float x, float z, float feetY) {
    const float headY = feetY + PLAYER_HEIGHT;
    for (const CollisionTriangle& tri : gWorldTriangles) {
        if (std::fabs(tri.normal.y) < 0.75f) continue;
        if (tri.maxY <= feetY + 0.10f || tri.minY >= headY + 0.02f) continue;
        if (x < tri.minX - PLAYER_RADIUS || x > tri.maxX + PLAYER_RADIUS ||
            z < tri.minZ - PLAYER_RADIUS || z > tri.maxZ + PLAYER_RADIUS) continue;
        float u = 0.0f, v = 0.0f, w = 0.0f;
        if (BarycentricXZ(tri, x, z, u, v, w)) return true;
    }
    return false;
}

bool SpawnCandidateClear(float x, float z, float seedFeetY, float& outGroundY) {
    float groundY = seedFeetY;
    if (!FindGroundWide(x, z, seedFeetY, groundY)) return false;
    float resolvedX = x;
    float resolvedZ = z;
    const uint32_t contacts = ResolveWallPenetrations(resolvedX, resolvedZ, groundY);
    const float dx = resolvedX - x;
    const float dz = resolvedZ - z;
    if (contacts != 0u || dx*dx + dz*dz > 0.0001f) return false;
    if (HasOverheadBlock(x, z, groundY)) return false;
    outGroundY = groundY;
    return true;
}

bool FindSafeSpawn(float seedX, float seedZ, float currentPlayerYOffset,
                   float& outX, float& outZ, float& outPlayerYOffset) {
    const float seedFeetY = gCollisionFloorY + currentPlayerYOffset;
    constexpr std::array<float, 13> radii{
        0.0f, 0.30f, 0.60f, 0.90f, 1.20f, 1.50f, 1.80f,
        2.10f, 2.40f, 3.00f, 3.60f, 4.20f, 4.80f
    };
    constexpr int ANGLES = 32;
    for (float radius : radii) {
        const int samples = radius == 0.0f ? 1 : ANGLES;
        for (int i = 0; i < samples; ++i) {
            const float angle = samples == 1 ? 0.0f :
                (6.28318530717958647692f * static_cast<float>(i) / static_cast<float>(samples));
            const float x = seedX + std::cos(angle) * radius;
            const float z = seedZ + std::sin(angle) * radius;
            float groundY = seedFeetY;
            if (!SpawnCandidateClear(x, z, seedFeetY, groundY)) continue;
            outX = x;
            outZ = z;
            outPlayerYOffset = groundY - gCollisionFloorY;
            return true;
        }
    }
    return false;
}

bool FindGroundedSpawnRescue(float seedX, float seedZ, float currentPlayerYOffset,
                             float& outX, float& outZ, float& outPlayerYOffset) {
    const float seedFeetY = gCollisionFloorY + currentPlayerYOffset;
    constexpr std::array<float, 13> radii{
        0.0f, 0.30f, 0.60f, 0.90f, 1.20f, 1.50f, 1.80f,
        2.10f, 2.40f, 3.00f, 3.60f, 4.20f, 4.80f
    };
    constexpr int ANGLES = 32;
    for (float radius : radii) {
        const int samples = radius == 0.0f ? 1 : ANGLES;
        for (int i = 0; i < samples; ++i) {
            const float angle = samples == 1 ? 0.0f :
                (6.28318530717958647692f * static_cast<float>(i) / static_cast<float>(samples));
            float x = seedX + std::cos(angle) * radius;
            float z = seedZ + std::sin(angle) * radius;
            float groundY = seedFeetY;
            if (!FindGroundWide(x, z, seedFeetY, groundY)) continue;
            ResolveWallPenetrations(x, z, groundY);
            if (HasOverheadBlock(x, z, groundY)) continue;
            outX = x;
            outZ = z;
            outPlayerYOffset = groundY - gCollisionFloorY;
            return true;
        }
    }
    return false;
}

GLuint Compile(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[1024]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        Q6F_LOGE("Q6F COLLISION shader compile failed: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint BuildProgram() {
    static const char* vertexSource = R"(
        #version 300 es
        layout(location = 0) in vec3 aPosition;
        uniform mat4 uMvp;
        void main() {
            gl_Position = uMvp * vec4(aPosition, 1.0);
        }
    )";
    static const char* fragmentSource = R"(
        #version 300 es
        precision mediump float;
        out vec4 fragColor;
        void main() {
            fragColor = vec4(0.0, 1.0, 1.0, 1.0);
        }
    )";

    GLuint vs = Compile(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = Compile(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[1024]{};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        Q6F_LOGE("Q6F COLLISION shader link failed: %s", log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

void AppendPoint(std::vector<float>& lines, const Vec3& p) {
    lines.push_back(p.x);
    lines.push_back(p.y);
    lines.push_back(p.z);
}

} // namespace

void ResetFo3CollisionSceneCache() {
    // Call only after serialized asset work drains. Active triangles stay live.
    gQ1990CollisionPlacementCache.clear();
    gQ1820NegativeCollisionPlacementCache.clear();
    gQ1990CollisionCacheContextValid = false;
}

void SetNextFo3CollisionExteriorModeQ1931(bool exterior) {
    gNextCollisionExteriorOverrideQ1931 = exterior ? 1 : 0;
}

static bool MissingCollisionModel(const Fo3WorldPlacement& p) {
    const auto missing=gQ1820NegativeCollisionPlacementCache.find(p.refFormId);
    return missing!=gQ1820NegativeCollisionPlacementCache.end()&&missing->second==p.modelPath;
}
bool IsFo3CollisionPlacementCachedQ1820(const Fo3WorldPlacement& p) {
    if(!p.refFormId)return true;
    const auto found=gQ1990CollisionPlacementCache.find(p.refFormId);
    return (found!=gQ1990CollisionPlacementCache.end()&&found->second.modelPath==p.modelPath)||
        MissingCollisionModel(p);
}
// Only the serialized collision builder changes this cache. Published scene
// triangles keep their ownership while a new destruction stage is prepared.
static void DiscardObsoleteCollisionModel(const Fo3WorldPlacement& p) {
    const auto old=gQ1990CollisionPlacementCache.find(p.refFormId);
    if(old!=gQ1990CollisionPlacementCache.end()&&old->second.modelPath!=p.modelPath)
        gQ1990CollisionPlacementCache.erase(old);
    const auto missing=gQ1820NegativeCollisionPlacementCache.find(p.refFormId);
    if(missing!=gQ1820NegativeCollisionPlacementCache.end()&&missing->second!=p.modelPath)
        gQ1820NegativeCollisionPlacementCache.erase(missing);
}

bool BuildFo3CollisionPlacementChunk(const Fo3WorldPlacement& placement,
        const std::vector<Fo3NifCollisionShapeQ6F>& shapes,const Fo3PackedMetadataMapQ714& modelMetadata,
        float centerX,float centerY,float floorZ,float sceneForward,float floorY,float unitsPerMetre,
        Q1990CachedCollisionPlacement& entry,bool requireComplete=false) {
    entry.modelPath=placement.modelPath;
    if(placement.baseRecordType=="MSTT"&&Fo3MovablePropBody(shapes))return true;
    std::unordered_set<uint64_t> uniqueSurfaceKeys;
    for (const Fo3NifCollisionShapeQ6F& shape : shapes) {
        if(placement.modelStage>=0&&placement.baseRecordType=="MSTT"&&shape.destructionPart)continue;
        const size_t vertexCount = shape.positions.size() / 3u;
        if(requireComplete&&(shape.positions.size()%3||shape.indices.size()%3||!vertexCount||shape.indices.empty()))return false;
        if(requireComplete)for(float value:shape.positions)if(!std::isfinite(value))return false;
        if (vertexCount == 0u || shape.indices.empty()) continue;

        const std::vector<Fo3PackedSubShapeMetadataQ714>* packedMetadata = nullptr;
        if (shape.dataBlock != 0xffffffffu) {
            const auto metaIt = modelMetadata.find(shape.dataBlock);
            if (metaIt != modelMetadata.end()) packedMetadata = &metaIt->second;
        }

        const size_t beforeShape = entry.triangles.size();
        for (size_t i = 0; i + 2u < shape.indices.size(); i += 3u) {
            const uint32_t ia = shape.indices[i];
            const uint32_t ib = shape.indices[i + 1u];
            const uint32_t ic = shape.indices[i + 2u];
            if (ia >= vertexCount || ib >= vertexCount || ic >= vertexCount) {if(requireComplete)return false;continue;}

            uint16_t subShapeIndex = 0xffffu;
            const Fo3PackedSubShapeMetadataQ714* meta = nullptr;
            if (packedMetadata) {
                subShapeIndex = FindFo3PackedSubShapeForTriangleQ714(
                    *packedMetadata, ia, ib, ic);
                if (subShapeIndex != 0xffffu &&
                    subShapeIndex < packedMetadata->size()) {
                    meta = &(*packedMetadata)[subShapeIndex];
                }
            }
            if(requireComplete&&shape.dataBlock!=0xffffffffu&&!meta)return false;
            if ((meta && !meta->BlocksPlayer()) ||
                (!meta && !Fo3HavokLayerBlocksPlayerQ714(shape.havokLayer))) {
                ++entry.filteredNonSolid;
                continue;
            }

            auto point = [&](uint32_t index) {
                Vec3 p{
                    shape.positions[index * 3u],
                    shape.positions[index * 3u + 1u],
                    shape.positions[index * 3u + 2u],
                };
                return ToVr(ApplyPlacement(p, placement),
                            centerX, centerY, floorZ,
                            sceneForward, floorY, unitsPerMetre);
            };

            CollisionTriangle tri;
            if (!BuildTriangle(point(ia), point(ib), point(ic), tri)) {if(requireComplete)return false;continue;}
            tri.animationTargetBlock=shape.targetBlock;
            tri.walkableModuleQ723 = IsWalkableModuleQ723(placement);
            tri.surfaceKeyQ714 = MakeSurfaceKeyQ714(
                placement.refFormId, shape.sourceShapeBlock, subShapeIndex);
            tri.meshKeyQ801 = MakeSurfaceKeyQ714(
                placement.refFormId, shape.sourceShapeBlock, 0xfffeu);
            tri.vertexAQ801 = ia;
            tri.vertexBQ801 = ib;
            tri.vertexCQ801 = ic;
            const size_t ordinal = i / 3u;
            if (ordinal < shape.triangleWeldingInfo.size())
                tri.weldingInfoQ801 = shape.triangleWeldingInfo[ordinal];
            tri.havokMaterialQ714=shape.havokMaterial;
            if (meta) {
                tri.havokLayerQ714 = meta->layer;
                tri.havokMaterialQ714 = meta->material;
                tri.stairsQ714 = meta->IsStairs();
                tri.platformQ714 = meta->IsPlatform();
            }
            if (uniqueSurfaceKeys.insert(tri.surfaceKeyQ714).second)
                entry.surfaceKeys.push_back(tri.surfaceKeyQ714);
            entry.triangles.push_back(tri);

            if (entry.triangles.size() > MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A) {
                Q6G_LOGW("COLLISION SAFETY CAP: ref=%08X model=%s triangles=%zu perPlacementTriangleLimit=%zu action=retain-old-world",
                    placement.refFormId, placement.modelPath.c_str(), entry.triangles.size(),
                    MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A);
                return false;
            }
        }
        if (entry.triangles.size() > beforeShape) {
            ++entry.shapeCount;
            ++entry.kindCounts[static_cast<size_t>(shape.kind)];
        }
    }

    return true;
}

bool PrimeFo3CollisionPlacementCacheQ1820(
        const Fo3WorldPlacement& placement,
        float centerX, float centerY, float floorZ,
        float sceneForward, float floorY, float unitsPerMetre,
        size_t* outTriangles) {
    if (outTriangles) *outTriangles = 0u;
    if (placement.refFormId == 0u || unitsPerMetre <= 0.0f) return true;
    // Eligibility precedes every cache lookup; policy exclusions are never
    // cached as missing assets (the same model can be static in the next CELL).
    if (!ShouldLoadFo3StaticCollisionModelQ710(placement.modelPath)) return true;

    const bool sameContext = gQ1990CollisionCacheContextValid &&
        std::fabs(gQ1990CollisionCacheCenterX - centerX) < 0.01f &&
        std::fabs(gQ1990CollisionCacheCenterY - centerY) < 0.01f &&
        std::fabs(gQ1990CollisionCacheFloorZ - floorZ) < 0.01f &&
        std::fabs(gQ1990CollisionCacheSceneForward - sceneForward) < 0.0001f &&
        std::fabs(gQ1990CollisionCacheFloorY - floorY) < 0.0001f &&
        std::fabs(gQ1990CollisionCacheUnitsPerMetre - unitsPerMetre) < 0.0001f;
    if (!sameContext) {
        const size_t oldEntries = gQ1990CollisionPlacementCache.size();
        gQ1990CollisionPlacementCache.clear();
        gQ1820NegativeCollisionPlacementCache.clear();
        gQ1990CollisionCacheContextValid = true;
        gQ1990CollisionCacheCenterX = centerX;
        gQ1990CollisionCacheCenterY = centerY;
        gQ1990CollisionCacheFloorZ = floorZ;
        gQ1990CollisionCacheSceneForward = sceneForward;
        gQ1990CollisionCacheFloorY = floorY;
        gQ1990CollisionCacheUnitsPerMetre = unitsPerMetre;
        Q6F_LOGI("Q18.2 COLLISION PREWARM CONTEXT: oldEntries=%zu origin=(%.2f %.2f %.2f)",
                 oldEntries, centerX, centerY, floorZ);
    }

    DiscardObsoleteCollisionModel(placement);
    auto already = gQ1990CollisionPlacementCache.find(placement.refFormId);
    if (already != gQ1990CollisionPlacementCache.end()) {
        already->second.lastUse = ++gQ1990CollisionCacheSerial;
        if (outTriangles) *outTriangles = already->second.triangles.size();
        return true;
    }
    if (gQ1820NegativeCollisionPlacementCache.find(placement.refFormId) !=
        gQ1820NegativeCollisionPlacementCache.end()) return true;

    if (gQ1820NoCollisionModels.find(placement.modelPath) !=
        gQ1820NoCollisionModels.end()) {
        gQ1820NegativeCollisionPlacementCache[placement.refFormId]=placement.modelPath;
        return true;
    }

    auto modelIt = gQ1820CollisionModelCache.find(placement.modelPath);
    if (modelIt == gQ1820CollisionModelCache.end()) {
        std::vector<Fo3NifCollisionShapeQ6F> shapes;
        if (!LoadFo3NifCollisionShapesQ6F(placement.modelPath, shapes) ||
            shapes.empty()) {
            gQ1820NoCollisionModels.insert(placement.modelPath);
            gQ1820NegativeCollisionPlacementCache[placement.refFormId]=placement.modelPath;
            return true;
        }
        modelIt = gQ1820CollisionModelCache.emplace(
            placement.modelPath, std::move(shapes)).first;
    }

    auto metadataIt = gQ1820CollisionMetadataCache.find(placement.modelPath);
    if (metadataIt == gQ1820CollisionMetadataCache.end()) {
        Fo3PackedMetadataMapQ714 metadata;
        LoadFo3PackedMetadataQ714(placement.modelPath, metadata);
        metadataIt = gQ1820CollisionMetadataCache.emplace(
            placement.modelPath, std::move(metadata)).first;
    }
    const Fo3PackedMetadataMapQ714& modelMetadata = metadataIt->second;

    Q1990CachedCollisionPlacement entry;
    if(!BuildFo3CollisionPlacementChunk(placement,modelIt->second,modelMetadata,
            centerX,centerY,floorZ,sceneForward,floorY,unitsPerMetre,entry))return false;

    // Retain empty decoded chunks too, so filtered layers remain diagnosable.

    entry.lastUse = ++gQ1990CollisionCacheSerial;
    if (outTriangles) *outTriangles = entry.triangles.size();
    gQ1990CollisionPlacementCache[placement.refFormId] = std::move(entry);
    return true;
}

void InvalidateDerivedCollisionCachesQ17();

bool InitializeFo3CollisionOverlay(const std::vector<Fo3WorldPlacement>& placements,
                                   float centerX, float centerY, float floorZ,
                                   float sceneForward, float floorY,
                                   float unitsPerMetre) {
    ShutdownFo3CollisionOverlay();
    if (placements.empty() || unitsPerMetre <= 0.0f) return false;
    gCollisionFloorY = floorY;

    // Q18.2 also calls this from the budgeted prewarm path. It is a no-op for
    // ordinary rolling CELL streams because the exterior render origin is fixed.
    const bool q1990SameCollisionContext = gQ1990CollisionCacheContextValid &&
        std::fabs(gQ1990CollisionCacheCenterX - centerX) < 0.01f &&
        std::fabs(gQ1990CollisionCacheCenterY - centerY) < 0.01f &&
        std::fabs(gQ1990CollisionCacheFloorZ - floorZ) < 0.01f &&
        std::fabs(gQ1990CollisionCacheSceneForward - sceneForward) < 0.0001f &&
        std::fabs(gQ1990CollisionCacheFloorY - floorY) < 0.0001f &&
        std::fabs(gQ1990CollisionCacheUnitsPerMetre - unitsPerMetre) < 0.0001f;
    if (!q1990SameCollisionContext) {
        const size_t q1990OldEntries = gQ1990CollisionPlacementCache.size();
        gQ1990CollisionPlacementCache.clear();
        gQ1820NegativeCollisionPlacementCache.clear();
        gQ1990CollisionCacheContextValid = true;
        gQ1990CollisionCacheCenterX = centerX;
        gQ1990CollisionCacheCenterY = centerY;
        gQ1990CollisionCacheFloorZ = floorZ;
        gQ1990CollisionCacheSceneForward = sceneForward;
        gQ1990CollisionCacheFloorY = floorY;
        gQ1990CollisionCacheUnitsPerMetre = unitsPerMetre;
        Q6F_LOGI("Q18.2 COLLISION CACHE RESET: oldEntries=%zu origin=(%.2f %.2f %.2f) unitsPerMetre=%.2f",
                 q1990OldEntries, centerX, centerY, floorZ, unitsPerMetre);
    }

    const bool inferredExteriorQ1931 = IsExteriorMegatonPlacementSetQ78A(placements);
    const bool exteriorAllBhksQ78A =
        gNextCollisionExteriorOverrideQ1931 >= 0
            ? (gNextCollisionExteriorOverrideQ1931 != 0)
            : inferredExteriorQ1931;
    if (gNextCollisionExteriorOverrideQ1931 >= 0) {
        Q6F_LOGI("Q16.25 COLLISION MODE OVERRIDE: exterior=%d inferredMegaton=%d placements=%zu",
                 exteriorAllBhksQ78A ? 1 : 0,
                 inferredExteriorQ1931 ? 1 : 0,
                 placements.size());
    }
    gNextCollisionExteriorOverrideQ1931 = -1;
    gExteriorAllBhksQ78A = exteriorAllBhksQ78A;
    gCollisionScopeRefs.clear();
    const size_t placementLimitQ78A = exteriorAllBhksQ78A
        ? MAX_EXTERIOR_COLLISION_PLACEMENTS_Q78A
        : placements.size();

    std::unordered_set<uint32_t> seenRefs;
    // Q18.2: shared with budgeted collision prewarming.
    auto& modelCache = gQ1820CollisionModelCache;
    auto& metadataCacheQ714 = gQ1820CollisionMetadataCache;
    auto& noCollisionModelsQ78A = gQ1820NoCollisionModels;
    std::vector<float> lines;
    lines.reserve(65536u);
    gWorldTriangles.reserve(exteriorAllBhksQ78A ? 65536u : 8192u);

    size_t misses = 0;
    size_t cacheHits = 0;
    size_t q1990PlacementCacheHits = 0u;
    size_t q1990PlacementCacheMisses = 0u;
    size_t q1990PlacementCacheTriangles = 0u;
    size_t negativeCacheHitsQ78A = 0;
    size_t pathFilteredQ78A = 0;
    size_t bhkAttemptsQ78A = 0;
    size_t metadataBlocksQ714 = 0u;
    size_t metadataTaggedTrianglesQ714 = 0u;
    size_t metadataUnmatchedTrianglesQ714 = 0u;
    size_t filteredNonSolidTrianglesQ714 = 0u;
    size_t stairTrianglesQ714 = 0u;
    size_t platformTrianglesQ714 = 0u;
    bool capped = false;
    size_t q1860CollisionPumpCount = 0u;

    for (const Fo3WorldPlacement& placement : placements) {
        PumpFo3AndroidEventsQ1860();
        ++q1860CollisionPumpCount;
        if (gPlacementCount >= placementLimitQ78A) {
            capped = true;
            break;
        }
        if (exteriorAllBhksQ78A &&
            gWorldTriangles.size() >= MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A) {
            capped = true;
            break;
        }
        if (!ShouldLoadFo3StaticCollisionModelQ710(placement.modelPath)) {
            ++pathFilteredQ78A;
            continue;
        }
        if (!seenRefs.insert(placement.refFormId).second) continue;
        ++bhkAttemptsQ78A;

        if (exteriorAllBhksQ78A) {
            DiscardObsoleteCollisionModel(placement);
            auto q1990CachedPlacement = gQ1990CollisionPlacementCache.find(placement.refFormId);
            if (q1990CachedPlacement != gQ1990CollisionPlacementCache.end()) {
                Q1990CachedCollisionPlacement& q1990Entry = q1990CachedPlacement->second;
                if (gWorldTriangles.size() + q1990Entry.triangles.size() >
                    MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A) {
                    capped = true;
                    break;
                }
                if(!q1990Entry.triangles.empty())gCollisionScopeRefs.insert(placement.refFormId);
                gWorldTriangles.insert(gWorldTriangles.end(),
                                       q1990Entry.triangles.begin(), q1990Entry.triangles.end());
                for (uint64_t q1990SurfaceKey : q1990Entry.surfaceKeys) {
                    if (gSurfaceSourcesQ722.find(q1990SurfaceKey) ==
                        gSurfaceSourcesQ722.end()) {
                        gSurfaceSourcesQ722.emplace(
                            q1990SurfaceKey,
                            CollisionSurfaceSourceQ722{placement.refFormId,
                                                       placement.editorId,
                                                       placement.modelPath});
                    }
                }
                ++gPlacementCount;
                gCollisionShapeCount += q1990Entry.shapeCount;
                gTriangleCount += q1990Entry.triangles.size();
                for (size_t q1990Kind = 0u; q1990Kind < gKindCounts.size(); ++q1990Kind)
                    gKindCounts[q1990Kind] += q1990Entry.kindCounts[q1990Kind];
                ++q1990PlacementCacheHits;
                q1990PlacementCacheTriangles += q1990Entry.triangles.size();
                q1990Entry.lastUse = ++gQ1990CollisionCacheSerial;
                continue;
            }
            ++q1990PlacementCacheMisses;
        }

        if (exteriorAllBhksQ78A &&
            gQ1820NegativeCollisionPlacementCache.find(placement.refFormId) !=
                gQ1820NegativeCollisionPlacementCache.end()) {
            ++negativeCacheHitsQ78A;
            continue;
        }
        if (noCollisionModelsQ78A.find(placement.modelPath) != noCollisionModelsQ78A.end()) {
            if (exteriorAllBhksQ78A && placement.refFormId != 0u)
                gQ1820NegativeCollisionPlacementCache[placement.refFormId]=placement.modelPath;
            ++negativeCacheHitsQ78A;
            continue;
        }

        auto cached = modelCache.find(placement.modelPath);
        if (cached == modelCache.end()) {
            std::vector<Fo3NifCollisionShapeQ6F> shapes;
            if (!LoadFo3NifCollisionShapesQ6F(placement.modelPath, shapes) || shapes.empty()) {
                noCollisionModelsQ78A.insert(placement.modelPath);
                ++misses;
                continue;
            }
            cached = modelCache.emplace(placement.modelPath, std::move(shapes)).first;

            Fo3PackedMetadataMapQ714 metadata;
            LoadFo3PackedMetadataQ714(placement.modelPath, metadata);
            metadataBlocksQ714 += metadata.size();
            metadataCacheQ714.emplace(placement.modelPath, std::move(metadata));
        } else {
            ++cacheHits;
        }

        if (metadataCacheQ714.find(placement.modelPath) == metadataCacheQ714.end()) {
            Fo3PackedMetadataMapQ714 metadata;
            LoadFo3PackedMetadataQ714(placement.modelPath, metadata);
            metadataBlocksQ714 += metadata.size();
            metadataCacheQ714.emplace(placement.modelPath, std::move(metadata));
        }
        const Fo3PackedMetadataMapQ714& modelMetadataQ714 = metadataCacheQ714.at(placement.modelPath);

        const size_t q1990PlacementTriangleStart = gWorldTriangles.size();
        size_t placementTriangles = 0;
        size_t placementShapes = 0;
        std::array<size_t, 5> placementKinds{};
        const std::vector<Fo3NifCollisionShapeQ6F>& shapes = cached->second;
        if(placement.baseRecordType=="MSTT"&&Fo3MovablePropBody(shapes))continue;
        for (const Fo3NifCollisionShapeQ6F& shape : shapes) {
            if(placement.modelStage>=0&&placement.baseRecordType=="MSTT"&&shape.destructionPart)continue;
            const size_t vertexCount = shape.positions.size() / 3u;
            if (vertexCount == 0u || shape.indices.empty()) continue;

            const std::vector<Fo3PackedSubShapeMetadataQ714>* packedMetadata = nullptr;
            if (shape.dataBlock != 0xffffffffu) {
                const auto metaIt = modelMetadataQ714.find(shape.dataBlock);
                if (metaIt != modelMetadataQ714.end()) packedMetadata = &metaIt->second;
            }

            for (size_t i = 0; i + 2u < shape.indices.size(); i += 3u) {
                if (exteriorAllBhksQ78A &&
                    gWorldTriangles.size() >= MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A) {
                    capped = true;
                    break;
                }
                const uint32_t ia = shape.indices[i];
                const uint32_t ib = shape.indices[i + 1u];
                const uint32_t ic = shape.indices[i + 2u];
                if (ia >= vertexCount || ib >= vertexCount || ic >= vertexCount) continue;

                uint16_t subShapeIndexQ714 = 0xffffu;
                const Fo3PackedSubShapeMetadataQ714* metaQ714 = nullptr;
                if (packedMetadata) {
                    subShapeIndexQ714 = FindFo3PackedSubShapeForTriangleQ714(
                        *packedMetadata, ia, ib, ic);
                    if (subShapeIndexQ714 != 0xffffu &&
                        subShapeIndexQ714 < packedMetadata->size()) {
                        metaQ714 = &(*packedMetadata)[subShapeIndexQ714];
                    }
                }

                if ((metaQ714 && !metaQ714->BlocksPlayer()) ||
                    (!metaQ714 && !Fo3HavokLayerBlocksPlayerQ714(shape.havokLayer))) {
                    ++filteredNonSolidTrianglesQ714;
                    continue;
                }

                auto point = [&](uint32_t index) {
                    Vec3 p{
                        shape.positions[index * 3u],
                        shape.positions[index * 3u + 1u],
                        shape.positions[index * 3u + 2u],
                    };
                    return ToVr(ApplyPlacement(p, placement),
                                centerX, centerY, floorZ,
                                sceneForward, floorY, unitsPerMetre);
                };
                const Vec3 a = point(ia);
                const Vec3 b = point(ib);
                const Vec3 c = point(ic);

                CollisionTriangle worldTriangle;
                if (!BuildTriangle(a, b, c, worldTriangle)) continue;
                worldTriangle.animationTargetBlock=shape.targetBlock;
                worldTriangle.walkableModuleQ723 = IsWalkableModuleQ723(placement);
                worldTriangle.surfaceKeyQ714 = MakeSurfaceKeyQ714(
                    placement.refFormId, shape.sourceShapeBlock, subShapeIndexQ714);
                worldTriangle.meshKeyQ801 = MakeSurfaceKeyQ714(
                    placement.refFormId, shape.sourceShapeBlock, 0xfffeu);
                worldTriangle.vertexAQ801 = ia;
                worldTriangle.vertexBQ801 = ib;
                worldTriangle.vertexCQ801 = ic;
                const size_t packedTriOrdinalQ801 = i / 3u;
                if (packedTriOrdinalQ801 < shape.triangleWeldingInfo.size()) {
                    worldTriangle.weldingInfoQ801 =
                        shape.triangleWeldingInfo[packedTriOrdinalQ801];
                }
                if (gSurfaceSourcesQ722.find(worldTriangle.surfaceKeyQ714) == gSurfaceSourcesQ722.end()) {
                    gSurfaceSourcesQ722.emplace(
                        worldTriangle.surfaceKeyQ714,
                        CollisionSurfaceSourceQ722{placement.refFormId,
                                                   placement.editorId,
                                                   placement.modelPath});
                }
                worldTriangle.havokMaterialQ714=shape.havokMaterial;
                if (metaQ714) {
                    worldTriangle.havokLayerQ714 = metaQ714->layer;
                    worldTriangle.havokMaterialQ714 = metaQ714->material;
                    worldTriangle.stairsQ714 = metaQ714->IsStairs();
                    worldTriangle.platformQ714 = metaQ714->IsPlatform();
                    ++metadataTaggedTrianglesQ714;
                    if (worldTriangle.stairsQ714) ++stairTrianglesQ714;
                    if (worldTriangle.platformQ714) ++platformTrianglesQ714;
                } else if (packedMetadata) {
                    ++metadataUnmatchedTrianglesQ714;
                }
                gWorldTriangles.push_back(worldTriangle);

                if (SHOW_COLLISION_DEBUG_Q6G) {
                    if ((lines.size() / 3u) + 6u > MAX_LINE_VERTICES) {
                        capped = true;
                        break;
                    }
                    AppendPoint(lines, a); AppendPoint(lines, b);
                    AppendPoint(lines, b); AppendPoint(lines, c);
                    AppendPoint(lines, c); AppendPoint(lines, a);
                }
                ++placementTriangles;
            }
            if (capped) break;
            ++placementShapes;
            ++placementKinds[static_cast<size_t>(shape.kind)];
        }

        if (placementTriangles > 0u) {
            gCollisionScopeRefs.insert(placement.refFormId);
            ++gPlacementCount;
            gCollisionShapeCount += placementShapes;
            gTriangleCount += placementTriangles;
            for (size_t i = 0; i < gKindCounts.size(); ++i) gKindCounts[i] += placementKinds[i];
            if (exteriorAllBhksQ78A && !capped && placement.refFormId != 0u &&
                q1990PlacementTriangleStart < gWorldTriangles.size()) {
                Q1990CachedCollisionPlacement q1990Entry;
                q1990Entry.modelPath=placement.modelPath;
                q1990Entry.triangles.assign(
                    gWorldTriangles.begin() + static_cast<std::ptrdiff_t>(q1990PlacementTriangleStart),
                    gWorldTriangles.end());
                {
                    std::unordered_set<uint64_t> q1820SurfaceKeys;
                    for (const CollisionTriangle& q1820Tri : q1990Entry.triangles) {
                        if (q1820SurfaceKeys.insert(q1820Tri.surfaceKeyQ714).second)
                            q1990Entry.surfaceKeys.push_back(q1820Tri.surfaceKeyQ714);
                    }
                }
                q1990Entry.shapeCount = placementShapes;
                q1990Entry.kindCounts = placementKinds;
                q1990Entry.lastUse = ++gQ1990CollisionCacheSerial;
                gQ1990CollisionPlacementCache[placement.refFormId] = std::move(q1990Entry);
            }
            if (gPlacementCount <= 8u) {
                Q6F_LOGI("Q6F COLLISION OBJECT: ref=%08X EDID=%s model=%s shapes=%zu triangles=%zu packed=%zu convex=%zu box=%zu sphere=%zu capsule=%zu",
                         placement.refFormId,
                         placement.editorId.empty() ? "<none>" : placement.editorId.c_str(),
                         placement.modelPath.c_str(), placementShapes, placementTriangles,
                         placementKinds[0], placementKinds[1], placementKinds[2], placementKinds[3], placementKinds[4]);
            }
        }
        if (capped) break;
    }

    Q6G_LOGI("Q7.8A COLLISION COVERAGE: exterior=%d policy=%s inputPlacements=%zu bhkAttempts=%zu successfulPlacements=%zu triangles=%zu uniqueCollisionModels=%zu noCollisionModels=%zu cacheHits=%zu negativeCacheHits=%zu dynamicExcluded=%zu placementLimit=%zu triangleLimit=%zu capped=%d",
             exteriorAllBhksQ78A ? 1 : 0,
             exteriorAllBhksQ78A ? "all-authored-bhk" : "all-authored-static-bhk",
             placements.size(), bhkAttemptsQ78A, gPlacementCount, gWorldTriangles.size(),
             modelCache.size(), noCollisionModelsQ78A.size(), cacheHits,
             negativeCacheHitsQ78A, pathFilteredQ78A, placementLimitQ78A,
             exteriorAllBhksQ78A ? MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A : 0u,
             capped ? 1 : 0);

    Q6G_LOGI("Q7.14 HAVOK META READY: metadataBlocks=%zu taggedTriangles=%zu unmatchedPackedTriangles=%zu filteredNonSolidTriangles=%zu stairsTriangles=%zu platformTriangles=%zu allSceneLayerFilter=%d",
             metadataBlocksQ714, metadataTaggedTrianglesQ714,
             metadataUnmatchedTrianglesQ714, filteredNonSolidTrianglesQ714,
             stairTrianglesQ714, platformTrianglesQ714,
             1);

    // Bound the persistent transformed cache. A few thousand refs cover several
    // neighbouring 3x3 windows/backtracking without turning traversal into an
    // unbounded memory sink.
    if (gQ1990CollisionPlacementCache.size() > 4096u) {
        std::vector<std::pair<uint64_t, uint32_t>> q1990Ages;
        q1990Ages.reserve(gQ1990CollisionPlacementCache.size());
        for (const auto& q1990Pair : gQ1990CollisionPlacementCache)
            q1990Ages.emplace_back(q1990Pair.second.lastUse, q1990Pair.first);
        std::sort(q1990Ages.begin(), q1990Ages.end());
        const size_t q1990Remove = gQ1990CollisionPlacementCache.size() - 3072u;
        for (size_t q1990Index = 0u; q1990Index < q1990Remove; ++q1990Index)
            gQ1990CollisionPlacementCache.erase(q1990Ages[q1990Index].second);
    }
    Q6F_LOGI("Q16.27 COLLISION CACHE: placementHits=%zu placementMisses=%zu reusedTriangles=%zu entries=%zu mode=persistent-transformed-REFR-chunks",
             q1990PlacementCacheHits, q1990PlacementCacheMisses,
             q1990PlacementCacheTriangles, gQ1990CollisionPlacementCache.size());

    if (gWorldTriangles.empty()) {
        Q6F_LOGW("Q6F COLLISION READY FAILED: placements=0 misses=%zu uniqueModels=%zu",
                 misses, modelCache.size());
        return false;
    }

    InvalidateDerivedCollisionCachesQ17();
    gLiveCollisionContext = {centerX,centerY,floorZ,sceneForward,floorY,unitsPerMetre,true};
    gPlayerCollisionReady = true;
    Q225RebuildDynamicGrid();
    SetFo3CollectedCollisionRefs(gCollectedCollisionRefs);
    Q6F_LOGI("Q6F COLLISION READY: placements=%zu shapes=%zu triangles=%zu uniqueModels=%zu modelCacheHits=%zu misses=%zu packed=%zu convex=%zu box=%zu sphere=%zu capsule=%zu capped=%d",
             gPlacementCount, gCollisionShapeCount, gTriangleCount,
             modelCache.size(), cacheHits, misses,
             gKindCounts[0], gKindCounts[1], gKindCounts[2], gKindCounts[3], gKindCounts[4], capped ? 1 : 0);
    Q6G_LOGI("Q7.16 PHYSICS READY: controller=sweep-slide-step recoveryOnly=1 authoredTriangles=%zu capsuleRadius=%.2f exteriorCollisionRadius=%.3f contactSlop=%.3f interiorStep=%.2f exteriorStep=%.2f exteriorWalkableNormalY=%.2f authoredStairsNormalY=%.2f manifoldContacts=%zu predictiveStep=0 exterior=%d",
             gWorldTriangles.size(), PLAYER_RADIUS, CollisionRadiusQ712(),
             gExteriorAllBhksQ78A ? EXTERIOR_CONTACT_SLOP_Q712 : 0.0f,
             MAX_STEP_UP, EXTERIOR_MAX_STEP_UP_Q78B,
             gExteriorAllBhksQ78A ? EXTERIOR_WALKABLE_NORMAL_Y_Q713 : 0.55f,
             EXTERIOR_STAIRS_NORMAL_Y_Q714,
             gExteriorAllBhksQ78A ? EXTERIOR_MAX_MANIFOLD_CONTACTS_Q714 : 0u,
             gExteriorAllBhksQ78A ? 1 : 0);

    if (!SHOW_COLLISION_DEBUG_Q6G) return true;

    gProgram = BuildProgram();
    if (!gProgram) return true;
    gMvpLocation = glGetUniformLocation(gProgram, "uMvp");
    if (gMvpLocation < 0) {
        glDeleteProgram(gProgram);
        gProgram = 0;
        return true;
    }

    glGenVertexArrays(1, &gVao);
    glBindVertexArray(gVao);
    glGenBuffers(1, &gVbo);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(lines.size() * sizeof(float)),
                 lines.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    gVertexCount = static_cast<GLsizei>(lines.size() / 3u);
    return true;
}

bool ResolveFo3PlayerMotionLegacyQ716(float currentX, float currentZ,
                               float desiredX, float desiredZ,
                               float currentPlayerYOffset,
                               float* outX, float* outZ,
                               float* outPlayerYOffset) {
    if (!outX || !outZ || !outPlayerYOffset) return false;
    if (ConsumeFo3PlayerResetQ74()) {
        *outX = 0.0f;
        *outZ = 0.0f;
        *outPlayerYOffset = 0.0f;
        gSafeSpawnResolved = false;
        Q6G_LOGI("Q7.4 PLAYER RESET: bodyCenter=(0,0) source=XTEL newCollisionReady=%d",
                 gPlayerCollisionReady ? 1 : 0);
        return true;
    }
    if (!gPlayerCollisionReady) return false;
    // An admitted in-place mutation may remove the last authored surface. Keep
    // the established no-ground height policy, allow horizontal motion and use
    // actual LAND when available. Do not run CELL arrival rescue in this state.
    if (gWorldTriangles.empty()) {
        *outX = desiredX;
        *outZ = desiredZ;
        *outPlayerYOffset = currentPlayerYOffset;
        float terrainOffset = currentPlayerYOffset;
        if (gExteriorAllBhksQ78A &&
            SampleFo3TerrainGroundQ77(desiredX, desiredZ, &terrainOffset) &&
            std::isfinite(terrainOffset)) *outPlayerYOffset = terrainOffset;
        return true;
    }

    ++gResolveCounter;

    if (!gSafeSpawnResolved) {
        if (gExteriorAllBhksQ78A) {
            const float referenceFeetY = gCollisionFloorY + currentPlayerYOffset;
            float authoredSpawnGroundY = referenceFeetY;
            if (FindAuthoredSpawnGroundQ78B(currentX, currentZ,
                                            referenceFeetY, authoredSpawnGroundY) &&
                !HasOverheadBlock(currentX, currentZ, authoredSpawnGroundY)) {
                *outX = currentX;
                *outZ = currentZ;
                *outPlayerYOffset = authoredSpawnGroundY - gCollisionFloorY;
                gSafeSpawnResolved = true;
                Q6I_LOGI("Q7.8B XTEL AUTHORED SPAWN: seed=(%.3f %.3f) referenceY=%.3f groundY=%.3f playerY=%.3f source=bhk LANDfallback=0",
                         currentX, currentZ, referenceFeetY, authoredSpawnGroundY,
                         *outPlayerYOffset);
                return true;
            }
        }

        float terrainSpawnY = currentPlayerYOffset;
        if (SampleFo3TerrainGroundQ77(currentX, currentZ, &terrainSpawnY)) {
            *outX = currentX;
            *outZ = currentZ;
            *outPlayerYOffset = terrainSpawnY;
            gSafeSpawnResolved = true;
            Q6I_LOGI("Q7.8B XTEL LAND FALLBACK: seed=(%.3f %.3f) playerY=%.3f source=VHGT authoredNearMarker=0",
                     currentX, currentZ, terrainSpawnY);
            return true;
        }

        float spawnX = currentX;
        float spawnZ = currentZ;
        float spawnPlayerY = currentPlayerYOffset;
        if (FindSafeSpawn(currentX, currentZ, currentPlayerYOffset,
                          spawnX, spawnZ, spawnPlayerY)) {
            *outX = spawnX;
            *outZ = spawnZ;
            *outPlayerYOffset = spawnPlayerY;
            gSafeSpawnResolved = true;
            Q6I_LOGI("Q6I SAFE SPAWN: seed=(%.3f %.3f) resolved=(%.3f %.3f) playerY=%.3f capsuleClear=1 grounded=1 verticalSearch=%.1f",
                     currentX, currentZ, spawnX, spawnZ, spawnPlayerY, SAFE_SPAWN_VERTICAL_SEARCH);
            return true;
        }

        if (FindGroundedSpawnRescue(currentX, currentZ, currentPlayerYOffset,
                                    spawnX, spawnZ, spawnPlayerY)) {
            *outX = spawnX;
            *outZ = spawnZ;
            *outPlayerYOffset = spawnPlayerY;
            gSafeSpawnResolved = true;
            Q6I_LOGW("Q6I SAFE SPAWN RESCUE: seed=(%.3f %.3f) resolved=(%.3f %.3f) playerY=%.3f grounded=1 capsuleDepenetrated=1",
                     currentX, currentZ, spawnX, spawnZ, spawnPlayerY);
            return true;
        }

        *outX = currentX;
        *outZ = currentZ;
        *outPlayerYOffset = currentPlayerYOffset;
        Q6I_LOGW("Q6I SAFE SPAWN DEFER: no grounded collision candidate within 4.80m; movement held and retrying");
        return true;
    }

    float x = currentX;
    float z = currentZ;
    float feetY = gCollisionFloorY + currentPlayerYOffset;

    if (gExteriorAllBhksQ78A) {
        float currentGroundY = feetY;
        if (FindGround(x, z, feetY, currentGroundY) &&
            currentGroundY > feetY + STEP_MIN_RISE_Q78B &&
            !HasOverheadBlock(x, z, currentGroundY)) {
            feetY = currentGroundY;
        }
    }

    uint32_t contacts = ResolveWallPenetrations(x, z, feetY);

    const float dx = desiredX - currentX;
    const float dz = desiredZ - currentZ;
    const float distance = std::sqrt(dx*dx + dz*dz);
    const float maxSubstep = PLAYER_RADIUS * 0.40f;
    const int steps = std::clamp(static_cast<int>(std::ceil(distance / maxSubstep)), 1, 12);

    for (int step = 1; step <= steps; ++step) {
        const float t = static_cast<float>(step) / static_cast<float>(steps);
        float targetX = currentX + dx*t;
        float targetZ = currentZ + dz*t;

        if (step == 1) {
            targetX += x - currentX;
            targetZ += z - currentZ;
        } else {
            const float prevT = static_cast<float>(step - 1) / static_cast<float>(steps);
            const float requestedPrevX = currentX + dx*prevT;
            const float requestedPrevZ = currentZ + dz*prevT;
            targetX += x - requestedPrevX;
            targetZ += z - requestedPrevZ;
        }

        if (gExteriorAllBhksQ78A) {
            float stepGroundY = feetY;
            if (FindStepGroundQ713(targetX, targetZ, feetY, stepGroundY) &&
                !HasOverheadBlock(targetX, targetZ, stepGroundY)) {
                const float rise = stepGroundY - feetY;
                feetY = stepGroundY;
                if (gStepUpLogCountQ78B < 20u || (gResolveCounter % 360u) == 0u) {
                    ++gStepUpLogCountQ78B;
                    Q6G_LOGI("Q7.14 STEP UP: target=(%.3f %.3f) rise=%.3f feetY=%.3f maxStep=%.3f baseWalkableNormalY=%.2f authoredStairs=1-or-normal predictive=0",
                             targetX, targetZ, rise, feetY, StepHeightQ78B(),
                             GroundNormalThresholdQ713());
                }
            }
        }

        x = targetX;
        z = targetZ;
        contacts += ResolveWallPenetrations(x, z, feetY);
    }

    float groundY = feetY;
    bool grounded = FindGround(x, z, feetY, groundY);
    const bool authoredGrounded = grounded;

    float terrainPlayerY = currentPlayerYOffset;
    bool terrainGrounded = SampleFo3TerrainGroundQ77(x, z, &terrainPlayerY);
    if (terrainGrounded) {
        const float terrainGroundY = gCollisionFloorY + terrainPlayerY;
        if (!grounded || terrainGroundY > groundY) {
            groundY = terrainGroundY;
            grounded = true;
        }
        if (gTerrainGroundLogCountQ77 < 12u || (gResolveCounter % 360u) == 0u) {
            ++gTerrainGroundLogCountQ77;
            Q6G_LOGI("Q7.7 LAND GROUND: pos=(%.3f %.3f) terrainY=%.3f selectedGroundY=%.3f authoredGround=%d",
                     x, z, terrainGroundY, groundY, authoredGrounded ? 1 : 0);
        }
    }

    float playerYOffset = feetY - gCollisionFloorY;
    if (grounded) playerYOffset = groundY - gCollisionFloorY;

    *outX = x;
    *outZ = z;
    *outPlayerYOffset = playerYOffset;

    const float correctionX = x - desiredX;
    const float correctionZ = z - desiredZ;
    const bool blocked = contacts > 0u || (correctionX*correctionX + correctionZ*correctionZ) > 0.000004f;
    if (blocked && (gContactLogCount < 24u || (gResolveCounter % 120u) == 0u)) {
        ++gContactLogCount;
        Q6G_LOGI("Q7.14 CONTACT: desired=(%.3f %.3f) resolved=(%.3f %.3f) correction=(%.3f %.3f) manifoldContacts=%u grounded=%d playerY=%.3f",
                 desiredX, desiredZ, x, z,
                 correctionX, correctionZ, contacts,
                 grounded ? 1 : 0, playerYOffset);
    }
    return true;
}


#include "player/fo3-player-controller.inc"

// Q19.3 exterior collision snapshot. All expensive derived structures are built
// from the prewarmed transformed REFR cache on the serialized asset worker.
// The live controller continues using the previous snapshot until publish.
struct Q1930PreparedCollisionSnapshot {
    CollisionTransformContext context;
    // Only explicit mutation candidates may be exchanged, never legacy tokens.
    bool exchangeReady = false, exchanged = false, groundIndexReady = false;
    bool ownsPolicy=false,policyApplied=false;
    std::unordered_set<std::string> expectedPolicy,candidatePolicyIdentity,policyPayload;
    uint64_t expectedRevision = 0u;
    std::unordered_set<uint32_t> collectedRefs;
    std::unordered_map<uint32_t,Fo3DoorCollisionPose> doorPoses;
    bool playerReady = true, safeSpawnResolved = false;
    bool weldReady = false, shapesReady = false, broadphaseReady = false;
    uint32_t q950QuerySerial = 1u, dynamicQuerySerial = 1u;
    std::unordered_map<uint64_t, std::vector<uint32_t>> dynamicGrid;
    std::vector<uint32_t> dynamicLarge, dynamicStamp;
    bool exterior = true;
    uint32_t cellFormId = 0u;
    size_t inputPlacements = 0u, staticEligible = 0u, dynamicExcluded = 0u;
    size_t bhkMissing = 0u, decodedPlacements = 0u, nonSolidFiltered = 0u;
    bool capped = false;
    std::vector<CollisionTriangle> triangles;
    std::unordered_set<uint32_t> scopeRefs;
    std::unordered_map<uint64_t, CollisionSurfaceSourceQ722> surfaceSources;
    size_t placementCount = 0u;
    size_t collisionShapeCount = 0u;
    size_t triangleCount = 0u;
    std::array<size_t, 5> kindCounts{};
    float floorY = -1.55f;

    std::vector<std::array<int32_t, 3>> weldNeighbours;
    std::vector<HkCoherentShapeQ900> shapes;
    std::unordered_map<uint64_t, size_t> shapeIndex;

    std::vector<Q950CollisionObject> q950Objects;
    std::vector<uint32_t> q950TriangleObject;
    std::unordered_map<uint64_t, Q950GridCell> q950Grid;
    std::vector<uint32_t> q950LargeObjects;
    std::vector<uint32_t> q950LargeLegacy;
    std::vector<uint32_t> q950ObjectStamp;
    std::vector<uint32_t> q950TriangleStamp;

    size_t shapedTriangles = 0u;
    size_t walkableTriangles = 0u;
    size_t authoredWeldTriangles = 0u;
    size_t sharedEdges = 0u;
    size_t q950ShapedTriangles = 0u;
    size_t q950LegacyTriangles = 0u;

    uint64_t assemblyUs = 0u;
    uint64_t shapesUs = 0u;
    uint64_t weldUs = 0u;
    uint64_t broadphaseUs = 0u;
    uint64_t totalUs = 0u;
};

std::mutex gQ1930SnapshotMutex;
std::unordered_map<uint64_t, std::shared_ptr<Q1930PreparedCollisionSnapshot>>
    gQ1930PreparedSnapshots;
uint64_t gQ1930SnapshotSerial = 0u;

float Q1930WalkableThreshold(const CollisionTriangle& tri) {
    return tri.stairsQ714
        ? std::min(EXTERIOR_WALKABLE_NORMAL_Y_Q713,
                   EXTERIOR_STAIRS_NORMAL_Y_Q714)
        : EXTERIOR_WALKABLE_NORMAL_Y_Q713;
}

bool Q1930AssembleCachedAuthored(
        const std::vector<Fo3WorldPlacement>& placements,
        Q1930PreparedCollisionSnapshot& snapshot,
        std::unordered_map<uint32_t,Q1990CachedCollisionPlacement>* privateChunks=nullptr,
        const std::unordered_set<std::string>* privatePolicy=nullptr) {
    auto& chunks=privateChunks?*privateChunks:gQ1990CollisionPlacementCache;
    std::unordered_set<uint32_t> seenRefs;
    snapshot.triangles.reserve(snapshot.exterior ? 140000u : 8192u);
    snapshot.inputPlacements = placements.size();

    for (const Fo3WorldPlacement& placement : placements) {
        if (placement.refFormId == 0u ||
            !seenRefs.insert(placement.refFormId).second) continue;
        if ((privatePolicy?privatePolicy->count(NormalizeFo3CollisionModelPathQ710(placement.modelPath))!=0:
                            !ShouldLoadFo3StaticCollisionModelQ710(placement.modelPath))) {
            ++snapshot.dynamicExcluded;
            continue;
        }
        ++snapshot.staticEligible;
        if (snapshot.exterior && snapshot.placementCount >= MAX_EXTERIOR_COLLISION_PLACEMENTS_Q78A) {
            snapshot.capped = true;
            break;
        }

        const auto cached =
            chunks.find(placement.refFormId);
        if (cached == chunks.end()||cached->second.modelPath!=placement.modelPath) {
            if (!privateChunks && MissingCollisionModel(placement)) {
                ++snapshot.bhkMissing;
                continue;
            }
            Q6G_LOGW("Q19.3 COLLISION SNAPSHOT MISS: ref=%08X model=%s reason=not-prewarmed",
                     placement.refFormId, placement.modelPath.c_str());
            return false;
        }

        Q1990CachedCollisionPlacement& entry = cached->second;
        ++snapshot.decodedPlacements;
        snapshot.nonSolidFiltered += entry.filteredNonSolid;
        if (entry.triangles.empty()) continue;
        if (snapshot.exterior && snapshot.triangles.size() + entry.triangles.size() >
            MAX_EXTERIOR_COLLISION_TRIANGLES_Q78A) {
            snapshot.capped = true;
            break;
        }
        if (!snapshot.exterior && snapshot.placementCount < 8u) {
            Q6G_LOGI("INTERIOR COLLISION MODEL: cell=%08X ref=%08X model=%s shapes=%zu triangles=%zu nonSolidFiltered=%zu packed=%zu convex=%zu box=%zu sphere=%zu capsule=%zu",
                snapshot.cellFormId, placement.refFormId, placement.modelPath.c_str(),
                entry.shapeCount, entry.triangles.size(), entry.filteredNonSolid,
                entry.kindCounts[0], entry.kindCounts[1], entry.kindCounts[2], entry.kindCounts[3], entry.kindCounts[4]);
        }

        snapshot.scopeRefs.insert(placement.refFormId);
        const auto pose = snapshot.doorPoses.find(placement.refFormId);
        if (pose == snapshot.doorPoses.end()) {
            snapshot.triangles.insert(snapshot.triangles.end(),
                                      entry.triangles.begin(), entry.triangles.end());
        } else {
            if (!pose->second.enabled) continue;
            for (const auto& original : entry.triangles) {
                const auto node=pose->second.nodeTransforms.find(original.animationTargetBlock);
                const auto& m=node==pose->second.nodeTransforms.end()?pose->second.transform:node->second;
                auto apply=[&](Vec3 p){return Vec3{m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};};
                CollisionTriangle moved=original;
                if(!BuildTriangle(apply(original.a),apply(original.b),apply(original.c),moved))return false;
                snapshot.triangles.push_back(std::move(moved));
            }
        }
        for (uint64_t surfaceKey : entry.surfaceKeys) {
            snapshot.surfaceSources.emplace(
                surfaceKey,
                CollisionSurfaceSourceQ722{
                    placement.refFormId,
                    placement.editorId,
                    placement.modelPath});
        }
        ++snapshot.placementCount;
        snapshot.collisionShapeCount += entry.shapeCount;
        snapshot.triangleCount += entry.triangles.size();
        for (size_t i = 0u; i < snapshot.kindCounts.size(); ++i)
            snapshot.kindCounts[i] += entry.kindCounts[i];
        if(!privateChunks)entry.lastUse = ++gQ1990CollisionCacheSerial;
    }
    // Completion is separate from surface count: all references may be disabled.
    return true;
}

void Q1930BuildShapes(Q1930PreparedCollisionSnapshot& snapshot) {
    snapshot.shapes.clear();
    snapshot.shapeIndex.clear();
    snapshot.shapeIndex.reserve(snapshot.triangles.size() / 8u + 32u);

    for (size_t triIndex = 0u; triIndex < snapshot.triangles.size(); ++triIndex) {
        const CollisionTriangle& tri = snapshot.triangles[triIndex];
        if (tri.meshKeyQ801 == 0u) continue;
        ++snapshot.shapedTriangles;

        size_t shapeIndex = 0u;
        const auto found = snapshot.shapeIndex.find(tri.meshKeyQ801);
        if (found == snapshot.shapeIndex.end()) {
            shapeIndex = snapshot.shapes.size();
            HkCoherentShapeQ900 shape;
            shape.key = tri.meshKeyQ801;
            shape.minX = tri.minX; shape.maxX = tri.maxX;
            shape.minY = tri.minY; shape.maxY = tri.maxY;
            shape.minZ = tri.minZ; shape.maxZ = tri.maxZ;
            snapshot.shapes.push_back(std::move(shape));
            snapshot.shapeIndex.emplace(tri.meshKeyQ801, shapeIndex);
        } else {
            shapeIndex = found->second;
        }

        HkCoherentShapeQ900& shape = snapshot.shapes[shapeIndex];
        shape.triangles.push_back(triIndex);
        shape.minX = std::min(shape.minX, tri.minX);
        shape.maxX = std::max(shape.maxX, tri.maxX);
        shape.minY = std::min(shape.minY, tri.minY);
        shape.maxY = std::max(shape.maxY, tri.maxY);
        shape.minZ = std::min(shape.minZ, tri.minZ);
        shape.maxZ = std::max(shape.maxZ, tri.maxZ);
        if (std::fabs(tri.normal.y) >= Q1930WalkableThreshold(tri)) {
            ++shape.walkableTriangles;
            ++snapshot.walkableTriangles;
        }
    }
}

void Q1930BuildWeldAdjacency(Q1930PreparedCollisionSnapshot& snapshot) {
    snapshot.weldNeighbours.assign(
        snapshot.triangles.size(), std::array<int32_t,3>{-1,-1,-1});
    struct EdgeOwner { size_t tri = 0u; int edge = 0; };
    std::unordered_map<HkWeldEdgeKeyQ801, EdgeOwner, HkWeldEdgeHashQ801> first;
    first.reserve(snapshot.triangles.size() * 2u);

    for (size_t triIndex = 0u; triIndex < snapshot.triangles.size(); ++triIndex) {
        const CollisionTriangle& tri = snapshot.triangles[triIndex];
        if (tri.weldingInfoQ801 != 0u) ++snapshot.authoredWeldTriangles;
        if (tri.meshKeyQ801 == 0u ||
            tri.vertexAQ801 == 0xffffffffu ||
            tri.vertexBQ801 == 0xffffffffu ||
            tri.vertexCQ801 == 0xffffffffu) continue;

        const std::array<std::pair<uint32_t,uint32_t>,3> edges{{
            {tri.vertexAQ801, tri.vertexBQ801},
            {tri.vertexBQ801, tri.vertexCQ801},
            {tri.vertexCQ801, tri.vertexAQ801}
        }};
        for (int edge = 0; edge < 3; ++edge) {
            uint32_t a = edges[edge].first;
            uint32_t b = edges[edge].second;
            if (a > b) std::swap(a, b);
            const HkWeldEdgeKeyQ801 key{tri.meshKeyQ801, a, b};
            const auto found = first.find(key);
            if (found == first.end()) {
                first.emplace(key, EdgeOwner{triIndex, edge});
            } else {
                const EdgeOwner owner = found->second;
                if (snapshot.weldNeighbours[owner.tri][owner.edge] < 0 &&
                    snapshot.weldNeighbours[triIndex][edge] < 0) {
                    snapshot.weldNeighbours[owner.tri][owner.edge] =
                        static_cast<int32_t>(triIndex);
                    snapshot.weldNeighbours[triIndex][edge] =
                        static_cast<int32_t>(owner.tri);
                    ++snapshot.sharedEdges;
                }
            }
        }
    }
}

void Q1930BuildBroadphase(Q1930PreparedCollisionSnapshot& snapshot) {
    snapshot.q950Objects.clear();
    snapshot.q950TriangleObject.assign(
        snapshot.triangles.size(), 0xffffffffu);
    snapshot.q950Grid.clear();
    snapshot.q950LargeObjects.clear();
    snapshot.q950LargeLegacy.clear();

    std::unordered_map<uint64_t,uint32_t> objectByKey;
    objectByKey.reserve(snapshot.shapes.size() + 32u);

    for (const HkCoherentShapeQ900& shape : snapshot.shapes) {
        if (shape.triangles.empty()) continue;
        uint32_t refFormId = 0u;
        for (size_t triIndex : shape.triangles) {
            if (triIndex >= snapshot.triangles.size()) continue;
            const auto src = snapshot.surfaceSources.find(
                snapshot.triangles[triIndex].surfaceKeyQ714);
            if (src != snapshot.surfaceSources.end() &&
                src->second.refFormId != 0u) {
                refFormId = src->second.refFormId;
                break;
            }
        }
        const uint64_t objectKey = refFormId != 0u
            ? (0x8000000000000000ULL | static_cast<uint64_t>(refFormId))
            : shape.key;

        uint32_t objectIndex = 0u;
        const auto found = objectByKey.find(objectKey);
        if (found == objectByKey.end()) {
            objectIndex = static_cast<uint32_t>(snapshot.q950Objects.size());
            Q950CollisionObject object;
            object.key = objectKey;
            object.refFormId = refFormId;
            object.minX = shape.minX; object.maxX = shape.maxX;
            object.minY = shape.minY; object.maxY = shape.maxY;
            object.minZ = shape.minZ; object.maxZ = shape.maxZ;
            snapshot.q950Objects.push_back(std::move(object));
            objectByKey.emplace(objectKey, objectIndex);
        } else {
            objectIndex = found->second;
        }

        Q950CollisionObject& object = snapshot.q950Objects[objectIndex];
        object.shapeKeys.push_back(shape.key);
        object.minX = std::min(object.minX, shape.minX);
        object.maxX = std::max(object.maxX, shape.maxX);
        object.minY = std::min(object.minY, shape.minY);
        object.maxY = std::max(object.maxY, shape.maxY);
        object.minZ = std::min(object.minZ, shape.minZ);
        object.maxZ = std::max(object.maxZ, shape.maxZ);
        object.walkableTriangles += shape.walkableTriangles;
        for (size_t triIndex : shape.triangles) {
            if (triIndex >= snapshot.triangles.size()) continue;
            object.triangles.push_back(triIndex);
            snapshot.q950TriangleObject[triIndex] = objectIndex;
            ++snapshot.q950ShapedTriangles;
        }
    }

    auto insertObject = [&](uint32_t objectIndex) {
        const Q950CollisionObject& object = snapshot.q950Objects[objectIndex];
        const int minCx = Q950CellCoord(object.minX);
        const int maxCx = Q950CellCoord(object.maxX);
        const int minCz = Q950CellCoord(object.minZ);
        const int maxCz = Q950CellCoord(object.maxZ);
        const int64_t spanX = static_cast<int64_t>(maxCx) - minCx + 1;
        const int64_t spanZ = static_cast<int64_t>(maxCz) - minCz + 1;
        if (spanX <= 0 || spanZ <= 0 ||
            static_cast<uint64_t>(spanX * spanZ) >
                Q950_MAX_GRID_CELLS_PER_ITEM) {
            snapshot.q950LargeObjects.push_back(objectIndex);
            return;
        }
        for (int cx = minCx; cx <= maxCx; ++cx)
            for (int cz = minCz; cz <= maxCz; ++cz)
                snapshot.q950Grid[Q950CellKey(cx,cz)].objects.push_back(
                    objectIndex);
    };
    for (uint32_t i = 0u; i < snapshot.q950Objects.size(); ++i)
        insertObject(i);

    for (uint32_t triIndex = 0u;
         triIndex < snapshot.triangles.size(); ++triIndex) {
        if (snapshot.q950TriangleObject[triIndex] != 0xffffffffu) continue;
        ++snapshot.q950LegacyTriangles;
        const CollisionTriangle& tri = snapshot.triangles[triIndex];
        const int minCx = Q950CellCoord(tri.minX);
        const int maxCx = Q950CellCoord(tri.maxX);
        const int minCz = Q950CellCoord(tri.minZ);
        const int maxCz = Q950CellCoord(tri.maxZ);
        const int64_t spanX = static_cast<int64_t>(maxCx) - minCx + 1;
        const int64_t spanZ = static_cast<int64_t>(maxCz) - minCz + 1;
        if (spanX <= 0 || spanZ <= 0 ||
            static_cast<uint64_t>(spanX * spanZ) >
                Q950_MAX_GRID_CELLS_PER_ITEM) {
            snapshot.q950LargeLegacy.push_back(triIndex);
            continue;
        }
        for (int cx = minCx; cx <= maxCx; ++cx)
            for (int cz = minCz; cz <= maxCz; ++cz)
                snapshot.q950Grid[Q950CellKey(cx,cz)]
                    .legacyTriangles.push_back(triIndex);
    }

    snapshot.q950ObjectStamp.assign(snapshot.q950Objects.size(), 0u);
    snapshot.q950TriangleStamp.assign(snapshot.triangles.size(), 0u);
}

static bool PrepareFo3CollisionSnapshotInternal(
        const std::vector<Fo3WorldPlacement>& placements,
        float centerX, float centerY, float floorZ,
        float sceneForward, float floorY, float unitsPerMetre,
        uint64_t* outToken, bool exterior, uint32_t cellFormId,
        const Fo3CollisionMutationState* mutation = nullptr,
        std::unordered_map<uint32_t,Q1990CachedCollisionPlacement>* privateChunks=nullptr,
        const std::unordered_set<std::string>* privatePolicy=nullptr) {
    if (outToken) *outToken = 0u;
    if (!outToken || (!mutation && placements.empty()) || unitsPerMetre <= 0.0f) return false;

    // Priming and snapshot construction are serialized by Q19.3's scheduler.
    // Guard against a context mismatch rather than rebuilding transformed data.
    const bool sameContext = privateChunks || (gQ1990CollisionCacheContextValid &&
        std::fabs(gQ1990CollisionCacheCenterX - centerX) < 0.01f &&
        std::fabs(gQ1990CollisionCacheCenterY - centerY) < 0.01f &&
        std::fabs(gQ1990CollisionCacheFloorZ - floorZ) < 0.01f &&
        std::fabs(gQ1990CollisionCacheSceneForward - sceneForward) < 0.0001f &&
        std::fabs(gQ1990CollisionCacheFloorY - floorY) < 0.0001f &&
        std::fabs(gQ1990CollisionCacheUnitsPerMetre - unitsPerMetre) < 0.0001f);
    if (!privateChunks && !sameContext) {
        Q6G_LOGW("Q19.3 COLLISION SNAPSHOT FAILED: reason=cache-context-mismatch");
        return false;
    }

    const auto totalStarted = std::chrono::steady_clock::now();
    auto snapshot = std::make_shared<Q1930PreparedCollisionSnapshot>();
    snapshot->context = {centerX,centerY,floorZ,sceneForward,floorY,unitsPerMetre,true};
    snapshot->floorY = floorY;
    snapshot->exterior = exterior;
    snapshot->cellFormId = cellFormId;
    if (mutation) {
        snapshot->doorPoses = mutation->doors;
        snapshot->expectedPolicy=mutation->dynamicOnlyModels;
    }
    if(privatePolicy) {
        snapshot->ownsPolicy=true;
        snapshot->candidatePolicyIdentity=*privatePolicy;
        snapshot->policyPayload=*privatePolicy;
    }

    auto phaseStarted = std::chrono::steady_clock::now();
    const bool assembled = Q1930AssembleCachedAuthored(placements, *snapshot,privateChunks,privatePolicy);
    const bool usable = assembled && (mutation ? !snapshot->capped : !snapshot->triangles.empty());
    if (!exterior) Q6G_LOGI("INTERIOR COLLISION SOURCE: cell=%08X mode=interior policy=all-authored-static-bhk inputPlacements=%zu staticEligible=%zu dynamicExcluded=%zu bhkAttempts=%zu bhkSuccess=%zu bhkMissing=%zu successfulPlacements=%zu triangles=%zu nonSolidFiltered=%zu capped=%d ready=%d",
        cellFormId, snapshot->inputPlacements, snapshot->staticEligible,
        snapshot->dynamicExcluded, snapshot->staticEligible, snapshot->decodedPlacements,
        snapshot->bhkMissing, snapshot->placementCount, snapshot->triangles.size(),
        snapshot->nonSolidFiltered, snapshot->capped ? 1 : 0, usable ? 1 : 0);
    if (snapshot->capped) Q6G_LOGW("COLLISION SAFETY CAP: cell=%08X exterior=%d placements=%zu triangles=%zu", cellFormId, exterior ? 1 : 0, snapshot->placementCount, snapshot->triangles.size());
    if (!usable) return false;
    if (mutation) {
        snapshot->collectedRefs = mutation->collected;
        auto& triangles = snapshot->triangles;
        triangles.erase(std::remove_if(triangles.begin(), triangles.end(),
            [&](const CollisionTriangle& tri) {
                const auto source = snapshot->surfaceSources.find(tri.surfaceKeyQ714);
                return source != snapshot->surfaceSources.end() &&
                       mutation->collected.count(source->second.refFormId);
            }), triangles.end());
        snapshot->triangleCount = triangles.size();
        snapshot->expectedRevision = mutation->revision;
        snapshot->exchangeReady = true;
        snapshot->weldReady = snapshot->shapesReady = snapshot->broadphaseReady = exterior;
        Q225BuildDynamicGrid(triangles, snapshot->dynamicGrid,
                             snapshot->dynamicLarge, snapshot->dynamicStamp);
        snapshot->groundIndexReady=true;
    }
    snapshot->assemblyUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - phaseStarted).count());

    // Preserve the legacy interior response. Exterior manifold structures are
    // prepared only for exterior snapshots; interiors retain triangle queries.
    if (exterior) {
        phaseStarted = std::chrono::steady_clock::now();
        Q1930BuildShapes(*snapshot);
        snapshot->shapesUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - phaseStarted).count());

        phaseStarted = std::chrono::steady_clock::now();
        Q1930BuildWeldAdjacency(*snapshot);
        snapshot->weldUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - phaseStarted).count());

        phaseStarted = std::chrono::steady_clock::now();
        Q1930BuildBroadphase(*snapshot);
        snapshot->broadphaseUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - phaseStarted).count());

    }
    snapshot->totalUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - totalStarted).count());

    uint64_t token = 0u;
    {
        std::lock_guard<std::mutex> lock(gQ1930SnapshotMutex);
        token = ++gQ1930SnapshotSerial;
        gQ1930PreparedSnapshots[token] = snapshot;
    }
    *outToken = token;

    Q6G_LOGI("Q19.3 COLLISION SNAPSHOT PREPARED: token=%llu placements=%zu triangles=%zu shapes=%zu weldEdges=%zu objects=%zu gridCells=%zu assemblyUs=%llu shapesUs=%llu weldUs=%llu broadphaseUs=%llu totalUs=%llu thread=serialized-asset-worker",
             static_cast<unsigned long long>(token),
             snapshot->placementCount, snapshot->triangles.size(),
             snapshot->shapes.size(), snapshot->sharedEdges,
             snapshot->q950Objects.size(), snapshot->q950Grid.size(),
             static_cast<unsigned long long>(snapshot->assemblyUs),
             static_cast<unsigned long long>(snapshot->shapesUs),
             static_cast<unsigned long long>(snapshot->weldUs),
             static_cast<unsigned long long>(snapshot->broadphaseUs),
             static_cast<unsigned long long>(snapshot->totalUs));
    return true;
}

bool PrepareFo3CollisionSnapshotQ1930(
        const std::vector<Fo3WorldPlacement>& placements,
        float centerX, float centerY, float floorZ,
        float sceneForward, float floorY, float unitsPerMetre,
        uint64_t* outToken, bool exterior, uint32_t cellFormId) {
    return PrepareFo3CollisionSnapshotInternal(placements, centerX, centerY, floorZ,
        sceneForward, floorY, unitsPerMetre, outToken, exterior, cellFormId);
}

uint64_t GetFo3CollisionPublicationRevision() { return gCollisionPublicationRevision; }
Fo3CollisionMutationState CaptureFo3CollisionMutationState() {
    return {gCollisionPublicationRevision, gCollectedCollisionRefs, gDoorCollisionPoses,
            Fo3DynamicOnlyCollisionModelsQ710()};
}

bool PrepareFo3CollisionMutationSnapshot(
        const std::vector<Fo3WorldPlacement>& placements,
        float centerX, float centerY, float floorZ,
        float sceneForward, float floorY, float unitsPerMetre,
        const Fo3CollisionMutationState& state,
        uint64_t* outToken, bool exterior, uint32_t cellFormId) {
    if (outToken) *outToken = 0u;
    if (!state.revision || !std::isfinite(centerX) || !std::isfinite(centerY) ||
        !std::isfinite(floorZ) || !std::isfinite(sceneForward) ||
        !std::isfinite(floorY) || !std::isfinite(unitsPerMetre)) return false;
    for (const auto& entry : state.doors) {
        if (!entry.first) return false;
        for (float value : entry.second.transform) if (!std::isfinite(value)) return false;
    }
    return PrepareFo3CollisionSnapshotInternal(placements, centerX, centerY, floorZ,
        sceneForward, floorY, unitsPerMetre, outToken, exterior, cellFormId, &state);
}

bool PrepareFo3ResidentCollisionSnapshot(
        const std::vector<Fo3WorldPlacement>& placements,
        float centerX,float centerY,float floorZ,float sceneForward,float floorY,float unitsPerMetre,
        const Fo3CollisionMutationState& published,const std::atomic<bool>& cancelled,
        uint64_t* outToken,bool exterior,uint32_t cellFormId) {
    if(outToken)*outToken=0;
    if(!outToken||!published.revision||!std::isfinite(centerX)||!std::isfinite(centerY)||
        !std::isfinite(floorZ)||!std::isfinite(sceneForward)||!std::isfinite(floorY)||
        !std::isfinite(unitsPerMetre)||unitsPerMetre<=0||cancelled.load(std::memory_order_acquire))return false;
    for(const auto& door:published.doors) {
        if(!door.first)return false;
        for(float value:door.second.transform)if(!std::isfinite(value))return false;
    }
    std::unordered_set<uint32_t> identities;
    for(const auto& p:placements) {
        if(!p.refFormId||p.modelPath.empty()||!identities.insert(p.refFormId).second||p.scale<=0)return false;
        for(float value:{p.x,p.y,p.z,p.rx,p.ry,p.rz,p.scale})if(!std::isfinite(value))return false;
    }
    const auto policy=BuildFo3CollisionPolicyQ710(placements);
    struct Model {std::vector<Fo3NifCollisionShapeQ6F> shapes;Fo3PackedMetadataMapQ714 metadata;};
    std::unordered_map<std::string,Model> models;
    std::unordered_map<uint32_t,Q1990CachedCollisionPlacement> chunks;
    for(const auto& p:placements) {
        if(cancelled.load(std::memory_order_acquire))return false;
        const auto key=NormalizeFo3CollisionModelPathQ710(p.modelPath);
        if(policy.count(key))continue;
        auto found=models.find(key);
        if(found==models.end()) {
            Model next;
            if(!LoadFo3NifCollisionShapesComplete(p.modelPath,next.shapes)||
               !LoadFo3PackedMetadataQ714(p.modelPath,next.metadata,true))return false;
            found=models.emplace(key,std::move(next)).first;
        }
        Q1990CachedCollisionPlacement chunk;
        if(!BuildFo3CollisionPlacementChunk(p,found->second.shapes,found->second.metadata,
                centerX,centerY,floorZ,sceneForward,floorY,unitsPerMetre,chunk,true))return false;
        chunks.emplace(p.refFormId,std::move(chunk));
    }
    if(cancelled.load(std::memory_order_acquire))return false;
    uint64_t token=0;
    if(!PrepareFo3CollisionSnapshotInternal(placements,centerX,centerY,floorZ,
            sceneForward,floorY,unitsPerMetre,&token,exterior,cellFormId,&published,&chunks,&policy))return false;
    if(cancelled.load(std::memory_order_acquire)){DiscardFo3CollisionSnapshotQ1930(token);return false;}
    *outToken=token;return true;
}

static bool Q1930CanExchangeMutation(const Q1930PreparedCollisionSnapshot& snapshot) {
    return !(!snapshot.exchangeReady || !gPlayerCollisionReady ||
        !snapshot.context.Matches(gLiveCollisionContext) ||
        snapshot.exterior != gExteriorAllBhksQ78A ||
        snapshot.expectedRevision != gCollisionPublicationRevision ||
        snapshot.collectedRefs != gCollectedCollisionRefs ||
        snapshot.doorPoses != gDoorCollisionPoses ||
        (snapshot.ownsPolicy&&snapshot.policyApplied?snapshot.candidatePolicyIdentity:snapshot.expectedPolicy)
            !=Fo3DynamicOnlyCollisionModelsQ710());
}
bool CanExchangeFo3CollisionMutationSnapshot(uint64_t token) {
    std::lock_guard<std::mutex> lock(gQ1930SnapshotMutex);
    const auto found=gQ1930PreparedSnapshots.find(token);
    return found!=gQ1930PreparedSnapshots.end()&&found->second&&Q1930CanExchangeMutation(*found->second);
}

bool ExchangeFo3CollisionMutationSnapshot(uint64_t token) {
    // All live collision readers/writers run on the render thread. The registry
    // lock protects worker token insertion, not concurrent gameplay simulation.
    std::lock_guard<std::mutex> lock(gQ1930SnapshotMutex);
    const auto found = gQ1930PreparedSnapshots.find(token);
    if (found == gQ1930PreparedSnapshots.end() || !found->second) return false;
    auto& snapshot = *found->second;
    if(!Q1930CanExchangeMutation(snapshot))return false;
    if (!snapshot.exchanged) snapshot.safeSpawnResolved = gSafeSpawnResolved;
    using std::swap;
    if(snapshot.ownsPolicy) {
        Fo3DynamicOnlyCollisionModelsQ710().swap(snapshot.policyPayload);
        snapshot.policyApplied=!snapshot.policyApplied;
    }
    gWorldTriangles.swap(snapshot.triangles);
    gCollisionScopeRefs.swap(snapshot.scopeRefs);
    gSurfaceSourcesQ722.swap(snapshot.surfaceSources);
    swap(gPlacementCount, snapshot.placementCount);
    swap(gCollisionShapeCount, snapshot.collisionShapeCount);
    swap(gTriangleCount, snapshot.triangleCount);
    swap(gKindCounts, snapshot.kindCounts);
    swap(gCollisionFloorY, snapshot.floorY);
    swap(gExteriorAllBhksQ78A, snapshot.exterior);
    swap(gPlayerCollisionReady, snapshot.playerReady);
    swap(gSafeSpawnResolved, snapshot.safeSpawnResolved);
    gHkWeldNeighboursQ801.swap(snapshot.weldNeighbours);
    swap(gHkWeldAdjacencyReadyQ801, snapshot.weldReady);
    gHkShapesQ900.swap(snapshot.shapes);
    gHkShapeIndexQ900.swap(snapshot.shapeIndex);
    swap(gHkShapesReadyQ900, snapshot.shapesReady);
    gQ950Objects.swap(snapshot.q950Objects);
    gQ950TriangleObject.swap(snapshot.q950TriangleObject);
    gQ950Grid.swap(snapshot.q950Grid);
    gQ950LargeObjects.swap(snapshot.q950LargeObjects);
    gQ950LargeLegacy.swap(snapshot.q950LargeLegacy);
    gQ950ObjectStamp.swap(snapshot.q950ObjectStamp);
    gQ950TriangleStamp.swap(snapshot.q950TriangleStamp);
    swap(gQ950QuerySerial, snapshot.q950QuerySerial);
    swap(gQ950Ready, snapshot.broadphaseReady);
    gQ225DynamicGrid.swap(snapshot.dynamicGrid);
    gInteractionLargeTriangles.swap(snapshot.dynamicLarge);
    gQ225DynamicStamp.swap(snapshot.dynamicStamp);
    swap(gQ225DynamicSerial, snapshot.dynamicQuerySerial);
    // Pointer sentinels refer to the *new* live vectors; stale manifold triangle
    // indices are invalid on both forward exchange and rollback.
    gHkWeldTriangleCountQ801 = gHkShapeTriangleCountQ900 = gQ950TriangleCount = gWorldTriangles.size();
    gHkWeldTriangleDataQ801 = gHkShapeTriangleDataQ900 = gQ950Data =
        gWorldTriangles.empty() ? nullptr : gWorldTriangles.data();
    gHkManifoldQ800.clear();
    gHkManifoldValidQ800 = false;
    ++gPipLocalMapRevision;
    const bool outgoingIndexReady=gQ226GroundIndexRevision==gCollisionPublicationRevision;
    AdvanceFo3CollisionPublicationRevision();
    gQ226GroundIndexRevision=snapshot.groundIndexReady?gCollisionPublicationRevision:0;
    snapshot.groundIndexReady=outgoingIndexReady;
    snapshot.expectedRevision = gCollisionPublicationRevision;
    snapshot.exchanged = true;
    return true;
}

bool PublishFo3CollisionSnapshotQ1930(uint64_t token, uint64_t* outSwapUs) {
    if (outSwapUs) *outSwapUs = 0u;
    std::shared_ptr<Q1930PreparedCollisionSnapshot> snapshot;
    {
        std::lock_guard<std::mutex> lock(gQ1930SnapshotMutex);
        const auto found = gQ1930PreparedSnapshots.find(token);
        if (found == gQ1930PreparedSnapshots.end() ||
            (found->second && found->second->exchangeReady)) return false;
        snapshot = std::move(found->second);
        gQ1930PreparedSnapshots.erase(found);
    }
    if (!snapshot || snapshot->triangles.empty()) return false;

    const auto started = std::chrono::steady_clock::now();

    // Rolling windows retain the live authored pose, including an endpoint
    // whose visual animation has already settled and will not sample again.
    const bool retainPoses=snapshot->cellFormId==0u&&gLiveCollisionContext.Matches(snapshot->context);
    auto livePoses=retainPoses?std::move(gDoorCollisionPoses):std::unordered_map<uint32_t,Fo3DoorCollisionPose>{};

    // Debug collision GL is disabled in normal Quest builds. If enabled later,
    // rebuild its visual overlay separately; locomotion data below is complete.
    gWorldTriangles = std::move(snapshot->triangles);
    gCollisionScopeRefs=std::move(snapshot->scopeRefs);
    gLiveCollisionContext = snapshot->context;
    gDoorCollisionPoses.clear();
    AdvanceFo3CollisionPublicationRevision();
    ++gPipLocalMapRevision;
    gSurfaceSourcesQ722 = std::move(snapshot->surfaceSources);
    gPlacementCount = snapshot->placementCount;
    gCollisionShapeCount = snapshot->collisionShapeCount;
    gTriangleCount = snapshot->triangleCount;
    gKindCounts = snapshot->kindCounts;
    gCollisionFloorY = snapshot->floorY;
    gExteriorAllBhksQ78A = snapshot->exterior;
    gPlayerCollisionReady = true;

    gHkWeldNeighboursQ801 = std::move(snapshot->weldNeighbours);
    gHkWeldAdjacencyReadyQ801 = snapshot->exterior;
    gHkWeldTriangleCountQ801 = gWorldTriangles.size();
    gHkWeldTriangleDataQ801 =
        gWorldTriangles.empty() ? nullptr : gWorldTriangles.data();

    gHkShapesQ900 = std::move(snapshot->shapes);
    gHkShapeIndexQ900 = std::move(snapshot->shapeIndex);
    gHkShapesReadyQ900 = snapshot->exterior;
    gHkShapeTriangleCountQ900 = gWorldTriangles.size();
    gHkShapeTriangleDataQ900 =
        gWorldTriangles.empty() ? nullptr : gWorldTriangles.data();

    gQ950Objects = std::move(snapshot->q950Objects);
    gQ950TriangleObject = std::move(snapshot->q950TriangleObject);
    gQ950Grid = std::move(snapshot->q950Grid);
    gQ950LargeObjects = std::move(snapshot->q950LargeObjects);
    gQ950LargeLegacy = std::move(snapshot->q950LargeLegacy);
    gQ950ObjectStamp = std::move(snapshot->q950ObjectStamp);
    gQ950TriangleStamp = std::move(snapshot->q950TriangleStamp);
    gQ950QuerySerial = 1u;
    gQ950Data = gWorldTriangles.empty() ? nullptr : gWorldTriangles.data();
    gQ950TriangleCount = gWorldTriangles.size();
    gQ950Ready = snapshot->exterior;
    Q225RebuildDynamicGrid();
    SetFo3CollectedCollisionRefs(gCollectedCollisionRefs);
    for(const auto& entry:livePoses)
        if(!SetFo3ScriptCollisionPose(entry.first,entry.second))
            gDoorCollisionPoses[entry.first]=entry.second; // Retain settled poses even after far-cache eviction.


    if (snapshot->cellFormId != 0u) {
        gSafeSpawnResolved = false;
        gContactLogCount = 0u;
        gResolveCounter = 0u;
        if (!snapshot->exterior) Q6G_LOGI("INTERIOR COLLISION READY: cell=%08X inputPlacements=%zu staticEligible=%zu dynamicExcluded=%zu bhkAttempts=%zu bhkSuccess=%zu bhkMissing=%zu successfulPlacements=%zu triangles=%zu nonSolidFiltered=%zu capped=%d ready=%d",
            snapshot->cellFormId, snapshot->inputPlacements, snapshot->staticEligible,
            snapshot->dynamicExcluded, snapshot->staticEligible, snapshot->decodedPlacements,
            snapshot->bhkMissing, snapshot->placementCount, gWorldTriangles.size(),
            snapshot->nonSolidFiltered, snapshot->capped ? 1 : 0, IsFo3PlayerCollisionReadyQ6G() ? 1 : 0);
    }
    // A rolling exterior snapshot is not a teleport. Preserve the player's
    // already-resolved standing state, but discard contact manifold indices that
    // referred to the previous triangle vector.
    gHkManifoldValidQ800 = false;

    const uint64_t swapUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started).count());
    if (outSwapUs) *outSwapUs = swapUs;

    Q6G_LOGI("Q19.3 COLLISION SNAPSHOT PUBLISHED: token=%llu triangles=%zu shapes=%zu objects=%zu gridCells=%zu swapUs=%llu derivedReadyAtPublish=1 lazyRebuild=0",
             static_cast<unsigned long long>(token),
             gWorldTriangles.size(), gHkShapesQ900.size(),
             gQ950Objects.size(), gQ950Grid.size(),
             static_cast<unsigned long long>(swapUs));
    return true;
}

void DiscardFo3CollisionSnapshotQ1930(uint64_t token) {
    if (token == 0u) return;
    std::lock_guard<std::mutex> lock(gQ1930SnapshotMutex);
    gQ1930PreparedSnapshots.erase(token);
}

void InvalidateDerivedCollisionCachesQ17() {
    InvalidateAnimatedReferenceIndex();
    gHkWeldAdjacencyReadyQ801 = false;
    gHkShapesReadyQ900 = false;
    gQ950Ready = false;
}

void SetFo3CollectedCollisionRefs(const std::unordered_set<uint32_t>& refs) {
    const bool changed = refs != gCollectedCollisionRefs;
    if (changed) {
        const bool indexReady=gQ226GroundIndexRevision==gCollisionPublicationRevision;
        AdvanceFo3CollisionPublicationRevision();
        // Updating collection policy alone leaves all triangle indices intact.
        // If triangles are removed below we rebuild the grid before returning.
        if(indexReady)gQ226GroundIndexRevision=gCollisionPublicationRevision;
    }
    gCollectedCollisionRefs=refs;
    if (refs.empty()) return;
    const auto before=gWorldTriangles.size();
    gWorldTriangles.erase(std::remove_if(gWorldTriangles.begin(),gWorldTriangles.end(),
        [&](const CollisionTriangle& tri) {
            const auto source=gSurfaceSourcesQ722.find(tri.surfaceKeyQ714);
            return source!=gSurfaceSourcesQ722.end() && refs.count(source->second.refFormId);
        }),gWorldTriangles.end());
    if (before==gWorldTriangles.size()) return;
    if (!changed) AdvanceFo3CollisionPublicationRevision();
    ++gPipLocalMapRevision;
    gTriangleCount=gWorldTriangles.size();
    InvalidateDerivedCollisionCachesQ17();
    gHkManifoldValidQ800=false;
    Q225RebuildDynamicGrid();
}

bool SetFo3DoorCollisionTransformQ2400(uint32_t refFormId,const float transform[16],bool enabled) {
    Fo3DoorCollisionPose pose;
    pose.enabled=enabled;
    if(transform)std::copy_n(transform,16,pose.transform.begin());
    return SetFo3ScriptCollisionPose(refFormId,pose);
}

#include "fo3-animated-collision.inc"

std::vector<uint32_t> GetFo3ScriptCollisionTargets(uint32_t reference) {
    std::vector<uint32_t> targets;
    const auto cached=gQ1990CollisionPlacementCache.find(reference);
    if(cached!=gQ1990CollisionPlacementCache.end())for(const auto& t:cached->second.triangles)
        if(t.animationTargetBlock!=0xffffffffu&&std::find(targets.begin(),targets.end(),t.animationTargetBlock)==targets.end())targets.push_back(t.animationTargetBlock);
    return targets;
}

bool SetFo3ScriptCollisionPose(uint32_t reference,const Fo3DoorCollisionPose& requested){
    if(!reference||!gPlayerCollisionReady)return false;
    const auto cached=gQ1990CollisionPlacementCache.find(reference);
    if(cached==gQ1990CollisionPlacementCache.end())return false;
    Fo3DoorCollisionPose pose;pose.enabled=requested.enabled;pose.transform=requested.transform;
    for(const auto& triangle:cached->second.triangles){
        const auto target=requested.nodeTransforms.find(triangle.animationTargetBlock);
        if(target!=requested.nodeTransforms.end())pose.nodeTransforms.emplace(*target);
    }
    const auto previous=gDoorCollisionPoses.find(reference);
    if(previous!=gDoorCollisionPoses.end()&&previous->second==pose)return true;
    EnsureAnimatedReferenceIndex();
    if(!gCollisionScopeRefs.count(reference)&&!gAnimatedReferenceTriangles.count(reference)){
        // A visual/NIF can outlive its 3x3 physical window. Keep its pose for
        // re-entry, without appending distant BHKs or invalidating world caches.
        gDoorCollisionPoses[reference]=std::move(pose);
        return true;
    }
    const auto poseStarted=std::chrono::steady_clock::now();
    std::vector<CollisionTriangle> moved;moved.reserve(cached->second.triangles.size());
    for(const auto& original:cached->second.triangles){
        const auto node=pose.nodeTransforms.find(original.animationTargetBlock);
        const auto& m=node==pose.nodeTransforms.end()?pose.transform:node->second;
        auto apply=[&](Vec3 p){return Vec3{m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};};
        CollisionTriangle tri=original;if(!BuildTriangle(apply(original.a),apply(original.b),apply(original.c),tri))return false;moved.push_back(std::move(tri));
    }
    const bool incremental=pose.enabled&&UpdateAnimatedCollisionInPlace(reference,moved);
    gDoorCollisionPoses[reference]=pose;
    if(incremental){
        AdvanceFo3CollisionPublicationRevision(reference);++gPipLocalMapRevision;
        gQ226GroundIndexRevision=gCollisionPublicationRevision;
        static uint64_t refits=0;++refits;
        if(refits<=8||(refits%120)==0)Q6G_LOGI("Q285 ANIMATED COLLISION: ref=%08X referenceTriangles=%zu worldTriangles=%zu incremental=1 poseUs=%lld",
            reference,moved.size(),gWorldTriangles.size(),static_cast<long long>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-poseStarted).count()));
        return true;
    }
    gWorldTriangles.erase(std::remove_if(gWorldTriangles.begin(),gWorldTriangles.end(),[&](const CollisionTriangle& t){const auto src=gSurfaceSourcesQ722.find(t.surfaceKeyQ714);return src!=gSurfaceSourcesQ722.end()&&src->second.refFormId==reference;}),gWorldTriangles.end());
    if(pose.enabled)gWorldTriangles.insert(gWorldTriangles.end(),moved.begin(),moved.end());
    AdvanceFo3CollisionPublicationRevision(reference);++gPipLocalMapRevision;gTriangleCount=gWorldTriangles.size();
    InvalidateDerivedCollisionCachesQ17();gHkManifoldValidQ800=false;Q225RebuildDynamicGrid();return true;
}

bool SetFo3RetainedCollisionEnabled(uint32_t reference,bool enabled){
    // Collisionless NIFs are prepared too. They have no physical pose to change.
    if(gQ1820NegativeCollisionPlacementCache.count(reference))return true;
    const auto existing=gDoorCollisionPoses.find(reference);
    Fo3DoorCollisionPose pose;
    if(existing!=gDoorCollisionPoses.end())pose=existing->second;
    pose.enabled=enabled;
    return SetFo3ScriptCollisionPose(reference,pose);
}

bool TraceFo3WorldSurface(float ox,float oy,float oz,float dx,float dy,float dz,
                         float distance,uint32_t ignoreReference,uint32_t ignoreTarget,Fo3WorldSurfaceHit* out){
    if(!out)return false;*out={};
    if(!gPlayerCollisionReady||gWorldTriangles.empty()||!std::isfinite(distance)||distance<=0)return false;
    for(float value:{ox,oy,oz,dx,dy,dz,ox+dx*distance,oz+dz*distance})if(!std::isfinite(value)||std::fabs(value)>10000000.f)return false;
    if(dx*dx+dy*dy+dz*dz<1e-12f)return false;
    if(gQ225DynamicStamp.size()!=gWorldTriangles.size())Q225RebuildDynamicGrid();
    if(++gQ225DynamicSerial==0){std::fill(gQ225DynamicStamp.begin(),gQ225DynamicStamp.end(),0);gQ225DynamicSerial=1;}
    const fo3interaction::Point origin{ox,oy,oz},direction{dx,dy,dz};
    float nearest=distance;bool found=false;
    auto consider=[&](uint32_t index){
      if(index>=gWorldTriangles.size()||gQ225DynamicStamp[index]==gQ225DynamicSerial)return;
      gQ225DynamicStamp[index]=gQ225DynamicSerial;const auto& tri=gWorldTriangles[index];
      const auto source=gSurfaceSourcesQ722.find(tri.surfaceKeyQ714);
      const uint32_t ref=source==gSurfaceSourcesQ722.end()?0:source->second.refFormId;
      if(ref&&(ref==ignoreReference||ref==ignoreTarget))return;
      float hit=nearest;
      if(!fo3interaction::Surface(origin,direction,{tri.a.x,tri.a.y,tri.a.z},{tri.b.x,tri.b.y,tri.b.z},{tri.c.x,tri.c.y,tri.c.z},hit))return;
      if(!found||hit<nearest||(hit==nearest&&ref<out->reference)){found=true;nearest=hit;*out={ref,hit,{tri.normal.x,tri.normal.y,tri.normal.z}};}
    };
    for(auto index:gInteractionLargeTriangles)consider(index);
    // Walk only ray-crossed XZ buckets, rather than a range-sized rectangle.
    int x=Q225CellCoord(ox),z=Q225CellCoord(oz);
    const int stepX=dx>0?1:dx<0?-1:0,stepZ=dz>0?1:dz<0?-1:0;
    const float infinity=std::numeric_limits<float>::infinity();
    float nextX=stepX?((x+(stepX>0))*Q225_DYNAMIC_GRID_CELL-ox)/dx:infinity;
    float nextZ=stepZ?((z+(stepZ>0))*Q225_DYNAMIC_GRID_CELL-oz)/dz:infinity;
    const float deltaX=stepX?Q225_DYNAMIC_GRID_CELL/std::fabs(dx):infinity,deltaZ=stepZ?Q225_DYNAMIC_GRID_CELL/std::fabs(dz):infinity;
    for(;;){
      const auto cell=gQ225DynamicGrid.find(Q225CellKey(x,z));if(cell!=gQ225DynamicGrid.end())for(auto index:cell->second)consider(index);
      if(std::min(nextX,nextZ)>nearest||(!stepX&&!stepZ))break;
      if(nextX<=nextZ){x+=stepX;nextX+=deltaX;}else{z+=stepZ;nextZ+=deltaZ;}
    }
    return found;
}

bool HasFo3InteractionOccluder(float ox,float oy,float oz,float dx,float dy,float dz,
                              float distance,uint32_t targetRef) {
    if (distance<=0.01f || !gPlayerCollisionReady || gWorldTriangles.empty()) return false;
    const fo3interaction::Point origin{ox,oy,oz},direction{dx,dy,dz};
    const float endX=ox+dx*distance,endZ=oz+dz*distance;
    const float endY=oy+dy*distance;
    const float lowY=std::min(oy,endY)-.001f,highY=std::max(oy,endY)+.001f;
    auto blocked=[&](uint32_t index) {
        if (index>=gWorldTriangles.size()) return false;
        const auto& tri=gWorldTriangles[index];
        if(tri.maxY<lowY||tri.minY>highY)return false;
        const bool hit=fo3interaction::Triangle(origin,direction,{tri.a.x,tri.a.y,tri.a.z},
            {tri.b.x,tri.b.y,tri.b.z},{tri.c.x,tri.c.y,tri.c.z},distance);
        if(hit){
            const auto source=gSurfaceSourcesQ722.find(tri.surfaceKeyQ714);
            if(source!=gSurfaceSourcesQ722.end()&&source->second.refFormId==targetRef)return false;
            static auto nextReport=std::chrono::steady_clock::time_point{};
            const auto now=std::chrono::steady_clock::now();
            if(now>=nextReport){nextReport=now+std::chrono::seconds(2);
                Q6G_LOGI("Q286 INTERACTION OCCLUDED target=%08X blocker=%08X node=%u posed=%d model=%s distance=%.3f",
                    targetRef,source==gSurfaceSourcesQ722.end()?0:source->second.refFormId,
                    tri.animationTargetBlock,source!=gSurfaceSourcesQ722.end()&&gDoorCollisionPoses.count(source->second.refFormId)?1:0,
                    source==gSurfaceSourcesQ722.end()?"<terrain>":source->second.modelPath.c_str(),distance);
            }
        }
        return hit;
    };
    if(fo3interaction::SightCells(ox,oz,endX,endZ,Q225_DYNAMIC_GRID_CELL,[&](int x,int z){
        const auto cell=gQ225DynamicGrid.find(Q225CellKey(x,z));
        if(cell!=gQ225DynamicGrid.end())
            for(auto index:cell->second)if(blocked(index))return true;
        return false;
    }))return true;
    for (auto index:gInteractionLargeTriangles) if (blocked(index)) return true;
    return false;
}

bool ResolveFo3DynamicBoxQ225(
        uint32_t movingRefFormId,
        float currentX, float currentY, float currentZ,
        float desiredX, float desiredY, float desiredZ,
        float halfX, float halfY, float halfZ,
        float axisXx, float axisXy, float axisXz,
        float axisYx, float axisYy, float axisYz,
        float axisZx, float axisZy, float axisZz,
        float broadRadius,
        float* outX, float* outY, float* outZ,
        float* outNormalX, float* outNormalY, float* outNormalZ,
        uint32_t* outContacts,
        uint32_t* outCandidates) {
    if (!outX || !outY || !outZ ||
        !outNormalX || !outNormalY || !outNormalZ ||
        !outContacts || !outCandidates ||
        !(broadRadius > 0.0f) ||
        !gPlayerCollisionReady) {
        return false;
    }

    if (gWorldTriangles.empty()) {
        // The integrator supplies gravity and the desired pose. An empty world
        // resolves that pose without contacts, normals or broadphase candidates.
        *outX = desiredX; *outY = desiredY; *outZ = desiredZ;
        *outNormalX = *outNormalY = *outNormalZ = 0.0f;
        *outContacts = *outCandidates = 0u;
        return true;
    }

    auto dot3 = [](Vec3 a, Vec3 b) {
        return a.x*b.x + a.y*b.y + a.z*b.z;
    };
    auto add3 = [](Vec3 a, Vec3 b) {
        return Vec3{a.x+b.x, a.y+b.y, a.z+b.z};
    };
    auto mul3 = [](Vec3 v, float s) {
        return Vec3{v.x*s, v.y*s, v.z*s};
    };
    auto closestPointTriangle = [&](Vec3 p, const CollisionTriangle& tri) {
        const Vec3 a = tri.a, b = tri.b, c = tri.c;
        const Vec3 ab = Sub(b,a), ac = Sub(c,a), ap = Sub(p,a);
        const float d1 = dot3(ab,ap), d2 = dot3(ac,ap);
        if (d1 <= 0.0f && d2 <= 0.0f) return a;
        const Vec3 bp = Sub(p,b);
        const float d3 = dot3(ab,bp), d4 = dot3(ac,bp);
        if (d3 >= 0.0f && d4 <= d3) return b;
        const float vc = d1*d4 - d3*d2;
        if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f)
            return add3(a,mul3(ab,d1/(d1-d3)));
        const Vec3 cp = Sub(p,c);
        const float d5 = dot3(ab,cp), d6 = dot3(ac,cp);
        if (d6 >= 0.0f && d5 <= d6) return c;
        const float vb = d5*d2 - d1*d6;
        if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f)
            return add3(a,mul3(ac,d2/(d2-d6)));
        const float va = d3*d6 - d5*d4;
        if (va <= 0.0f &&
            (d4-d3) >= 0.0f &&
            (d5-d6) >= 0.0f) {
            const Vec3 bc = Sub(c,b);
            const float w = (d4-d3)/((d4-d3)+(d5-d6));
            return add3(b,mul3(bc,w));
        }
        const float denom = 1.0f/(va+vb+vc);
        const float v = vb*denom;
        const float w = vc*denom;
        return add3(a,add3(mul3(ab,v),mul3(ac,w)));
    };
    auto sourceRef = [&](const CollisionTriangle& tri) {
        const auto found =
            gSurfaceSourcesQ722.find(tri.surfaceKeyQ714);
        return found == gSurfaceSourcesQ722.end()
            ? 0u : found->second.refFormId;
    };

    const Vec3 axisX{axisXx,axisXy,axisXz};
    const Vec3 axisY{axisYx,axisYy,axisYz};
    const Vec3 axisZ{axisZx,axisZy,axisZz};

    const float minX = std::min(currentX,desiredX)-broadRadius;
    const float maxX = std::max(currentX,desiredX)+broadRadius;
    const float minZ = std::min(currentZ,desiredZ)-broadRadius;
    const float maxZ = std::max(currentZ,desiredZ)+broadRadius;
    const int minCx=Q225CellCoord(minX), maxCx=Q225CellCoord(maxX);
    const int minCz=Q225CellCoord(minZ), maxCz=Q225CellCoord(maxZ);

    if (++gQ225DynamicSerial == 0u) {
        std::fill(gQ225DynamicStamp.begin(),
                  gQ225DynamicStamp.end(),0u);
        gQ225DynamicSerial = 1u;
    }

    std::vector<uint32_t> candidates;
    candidates.reserve(192u);
    for(int cx=minCx;cx<=maxCx;++cx){
        for(int cz=minCz;cz<=maxCz;++cz){
            const auto cell =
                gQ225DynamicGrid.find(Q225CellKey(cx,cz));
            if(cell==gQ225DynamicGrid.end()) continue;
            for(uint32_t triIndex:cell->second){
                if(triIndex>=gWorldTriangles.size()) continue;
                if(triIndex<gQ225DynamicStamp.size() &&
                   gQ225DynamicStamp[triIndex]==gQ225DynamicSerial) continue;
                if(triIndex<gQ225DynamicStamp.size())
                    gQ225DynamicStamp[triIndex]=gQ225DynamicSerial;
                candidates.push_back(triIndex);
            }
        }
    }
    *outCandidates=static_cast<uint32_t>(candidates.size());

    Vec3 p{currentX,currentY,currentZ};
    const Vec3 desired{desiredX,desiredY,desiredZ};
    const Vec3 total=Sub(desired,p);
    const float travel=Length(total);
    // Thin dropped weapons must not move farther than their smallest OBB
    // support extent between collision samples. Broad-radius stepping allowed a
    // pistol to skip cleanly through a floor once its fall velocity increased.
    const float thinHalf=std::max(0.004f,std::min({halfX,halfY,halfZ}));
    const float stepLength=std::max(0.006f,std::min(broadRadius*0.25f,thinHalf*0.50f));
    const int steps=std::clamp(
        static_cast<int>(std::ceil(
            travel/std::max(stepLength,0.001f))),1,48);
    const Vec3 perStep=
        mul3(total,1.0f/static_cast<float>(steps));

    Vec3 normalSum{};
    uint32_t contacts=0u;
    constexpr float CONTACT_SKIN=0.0010f;

    for(int step=0;step<steps;++step){
        const Vec3 previous=p;
        p=add3(p,perStep);
        for(int iteration=0;iteration<4;++iteration){
            float deepest=0.0f;
            Vec3 deepestNormal{0.0f,1.0f,0.0f};

            for(uint32_t triIndex:candidates){
                const CollisionTriangle& tri=gWorldTriangles[triIndex];
                if(movingRefFormId!=0u &&
                   sourceRef(tri)==movingRefFormId) continue;

                if(p.x < tri.minX-broadRadius ||
                   p.x > tri.maxX+broadRadius ||
                   p.y < tri.minY-broadRadius ||
                   p.y > tri.maxY+broadRadius ||
                   p.z < tri.minZ-broadRadius ||
                   p.z > tri.maxZ+broadRadius) continue;

                const Vec3 q=closestPointTriangle(p,tri);
                Vec3 separation=Sub(p,q);
                const float distance=Length(separation);
                Vec3 normal=tri.normal;
                // Resolve back toward the side occupied at the beginning of
                // the sweep step. After crossing a plane, current separation
                // points to the wrong side and would push the body through it.
                const Vec3 previousQ=closestPointTriangle(previous,tri);
                const Vec3 previousSeparation=Sub(previous,previousQ);
                const float previousDistance=Length(previousSeparation);
                if(previousDistance>1.0e-6f){
                    normal=mul3(previousSeparation,1.0f/previousDistance);
                } else if(distance>1.0e-6f){
                    normal=mul3(separation,1.0f/distance);
                } else if(dot3(normal,perStep)>0.0f){
                    normal=mul3(normal,-1.0f);
                }

                const float support=
                    std::fabs(dot3(normal,axisX))*halfX+
                    std::fabs(dot3(normal,axisY))*halfY+
                    std::fabs(dot3(normal,axisZ))*halfZ;
                const float effective=std::max(0.004f,support);
                if(distance>=effective) continue;

                const float penetration=
                    effective-distance+CONTACT_SKIN;
                if(penetration>deepest){
                    deepest=penetration;
                    deepestNormal=normal;
                }
            }

            if(deepest<=0.0f) break;
            p=add3(p,mul3(deepestNormal,deepest));
            normalSum=add3(normalSum,deepestNormal);
            ++contacts;
        }
    }

    *outX=p.x; *outY=p.y; *outZ=p.z;
    *outContacts=contacts;
    const float normalLen=Length(normalSum);
    if(normalLen>1.0e-6f){
        *outNormalX=normalSum.x/normalLen;
        *outNormalY=normalSum.y/normalLen;
        *outNormalZ=normalSum.z/normalLen;
    } else {
        *outNormalX=0.0f;
        *outNormalY=0.0f;
        *outNormalZ=0.0f;
    }
    return true;
}

bool IsFo3PlayerCollisionReadyQ6G() {
    return gPlayerCollisionReady;
}

bool SampleFo3ActorGroundQ240(float x, float z, float referenceY, float feetY,
                              float* outGroundY) {
    if (!outGroundY || !std::isfinite(x) || !std::isfinite(z) ||
        !std::isfinite(referenceY) || !gPlayerCollisionReady) return false;

    // The caller supplies the height of the actor's current NAVM layer.
    // Take the top walkable surface within a step of it, including LAND.
    // This keeps a buried road or a lower storey from winning under rubble.
    const float step=gExteriorAllBhksQ78A?EXTERIOR_MAX_STEP_UP_Q78B:MAX_STEP_UP;
    // A continuing slope can rise above its coarse navigation triangle.
    // Extend the upper boundary by at most one step from established footing.
    const float rise=std::isfinite(feetY)?std::clamp(feetY-referenceY,0.f,step):0.f;
    const float middle=referenceY+.5f*rise,reach=step+.5f*rise;
    float support=referenceY;
    bool found=FindGroundWide(x,z,middle,support,nullptr,true,reach);
    float terrainOffset=0;
    if ((gExteriorAllBhksQ78A||!gWorldTriangles.empty())&&
        SampleFo3TerrainGroundQ77(x,z,&terrainOffset)) {
        const float terrain=gCollisionFloorY+terrainOffset;
        if(std::fabs(terrain-middle)<=reach&&(!found||terrain>support)){
            found=true;support=terrain;
        }
    }
    if(found)*outGroundY=support;
    return found;
}

bool SampleFo3PlayerFootstepSurface(float x,float z,float playerYOffset,uint32_t* material) {
    FQ_PERF_SCOPE(PlayerFootstep);
    if(!material||!gPlayerCollisionReady||!std::isfinite(x)||!std::isfinite(z)||
       !std::isfinite(playerYOffset))return false;
    const float feet=gCollisionFloorY+playerYOffset;
    float bestDistance=.08f,ground=feet;
    bool found=false;size_t index=0;
    if(FindGroundWide(x,z,feet,ground,&index) && std::fabs(ground-feet)<=bestDistance) {
        bestDistance=std::fabs(ground-feet);found=true;
        *material=gWorldTriangles[index].havokMaterialQ714;
        if(gWorldTriangles[index].stairsQ714)*material|=64u;
    }
    float offset=0;
    if(SampleFo3TerrainGroundQ77(x,z,&offset) &&
       std::fabs(gCollisionFloorY+offset-feet)<bestDistance) {
        found=SampleFo3TerrainFootstepMaterial(x,z,material);
    }
    return found;
}

void RenderFo3CollisionOverlay(const float* mvp16) {
    if (!SHOW_COLLISION_DEBUG_Q6G) return;
    if (!mvp16 || !gProgram || !gVao || gVertexCount <= 0) return;

    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLint previousProgram = 0;
    GLint previousVao = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVao);

    glDisable(GL_DEPTH_TEST);
    glUseProgram(gProgram);
    glUniformMatrix4fv(gMvpLocation, 1, GL_FALSE, mvp16);
    glBindVertexArray(gVao);
    glLineWidth(2.0f);
    glDrawArrays(GL_LINES, 0, gVertexCount);

    glBindVertexArray(static_cast<GLuint>(previousVao));
    glUseProgram(static_cast<GLuint>(previousProgram));
    if (depthWasEnabled) glEnable(GL_DEPTH_TEST);

    if (!gLoggedVisible) {
        gLoggedVisible = true;
        Q6F_LOGI("Q6F COLLISION VISIBLE: placements=%zu shapes=%zu triangles=%zu authored Fallout collision submitted as cyan both-eye wireframe",
                 gPlacementCount, gCollisionShapeCount, gTriangleCount);
    }
}

void ShutdownFo3CollisionOverlay() {
    AdvanceFo3CollisionPublicationRevision();
    gLiveCollisionContext.valid = false;
    gCollisionScopeRefs.clear();
    gDoorCollisionPoses.clear();
    if (gVbo) glDeleteBuffers(1, &gVbo);
    if (gVao) glDeleteVertexArrays(1, &gVao);
    if (gProgram) glDeleteProgram(gProgram);
    gVbo = 0;
    gVao = 0;
    gProgram = 0;
    gMvpLocation = -1;
    gVertexCount = 0;
    gPlacementCount = 0;
    gCollisionShapeCount = 0;
    gTriangleCount = 0;
    gKindCounts.fill(0u);
    gLoggedVisible = false;
    gWorldTriangles.clear();
    ++gPipLocalMapRevision;
    gSurfaceSourcesQ722.clear();
    gQ225DynamicGrid.clear();
    gQ225DynamicStamp.clear();
    gInteractionLargeTriangles.clear();
    gQ226GroundIndexRevision = 0u;
    gPlayerCollisionReady = false;
    gSafeSpawnResolved = false;
    gExteriorAllBhksQ78A = false;
    gResolveCounter = 0;
    gContactLogCount = 0;
    gTerrainGroundLogCountQ77 = 0;
    gStepUpLogCountQ78B = 0;
    gManifoldLogCountQ714 = 0;
}

// Pip-Boy consumes a read-only raster of the published collision world. This
// does not change collision, streaming or rendering policy.
#include "pipboy/fo3-local-map-build.h"
std::shared_ptr<const fo3pipdata::LocalMap>
fo3pipdata::CaptureLocalMap(uint32_t cell, uint64_t generation, float headY) {
  auto m = std::make_shared<LocalMap>();
  m->cell = cell;
  m->generation = generation;
  if (gWorldTriangles.empty())
    return m;
  float minX = INFINITY, minZ = INFINITY, maxX = -INFINITY, maxZ = -INFINITY;
  for (const auto &t : gWorldTriangles) {
    if (t.minY > headY)
      continue;
    minX = std::min(minX, t.minX);
    minZ = std::min(minZ, t.minZ);
    maxX = std::max(maxX, t.maxX);
    maxZ = std::max(maxZ, t.maxZ);
  }
  if (!std::isfinite(minX) || maxX <= minX || maxZ <= minZ)
    return m;
  m->minX = minX;
  m->maxX = maxX;
  m->minY = -maxZ;
  m->maxY = -minZ;
  constexpr int N = 256;
  std::vector<float> heights(N * N, -INFINITY);
  auto project = [&](const Vec3 &v) {
    return fo3pipdata::Point{(v.x - minX) / (maxX - minX) * (N - 1),
                             (v.z - minZ) / (maxZ - minZ) * (N - 1)};
  };
  auto edge = [](Point a, Point b, float x, float y) {
    return (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x);
  };
  for (const auto &t : gWorldTriangles) {
    if (t.minY > headY)
      continue;
    auto a = project(t.a), b = project(t.b), c = project(t.c);
    float area = edge(a, b, c.x, c.y);
    if (std::fabs(area) < .001f)
      continue;
    int x0 = std::clamp(int(std::floor(std::min({a.x, b.x, c.x}))), 0, N - 1),
        x1 = std::clamp(int(std::ceil(std::max({a.x, b.x, c.x}))), 0, N - 1);
    int y0 = std::clamp(int(std::floor(std::min({a.y, b.y, c.y}))), 0, N - 1),
        y1 = std::clamp(int(std::ceil(std::max({a.y, b.y, c.y}))), 0, N - 1);
    for (int y = y0; y <= y1; ++y)
      for (int x = x0; x <= x1; ++x) {
        float wa = edge(b, c, x + .5f, y + .5f) / area,
              wb = edge(c, a, x + .5f, y + .5f) / area, wc = 1 - wa - wb;
        if (wa >= 0 && wb >= 0 && wc >= 0) {
          float h = wa * t.a.y + wb * t.b.y + wc * t.c.y;
          if (h <= headY)
            heights[y * N + x] = std::max(heights[y * N + x], h);
        }
      }
  }
  m->rgba.resize(N * N * 4);
  for (int y = 0; y < N; ++y)
    for (int x = 0; x < N; ++x) {
      int i = y * N + x;
      bool valid = std::isfinite(heights[i]);
      float gradient = 0;
      if (valid) {
        for (auto j :
             {y * N + std::max(0, x - 1), y * N + std::min(N - 1, x + 1),
              std::max(0, y - 1) * N + x, std::min(N - 1, y + 1) * N + x})
          gradient = std::max(gradient, std::isfinite(heights[j])
                                            ? std::fabs(heights[i] - heights[j])
                                            : 1.f);
      }
      uint8_t v =
          valid ? uint8_t(std::clamp(45.f + gradient * 180, 45.f, 255.f)) : 0;
      m->rgba[4 * i] = m->rgba[4 * i + 1] = m->rgba[4 * i + 2] = v;
      m->rgba[4 * i + 3] = 255;
    }
  return m;
}

uint64_t fo3pipdata::LocalMapGeometryRevision() { return gPipLocalMapRevision; }

void SynchronizeFo3RigidWorld(float x,float z) {
    FQ_PERF_SCOPE(CollisionSync);
    static std::unordered_set<uint32_t> published;
    auto& world=fo3rigid::Live();
    if(gRigidFullDirty||!gRigidDirtyRefs.empty()) {
        FQ_PERF_SCOPE(StaticSceneSync);
        std::unordered_map<uint32_t,std::vector<fo3rigid::Triangle>> chunks;
        auto append=[](auto& chunk,const CollisionTriangle& t){
            chunk.push_back({{t.a.x,t.a.y,t.a.z},{t.b.x,t.b.y,t.b.z},{t.c.x,t.c.y,t.c.z}});
        };
        if(gRigidFullDirty){
            uint64_t surface=0;
            std::vector<fo3rigid::Triangle>* chunk=nullptr;
            bool first=true;
            for(const auto& t:gWorldTriangles){
                if(first||surface!=t.surfaceKeyQ714){
                    first=false;surface=t.surfaceKeyQ714;
                    const auto source=gSurfaceSourcesQ722.find(surface);
                    const uint32_t ref=source==gSurfaceSourcesQ722.end()?0:source->second.refFormId;
                    chunk=world.Has(ref)?nullptr:&chunks[ref];
                }
                if(chunk)append(*chunk,t);
            }
        }else{
            EnsureAnimatedReferenceIndex();
            for(uint32_t ref:gRigidDirtyRefs){
                if(world.Has(ref))continue;
                const auto entry=gAnimatedReferenceTriangles.find(ref);
                if(entry==gAnimatedReferenceTriangles.end()||entry->second.empty())continue;
                auto& chunk=chunks[ref];chunk.reserve(entry->second.size());
                for(uint32_t index:entry->second)append(chunk,gWorldTriangles[index]);
            }
        }
        if(gRigidFullDirty){
            for(auto it=published.begin();it!=published.end();){
                if(chunks.count(*it)){++it;continue;}
                world.RemoveStatic(*it);it=published.erase(it);
            }
        }else{
            for(auto ref:gRigidDirtyRefs)if(!chunks.count(ref)){
                world.RemoveStatic(ref);published.erase(ref);
            }
        }
        for(const auto& c:chunks){world.Static(c.first,c.second);published.insert(c.first);}
        gRigidFullDirty=false;gRigidDirtyRefs.clear();
    }
    FQ_PERF_SCOPE(TerrainSync);
    SynchronizeFo3TerrainPhysics(x,z);
}

void SetFo3PlayerScale(float scale){
 if(!std::isfinite(scale)||scale<.1f||scale>10||scale==gPlayerCollisionScale)return;
 PLAYER_HEIGHT*=scale/gPlayerCollisionScale;PLAYER_RADIUS=PLAYER_BASE_RADIUS*scale;gPlayerCollisionScale=scale;
}
float SetFo3PlayerStanceHeight(float x,float z,float feetOffset,float height){
 FQ_PERF_SCOPE(PlayerClearance);
 if(!std::isfinite(height))return PLAYER_HEIGHT;
 height=fo3vrheight::CapsuleHeight(height,CollisionRadiusQ712(),gPlayerCollisionScale);
 if(height>PLAYER_HEIGHT+.001f){SynchronizeFo3RigidWorld(x,z);if(!fo3rigid::Live().CanExpandCapsule({x,gCollisionFloorY+feetOffset,z},CollisionRadiusQ712(),PLAYER_HEIGHT,height))return PLAYER_HEIGHT;}
 PLAYER_HEIGHT=height;return PLAYER_HEIGHT;
}

namespace {
float gFallVelocity=0;
bool gFallGrounded=true;
}
void ResetFo3PlayerGravity(){gFallVelocity=0;gFallGrounded=true;}
bool IsFo3PlayerGrounded(){return gPlayerCollisionReady&&gSafeSpawnResolved&&gFallGrounded;}
float GetFo3PlayerCollisionRadius(){return CollisionRadiusQ712();}
bool ResolveFo3PlayerMotionWithGravity(float currentX,float currentZ,float desiredX,float desiredZ,
    float currentY,float seconds,float* outX,float* outZ,float* outY) {
    if(!outX||!outZ||!outY)return false;
    if(!gPlayerCollisionReady){*outX=currentX;*outZ=currentZ;*outY=currentY;return true;}
    const bool arrival=!gSafeSpawnResolved;
    float planarY=currentY;
    if(!ResolveFo3PlayerMotionQ6G(currentX,currentZ,desiredX,desiredZ,currentY,outX,outZ,&planarY))return false;
    SynchronizeFo3RigidWorld(*outX,*outZ);
    if(arrival||!gSafeSpawnResolved){gFallVelocity=0;gFallGrounded=true;*outY=planarY;return true;}
    const float initialFeet=gCollisionFloorY+currentY;
    if(*outX!=currentX||*outZ!=currentZ){
        // The controller already clipped travel against fixed geometry. Dynamic
        // props own their current shape and can receive momentum from a step.
        FQ_PERF_SCOPE(PlayerSweep);
        fo3rigid::V stop,normal;
        if(fo3rigid::Live().SweepCapsule({currentX,initialFeet,currentZ},{*outX,initialFeet,*outZ},
                CollisionRadiusQ712(),PLAYER_HEIGHT,stop,normal,-1.f,seconds,true,true)){
            *outX=stop[0];*outZ=stop[2];
        }
    }
    float feet=initialFeet;
    // Only an already grounded character can step up; never snap down a ledge.
    if(gFallGrounded&&planarY>currentY&&planarY-currentY<=StepHeightQ78B()+.01f)feet=gCollisionFloorY+planarY;
    float remaining=std::clamp(seconds,0.f,.064f);
    auto& world=fo3rigid::Live();
    const float radius=CollisionRadiusQ712(),minimumNormal=.45f;
    const float moved=std::hypot(*outX-currentX,*outZ-currentZ);
    // A supported capsule follows a walkable downhill slope rather than
    // becoming airborne whenever descent exceeds the numerical contact skin.
    const float slope=std::sqrt(1-minimumNormal*minimumNormal)/minimumNormal;
    const float adhesion=std::min(StepHeightQ78B(),.012f+moved*slope);
    const float stepCeiling=initialFeet+StepHeightQ78B()+PLAYER_SKIN;
    FQ_PERF_SCOPE(PlayerGravity);
    float clearanceFeet=initialFeet;
    while(remaining>1e-6f){const float dt=std::min(remaining,1.f/120.f);remaining-=dt;
        gFallVelocity-=9.80665f*dt;
        fo3rigid::V resolved,normal;
        const float target=feet+gFallVelocity*dt;
        const bool supported=gFallGrounded;
        const float previousFeet=feet;
        const float probeTarget=supported?std::min(target,feet-adhesion):target;
        // Search with the capsule's bottom sphere from above the step envelope.
        // A full-height raised cast overlaps low ceilings; a cast starting at
        // the feet can start inside the next sloped facet and select its bottom
        // or an adjacent edge instead. Upper-body clearance is checked below.
        const float from=supported?stepCeiling:feet+.002f;
        const bool hit=world.SweepCapsule({*outX,from,*outZ},{*outX,probeTarget,*outZ},radius,
            supported?2*radius:PLAYER_HEIGHT,resolved,normal,minimumNormal,0,false,true);
        if(hit&&normal[1]>minimumNormal&&(!supported||resolved[1]<=stepCeiling)){
            CapsuleHitQ910 ceiling;
            if(supported&&resolved[1]>clearanceFeet+PLAYER_SKIN&&(!world.CanExpandCapsule({*outX,clearanceFeet,*outZ},radius,PLAYER_HEIGHT,
                    PLAYER_HEIGHT+std::max(0.f,resolved[1]-clearanceFeet))||
                    UpperBlockedQ950(*outX,*outZ,resolved[1],0,0,ceiling))){
                // The new support is real but cannot accommodate the body.
                // Stop the horizontal move instead of proceeding underneath it.
                *outX=currentX;*outZ=currentZ;feet=initialFeet;gFallVelocity=0;gFallGrounded=true;break;
            }
            clearanceFeet=std::max(clearanceFeet,resolved[1]);
            feet=resolved[1];gFallVelocity=0;gFallGrounded=true;
        }else {feet=target;gFallGrounded=false;}
        // The exact LAND surface is also a conservative recovery for an
        // initial overlap or a cell arriving under an airborne capsule.
        float terrain=0;if(SampleFo3TerrainGroundQ77(*outX,*outZ,&terrain)&&feet<gCollisionFloorY+terrain){feet=gCollisionFloorY+terrain;gFallVelocity=0;gFallGrounded=true;}
        // The world and horizontal position are fixed throughout this loop.
        // Once the support cast returns the same feet, later supported casts
        // use the identical adhesion interval and zero initial velocity.
        if(supported&&hit&&normal[1]>minimumNormal&&resolved[1]==previousFeet&&feet==previousFeet&&gFallVelocity==0)break;
    }
    *outY=feet-gCollisionFloorY;return true;
}
