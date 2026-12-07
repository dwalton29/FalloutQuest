// Q19 - persistent exterior CELL streaming.
// Included by fo3-runtime.cpp inside its anonymous namespace after the legacy
// Q18 whole-window pipeline. Q20.10 routes every exterior worldspace through
// this CELL-specific path; native Wasteland Level4 LOD remains separately gated.

enum class Q1900CellStageQ19 : uint8_t {
    Ready = 0,
    Requested,
    Worker,
    Uploading,
    Failed,
};

struct Q1900TextureRequestQ19 {
    std::string path;
    std::string label;
    std::array<uint8_t, 4> fallback{};
};

struct Q1960TextureUploadQ19 {
    bool active = false;
    GLuint id = 0u;
    std::string cacheKey;
    std::string path;
    std::string label;
    Fo3RgbaTexture texture;
    bool real = false;
    size_t nextRow = 0u;
    size_t chunks = 0u;
    uint64_t totalUs = 0u;
    uint64_t maxStepUs = 0u;
};

struct Q1960ShapeUploadQ19 {
    bool active = false;
    GpuObject gpu;
    std::vector<float> vertices;
    size_t nextByte = 0u;
    size_t chunks = 0u;
    uint64_t totalUs = 0u;
    uint64_t maxStepUs = 0u;
};

struct Q1900CellWorkerTaskQ19 {
    fo3scene::PublicationStamp publication;
    std::shared_ptr<const fo3world::ReferenceStateSnapshot> referenceState;
    uint64_t contextSerial = 0u;
    uint32_t worldspace = 0u;
    uint32_t persistentCell = 0u;
    int32_t gridX = 0;
    int32_t gridY = 0;
    float originX = 0.0f;
    float originY = 0.0f;
    float originZ = 0.0f;
    bool needVisual = false;
    bool primeCollision = false;
    bool placementsProvided = false;
    std::unordered_set<uint32_t> replacementRefs;

    std::vector<Fo3WorldPlacement> placements;
    std::vector<CpuObject> cpu;
    std::vector<Q1900TextureRequestQ19> textures;

    size_t skipped = 0u;
    size_t unsupported = 0u;
    size_t collisionPrimedRefs = 0u;
    size_t collisionTriangles = 0u;
    uint64_t metadataUs = 0u;
    uint64_t cpuUs = 0u;
    uint64_t textureUs = 0u;
    uint64_t collisionUs = 0u;
    uint64_t maxCollisionItemUs = 0u;
    bool success = false;
    std::atomic<bool> ready{false};
};

struct Q1900CellStateQ19 {
    fo3scene::PublicationStamp publication;
    int32_t gridX = 0;
    int32_t gridY = 0;
    Q1900CellStageQ19 stage = Q1900CellStageQ19::Requested;
    bool visualReady = false;
    std::unordered_set<uint32_t> replacementRefs;
    bool metadataReady = false;
    bool collisionPrimed = false;
    bool wanted = false;
    bool prefetched = false;
    uint64_t lastWantedTick = 0u;
    std::chrono::steady_clock::time_point requestedAt{};

    std::vector<Fo3WorldPlacement> placements;
    std::vector<CpuObject> cpu;
    std::vector<Q1900TextureRequestQ19> textures;
    std::vector<GpuObject> stagedGpu;
    size_t textureCursor = 0u;
    size_t gpuCursor = 0u;
    size_t skipped = 0u;
    size_t unsupported = 0u;
    uint64_t workerUs = 0u;
    uint64_t gpuUs = 0u;
    uint64_t maxTextureGpuUs = 0u;
    uint64_t maxShapeGpuUs = 0u;
    Q1960TextureUploadQ19 q1960TextureUpload;
    Q1960ShapeUploadQ19 q1960ShapeUpload;
};

constexpr size_t Q2012_CELL_WORKER_SLOTS = 3u;

struct Q1930CollisionSnapshotTaskQ19 {
    fo3scene::PublicationStamp publication;
    uint64_t contextSerial = 0u;
    int32_t centreX = 0;
    int32_t centreY = 0;
    std::vector<Fo3WorldPlacement> placements;
    float originX = 0.0f;
    float originY = 0.0f;
    float originZ = 0.0f;
    uint64_t snapshotToken = 0u;
    uint64_t prepareUs = 0u;
    bool success = false;
    std::atomic<bool> ready{false};
};
// One owner for the live CELL pipeline. Mutated on the render thread; detached
// workers publish only into their captured task payloads through ready atomics.
struct Fo3WorldStreamingState {
    fo3scene::PublicationStamp publication;
    std::unordered_map<uint64_t, Q1900CellStateQ19> cells;
    std::array<std::shared_ptr<Q1900CellWorkerTaskQ19>, Q2012_CELL_WORKER_SLOTS> workers;
    std::shared_ptr<Q1930CollisionSnapshotTaskQ19> collisionTask;
    uint64_t contextSerial = 0u;
    uint64_t tick = 0u;
    bool contextReady = false;
    uint32_t worldspace = 0u;
    uint32_t persistentCell = 0u;
    std::deque<GpuObject> deferredGpuDeletes;
    float originX = 0.0f;
    float originY = 0.0f;
    float originZ = 0.0f;
    uint64_t collisionDamageRevision = 0;
    bool collisionCentreValid = false;
    int32_t collisionCentreX = 0;
    int32_t collisionCentreY = 0;
    bool terrainCentreValid = false;
    int32_t terrainCentreX = 0;
    int32_t terrainCentreY = 0;
    int32_t lastActualX = INT32_MIN;
    int32_t lastActualY = INT32_MIN;
    fo3world::ResidencyPlanner residency;
    uint64_t prefetchHeartbeat = 0u;
};
Fo3WorldStreamingState gWorldStreaming;

bool Q1900AnyCellWorkerQ19() {
    for (const auto& worker : gWorldStreaming.workers)
        if (worker) return true;
    return false;
}

size_t Q1900ActiveCellWorkersQ19() {
    size_t active = 0u;
    for (const auto& worker : gWorldStreaming.workers)
        if (worker) ++active;
    return active;
}

bool Q1900CellWorkerOwnsQ19(uint64_t key) {
    for (const auto& worker : gWorldStreaming.workers) {
        if (!worker) continue;
        const uint64_t workerKey =
            (static_cast<uint64_t>(static_cast<uint32_t>(worker->gridX)) << 32u) |
            static_cast<uint32_t>(worker->gridY);
        if (workerKey == key) return true;
    }
    return false;
}

// Defined later in fo3-runtime.cpp after the Level4 worker type is complete.
bool Q1970AnyLodWorkerQ19();


constexpr int Q1900_RESIDENT_RADIUS_Q19 = fo3world::ResidentRadius;
constexpr int Q2013_WARM_RADIUS_Q19 = fo3world::WarmRadius;
constexpr int Q1900_CACHE_RADIUS_Q19 = fo3world::CacheRadius;
// Begin the next strip before the final quarter of the current CELL. 1792
// leaves a 512-unit neutral band around centre, avoiding an arbitrary direction
// choice while giving the asset worker substantially more lead time.
constexpr float Q1900_PREFETCH_EDGE_UNITS_Q19 = 1792.0f;
constexpr float Q2012_PREFETCH_MOTION_EPSILON = 0.35f;
constexpr uint64_t Q1900_GPU_BUDGET_US_Q19 = 2200u;
// Q20.11: the previous 256 KiB cap was reached well before the 2.2 ms time
// budget on Quest 3, stretching dense CELL publication over many frames.
// Keep the time cap unchanged, but allow more bytes when the CELL is close.
constexpr size_t Q1960_GPU_BYTES_PER_FRAME = 512u * 1024u;
constexpr size_t Q1960_GPU_BYTES_PER_FRAME_URGENT = 1024u * 1024u;
constexpr size_t Q1960_TEXTURE_CHUNK_BYTES = 128u * 1024u;
constexpr size_t Q1960_VBO_CHUNK_BYTES = 128u * 1024u;
constexpr uint64_t Q1910_GPU_DELETE_BUDGET_US = 750u;
constexpr uint64_t Q1910_GPU_ITEM_WARN_US = 8000u;

void Q1910QueueGpuDeleteQ19(GpuObject& object) {
    if (object.vbo == 0u && object.vao == 0u) return;
    gWorldStreaming.deferredGpuDeletes.push_back(std::move(object));
    // GpuObject is not RAII. Clear the source handles explicitly so moved-from
    // vectors can be compacted/destroyed without double-deleting GL geometry.
    object.vbo = 0u;
    object.vao = 0u;
    object.q2017SharedGeometry = false;
    object.q2017SharedCandidate = false;
    object.q2017SharedMeshKey = 0u;
}

void Q1910DrainDeferredGpuDeletesQ19(bool flushAll = false) {
    if(!flushAll && !fqloading::Allow())return;
    if (gWorldStreaming.deferredGpuDeletes.empty()) return;
    fqloading::WorkScope operation("deferred-gpu-destruction");
    const size_t queuedBefore = gWorldStreaming.deferredGpuDeletes.size();
    const auto started = std::chrono::steady_clock::now();
    size_t deleted = 0u;
    uint64_t maxItemUs = 0u;

    while (!gWorldStreaming.deferredGpuDeletes.empty()) {
        const auto itemStarted = std::chrono::steady_clock::now();
        Q1900DeleteGpuShape(gWorldStreaming.deferredGpuDeletes.front());
        gWorldStreaming.deferredGpuDeletes.pop_front();
        const uint64_t itemUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - itemStarted).count());
        maxItemUs = std::max(maxItemUs, itemUs);
        ++deleted;

        if (!flushAll) {
            const uint64_t elapsedUs = static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - started).count());
            if (elapsedUs >= Q1910_GPU_DELETE_BUDGET_US) break;
        }
    }

    const uint64_t elapsedUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started).count());
    if (flushAll || gWorldStreaming.deferredGpuDeletes.empty() ||
        maxItemUs >= Q1910_GPU_ITEM_WARN_US ||
        elapsedUs >= Q1910_GPU_DELETE_BUDGET_US * 2u) {
        Q6H_LOGI("Q19.1 GPU DELETE DRAIN: deleted=%zu queuedBefore=%zu remaining=%zu elapsedUs=%llu maxItemUs=%llu budgetUs=%llu flush=%d",
                 deleted, queuedBefore, gWorldStreaming.deferredGpuDeletes.size(),
                 static_cast<unsigned long long>(elapsedUs),
                 static_cast<unsigned long long>(maxItemUs),
                 static_cast<unsigned long long>(Q1910_GPU_DELETE_BUDGET_US),
                 flushAll ? 1 : 0);
    }
}

