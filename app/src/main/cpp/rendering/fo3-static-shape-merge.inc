// Build small render batches within one immutable placement. The first authored
// shape index and contiguous run length identify the exact shared mesh.
bool StaticShapeMergeEnabled() {
#ifdef __ANDROID__
    static const bool enabled = [] {
        char value[PROP_VALUE_MAX]{};
        __system_property_get("debug.falloutquest.scenery_merge", value);
        return std::strcmp(value, "0") != 0;
    }();
    return enabled;
#else
    return true;
#endif
}

bool MergeableStaticShape(const Fo3StaticNifMesh& m) {
    const size_t n = m.positions.size()/3;
    return !m.skinned && !m.dismemberSkin && m.destructionBody == UINT32_MAX &&
        !m.RefractionOnly() && !m.noLightingFalloff && !m.alphaBlend &&
        !m.alphaTest && m.alpha == 1.f && (m.shaderFlags1 & 0x80000000u) &&
        (m.shaderFlags2 & 1u) && !(m.shaderFlags1 &
        (0x04000000u | fo3emittance::EXTERNAL_EMITTANCE_SHADER_FLAG)) &&
        n > 0 && m.positions.size() == 3*n && m.normals.size() == 3*n &&
        m.tangents.size() == 3*n && m.bitangents.size() == 3*n &&
        m.texcoords.size() == 2*n && (m.vertexColors.empty() || m.vertexColors.size() == 4*n) &&
        !m.indices.empty() && m.indices.size()%3 == 0 &&
        std::all_of(m.indices.begin(), m.indices.end(), [n](uint32_t i){return i < n;});
}

bool SameStaticMaterial(const Fo3StaticNifMesh& a, const Fo3StaticNifMesh& b) {
    auto material = [](const Fo3StaticNifMesh& m) {
        return std::tie(m.shaderType,m.shaderFlags1,m.shaderFlags2,m.diffuseTexturePath,
            m.normalTexturePath,m.glowTexturePath,m.environmentCubeTexturePath,
            m.environmentMaskTexturePath,m.environmentMapScale,m.emissiveMult,m.glossiness,
            m.noLighting,m.stencilDrawModePresent,m.stencilDrawMode,m.alphaPropertyPresent,
            m.alphaThreshold,m.alphaSourceBlend,m.alphaDestBlend);
    };
    return material(a) == material(b) && a.vertexColors.empty() == b.vertexColors.empty() &&
        std::equal(a.specularColor,a.specularColor+3,b.specularColor) &&
        std::equal(a.emissiveColor,a.emissiveColor+3,b.emissiveColor);
}

void AppendStaticShape(CpuObject& target, const CpuObject& source) {
    auto& dst = target.mesh;
    const auto& src = source.mesh;
    const uint32_t vertexBase = uint32_t(dst.positions.size()/3);
    for (uint32_t index : src.indices) dst.indices.push_back(vertexBase + index);
    auto append = [](auto& to, const auto& from){to.insert(to.end(), from.begin(), from.end());};
    append(dst.positions,src.positions);
    append(dst.normals,src.normals);
    append(dst.tangents,src.tangents);
    append(dst.bitangents,src.bitangents);
    append(dst.texcoords,src.texcoords);
    append(dst.vertexColors,src.vertexColors);
    append(target.positionsGame,source.positionsGame);
    append(target.normalsGame,source.normalsGame);
    append(target.tangentsGame,source.tangentsGame);
    append(target.bitangentsGame,source.bitangentsGame);
    ++target.mergedExtraShapes;
}

void MergeStaticShapeRuns(std::vector<CpuObject>& parts) {
    size_t kept = 0;
    bool previousEligible = false;
    Vec3 runLo{}, runHi{};
    for (auto& part : parts) {
        const bool eligible = MergeableStaticShape(part.mesh) && part.positionsGame.size() <= 8192;
        Vec3 lo{}, hi{};
        if (eligible) {
            lo = hi = part.positionsGame.front();
            for (const auto& p : part.positionsGame) {
                lo = {std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                hi = {std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
            }
        }
        if (previousEligible && eligible) {
            auto& previous = parts[kept-1];
            Vec3 low{std::min(lo.x,runLo.x),std::min(lo.y,runLo.y),std::min(lo.z,runLo.z)};
            Vec3 high{std::max(hi.x,runHi.x),std::max(hi.y,runHi.y),std::max(hi.z,runHi.z)};
            if (part.q2016ShapeIndex == previous.q2016ShapeIndex + previous.mergedExtraShapes + 1 &&
                high.x-low.x <= 512 && high.y-low.y <= 512 && high.z-low.z <= 512 &&
                previous.positionsGame.size() + part.positionsGame.size() <= 8192 &&
                SameStaticMaterial(previous.mesh,part.mesh)) {
                AppendStaticShape(previous,part);
                runLo = low;
                runHi = high;
                continue;
            }
        }
        previousEligible = eligible;
        runLo = lo;
        runHi = hi;
        if (&parts[kept] != &part) parts[kept] = std::move(part);
        ++kept;
    }
    parts.resize(kept);
}
