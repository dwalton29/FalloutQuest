// Included after the stereo camera and scene lists are defined.
namespace q241 {
using Clock=std::chrono::steady_clock;
constexpr uint32_t MaxTests=40000;
constexpr double BuildBudgetUs=900,TotalBudgetUs=1500;
fo3occ::TiledBuffer eyes[2];
fo3occ::ScreenBins walls[2];
uint32_t wallHidden=0;
Clock::time_point buildStarted;
double phaseBudgetUs=BuildBudgetUs;
uint64_t generation=0,frame=~uint64_t{0},revision=0;
const GpuObject* storage=nullptr;
size_t objectCount=0;
float matrices[2][16]{};
uint32_t world=0,tests=0,tested=0,hidden=0,candidates=0,cooldown=0;
uint64_t hiddenCorners=0;
double buildUs=0,testUs=0;
bool active=false,stopped=false;
bool Enabled() {
    static const bool enabled=[] {
        char value[PROP_VALUE_MAX]{};
        __system_property_get("debug.falloutquest.occlusion",value);
        return std::strcmp(value,"1")==0;
    }();
    return enabled;
}
double Us(Clock::time_point start) {
    return std::chrono::duration<double,std::micro>(Clock::now()-start).count();
}
bool Static(const GpuObject& o) {
    return !o.q220LooseObject&&!o.physicalWeapon&&!o.q2400SwingDoor&&
           !o.q210PlayerBody&&!o.q230NpcActor&&!o.skinMode&&!o.scriptAnimated&&
           (o.q1990NativeLod||o.baseRecordType=="STAT"||o.baseRecordType=="SCOL"||o.baseRecordType=="TREE");
}
void Add(const fo3occ::Point* points,unsigned n,bool twoSided=false,bool clockwise=false) {
    ++candidates;
    for(unsigned eye=0;eye<2;++eye) {
        fo3occ::Polygon p;
        if(fo3occ::ProjectPolygon(gStereoMvp[eye],points,n,twoSided,clockwise,p))eyes[eye].Add(p,[]{return Us(buildStarted)<phaseBudgetUs;});
    }
}
void Prepare() {
    if(!Enabled())return;
    const auto rev=gFo3VisualPublication.Revision();
    if(frame==gStereoFrame&&revision==rev&&storage==gObjects.data()&&
       objectCount==gObjects.size()&&world==gExteriorWorldspaceQ1890&&
       std::memcmp(matrices,gStereoMvp,sizeof(matrices))==0)return;
    const bool newFrame=frame!=gStereoFrame;
    if(newFrame) {
        if(buildUs>0) {
            if(buildUs+testUs>TotalBudgetUs)cooldown=30;
            else if(hiddenCorners<10000)cooldown=7;
            static uint64_t lastReport=0;
            if(gStereoFrame-lastReport>=60) {
                lastReport=gStereoFrame;
                Q6H_LOGI("Q284 TILED OCCLUSION: covered=%zu/%zu overflow=%zu/%zu rasterCells=%zu/%zu currentCamera=1",eyes[0].coveredCells,eyes[1].coveredCells,eyes[0].overflowCells,eyes[1].overflowCells,eyes[0].rasterCells,eyes[1].rasterCells);
                Q6H_LOGI("Q241 OCCLUSION: frame=%llu candidates=%u polygons=%zu/%zu testedShapes=%u hiddenShapes=%u hiddenCorners=%llu polygonTests=%u buildUs=%.1f testUs=%.1f stopped=%d cooldown=%u scope=main-stereo-static mirrors=independent distanceCut=0 gpuReadbacks=0",
                    (unsigned long long)frame,candidates,eyes[0].count,eyes[1].count,tested,hidden,
                    (unsigned long long)hiddenCorners,tests,buildUs,testUs,stopped,cooldown);
            }
        }
    }
    const auto prepareStarted=Clock::now();
    frame=gStereoFrame;revision=rev;storage=gObjects.data();objectCount=gObjects.size();world=gExteriorWorldspaceQ1890;
    std::memcpy(matrices,gStereoMvp,sizeof(matrices));
    ++generation;active=false;stopped=false;eyes[0].Clear();eyes[1].Clear();
    walls[0].Clear();walls[1].Clear();wallHidden=0;
    tests=tested=hidden=candidates=0;hiddenCorners=0;buildUs=testUs=0;
    if(!rev||!gStereoMvpReady||gFo3Environment.interior||!gExteriorStreamingActiveQ1890)return;
    if(newFrame&&cooldown){--cooldown;return;}
    const auto start=prepareStarted;buildStarted=start;
    // First collect architecture for both eyes. A near wall can cover
    // thousands of tiles, so don't spend the second eye's budget on the first.
    constexpr double wallBudgetUs=BuildBudgetUs*.36;
    // At most 64 static source shapes, each with <=16 original triangles.
    // The pointer list is rebuilt only with normal visual publication.
    size_t selected=0,visited=0;
    for(const auto* source:gOccluderFrameOrder) {
        if((++visited%32)==0&&Us(start)>wallBudgetUs)break;
        const auto& o=*source;
        if(!Static(o)||!o.occluders||!Q1970ShouldRenderFullDetail(o)||!Q2015AabbVisible(o))continue;
        if(!o.scriptVisible||o.scriptAnimated||Fo3WorldReferenceHidden(o.refFormId))continue;
        if(world==0x3Cu&&gQ2021PlayerSceneValid) {
            // Alpha-to-coverage LOD fades are holes, not solid occluders.
            const float dx=std::max(std::fabs(o.minX-gQ2021PlayerSceneX),std::fabs(o.maxX-gQ2021PlayerSceneX));
            const float dz=std::max(std::fabs(o.minZ-gQ2021PlayerSceneZ),std::fabs(o.maxZ-gQ2021PlayerSceneZ));
            const float limit=o.q2025LandscapeRock&&!o.q2025VisibleWhenDistant ? Q2025_ROCK_FADE_START_M : Q2021_DETAIL_FADE_START_M;
            if(dx*dx+dz*dz>=(limit-0.5f)*(limit-0.5f))continue;
        }
        const bool two=o.stencilDrawModePresent&&o.stencilDrawMode==3;
        const bool clockwise=o.stencilDrawModePresent&&o.stencilDrawMode==2;
        for(const auto& t:*o.occluders){
            ++candidates;
            for(unsigned eye=0;eye<2;++eye){
                fo3occ::Polygon p;
                if(fo3occ::ProjectPolygon(gStereoMvp[eye],t.p,t.count,two,clockwise,p)&&p.area>.0001f)
                    walls[eye].Add(p);
            }
        }
        if(++selected>=64||Us(start)>wallBudgetUs)break;
    }
    for(auto& wall:walls)wall.Build();
    phaseBudgetUs=BuildBudgetUs*.70;
    for(size_t i=0;i<std::max(walls[0].count,walls[1].count)&&Us(start)<phaseBudgetUs;++i)
        for(unsigned eye=0;eye<2;++eye)if(i<walls[eye].count)
            eyes[eye].Add(walls[eye].polygons[i],[]{return Us(buildStarted)<phaseBudgetUs;});
    // Published LAND only. Two closest resident CELLs, interior quads only:
    // border heights can be stitched differently from grounding heights.
    struct Cell {const Fo3TerrainCellQ76* land=nullptr;float distance=1e30f;};
    std::array<Cell,2> nearest{};
    const float gx=gExteriorOriginXQ1890+gFo3EyePosition[0]*70.f;
    const float gy=gExteriorOriginYQ1890-gFo3EyePosition[2]*70.f;
    const int cx=int(std::floor(gx/4096.f)),cy=int(std::floor(gy/4096.f));
    for(int y=cy-1;y<=cy+1&&Us(start)<=BuildBudgetUs;++y)for(int x=cx-1;x<=cx+1;++x) {
        const auto* cell=GetFo3TerrainOcclusionCellQ241(world,x,y,
            gExteriorOriginXQ1890,gExteriorOriginYQ1890,gExteriorOriginZQ1890);
        if(!cell)continue;
        const float dx=(x+.5f)*4096.f-gx,dy=(y+.5f)*4096.f-gy,d=dx*dx+dy*dy;
        if(d<nearest[0].distance){nearest[1]=nearest[0];nearest[0]={cell,d};}
        else if(d<nearest[1].distance)nearest[1]={cell,d};
    }
    // Interleave both CELLs using the remaining time for terrain coverage.
    phaseBudgetUs=BuildBudgetUs;
    for(int radius=0;radius<31&&Us(start)<phaseBudgetUs;++radius)for(const auto& entry:nearest){
        if(!entry.land)continue;
        const auto& cell=*entry.land;
        const int centreX=std::clamp(int(std::floor((gx-cell.gridX*4096.f)/128.f)),1,30);
        const int centreY=std::clamp(int(std::floor((gy-cell.gridY*4096.f)/128.f)),1,30);
        auto visit=[&](int x,int y){
            if(x<1||x>30||y<1||y>30||Us(start)>=phaseBudgetUs)return;
            const unsigned quadrant=(y>=16?2:0)+(x>=16?1:0);
            if(cell.forceHideMask&(1u<<quadrant))return;
            auto point=[&](int px,int py)->fo3occ::Point{
                return {(cell.gridX*4096.f+px*128.f-gExteriorOriginXQ1890)/70.f,
                    FLOOR_Y+(cell.heights[py*33+px]-gExteriorOriginZQ1890)/70.f,
                    SCENE_FORWARD-(cell.gridY*4096.f+py*128.f-gExteriorOriginYQ1890)/70.f};
            };
            const fo3occ::Point points[]{point(x,y),point(x+1,y),point(x+1,y+1),point(x,y+1)};Add(points,4);
        };
        if(!radius){visit(centreX,centreY);continue;}
        for(int x=-radius;x<=radius;++x){visit(centreX+x,centreY-radius);visit(centreX+x,centreY+radius);}
        for(int y=-radius+1;y<radius;++y){visit(centreX-radius,centreY+y);visit(centreX+radius,centreY+y);}
    }
    buildUs=Us(start);
    active=(walls[0].count||eyes[0].coveredCells)&&(walls[1].count||eyes[1].coveredCells);
}
}