uint64_t Q1900CellKeyQ19(int32_t x, int32_t y) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32u) |
           static_cast<uint32_t>(y);
}

bool Q1900CellVisualReadyQ19(int32_t x, int32_t y) {
    if (!gWorldStreaming.contextReady) return false;
    const auto found = gWorldStreaming.cells.find(Q1900CellKeyQ19(x, y));
    return found != gWorldStreaming.cells.end() && found->second.visualReady;
}

// Published placements are bounded by the warm/cache window plus explicitly
// wanted prefetch strips. Deferred deletes retain geometry refs only until drained.
void Q1900LogLifetimeQ19(size_t added, size_t removed) {
    static uint64_t updates=0;
    if(!added && !removed && (++updates % 120u)!=1u) return;
    size_t active=0, ready=0, staged=0, sharedRefs=0;
    for(const auto& entry:gWorldStreaming.cells) {
        if(entry.second.wanted && std::max(std::abs(entry.second.gridX-gQ1920LatestGridX),
            std::abs(entry.second.gridY-gQ1920LatestGridY)) <= fo3world::ResidentRadius) ++active;
        if(entry.second.visualReady) ++ready;
        staged+=entry.second.stagedGpu.size();
    }
    for(const auto& entry:gQ2017SharedGeometry) sharedRefs+=entry.second.refs;
    size_t outsideUnwanted=0;
    for(const auto& object:gObjects) {
        if(object.q1990NativeLod) continue;
        const auto cell=gWorldStreaming.cells.find(Q1900CellKeyQ19(object.q1970GridX,object.q1970GridY));
        if(std::max(std::abs(object.q1970GridX-gQ1920LatestGridX),
                    std::abs(object.q1970GridY-gQ1920LatestGridY)) > Q1900_CACHE_RADIUS_Q19 &&
           (cell==gWorldStreaming.cells.end() || !cell->second.wanted)) ++outsideUnwanted;
    }
    Q6H_LOGI("DETAIL LIFETIME activeDetailedCells=%zu detailedCellsResident=%zu outsideWarmUnwanted=%zu added=%zu removed=%zu liveDetailed=%zu stagedDetailed=%zu deferredPlacements=%zu retainedSharedBuffers=%zu sharedPlacementRefs=%zu retainedTextures=%zu retainedCubes=%zu cacheRadius=%d ownership=live-staged-deferred-refs+texture-cache",
        active, ready, outsideUnwanted, added, removed, gObjects.size(), staged,
        gWorldStreaming.deferredGpuDeletes.size(), gQ2017SharedGeometry.size(), sharedRefs,
        gTextureCache.size(), gCubeTextureCacheQ2050.size(), Q1900_CACHE_RADIUS_Q19);
}

Q1900CellStateQ19& Q1900EnsureCellStateQ19(int32_t x, int32_t y) {
    const uint64_t key = Q1900CellKeyQ19(x, y);
    auto found = gWorldStreaming.cells.find(key);
    if (found != gWorldStreaming.cells.end()) return found->second;
    Q1900CellStateQ19 state;
    state.publication = gWorldStreaming.publication;
    state.gridX = x;
    state.gridY = y;
    state.stage = Q1900CellStageQ19::Requested;
    state.requestedAt = std::chrono::steady_clock::now();
    auto inserted = gWorldStreaming.cells.emplace(key, std::move(state));
    Q6H_LOGI("Q19 CELL REQUEST: cell=(%d,%d) reason=new-resident-cell", x, y);
    return inserted.first->second;
}

void Q1900SeedTextureKnowledgeQ19() {
    std::lock_guard<std::mutex> lock(gQ1900TextureCpuMutexQ19);
    for (const auto& entry : gTextureCache)
        gQ1900KnownGpuTextureKeysQ19.insert(entry.first);
}

void Q2015DiscardCellUploadQ19(Q1900CellStateQ19& state);

void Q1900ResetCellsQ19(int32_t actualGridX, int32_t actualGridY) {
    ++gWorldStreaming.contextSerial;
    ResetFo3TerrainStreamingQ2000();
    // GL resources are not RAII: even a same-CELL scene replacement must retire
    // partially uploaded VBOs/textures before dropping the old metadata epoch.
    for (auto& entry : gWorldStreaming.cells)
        Q2015DiscardCellUploadQ19(entry.second);
    gWorldStreaming.cells.clear();
    gWorldStreaming.publication = gFo3ScenePublication.Stamp();
    gWorldStreaming.contextReady = true;
    gWorldStreaming.worldspace = gExteriorWorldspaceQ1890;
    gWorldStreaming.persistentCell = gExteriorPersistentCellQ1890;
    gWorldStreaming.originX = gExteriorOriginXQ1890;
    gWorldStreaming.originY = gExteriorOriginYQ1890;
    gWorldStreaming.originZ = gExteriorOriginZQ1890;
    const auto snapshot=gFo3ScenePublication.Snapshot();
    gWorldStreaming.collisionCentreValid=!snapshot||
        gWorldStreaming.collisionDamageRevision==snapshot->damageModelRevision;
    gWorldStreaming.collisionCentreX = gExteriorWindowGridXQ1890;
    gWorldStreaming.collisionCentreY = gExteriorWindowGridYQ1890;
    gWorldStreaming.terrainCentreValid = true;
    gWorldStreaming.terrainCentreX = gExteriorWindowGridXQ1890;
    gWorldStreaming.terrainCentreY = gExteriorWindowGridYQ1890;
    gWorldStreaming.lastActualX = actualGridX;
    gWorldStreaming.lastActualY = actualGridY;
    gWorldStreaming.residency.Reset();

    // The boot/transition path already built a complete radius-2 visual window.
    // Seed all 25 CELLs as visually ready, including authored empty cells.
    for (int dy = -Q1900_RESIDENT_RADIUS_Q19;
         dy <= Q1900_RESIDENT_RADIUS_Q19; ++dy) {
        for (int dx = -Q1900_RESIDENT_RADIUS_Q19;
             dx <= Q1900_RESIDENT_RADIUS_Q19; ++dx) {
            Q1900CellStateQ19 state;
            state.publication = gWorldStreaming.publication;
            state.gridX = gExteriorWindowGridXQ1890 + dx;
            state.gridY = gExteriorWindowGridYQ1890 + dy;
            state.stage = Q1900CellStageQ19::Requested;
            state.visualReady = true;
            state.requestedAt = std::chrono::steady_clock::now();
            gWorldStreaming.cells.emplace(
                Q1900CellKeyQ19(state.gridX, state.gridY),
                std::move(state));
        }
    }
    // A same-cell script publication retains the previous live meshes. A
    // destroyed reference can have several parts; invalidate its owning cell
    // once, and let the normal cell worker stage the complete replacement.
    if(snapshot&&!snapshot->modelStages.empty()){
        for(const auto& object:gObjects){
            const auto model=snapshot->modelOverrides.find(object.refFormId);
            if(object.q1990NativeLod)continue;
            if(snapshot->ModelStage(object.refFormId)==object.modelStage&&
               (model==snapshot->modelOverrides.end()||fo3script::Lower(model->second)==fo3script::Lower(object.modelPath)))continue;
            auto& cell=Q1900EnsureCellStateQ19(object.q1970GridX,object.q1970GridY);
            if(cell.visualReady||!cell.replacementRefs.empty())cell.replacementRefs.insert(object.refFormId);
            cell.visualReady=false;
        }
    }
    Q1900SeedTextureKnowledgeQ19();

    // Retire any in-flight legacy Q18 generation. Its completed live objects
    // remain in gObjects and are now owned by the seeded CELL states above.
    if (gPendingStreamQ1900.active)
        Q1900CancelPending("q19-cell-streaming-takeover");
    gExteriorStreamBusyQ1890 = false;

    Q6H_LOGI("Q20.13 CELL STREAM RESET: context=%llu worldspace=%08X persistent=%08X bootCentre=(%d,%d) actual=(%d,%d) seededVisibleCells=25 warmTargetCells=49 warmRadius=3 workers=3 cpuOffThread=1 textureDecodeOffThread=1 progressiveGpu=1",
             static_cast<unsigned long long>(gWorldStreaming.contextSerial),
             gWorldStreaming.worldspace, gWorldStreaming.persistentCell,
             gExteriorWindowGridXQ1890, gExteriorWindowGridYQ1890,
             actualGridX, actualGridY);
}

bool Q1900ContextChangedQ19() {
    return !gWorldStreaming.contextReady ||
        !(gWorldStreaming.publication == gFo3ScenePublication.Stamp()) ||
        gWorldStreaming.worldspace != gExteriorWorldspaceQ1890 ||
        gWorldStreaming.persistentCell != gExteriorPersistentCellQ1890 ||
        std::fabs(gWorldStreaming.originX - gExteriorOriginXQ1890) > 0.01f ||
        std::fabs(gWorldStreaming.originY - gExteriorOriginYQ1890) > 0.01f ||
        std::fabs(gWorldStreaming.originZ - gExteriorOriginZQ1890) > 0.01f;
}

void Q1900MarkWantedQ19(int32_t x, int32_t y, bool prefetch) {
    Q1900CellStateQ19& state = Q1900EnsureCellStateQ19(x, y);
    state.wanted = true;
    state.prefetched = state.prefetched || prefetch;
    state.lastWantedTick = gWorldStreaming.tick;
    if (state.stage == Q1900CellStageQ19::Failed)
        state.stage = Q1900CellStageQ19::Requested;
    // Visual publication is independent from collision prewarming. Ready
    // visuals are requeued only when their metadata or active 3x3 collision
    // cache still needs background work.
    if ((!state.metadataReady || !state.collisionPrimed) &&
        state.stage == Q1900CellStageQ19::Ready)
        state.stage = Q1900CellStageQ19::Requested;
}

void Q1900EnsureWantedCellsQ19(float gameX, float gameY,
                               int32_t actualGridX, int32_t actualGridY) {
    ++gWorldStreaming.tick;
    for (auto& entry : gWorldStreaming.cells) entry.second.wanted = false;

    const fo3world::ResidencyPlan plan = gWorldStreaming.residency.Update(
        gameX, gameY, actualGridX, actualGridY);
    for (const fo3world::WantedCell& cell : plan)
        Q1900MarkWantedQ19(cell.x, cell.y, cell.prefetch);

    ++gWorldStreaming.prefetchHeartbeat;
    if ((plan.east || plan.west || plan.north || plan.south) &&
        (gWorldStreaming.prefetchHeartbeat % 120u) == 1u) {
        Q6H_LOGI("Q20.21 LOOKAHEAD: actual=(%d,%d) local=(%.0f,%.0f) motion=(%.2f,%.2f) strips=E%dW%dN%dS%d visibleDistanceUnchanged=1",
                 actualGridX, actualGridY,
                 plan.localX, plan.localY,
                 plan.motionX, plan.motionY,
                 plan.east ? 1 : 0, plan.west ? 1 : 0,
                 plan.north ? 1 : 0, plan.south ? 1 : 0);
    }

}

bool Q1900WarmShellReadyQ2013(
        int32_t actualGridX, int32_t actualGridY,
        size_t* outReady = nullptr) {
    size_t ready = 0u;
    for (int dy = -Q2013_WARM_RADIUS_Q19;
         dy <= Q2013_WARM_RADIUS_Q19; ++dy) {
        for (int dx = -Q2013_WARM_RADIUS_Q19;
             dx <= Q2013_WARM_RADIUS_Q19; ++dx) {
            const auto found = gWorldStreaming.cells.find(
                Q1900CellKeyQ19(actualGridX + dx, actualGridY + dy));
            if (found != gWorldStreaming.cells.end() &&
                found->second.visualReady) ++ready;
        }
    }
    if (outReady) *outReady = ready;
    return ready == 49u;
}

int Q1900CellPriorityQ19(const Q1900CellStateQ19& state,
                         int32_t actualGridX, int32_t actualGridY) {
    const int dx = std::abs(state.gridX - actualGridX);
    const int dy = std::abs(state.gridY - actualGridY);
    const int cheb = std::max(dx, dy);
    if (!state.visualReady) {
        if (cheb == 0) return 0;
        if (cheb == 1) return 10 + dx + dy;
        if (cheb == 2) return 30 + dx + dy;
        if (cheb == 3) return 40 + dx + dy;
        if (cheb == 4 && state.prefetched) return 48 + dx + dy;
        return 70 + dx + dy;
    }
    if (!state.metadataReady) {
        if (cheb <= 1) return 100 + dx + dy;
        if (cheb <= 2) return 120 + dx + dy;
        return 160 + cheb;
    }
    if (!state.collisionPrimed) {
        // Q20.11: do not let neighbour collision work leapfrog the radius-2
        // visual ring. The current CELL still gets prompt collision service,
        // but surrounding collision yields to buildings the player can see.
        if (cheb == 0) return 15;
        if (cheb == 1) return 80 + dx + dy;
        return 1000000;
    }
    return 1000000;
}

void Q1900AddTextureRequestQ19(
        std::vector<Q1900TextureRequestQ19>& requests,
        std::unordered_set<std::string>& seen,
        const std::string& path, const char* label,
        std::array<uint8_t,4> fallback) {
    if (path.empty()) return;
    const std::string key = TextureCacheKey(path, "");
    if (!seen.insert(key).second) return;
    Q1900TextureRequestQ19 request;
    request.path = path;
    request.label = label;
    request.fallback = fallback;
    requests.push_back(std::move(request));
}

void Q1900RunCellWorkerQ19(
        const std::shared_ptr<Q1900CellWorkerTaskQ19>& task) {
    if (!task->placementsProvided) {
        const auto metadataStarted = std::chrono::steady_clock::now();
        std::vector<Fo3WorldPlacement> neighborhood;
        const float selectionX =
            (static_cast<float>(task->gridX) + 0.5f) * fo3world::CellSize;
        const float selectionY =
            (static_cast<float>(task->gridY) + 0.5f) * fo3world::CellSize;
        const bool loaded = LoadFo3WorldspacePlacements(
            {task->worldspace, task->persistentCell, selectionX, selectionY, 0},
            neighborhood, task->referenceState.get());
        task->metadataUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - metadataStarted).count());

        if (!loaded) {
            task->success = false;
            task->ready.store(true, std::memory_order_release);
            return;
        }

        std::unordered_set<uint32_t> seenRefs;
        for (const Fo3WorldPlacement& placement : neighborhood) {
            const int32_t gridX = placement.hasExteriorGrid
                ? placement.gridX
                : static_cast<int32_t>(
                    std::floor(placement.x / Q1890_EXTERIOR_CELL_SIZE));
            const int32_t gridY = placement.hasExteriorGrid
                ? placement.gridY
                : static_cast<int32_t>(
                    std::floor(placement.y / Q1890_EXTERIOR_CELL_SIZE));
            if (gridX != task->gridX || gridY != task->gridY) continue;
            if (placement.refFormId != 0u &&
                !seenRefs.insert(placement.refFormId).second) continue;
            task->placements.push_back(placement);
        }
    }

    if (task->needVisual) {
        const auto cpuStarted = std::chrono::steady_clock::now();
        std::unordered_set<std::string> textureSeen;
        for (const Fo3WorldPlacement& placement : task->placements) {
            if(!task->replacementRefs.empty()&&!task->replacementRefs.count(placement.refFormId))continue;
            if (Q74ShouldSkipPlacement(placement)) {
                ++task->skipped;
                continue;
            }
            std::vector<CpuObject> parts;
            if (!BuildCpuObjects(placement, parts)) {
                if(!task->replacementRefs.empty()){
                    task->ready.store(true,std::memory_order_release);
                    return;
                }
                ++task->unsupported;
                continue;
            }
            for (CpuObject& part : parts) {
                Q1900AddTextureRequestQ19(
                    task->textures, textureSeen,
                    part.mesh.diffuseTexturePath, "DIFFUSE",
                    {190u,170u,135u,255u});
                Q1900AddTextureRequestQ19(
                    task->textures, textureSeen,
                    part.mesh.normalTexturePath, "NORMAL",
                    {128u,128u,255u,0u});
                Q1900AddTextureRequestQ19(
                    task->textures, textureSeen,
                    part.mesh.glowTexturePath, "GLOW",
                    {0u,0u,0u,255u});
                Q1900AddTextureRequestQ19(
                    task->textures, textureSeen,
                    part.mesh.environmentMaskTexturePath, "ENV_MASK",
                    {255u,255u,255u,255u});
                if (!PrepareExpandedVertexStreamQ1960(
                        part,
                        task->originX, task->originY, task->originZ)) {
                    ++task->unsupported;
                    continue;
                }
                task->cpu.push_back(std::move(part));
            }
        }
        task->cpuUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - cpuStarted).count());

        const auto textureStarted = std::chrono::steady_clock::now();
        for (const Q1900TextureRequestQ19& request : task->textures)
            Q1900PrepareTextureCpuQ19(request.path);
        task->textureUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - textureStarted).count());
    }

    // New visual CELLs publish first. Collision prewarming is a second,
    // lower-priority pass for the active 3x3 so slow Havok/NIF work can no
    // longer hold the visible CELL behind the worker.
    if (task->primeCollision) {
        const auto collisionStarted = std::chrono::steady_clock::now();
        for (const Fo3WorldPlacement& placement : task->placements) {
            if (placement.refFormId == 0u || Q74ShouldSkipPlacement(placement))
                continue;
            const auto itemStarted = std::chrono::steady_clock::now();
            size_t triangles = 0u;
            if (PrimeFo3CollisionPlacementCacheQ1820(
                    placement,
                    task->originX, task->originY, task->originZ,
                    SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE,
                    &triangles)) {
                ++task->collisionPrimedRefs;
                task->collisionTriangles += triangles;
            }
            const uint64_t itemUs = static_cast<uint64_t>(
                std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - itemStarted).count());
            task->maxCollisionItemUs =
                std::max(task->maxCollisionItemUs, itemUs);
        }
        task->collisionUs = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - collisionStarted).count());
    }

    task->success = true;
    task->ready.store(true, std::memory_order_release);
}