bool Q241Hidden(const GpuObject& object) {
    using namespace q241;
    if(!active||frame!=gStereoFrame||world!=gExteriorWorldspaceQ1890||
       IsFo3LoadingVisible()||gWaterReflectionPassQ2090||!Static(object))return false;
    if(object.occlusionGeneration==generation)return object.occlusionHidden;
    object.occlusionGeneration=generation;object.occlusionHidden=false;
    // Reserve the final few microseconds for the last stereo query. Reaching
    // the cap normally should not trigger the 30-frame overrun cooldown.
    if(stopped||tests>=MaxTests||buildUs+testUs>=TotalBudgetUs-16){stopped=true;return false;}
    const auto start=Clock::now();++tested;
    const questrender::Bounds b{object.minX,object.maxX,object.minY,object.maxY,object.minZ,object.maxZ};
    bool covered=true,wallOnly=true;
    for(unsigned eye=0;eye<2&&covered;++eye) {
        fo3occ::Rect r;
        if(!fo3occ::ProjectBounds(gStereoMvp[eye],b,r)){covered=false;break;}
        if(walls[eye].Hidden(r,tests,MaxTests))continue;
        wallOnly=false;
        covered=eyes[eye].coveredCells&&eyes[eye].Hidden(r,tests,MaxTests);
    }
    if(covered){wallHidden+=wallOnly;object.occlusionHidden=true;++hidden;hiddenCorners+=object.vertexCount;}
    testUs+=Us(start);return covered;
}