void Q1900ConsumeWorkerSlotQ19(size_t slot) {
    auto& worker = gWorldStreaming.workers[slot];
    if (!worker ||
        !worker->ready.load(std::memory_order_acquire)) return;

    const auto task = worker;
    worker.reset();
    if (!Fo3AcceptsScenePublication(task->publication) ||
        !(task->publication == gWorldStreaming.publication) ||
        task->contextSerial != gWorldStreaming.contextSerial ||
        task->worldspace != gExteriorWorldspaceQ1890 ||
        task->persistentCell != gExteriorPersistentCellQ1890) {
        // A rolled-back transaction can restore this same scene revision.
        // Requeue its cell instead of leaving it permanently owned by a worker
        // whose result has just been discarded. Never touch a newer context.
        if (task->contextSerial == gWorldStreaming.contextSerial &&
            task->publication == gWorldStreaming.publication) {
            auto found = gWorldStreaming.cells.find(Q1900CellKeyQ19(task->gridX, task->gridY));
            if (found != gWorldStreaming.cells.end() &&
                found->second.stage == Q1900CellStageQ19::Worker)
                found->second.stage = Q1900CellStageQ19::Requested;
        }
        Q6H_LOGW("Q19 WORKER DROP: cell=(%d,%d) workerContext=%llu liveContext=%llu reason=context-changed",
                 task->gridX, task->gridY,
                 static_cast<unsigned long long>(task->contextSerial),
                 static_cast<unsigned long long>(gWorldStreaming.contextSerial));
        return;
    }

    auto found = gWorldStreaming.cells.find(
        Q1900CellKeyQ19(task->gridX, task->gridY));
    if (found == gWorldStreaming.cells.end()) return;
    Q1900CellStateQ19& state = found->second;

    if (task->needVisual && !state.wanted && !state.visualReady) {
        Q6H_LOGI("Q20.15 WORKER DROP: cell=(%d,%d) reason=no-longer-wanted cpuShapes=%zu textures=%zu",
                 task->gridX, task->gridY,
                 task->cpu.size(), task->textures.size());
        gWorldStreaming.cells.erase(found);
        return;
    }

    if (!task->success) {
        state.stage = Q1900CellStageQ19::Failed;
        Q6H_LOGE("Q19 WORKER FAILED: cell=(%d,%d) metadataUs=%llu",
                 state.gridX, state.gridY,
                 static_cast<unsigned long long>(task->metadataUs));
        return;
    }

    state.placements = std::move(task->placements);
    state.metadataReady = true;
    if (task->primeCollision) state.collisionPrimed = true;
    state.skipped = task->skipped;
    state.unsupported = task->unsupported;
    state.workerUs = task->metadataUs + task->cpuUs +
                     task->textureUs + task->collisionUs;

    if (task->needVisual) {
        state.cpu = std::move(task->cpu);
        state.textures = std::move(task->textures);
        state.textureCursor = 0u;
        state.gpuCursor = 0u;
        state.stagedGpu.clear();
        state.stagedGpu.reserve(state.cpu.size());
        state.stage = Q1900CellStageQ19::Uploading;
    } else {
        state.stage = Q1900CellStageQ19::Ready;
    }

    Q6H_LOGI("Q20.12 WORKER READY: cell=(%d,%d) needVisual=%d primeCollision=%d reusedMetadata=%d placements=%zu cpuShapes=%zu textures=%zu skipped=%zu unsupported=%zu metadataUs=%llu cpuUs=%llu textureUs=%llu collisionUs=%llu collisionRefs=%zu collisionTriangles=%zu maxCollisionItemUs=%llu",
             state.gridX, state.gridY, task->needVisual ? 1 : 0,
             task->primeCollision ? 1 : 0,
             task->placementsProvided ? 1 : 0,
             state.placements.size(), state.cpu.size(), state.textures.size(),
             state.skipped, state.unsupported,
             static_cast<unsigned long long>(task->metadataUs),
             static_cast<unsigned long long>(task->cpuUs),
             static_cast<unsigned long long>(task->textureUs),
             static_cast<unsigned long long>(task->collisionUs),
             task->collisionPrimedRefs, task->collisionTriangles,
             static_cast<unsigned long long>(task->maxCollisionItemUs));
}

void Q1900ConsumeWorkerQ19() {
    if(Fo3ResidentAssetLaneBlocked())return;
    for (size_t slot = 0u; slot < Q2012_CELL_WORKER_SLOTS; ++slot)
        Q1900ConsumeWorkerSlotQ19(slot);
}

void Q1900LaunchWorkerQ19(int32_t actualGridX, int32_t actualGridY) {
    if(Fo3ResidentAssetLaneBlocked())return;
    // Collision/terrain mutate shared caches and remain serialized. Distant
    // LOD is allowed to coexist with visual CELL preparation in Q20.12.
    if (gWorldStreaming.collisionTask || IsFo3TerrainStreamingCpuBusyQ2000()) return;

    for (size_t slot = 0u; slot < Q2012_CELL_WORKER_SLOTS; ++slot) {
        if (gWorldStreaming.workers[slot]) continue;

        const size_t activeBefore = Q1900ActiveCellWorkersQ19();
        Q1900CellStateQ19* best = nullptr;
        int bestPriority = 1000000;

        for (auto& entry : gWorldStreaming.cells) {
            Q1900CellStateQ19& state = entry.second;
            if (state.stage != Q1900CellStageQ19::Requested) continue;
            if (!state.wanted && state.visualReady) continue;

            // Only missing visuals may run concurrently. Metadata/collision
            // prewarm keeps the old single-writer guarantee.
            if (activeBefore > 0u && state.visualReady) continue;

            const int priority =
                Q1900CellPriorityQ19(state, actualGridX, actualGridY);
            if (!best || priority < bestPriority) {
                best = &state;
                bestPriority = priority;
            }
        }
        if (!best || bestPriority >= 1000000) break;

        auto task = std::make_shared<Q1900CellWorkerTaskQ19>();
        task->publication = gWorldStreaming.publication;
        task->referenceState = gFo3ScenePublication.Snapshot();
        task->contextSerial = gWorldStreaming.contextSerial;
        task->worldspace = gExteriorWorldspaceQ1890;
        task->persistentCell = gExteriorPersistentCellQ1890;
        task->gridX = best->gridX;
        task->gridY = best->gridY;
        task->originX = gExteriorOriginXQ1890;
        task->originY = gExteriorOriginYQ1890;
        task->originZ = gExteriorOriginZQ1890;
        task->needVisual = !best->visualReady;
        task->replacementRefs=best->replacementRefs;
        task->primeCollision =
            best->visualReady && !best->collisionPrimed;
        if (best->metadataReady && best->publication == task->publication) {
            task->placements = best->placements;
            task->placementsProvided = true;
        }

        best->stage = Q1900CellStageQ19::Worker;
        gWorldStreaming.workers[slot] = task;

        const uint64_t queueWaitUs =
            best->requestedAt.time_since_epoch().count() == 0
                ? 0u
                : static_cast<uint64_t>(
                    std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() -
                        best->requestedAt).count());

        Q6H_LOGI("Q20.12 WORKER START: slot=%zu/%zu cell=(%d,%d) needVisual=%d primeCollision=%d reuseMetadata=%d priority=%d actual=(%d,%d) activeWorkers=%zu queueWaitUs=%llu",
                 slot + 1u, Q2012_CELL_WORKER_SLOTS,
                 task->gridX, task->gridY,
                 task->needVisual ? 1 : 0,
                 task->primeCollision ? 1 : 0,
                 task->placementsProvided ? 1 : 0,
                 bestPriority, actualGridX, actualGridY,
                 activeBefore + 1u,
                 static_cast<unsigned long long>(queueWaitUs));

        std::thread([task]() { Q1900RunCellWorkerQ19(task); }).detach();

        // Collision/metadata prewarm remains strictly single-worker.
        if (!task->needVisual) break;
    }
}

enum class Q1960UploadStepQ19 : uint8_t {
    Pending = 0,
    Complete,
    Failed,
};

uint64_t Q1960ElapsedUsQ19(
        const std::chrono::steady_clock::time_point& started) {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started).count());
}

void Q1960RecordStepQ19(uint64_t stepUs, uint64_t& totalUs,
                        uint64_t& maxStepUs) {
    totalUs += stepUs;
    maxStepUs = std::max(maxStepUs, stepUs);
}

Q1960UploadStepQ19 Q1960AdvanceTextureQ19(
        Q1900CellStateQ19& state, size_t& bytesThisFrame) {
    Q1960TextureUploadQ19& upload = state.q1960TextureUpload;

    if (!upload.active) {
        if (state.textureCursor >= state.textures.size())
            return Q1960UploadStepQ19::Complete;

        const Q1900TextureRequestQ19& request =
            state.textures[state.textureCursor];
        const std::string cacheKey =
            TextureCacheKey(request.path, request.label.c_str());
        const auto cached = gTextureCache.find(cacheKey);
        if (cached != gTextureCache.end()) {
            Q1900MarkGpuTextureKnownQ19(cacheKey);
            ++state.textureCursor;
            return Q1960UploadStepQ19::Complete;
        }

        const auto started = std::chrono::steady_clock::now();
        Fo3RgbaTexture texture;
        bool real = false;
        const bool prepared = Q1900TakePreparedTextureQ19(
            TextureCacheKey(request.path, ""), texture, real);
        if (!prepared) {
            // This should be unreachable because one active staged upload owns
            // the uploader until its cache entry is published. Keep a
            // correctness fallback rather than leaving the CELL permanently
            // stuck if an unexpected cache/preparation mismatch occurs.
            GLuint id = 0u;
            std::vector<uint8_t> fallback{
                request.fallback[0], request.fallback[1],
                request.fallback[2], request.fallback[3]};
            const bool ok = UploadTexture(
                request.path, fallback, id, real,
                request.label.c_str(), 0u);
            const uint64_t stepUs = Q1960ElapsedUsQ19(started);
            state.gpuUs += stepUs;
            state.maxTextureGpuUs =
                std::max(state.maxTextureGpuUs, stepUs);
            Q6H_LOGW("Q19.6 TEXTURE PREP MISS: cell=(%d,%d) path=%s fallbackSynchronous=%d itemUs=%llu",
                     state.gridX, state.gridY, request.path.c_str(),
                     ok ? 1 : 0,
                     static_cast<unsigned long long>(stepUs));
            ++state.textureCursor;
            return ok ? Q1960UploadStepQ19::Complete
                      : Q1960UploadStepQ19::Failed;
        }

        if (!real) {
            texture.width = 1;
            texture.height = 1;
            texture.rgba.assign(request.fallback.begin(),
                                request.fallback.end());
            texture.sourcePath = "<fallback>";
            texture.format = "fallback";
        }

        upload = {};
        upload.active = true;
        upload.cacheKey = cacheKey;
        upload.path = request.path;
        upload.label = request.label;
        upload.texture = std::move(texture);
        upload.real = real;

        glGenTextures(1, &upload.id);
        glBindTexture(GL_TEXTURE_2D, upload.id);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        // The texture is not published until complete, so use non-mip
        // filtering during construction and restore authored filtering later.
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        Q1070ApplyStaticAnisotropy();
        const GLenum internalFormat =
            upload.label == "DIFFUSE" ? GL_SRGB8_ALPHA8 : GL_RGBA8;
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat,
                     upload.texture.width, upload.texture.height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindTexture(GL_TEXTURE_2D, 0);

        const uint64_t stepUs = Q1960ElapsedUsQ19(started);
        Q1960RecordStepQ19(
            stepUs, upload.totalUs, upload.maxStepUs);
        state.gpuUs += stepUs;
        state.maxTextureGpuUs =
            std::max(state.maxTextureGpuUs, stepUs);

        if (glGetError() != GL_NO_ERROR || upload.id == 0u) {
            if (upload.id) glDeleteTextures(1, &upload.id);
            upload = {};
            Q6H_LOGE("Q19.6 TEXTURE STAGE FAILED: cell=(%d,%d) phase=allocate path=%s",
                     state.gridX, state.gridY, request.path.c_str());
            ++state.textureCursor;
            return Q1960UploadStepQ19::Failed;
        }
        if (stepUs >= Q1910_GPU_ITEM_WARN_US) {
            Q6H_LOGW("Q19.6 GPU STAGE SPIKE: phase=texture-allocate cell=(%d,%d) itemUs=%llu path=%s size=%dx%d",
                     state.gridX, state.gridY,
                     static_cast<unsigned long long>(stepUs),
                     upload.path.c_str(),
                     upload.texture.width, upload.texture.height);
        }
        return Q1960UploadStepQ19::Pending;
    }

    if (upload.nextRow <
        static_cast<size_t>(std::max(upload.texture.height, 0))) {
        const size_t rowBytes =
            static_cast<size_t>(upload.texture.width) * 4u;
        if (rowBytes == 0u) return Q1960UploadStepQ19::Failed;
        const size_t rowsByBytes =
            std::max<size_t>(1u, Q1960_TEXTURE_CHUNK_BYTES / rowBytes);
        const size_t remainingRows =
            static_cast<size_t>(upload.texture.height) - upload.nextRow;
        const size_t rows = std::min(rowsByBytes, remainingRows);
        const size_t bytes = rows * rowBytes;

        const auto started = std::chrono::steady_clock::now();
        glBindTexture(GL_TEXTURE_2D, upload.id);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(
            GL_TEXTURE_2D, 0,
            0, static_cast<GLint>(upload.nextRow),
            upload.texture.width, static_cast<GLsizei>(rows),
            GL_RGBA, GL_UNSIGNED_BYTE,
            upload.texture.rgba.data() + upload.nextRow * rowBytes);
        glBindTexture(GL_TEXTURE_2D, 0);
        const uint64_t stepUs = Q1960ElapsedUsQ19(started);

        Q1960RecordStepQ19(
            stepUs, upload.totalUs, upload.maxStepUs);
        state.gpuUs += stepUs;
        state.maxTextureGpuUs =
            std::max(state.maxTextureGpuUs, stepUs);
        upload.nextRow += rows;
        ++upload.chunks;
        bytesThisFrame += bytes;

        if (stepUs >= Q1910_GPU_ITEM_WARN_US) {
            Q6H_LOGW("Q19.6 GPU STAGE SPIKE: phase=texture-chunk cell=(%d,%d) itemUs=%llu bytes=%zu path=%s row=%zu/%d",
                     state.gridX, state.gridY,
                     static_cast<unsigned long long>(stepUs),
                     bytes, upload.path.c_str(),
                     upload.nextRow, upload.texture.height);
        }
        return Q1960UploadStepQ19::Pending;
    }

    // Mipmap generation remains one driver operation. Keeping it separate from
    // the final pixel chunk lets telemetry prove whether it is the next stall.
    const auto started = std::chrono::steady_clock::now();
    glBindTexture(GL_TEXTURE_2D, upload.id);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    GL_LINEAR_MIPMAP_LINEAR);
    glBindTexture(GL_TEXTURE_2D, 0);
    bool ok = glGetError() == GL_NO_ERROR;
#ifdef FQ_ENABLE_VULKAN
    // Native preparation intentionally skips the GLES storage/row calls.
    // Queue the complete immutable image before publishing its CPU handle.
    // The Vulkan upload batch and the consuming frame use the same queue;
    // its existing fences/barriers protect staging reuse and image visibility.
    if (ok) ok = fqvk::Texture(upload.id,
        upload.texture.width, upload.texture.height, upload.texture.rgba.data());
#endif
    const uint64_t stepUs = Q1960ElapsedUsQ19(started);
    Q1960RecordStepQ19(stepUs, upload.totalUs, upload.maxStepUs);
    state.gpuUs += stepUs;
    state.maxTextureGpuUs =
        std::max(state.maxTextureGpuUs, stepUs);

    if (ok) {
        gTextureCache.emplace(
            upload.cacheKey,
            CachedGpuTexture{upload.id, upload.real});
        Q1900MarkGpuTextureKnownQ19(upload.cacheKey);
        Q6H_LOGI("Q19.6 TEXTURE READY: cell=(%d,%d) path=%s size=%dx%d chunks=%zu totalUs=%llu maxStepUs=%llu stagedRows=1 mipFinalizeUs=%llu real=%d nativeUpload=%d handle=%u",
                 state.gridX, state.gridY, upload.path.c_str(),
                 upload.texture.width, upload.texture.height,
                 upload.chunks,
                 static_cast<unsigned long long>(upload.totalUs),
                 static_cast<unsigned long long>(upload.maxStepUs),
                 static_cast<unsigned long long>(stepUs),
                 upload.real ? 1 : 0, fqrender::nativeOnly ? 1 : 0,
                 static_cast<unsigned>(upload.id));
        upload.id = 0u; // cache now owns the GL texture.
    } else {
        if (upload.id) glDeleteTextures(1, &upload.id);
        Q6H_LOGE("Q19.6 TEXTURE STAGE FAILED: cell=(%d,%d) phase=texture-finalize path=%s",
                 state.gridX, state.gridY, upload.path.c_str());
    }
    if (stepUs >= Q1910_GPU_ITEM_WARN_US) {
        Q6H_LOGW("Q19.6 GPU STAGE SPIKE: phase=texture-mipmap cell=(%d,%d) itemUs=%llu path=%s",
                 state.gridX, state.gridY,
                 static_cast<unsigned long long>(stepUs),
                 upload.path.c_str());
    }

    upload = {};
    ++state.textureCursor;
    return ok ? Q1960UploadStepQ19::Complete
              : Q1960UploadStepQ19::Failed;
}

Q1960UploadStepQ19 Q1960AdvanceShapeQ19(
        Q1900CellStateQ19& state, size_t& bytesThisFrame) {
    Q1960ShapeUploadQ19& upload = state.q1960ShapeUpload;

    if (!upload.active) {
        if (state.gpuCursor >= state.cpu.size())
            return Q1960UploadStepQ19::Complete;

        CpuObject& cpu = state.cpu[state.gpuCursor];
        const auto started = std::chrono::steady_clock::now();
        upload = {};
        gQ1960CaptureVboQ19 = true;
        gQ1960CapturedVboVerticesQ19 = &upload.vertices;
        const bool ok = UploadCpuObject(
            cpu,
            gExteriorOriginXQ1890,
            gExteriorOriginYQ1890,
            gExteriorOriginZQ1890,
            upload.gpu);
        gQ1960CaptureVboQ19 = false;
        gQ1960CapturedVboVerticesQ19 = nullptr;
        const uint64_t stepUs = Q1960ElapsedUsQ19(started);

        state.gpuUs += stepUs;
        state.maxShapeGpuUs =
            std::max(state.maxShapeGpuUs, stepUs);
        Q1960RecordStepQ19(
            stepUs, upload.totalUs, upload.maxStepUs);

        if (ok && upload.gpu.q2017SharedGeometry &&
            upload.vertices.empty() && upload.gpu.vbo != 0u) {
            const std::string model = upload.gpu.modelPath;
            state.stagedGpu.push_back(std::move(upload.gpu));
            cpu = CpuObject{};
            upload = {};
            ++state.gpuCursor;
            static uint64_t q2018VboCacheHitsLogged = 0u;
            ++q2018VboCacheHitsLogged;
            if (q2018VboCacheHitsLogged <= 12u ||
                (q2018VboCacheHitsLogged % 256u) == 0u) {
                Q6H_LOGI("Q20.18 VBO CACHE HIT: count=%llu cell=(%d,%d) model=%s action=skip-vertex-upload log=first12+heartbeat256",
                         static_cast<unsigned long long>(
                             q2018VboCacheHitsLogged),
                         state.gridX, state.gridY, model.c_str());
            }
            return Q1960UploadStepQ19::Complete;
        }

        if (!ok || upload.vertices.empty() || upload.gpu.vbo == 0u) {
            Q1900DeleteGpuShape(upload.gpu);
            const std::string model = cpu.placement.modelPath;
            cpu = CpuObject{};
            upload = {};
            ++state.gpuCursor;
            Q6H_LOGE("Q19.6 VBO STAGE FAILED: cell=(%d,%d) phase=allocate model=%s",
                     state.gridX, state.gridY, model.c_str());
            return Q1960UploadStepQ19::Failed;
        }

        upload.active = true;
        // All material/texture metadata is now captured. The heavy vertex
        // stream itself remains CPU-side until the chunked sub-data steps.
        cpu = CpuObject{};

        if (stepUs >= Q1910_GPU_ITEM_WARN_US) {
            Q6H_LOGW("Q19.6 GPU STAGE SPIKE: phase=vbo-allocate cell=(%d,%d) itemUs=%llu bytes=%zu model=%s",
                     state.gridX, state.gridY,
                     static_cast<unsigned long long>(stepUs),
                     upload.vertices.size() * sizeof(float),
                     upload.gpu.modelPath.c_str());
        }
        return Q1960UploadStepQ19::Pending;
    }

    const size_t totalBytes = upload.vertices.size() * sizeof(float);
    if (upload.nextByte < totalBytes) {
        const size_t bytes =
            std::min(Q1960_VBO_CHUNK_BYTES,
                     totalBytes - upload.nextByte);
        const auto started = std::chrono::steady_clock::now();
        glBindBuffer(GL_ARRAY_BUFFER, upload.gpu.vbo);
        glBufferSubData(
            GL_ARRAY_BUFFER,
            static_cast<GLintptr>(upload.nextByte),
            static_cast<GLsizeiptr>(bytes),
            reinterpret_cast<const uint8_t*>(upload.vertices.data()) +
                upload.nextByte);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        const uint64_t stepUs = Q1960ElapsedUsQ19(started);

        Q1960RecordStepQ19(
            stepUs, upload.totalUs, upload.maxStepUs);
        state.gpuUs += stepUs;
        state.maxShapeGpuUs =
            std::max(state.maxShapeGpuUs, stepUs);
        upload.nextByte += bytes;
        ++upload.chunks;
        bytesThisFrame += bytes;

        if (stepUs >= Q1910_GPU_ITEM_WARN_US) {
            Q6H_LOGW("Q19.6 GPU STAGE SPIKE: phase=vbo-chunk cell=(%d,%d) itemUs=%llu bytes=%zu uploaded=%zu/%zu model=%s",
                     state.gridX, state.gridY,
                     static_cast<unsigned long long>(stepUs),
                     bytes, upload.nextByte, totalBytes,
                     upload.gpu.modelPath.c_str());
        }
        return Q1960UploadStepQ19::Pending;
    }

    const auto started = std::chrono::steady_clock::now();
    const GLenum error = glGetError();
    const uint64_t stepUs = Q1960ElapsedUsQ19(started);
    Q1960RecordStepQ19(
        stepUs, upload.totalUs, upload.maxStepUs);
    state.gpuUs += stepUs;
    state.maxShapeGpuUs =
        std::max(state.maxShapeGpuUs, stepUs);

    if (error != GL_NO_ERROR) {
        Q6H_LOGE("Q19.6 VBO STAGE FAILED: cell=(%d,%d) phase=finalize glError=0x%X model=%s",
                 state.gridX, state.gridY, error,
                 upload.gpu.modelPath.c_str());
        Q1900DeleteGpuShape(upload.gpu);
        upload = {};
        ++state.gpuCursor;
        return Q1960UploadStepQ19::Failed;
    }

    Q2017PublishSharedGeometry(upload.gpu);
    Q6H_LOGI("Q19.6 VBO READY: cell=(%d,%d) model=%s bytes=%zu chunks=%zu totalUs=%llu maxStepUs=%llu workerExpanded=1 shared=%d sharedMeshes=%zu",
             state.gridX, state.gridY,
             upload.gpu.modelPath.c_str(), totalBytes,
             upload.chunks,
             static_cast<unsigned long long>(upload.totalUs),
             static_cast<unsigned long long>(upload.maxStepUs),
             upload.gpu.q2017SharedGeometry ? 1 : 0,
             gQ2017SharedGeometry.size());
    state.stagedGpu.push_back(std::move(upload.gpu));
    upload = {};
    ++state.gpuCursor;
    return Q1960UploadStepQ19::Complete;
}

void Q1900CommitCellVisualsQ19(Q1900CellStateQ19& state) {
    if (!Fo3AcceptsScenePublication(state.publication)) return;
    // An omitted persistent REFR can leave both arrays empty. Only retire a
    // live model when an uploaded replacement exists for that exact REFR.
    const bool missing=std::any_of(state.replacementRefs.begin(),state.replacementRefs.end(),[&](uint32_t ref){
        return std::none_of(state.stagedGpu.begin(),state.stagedGpu.end(),[&](const auto& object){return object.refFormId==ref;});
    });
    if(missing||(!state.replacementRefs.empty()&&state.stagedGpu.size()!=state.cpu.size())){
        Q2015DiscardCellUploadQ19(state);
        state.stage=Q1900CellStageQ19::Failed;
        return;
    }
    gFo3VisualPublication.Changed();
    const auto retireStarted = std::chrono::steady_clock::now();
    size_t retired = 0u;
    size_t write = 0u;
    const size_t oldLive = gObjects.size();
    for (size_t read = 0u; read < oldLive; ++read) {
        GpuObject& object = gObjects[read];
        const bool replace =
            !object.q1990NativeLod &&
            object.q1970GridX == state.gridX &&
            object.q1970GridY == state.gridY &&
            (state.replacementRefs.empty()||state.replacementRefs.count(object.refFormId));
        if (replace) {
            Q1910QueueGpuDeleteQ19(object);
            ++retired;
            continue;
        }
        if (write != read) {
            gObjects[write] = std::move(object);
            object.vbo = 0u;
            object.vao = 0u;
        }
        ++write;
    }
    gObjects.resize(write);
    const uint64_t retireQueueUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - retireStarted).count());

    const size_t entering = state.stagedGpu.size();
    for (GpuObject& object : state.stagedGpu) {
        gObjects.push_back(std::move(object));
        object.vbo = 0u;
        object.vao = 0u;
    }
    state.stagedGpu.clear();
    state.cpu.clear();
    state.textures.clear();
    state.visualReady = true;
    state.replacementRefs.clear();
    Q1900LogLifetimeQ19(entering, retired);
    Q6H_LOGI("DETAIL COMMIT cell=(%d,%d) before=%zu retained=%zu entered=%zu retired=%zu finalLive=%zu balance=%d",
        state.gridX,state.gridY,oldLive,oldLive-retired,entering,retired,gObjects.size(),
        gObjects.size()==oldLive-retired+entering);
    state.stage = Q1900CellStageQ19::Ready;
    gSceneReady = !gObjects.empty();
    gLoggedFirstDraw = false;
    gShadowDirtyQ1050 = true;

    const uint64_t totalUs = state.requestedAt.time_since_epoch().count() == 0
        ? 0u
        : static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - state.requestedAt).count());

    Q6H_LOGI("Q20.13 CELL READY: cell=(%d,%d) enteringShapes=%zu replacedShapes=%zu liveShapes=%zu deferredDeletes=%zu placements=%zu workerUs=%llu gpuUs=%llu retireQueueUs=%llu maxTextureStepUs=%llu maxShapeStepUs=%llu totalUs=%llu publication=global-fair-queue warmRadius=3",
             state.gridX, state.gridY, entering, retired, gObjects.size(),
             gWorldStreaming.deferredGpuDeletes.size(), state.placements.size(),
             static_cast<unsigned long long>(state.workerUs),
             static_cast<unsigned long long>(state.gpuUs),
             static_cast<unsigned long long>(retireQueueUs),
             static_cast<unsigned long long>(state.maxTextureGpuUs),
             static_cast<unsigned long long>(state.maxShapeGpuUs),
             static_cast<unsigned long long>(totalUs));
}

bool Q2013AdvanceCellGpuSliceQ19(
        Q1900CellStateQ19& state,
        int32_t actualGridX, int32_t actualGridY,
        size_t& globalBytes) {
    if (!Fo3AcceptsScenePublication(state.publication)) return false;
    const auto sliceStarted = std::chrono::steady_clock::now();
    const size_t sliceStartBytes = globalBytes;
    bool didWork = false;
    const int cheb =
        std::max(std::abs(state.gridX - actualGridX),
                 std::abs(state.gridY - actualGridY));
    const bool urgent = cheb <= Q1900_RESIDENT_RADIUS_Q19;
    const size_t sliceByteBudget =
        urgent ? Q1960_GPU_BYTES_PER_FRAME_URGENT
               : Q1960_GPU_BYTES_PER_FRAME;
    const uint64_t sliceTimeBudgetUs = urgent ? 1400u : 950u;

    while (state.textureCursor < state.textures.size()) {
        if(!fqloading::Allow())return false;
        fqloading::WorkScope operation("cell-texture-step");
        Q1960AdvanceTextureQ19(state, globalBytes);
        didWork = true;
        if (globalBytes - sliceStartBytes >= sliceByteBudget ||
            Q1960ElapsedUsQ19(sliceStarted) >= sliceTimeBudgetUs) return false;
        if (state.q1960TextureUpload.active) continue;
    }
    while (state.gpuCursor < state.cpu.size()) {
        if(!fqloading::Allow())return false;
        fqloading::WorkScope operation("cell-shape-step");
        Q1960AdvanceShapeQ19(state, globalBytes);
        didWork = true;
        if (globalBytes - sliceStartBytes >= sliceByteBudget ||
            Q1960ElapsedUsQ19(sliceStarted) >= sliceTimeBudgetUs) return false;
        if (state.q1960ShapeUpload.active) continue;
    }

    if (state.textureCursor >= state.textures.size() &&
        state.gpuCursor >= state.cpu.size() &&
        !state.q1960TextureUpload.active &&
        !state.q1960ShapeUpload.active) {
        Q1900CommitCellVisualsQ19(state);
        return true;
    }
    if (didWork) {
        Q6H_LOGI("Q20.13 CELL GPU SLICE: cell=(%d,%d) cheb=%d textures=%zu/%zu shapes=%zu/%zu staged=%zu sliceBytes=%zu sliceBudget=%zu sliceTimeUs=%llu",
                 state.gridX, state.gridY, cheb,
                 state.textureCursor, state.textures.size(),
                 state.gpuCursor, state.cpu.size(), state.stagedGpu.size(),
                 globalBytes - sliceStartBytes, sliceByteBudget,
                 static_cast<unsigned long long>(Q1960ElapsedUsQ19(sliceStarted)));
    }
    return false;
}

void Q1900AdvanceGpuQ19(int32_t actualGridX, int32_t actualGridY) {
    std::vector<Q1900CellStateQ19*> uploading;
    uploading.reserve(gWorldStreaming.cells.size());
    for (auto& entry : gWorldStreaming.cells)
        if (entry.second.stage == Q1900CellStageQ19::Uploading)
            uploading.push_back(&entry.second);
    if (uploading.empty()) return;

    std::sort(uploading.begin(), uploading.end(),
              [&](const Q1900CellStateQ19* a, const Q1900CellStateQ19* b) {
        const int pa = Q1900CellPriorityQ19(*a, actualGridX, actualGridY);
        const int pb = Q1900CellPriorityQ19(*b, actualGridX, actualGridY);
        if (pa != pb) return pa < pb;
        return a->requestedAt < b->requestedAt;
    });

    const bool q2015Loading = IsFo3LoadingVisible();
    const uint64_t q2015GlobalGpuBudgetUs =
        q2015Loading ? 4200u : 1200u;
    const size_t q2015GlobalGpuBytes =
        q2015Loading ? 3u * 1024u * 1024u : 1024u * 1024u;
    const size_t q2015GpuCellsPerFrame =
        q2015Loading ? 6u : 3u;
    const auto frameStarted = std::chrono::steady_clock::now();
    size_t globalBytes = 0u;
    size_t serviced = 0u;
    for (Q1900CellStateQ19* state : uploading) {
        if (!state || state->stage != Q1900CellStageQ19::Uploading) continue;
        if (serviced >= q2015GpuCellsPerFrame ||
            globalBytes >= q2015GlobalGpuBytes ||
            Q1960ElapsedUsQ19(frameStarted) >= q2015GlobalGpuBudgetUs) break;
        Q2013AdvanceCellGpuSliceQ19(*state, actualGridX, actualGridY, globalBytes);
        ++serviced;
    }
    if (uploading.size() > 1u) {
        static size_t q2015LastUploadCount = SIZE_MAX;
        static uint64_t q2015UploadHeartbeat = 0u;
        ++q2015UploadHeartbeat;
        if (uploading.size() != q2015LastUploadCount ||
            (q2015UploadHeartbeat % 120u) == 0u) {
            q2015LastUploadCount = uploading.size();
            Q6H_LOGI("Q20.15 GPU QUEUE: uploading=%zu serviced=%zu frameBytes=%zu elapsedUs=%llu globalBytes=%zu globalBudgetUs=%llu loading=%d log=state-change-or-heartbeat",
                     uploading.size(), serviced, globalBytes,
                     static_cast<unsigned long long>(Q1960ElapsedUsQ19(frameStarted)),
                     q2015GlobalGpuBytes,
                     static_cast<unsigned long long>(q2015GlobalGpuBudgetUs),
                     q2015Loading ? 1 : 0);
        }
    }
}

constexpr int Q1900_COLLISION_RADIUS=1;
bool Q1900CollectCollisionWindowQ19(
        int32_t centreX, int32_t centreY,
        std::vector<Fo3WorldPlacement>& placements) {
    placements.clear();
    std::unordered_set<uint32_t> refs;
    for (int dy = -Q1900_COLLISION_RADIUS; dy <= Q1900_COLLISION_RADIUS; ++dy) {
        for (int dx = -Q1900_COLLISION_RADIUS; dx <= Q1900_COLLISION_RADIUS; ++dx) {
            const auto found = gWorldStreaming.cells.find(
                Q1900CellKeyQ19(centreX + dx, centreY + dy));
            if (found == gWorldStreaming.cells.end() ||
                !Fo3AcceptsScenePublication(found->second.publication) ||
                !found->second.metadataReady ||
                !found->second.collisionPrimed) {
                return false;
            }
            for (const Fo3WorldPlacement& placement :
                 found->second.placements) {
                if (placement.refFormId == 0u ||
                    !refs.insert(placement.refFormId).second ||
                    Q74ShouldSkipPlacement(placement)) continue;
                placements.push_back(placement);
            }
        }
    }
    return true;
}

void Q1930RunCollisionSnapshotTaskQ19(
        const std::shared_ptr<Q1930CollisionSnapshotTaskQ19>& task) {
    const auto started = std::chrono::steady_clock::now();
    task->success = PrepareFo3CollisionSnapshotQ1930(
        task->placements,
        task->originX,
        task->originY,
        task->originZ,
        SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE,
        &task->snapshotToken);
    task->prepareUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - started).count());
    task->ready.store(true, std::memory_order_release);
}

void Q1900TryPublishCollisionQ19(int32_t actualGridX, int32_t actualGridY) {
    if(Fo3ResidentAssetLaneBlocked())return;
    if (gWorldStreaming.collisionCentreValid &&
        gWorldStreaming.collisionCentreX == actualGridX &&
        gWorldStreaming.collisionCentreY == actualGridY) {
        return;
    }

    if (gWorldStreaming.collisionTask) {
        if (!gWorldStreaming.collisionTask->ready.load(std::memory_order_acquire))
            return;

        const auto task = gWorldStreaming.collisionTask;
        gWorldStreaming.collisionTask.reset();

        const bool stale =
            !Fo3AcceptsScenePublication(task->publication) ||
            task->contextSerial != gWorldStreaming.contextSerial ||
            task->centreX != actualGridX ||
            task->centreY != actualGridY;
        if (stale) {
            DiscardFo3CollisionSnapshotQ1930(task->snapshotToken);
            Q6H_LOGW("Q19.3 COLLISION SNAPSHOT STALE: preparedCentre=(%d,%d) actual=(%d,%d) prepareUs=%llu action=discard oldCollisionRetained=1",
                     task->centreX, task->centreY,
                     actualGridX, actualGridY,
                     static_cast<unsigned long long>(task->prepareUs));
        } else if (task->success && task->snapshotToken != 0u) {
            uint64_t swapUs = 0u;
            const bool ready = PublishFo3CollisionSnapshotQ1930(
                task->snapshotToken, &swapUs);
            if (ready) {
                const auto snapshot=gFo3ScenePublication.Snapshot();
                gWorldStreaming.collisionDamageRevision=snapshot?snapshot->damageModelRevision:0;
                gWorldStreaming.collisionCentreValid = true;
                gWorldStreaming.collisionCentreX = actualGridX;
                gWorldStreaming.collisionCentreY = actualGridY;
            }
            Q6H_LOGI("Q19.3 COLLISION PUBLISH: centre=(%d,%d) placements=%zu ready=%d prepareUs=%llu swapUs=%llu source=prepared-snapshot derivedReadyAtPublish=1 oldCollisionLiveDuringPrepare=1",
                     actualGridX, actualGridY, task->placements.size(),
                     ready ? 1 : 0,
                     static_cast<unsigned long long>(task->prepareUs),
                     static_cast<unsigned long long>(swapUs));
            return;
        } else {
            Q6H_LOGE("Q19.3 COLLISION SNAPSHOT FAILED: centre=(%d,%d) placements=%zu prepareUs=%llu oldCollisionRetained=1",
                     task->centreX, task->centreY,
                     task->placements.size(),
                     static_cast<unsigned long long>(task->prepareUs));
        }
    }

    // Q20.11: collision snapshot assembly is expensive and shares the same
    // serialized asset lane as visible CELL work. Do not start a new snapshot
    // while any radius-2 visual CELL is still missing.
    for (const auto& entry : gWorldStreaming.cells) {
        const Q1900CellStateQ19& state = entry.second;
        const int dx = std::abs(state.gridX - actualGridX);
        const int dy = std::abs(state.gridY - actualGridY);
        if (std::max(dx, dy) <= Q1900_RESIDENT_RADIUS_Q19 &&
            state.wanted && !state.visualReady) {
            return;
        }
    }

    // Keep one serialized background asset job at a time. The transformed REFR
    // cache is shared with CELL prewarming and was designed for single-writer use.
    if (Q1900AnyCellWorkerQ19() || gWorldStreaming.collisionTask ||
        Q1970AnyLodWorkerQ19() || IsFo3TerrainStreamingCpuBusyQ2000()) return;

    std::vector<Fo3WorldPlacement> placements;
    if (!Q1900CollectCollisionWindowQ19(
            actualGridX, actualGridY, placements)) return;

    auto task = std::make_shared<Q1930CollisionSnapshotTaskQ19>();
    task->publication = gWorldStreaming.publication;
    task->contextSerial = gWorldStreaming.contextSerial;
    task->centreX = actualGridX;
    task->centreY = actualGridY;
    task->originX = gWorldStreaming.originX;
    task->originY = gWorldStreaming.originY;
    task->originZ = gWorldStreaming.originZ;
    task->placements = std::move(placements);
    gWorldStreaming.collisionTask = task;

    Q6H_LOGI("Q19.3 COLLISION SNAPSHOT START: centre=(%d,%d) placements=%zu oldCollisionRetained=1 thread=serialized-asset-worker",
             actualGridX, actualGridY, task->placements.size());
    std::thread([task]() { Q1930RunCollisionSnapshotTaskQ19(task); }).detach();
}

void Q1900MaintainTerrainQ19(int32_t actualGridX, int32_t actualGridY) {
    if(Fo3ResidentAssetLaneBlocked())return;
    int32_t residentX = actualGridX;
    int32_t residentY = actualGridY;
    const bool haveResident =
        GetFo3TerrainResidentCentreQ2000(&residentX, &residentY);

    // Detailed radius-2 visuals normally get the serialized CPU lane first.
    // If LAND is two or more cells behind, however, it becomes safety-critical
    // and may take the next idle lane turn. Q20 itself only moves one CELL per
    // completed terrain target, so a normal shift remains 42 retained + 7 new.
    bool urgentVisualRequest = false;
    for (const auto& entry : gWorldStreaming.cells) {
        const Q1900CellStateQ19& state = entry.second;
        if (state.visualReady) continue;
        if (state.stage != Q1900CellStageQ19::Requested) continue;
        if (std::max(std::abs(state.gridX - actualGridX),
                     std::abs(state.gridY - actualGridY)) <=
            Q1900_RESIDENT_RADIUS_Q19) {
            urgentVisualRequest = true;
            break;
        }
    }

    const int terrainLag = haveResident
        ? std::max(std::abs(actualGridX - residentX),
                   std::abs(actualGridY - residentY))
        : 0;
    const bool serializedLaneIdle =
        !Q1900AnyCellWorkerQ19() && !gWorldStreaming.collisionTask &&
        !Q1970AnyLodWorkerQ19() && !IsFo3TerrainStreamingCpuBusyQ2000();
    const bool allowTerrainCpu =
        serializedLaneIdle && (!urgentVisualRequest || terrainLag >= 2);

    UpdateFo3TerrainStreamingQ2000(
        gExteriorWorldspaceQ1890,
        actualGridX, actualGridY,
        gExteriorOriginXQ1890,
        gExteriorOriginYQ1890,
        gExteriorOriginZQ1890,
        SCENE_FORWARD, FLOOR_Y, FO3_UNITS_PER_METRE,
        allowTerrainCpu);

    if (GetFo3TerrainResidentCentreQ2000(&residentX, &residentY)) {
        gWorldStreaming.terrainCentreValid = true;
        gWorldStreaming.terrainCentreX = residentX;
        gWorldStreaming.terrainCentreY = residentY;
    }
}

void Q2015DiscardCellUploadQ19(Q1900CellStateQ19& state) {
    if (state.q1960TextureUpload.id != 0u) {
        glDeleteTextures(1, &state.q1960TextureUpload.id);
    }
    state.q1960TextureUpload = {};

    if (state.q1960ShapeUpload.active) {
        Q1910QueueGpuDeleteQ19(state.q1960ShapeUpload.gpu);
    }
    state.q1960ShapeUpload = {};

    for (GpuObject& object : state.stagedGpu) {
        Q1910QueueGpuDeleteQ19(object);
    }
    state.stagedGpu.clear();
    state.cpu.clear();
    state.textures.clear();
}

void Q1900RetireFarCellsQ19(int32_t actualGridX, int32_t actualGridY) {
    if (actualGridX == gWorldStreaming.lastActualX &&
        actualGridY == gWorldStreaming.lastActualY) return;
    gWorldStreaming.lastActualX = actualGridX;
    gWorldStreaming.lastActualY = actualGridY;

    // Water follows the same logical CELL centre as the visual streamer. The
    // expensive ESM catalogue is cached inside Q20.9, so recentering is only a
    // small in-memory filter after the first worldspace load.
    const float q2010WaterX =
        (static_cast<float>(actualGridX) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
    const float q2010WaterY =
        (static_cast<float>(actualGridY) + 0.5f) * Q1890_EXTERIOR_CELL_SIZE;
    LoadFo3WaterSceneQ2070(
        gExteriorWorldspaceQ1890, q2010WaterX, q2010WaterY);

    const auto retireStarted = std::chrono::steady_clock::now();
    size_t retiredShapes = 0u;
    const size_t oldLive = gObjects.size();
    size_t write = 0u;

    gFo3VisualPublication.Changed();
    // Q19.1: one O(n) compaction. Outgoing shapes stop drawing immediately,
    // but their GL objects are destroyed later under a tiny frame budget.
    for (size_t read = 0u; read < oldLive; ++read) {
        GpuObject& object = gObjects[read];
        const int dx = std::abs(object.q1970GridX - actualGridX);
        const int dy = std::abs(object.q1970GridY - actualGridY);
        const auto q2021Cell = gWorldStreaming.cells.find(
            Q1900CellKeyQ19(
                object.q1970GridX, object.q1970GridY));
        const bool q2021Wanted =
            q2021Cell != gWorldStreaming.cells.end() &&
            q2021Cell->second.wanted;
        const bool retire =
            !object.q1990NativeLod &&
            std::max(dx, dy) > Q1900_CACHE_RADIUS_Q19 &&
            !q2021Wanted;
        if (retire) {
            Q1910QueueGpuDeleteQ19(object);
            ++retiredShapes;
            continue;
        }
        if (write != read) {
            gObjects[write] = std::move(object);
            object.vbo = 0u;
            object.vao = 0u;
        }
        ++write;
    }
    gObjects.resize(write);

    // In-flight visual workers own their CELL state until the render thread
    // consumes the completed task.
    size_t retiredStaged = 0u;
    for (auto it = gWorldStreaming.cells.begin(); it != gWorldStreaming.cells.end();) {
        const int dx = std::abs(it->second.gridX - actualGridX);
        const int dy = std::abs(it->second.gridY - actualGridY);
        const bool outsideWarm =
            std::max(dx, dy) > Q2013_WARM_RADIUS_Q19;
        if (!Q1900CellWorkerOwnsQ19(it->first) &&
            outsideWarm && !it->second.wanted) {
            if (it->second.stage == Q1900CellStageQ19::Uploading) {
                retiredStaged += it->second.stagedGpu.size();
                Q2015DiscardCellUploadQ19(it->second);
            } else {
                for (GpuObject& object : it->second.stagedGpu) {
                    Q1910QueueGpuDeleteQ19(object);
                    ++retiredStaged;
                }
            }
            it = gWorldStreaming.cells.erase(it);
        } else {
            ++it;
        }
    }

    const uint64_t retireQueueUs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - retireStarted).count());
    Q1900LogLifetimeQ19(0, retiredShapes);
    if (retiredShapes) Q6H_LOGI("DETAIL COMMIT kind=retire before=%zu retained=%zu entered=0 retired=%zu finalLive=%zu balance=%d",
        oldLive,oldLive-retiredShapes,retiredShapes,gObjects.size(),gObjects.size()==oldLive-retiredShapes);
    if (retiredShapes > 0u || retiredStaged > 0u) {
        gSceneReady = !gObjects.empty();
        gShadowDirtyQ1050 = true;
        Q6H_LOGI("Q19.1 CELL RETIRE QUEUED: actual=(%d,%d) retiredLiveShapes=%zu retiredStagedShapes=%zu liveShapes=%zu deferredDeletes=%zu cacheRadius=%d queueUs=%llu algorithm=single-pass-compact+deferred-gl-delete",
                 actualGridX, actualGridY, retiredShapes, retiredStaged,
                 gObjects.size(), gWorldStreaming.deferredGpuDeletes.size(),
                 Q2013_WARM_RADIUS_Q19,
                 static_cast<unsigned long long>(retireQueueUs));
    }
}

const char* Q1900CellStageNameQ19(Q1900CellStageQ19 stage) {
    switch (stage) {
        case Q1900CellStageQ19::Ready: return "ready";
        case Q1900CellStageQ19::Requested: return "requested";
        case Q1900CellStageQ19::Worker: return "worker";
        case Q1900CellStageQ19::Uploading: return "uploading";
        case Q1900CellStageQ19::Failed: return "failed";
    }
    return "unknown";
}

void Q1900UpdateCellStreamingQ19(
        float gameX, float gameY,
        int32_t actualGridX, int32_t actualGridY) {
    if(Fo3ResidentAssetLaneBlocked())return;
    // Until the live mutation coordinator can prepare the entire replacement,
    // fail closed. Do not seed the old visible window as a new revision or mix
    // current-state metadata with old visuals/collision. Existing live resources
    // stay owned by their published scene; finished stale work is reclaimed.
    if (!Fo3AcceptsScenePublication(gFo3ScenePublication.Stamp())) {
        Q1900ConsumeWorkerQ19();
        for (auto& entry : gWorldStreaming.cells) {
            auto& state = entry.second;
            if (state.stage != Q1900CellStageQ19::Uploading) continue;
            Q2015DiscardCellUploadQ19(state);
            state.textureCursor = state.gpuCursor = 0u;
            state.stage = Q1900CellStageQ19::Requested;
        }
        if (gWorldStreaming.collisionTask &&
            gWorldStreaming.collisionTask->ready.load(std::memory_order_acquire)) {
            DiscardFo3CollisionSnapshotQ1930(gWorldStreaming.collisionTask->snapshotToken);
            gWorldStreaming.collisionTask.reset();
        }
        Q1910DrainDeferredGpuDeletesQ19(false);
        return;
    }
    if (Q1900ContextChangedQ19())
        Q1900ResetCellsQ19(actualGridX, actualGridY);

    Q1900ConsumeWorkerQ19();
    Q1900EnsureWantedCellsQ19(gameX, gameY, actualGridX, actualGridY);
    Q1910DrainDeferredGpuDeletesQ19(false);
    Q1900AdvanceGpuQ19(actualGridX, actualGridY);
    Q1900TryPublishCollisionQ19(actualGridX, actualGridY);
    Q1900MaintainTerrainQ19(actualGridX, actualGridY);
    Q1900RetireFarCellsQ19(actualGridX, actualGridY);
    Q1900LaunchWorkerQ19(actualGridX, actualGridY);

    bool pendingVisual = false;
    size_t readyCells = 0u;
    size_t requestedCells = 0u;
    for (const auto& entry : gWorldStreaming.cells) {
        const Q1900CellStateQ19& state = entry.second;
        if (state.visualReady) ++readyCells;
        if (state.stage == Q1900CellStageQ19::Requested ||
            state.stage == Q1900CellStageQ19::Worker ||
            state.stage == Q1900CellStageQ19::Uploading) {
            ++requestedCells;
            if (!state.visualReady) pendingVisual = true;
        }
    }
    gExteriorStreamBusyQ1890 =
        Q1900AnyCellWorkerQ19() ||
        gWorldStreaming.collisionTask != nullptr ||
        IsFo3TerrainStreamingBusyQ2000() ||
        pendingVisual;

    // Logical centre follows the player; residency is now CELL-specific rather
    // than represented by a single 5x5 generation centre.
    gExteriorWindowGridXQ1890 = actualGridX;
    gExteriorWindowGridYQ1890 = actualGridY;

    static int32_t lastStatusX = INT32_MIN;
    static int32_t lastStatusY = INT32_MIN;
    static bool lastReady = true;
    const auto active = gWorldStreaming.cells.find(
        Q1900CellKeyQ19(actualGridX, actualGridY));
    const bool activeReady =
        active != gWorldStreaming.cells.end() && active->second.visualReady;
    if (actualGridX != lastStatusX || actualGridY != lastStatusY ||
        activeReady != lastReady) {
        const char* stage = active == gWorldStreaming.cells.end()
            ? "absent" : Q1900CellStageNameQ19(active->second.stage);
        Q6H_LOGI("Q19 ACTIVE CELL: cell=(%d,%d) ready=%d stage=%s readyCells=%zu trackedCells=%zu pendingCells=%zu lodKeptUntilReady=%d noGenerationCancel=1",
                 actualGridX, actualGridY, activeReady ? 1 : 0, stage,
                 readyCells, gWorldStreaming.cells.size(), requestedCells,
                 activeReady ? 0 : 1);
        lastStatusX = actualGridX;
        lastStatusY = actualGridY;
        lastReady = activeReady;
    }
}
