#include "fo3-rigid-world.h"
#include "rendering/performance-capture.h"
#include <btBulletDynamicsCommon.h>
#include <BulletDynamics/ConstraintSolver/btGeneric6DofSpring2Constraint.h>
#include <BulletCollision/NarrowPhaseCollision/btGjkPairDetector.h>
#include <BulletCollision/NarrowPhaseCollision/btGjkEpaPenetrationDepthSolver.h>
#include <BulletCollision/NarrowPhaseCollision/btPointCollector.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>
namespace fo3rigid {
namespace {
constexpr float MaxFrameSeconds=.064f;
btVector3 B(const V& v){return {v[0],v[1],v[2]};}
V A(const btVector3& v){return {float(v.x()),float(v.y()),float(v.z())};}
btTransform B(const M& m){btTransform t;t.setFromOpenGLMatrix(m.data());return t;}
M A(const btTransform& t){M m;t.getOpenGLMatrix(m.data());return m;}
bool Finite(const V& p){return std::all_of(p.begin(),p.end(),[](float x){return std::isfinite(x);});}
bool Finite(const M& m){return std::all_of(m.begin(),m.end(),[](float x){return std::isfinite(x);});}
btVector3 Nearest(const btVector3& p,const btVector3& a,const btVector3& b,const btVector3& c){
    const auto ab=b-a,ac=c-a,ap=p-a;const float d1=ab.dot(ap),d2=ac.dot(ap);
    if(d1<=0&&d2<=0)return a;const auto bp=p-b;const float d3=ab.dot(bp),d4=ac.dot(bp);
    if(d3>=0&&d4<=d3)return b;const float vc=d1*d4-d3*d2;if(vc<=0&&d1>=0&&d3<=0)return a+ab*(d1/(d1-d3));
    const auto cp=p-c;const float d5=ab.dot(cp),d6=ac.dot(cp);if(d6>=0&&d5<=d6)return c;
    const float vb=d5*d2-d1*d6;if(vb<=0&&d2>=0&&d6<=0)return a+ac*(d2/(d2-d6));
    const float va=d3*d6-d5*d4;if(va<=0&&(d4-d3)>=0&&(d5-d6)>=0)return b+(c-b)*((d4-d3)/((d4-d3)+(d5-d6)));
    const float denominator=va+vb+vc;if(std::abs(denominator)<1e-12f)return a;
    return a+ab*(vb/denominator)+ac*(vc/denominator);
}
struct SurfaceQuery:btTriangleCallback {
    btVector3 point,best,normal;float distance2;bool found=false;
    SurfaceQuery(btVector3 p,float radius):point(p),distance2(radius*radius){}
    void processTriangle(btVector3* t,int,int)override{
        const auto q=Nearest(point,t[0],t[1],t[2]);const float d=(q-point).length2();
        if(d<=distance2){found=true;distance2=d;best=q;normal=point-q;if(normal.length2()>1e-10f)normal.normalize();else{normal=(t[1]-t[0]).cross(t[2]-t[0]);if(normal.length2()>1e-10f)normal.normalize();else normal={0,1,0};}}
    }
};
struct Entry {
    bool selectiveSweep=false, debris=false, supported=false;
    bool staticSupport=false,externalContact=false;
    float quietSeconds=0;
    btTransform restPose=btTransform::getIdentity();
    float sweepRadius=0, discreteTravelLimit=.008f;
    uint32_t ragdollActor=0,ragdollBone=0;float ragdollScale=1,ragdollRadius=0,ragdollThinRadius=0;
    btTransform principal=btTransform::getIdentity();
    std::unique_ptr<btTriangleMesh> mesh,visualMesh;
    std::unique_ptr<btBvhTriangleMeshShape> visualShape;
    std::vector<std::unique_ptr<btCollisionShape>> children;
    std::unique_ptr<btCollisionShape> shape;
    std::unique_ptr<btRigidBody> body;
};
}
struct World::Impl {
    btDefaultCollisionConfiguration config;
    btCollisionDispatcher dispatcher{&config};
    btDbvtBroadphase broad;
    struct Solver : btSequentialImpulseConstraintSolver {
        fqperf::BulletTick* tick=nullptr;
        btScalar solveGroup(btCollisionObject** bodies,int bodyCount,btPersistentManifold** manifolds,int manifoldCount,
                            btTypedConstraint** constraints,int constraintCount,const btContactSolverInfo& info,
                            btIDebugDraw* debug,btDispatcher* dispatcher) override {
            if(tick){
                for(int i=0;i<manifoldCount;++i){
                    const int points=manifolds[i]->getNumContacts();
                    if(points){++tick->contactManifolds;tick->contactPoints+=points;}
                }
                for(int i=0;i<constraintCount;++i){
                    const auto& joint=*constraints[i];
                    if(joint.isEnabled()&&joint.getRigidBodyA().getUserIndex()==2&&joint.getRigidBodyB().getUserIndex()==2)
                        ++tick->ragdollJoints;
                }
            }
            return btSequentialImpulseConstraintSolver::solveGroup(bodies,bodyCount,manifolds,manifoldCount,
                constraints,constraintCount,info,debug,dispatcher);
        }
    } solver;
    // Bullet's built-in CCD skips compound shapes. Sweep each fast capsule and
    // submit its predicted contact to the same island solver as the joints.
    struct Dynamics : btDiscreteDynamicsWorld {
        using btDiscreteDynamicsWorld::btDiscreteDynamicsWorld;
        void solveConstraints(btContactSolverInfo& info) override {
            FQ_PERF_SCOPE(BulletConstraints);
            btDiscreteDynamicsWorld::solveConstraints(info);
        }
        void createPredictiveContacts(btScalar dt) override {
            FQ_PERF_SCOPE(BulletPredictive);
            btDiscreteDynamicsWorld::createPredictiveContacts(dt);
            for(int i=0;i<m_nonStaticRigidBodies.size();++i){
                auto* body=m_nonStaticRigidBodies[i];
                if(!body->isActive()||body->getUserIndex()!=2)continue;
                const auto& entry=*static_cast<const Entry*>(body->getUserPointer());
                const float travel=dt*(body->getLinearVelocity().length()+body->getAngularVelocity().length()*entry.ragdollRadius);
                const float threshold=std::max(.002f,entry.ragdollThinRadius*.5f);
                if(fqperf::capture.recording){
                    // Retain the former speed-based request for before/after captures.
                    auto& f=fqperf::capture.current;
                    const unsigned request=unsigned(std::ceil(std::clamp(travel/threshold,1.f,8.f)));
                    if(request>f.ragdollRequested){
                        f.ragdollRequested=request;f.ragdollRequestActor=entry.ragdollActor;f.ragdollRequestBone=entry.ragdollBone;
                        f.ragdollApplied=1;f.ragdollApplyActor=entry.ragdollActor;f.ragdollApplyBone=entry.ragdollBone;
                    }
                }
                if(travel<threshold)continue;
                const auto from=body->getWorldTransform();
                btTransform to;body->predictIntegratedTransform(dt,to);
                auto* compound=static_cast<btCompoundShape*>(body->getCollisionShape());
                for(int c=0;c<compound->getNumChildShapes();++c){
                    const auto start=from*compound->getChildTransform(c),end=to*compound->getChildTransform(c);
                    struct Sweep : ClosestConvexResultCallback {
                        btRigidBody* body;
                        Sweep(btRigidBody* b,const btTransform& a,const btTransform& z):
                            ClosestConvexResultCallback(a.getOrigin(),z.getOrigin()),body(b){}
                        bool needsCollision(btBroadphaseProxy* proxy) const override {
                            auto* other=static_cast<btCollisionObject*>(proxy->m_clientObject);
                            return other!=body&&body->checkCollideWith(other)&&other->checkCollideWith(body)&&
                                ClosestConvexResultCallback::needsCollision(proxy);
                        }
                    } hit(body,start,end);
                    hit.m_collisionFilterGroup=4;hit.m_collisionFilterMask=7;
                    convexSweepTest(static_cast<btConvexShape*>(compound->getChildShape(c)),start,end,hit);
                    if(!hit.hasHit()||hit.m_closestHitFraction<=.001f)continue;
                    const auto normal=hit.m_hitNormalWorld;
                    const auto point=hit.m_hitPointWorld;
                    const auto lever=point-from.getOrigin();
                    const float closing=-body->getVelocityInLocalPoint(lever).dot(normal);
                    if(closing<=0)continue;
                    const float gap=closing*dt*hit.m_closestHitFraction;
                    const auto pointA=point+normal*gap;
                    auto* other=hit.m_hitCollisionObject;
                    auto* manifold=getDispatcher()->getNewManifold(body,other);
                    m_predictiveManifolds.push_back(manifold);
                    btManifoldPoint contact(from.invXform(pointA),other->getWorldTransform().invXform(point),normal,gap);
                    contact.m_positionWorldOnA=pointA;contact.m_positionWorldOnB=point;
                    contact.m_combinedFriction=gCalculateCombinedFrictionCallback(body,other);
                    manifold->addManifoldPoint(contact,true);
                }
            }
        }
    };
    Dynamics world{&dispatcher,&broad,&solver,&config};
    std::unordered_map<uint64_t,Entry> statics,bodies;
    struct Grip {uint64_t id=0;btTransform anchor,offset,target;btVector3 carryVelocity{0,0,0};std::unique_ptr<btGeneric6DofSpring2Constraint> constraint;};
    struct Ragdoll {
        float quietSeconds=0,boundedSeconds=0;
        std::vector<btTransform> restPose,boundedPose;
        std::vector<uint64_t> bodies;
        std::vector<std::unique_ptr<btTypedConstraint>> joints;
        void ResetRest(){
            quietSeconds=boundedSeconds=0;
            restPose.clear();boundedPose.clear();
        }
    };
    std::unordered_map<uint32_t,Ragdoll> ragdolls;
    std::vector<uint32_t> activeRagdolls;

    Grip grips[2];
    float accumulated=0;
    std::vector<std::pair<Entry*,btTransform>> previous;
    Impl() {
        // Keep Bullet's contact-expanded broadphase bounds for thin walls.
        // The scenery filter below prunes fixed/fixed pairs independently.
        world.setGravity({0,-9.80665f,0});
        world.getSolverInfo().m_numIterations=20;
        world.getSolverInfo().m_splitImpulse=true;
    }
    void ClipMotion(Entry& entry,const btTransform& from,const btTransform& to,const btCollisionObject* carriedCompanion=nullptr){
        auto& body=*entry.body;
        const float rotation=from.getRotation().angleShortestPath(to.getRotation());
        if((to.getOrigin()-from.getOrigin()).length2()<1e-8f&&rotation<.001f)return;
        struct Query:btCollisionWorld::ClosestConvexResultCallback{
            const btCollisionObject* self;const btCollisionObject* companion;
            btTransform from,to;
            Query(const btTransform& a,const btTransform& b,const btCollisionObject* object,const btCollisionObject* other):ClosestConvexResultCallback(a.getOrigin(),b.getOrigin()),self(object),companion(other),from(a),to(b){}
            btScalar addSingleResult(btCollisionWorld::LocalConvexResult& result,bool normalWorld)override{
                const auto normal=normalWorld?result.m_hitNormalLocal:result.m_hitCollisionObject->getWorldTransform().getBasis()*result.m_hitNormalLocal;
                auto delta=to.getRotation()*from.getRotation().inverse();if(delta.w()<0)delta=-delta;
                const auto turn=delta.getAxis()*delta.getAngle();
                const auto centre=from.getOrigin().lerp(to.getOrigin(),result.m_hitFraction);
                // A resting/tangential or separating contact is not a new
                // obstruction. Test the contact point's rotational motion,
                // not just COM motion, so gentle lift/slide is never latched.
                const auto motion=to.getOrigin()-from.getOrigin()+turn.cross(result.m_hitPointLocal-centre);
                // Sub-contact-slop normal motion belongs to the discrete
                // contact solver; using an epsilon near float noise here
                // re-latches resting bodies on different CPUs/toolchains.
                constexpr float inwardSlop=.0001f; // 0.1 mm, sweep allowance is 1 mm
                if(motion.dot(normal)>=-inwardSlop)return 1;
                return ClosestConvexResultCallback::addSingleResult(result,normalWorld);
            }
            bool needsCollision(btBroadphaseProxy* proxy)const override{return proxy->m_clientObject!=self&&proxy->m_clientObject!=companion&&ClosestConvexResultCallback::needsCollision(proxy);}
        } hit(from,to,&body,carriedCompanion);
        hit.m_collisionFilterGroup=2;hit.m_collisionFilterMask=3;
        const Entry* source=&entry;
        for(const auto& child:source->children)world.convexSweepTest(static_cast<const btConvexShape*>(child.get()),from,to,hit,.001f);
        if(!hit.hasHit()||hit.m_closestHitFraction>=1)return;
        const float fraction=std::max(0.f,float(hit.m_closestHitFraction)-.001f);
        btTransform safe(from.getRotation().slerp(to.getRotation(),fraction),from.getOrigin().lerp(to.getOrigin(),fraction));
        // A blocked rotational component must not discard safe translation
        // along the surface. Sweep that remaining slide with fixed rotation
        // so a second wall/corner still blocks it.
        auto slide=to.getOrigin()-safe.getOrigin();
        slide-=hit.m_hitNormalWorld*std::min(btScalar(0),slide.dot(hit.m_hitNormalWorld));
        for(int plane=0;plane<3&&slide.length2()>1e-10f;++plane){
            auto end=safe;end.setOrigin(safe.getOrigin()+slide);
            Query next(safe,end,&body,carriedCompanion);next.m_collisionFilterGroup=2;next.m_collisionFilterMask=3;
            for(const auto& child:source->children)world.convexSweepTest(static_cast<const btConvexShape*>(child.get()),safe,end,next,.001f);
            if(!next.hasHit()){safe=end;break;}
            safe.setOrigin(safe.getOrigin()+slide*std::max(0.f,float(next.m_closestHitFraction)-.001f));
            slide=end.getOrigin()-safe.getOrigin();
            slide-=next.m_hitNormalWorld*std::min(btScalar(0),slide.dot(next.m_hitNormalWorld));
        }
        body.setWorldTransform(safe);body.setInterpolationWorldTransform(safe);
        auto velocity=body.getLinearVelocity();const float inward=velocity.dot(hit.m_hitNormalWorld);
        if(inward<0)body.setLinearVelocity(velocity-hit.m_hitNormalWorld*inward);
        if(rotation>.001f)body.setAngularVelocity(body.getAngularVelocity()*fraction);
        world.updateSingleAabb(&body);
    }
    void WakeNearMesh(const Entry& scenery){
        // Streamed meshes can span whole streets with empty space between parts.
        // Limit wake-ups to triangles close to the body, including contact slop.
        const btVector3 margin(.025f,.025f,.025f);
        btVector3 lo,hi;
        scenery.body->getAabb(lo,hi);
        const auto& mesh=static_cast<const btBvhTriangleMeshShape&>(*scenery.shape);
        for(auto& row:bodies){
            auto& entry=row.second;
            btVector3 a,b;
            entry.body->getAabb(a,b);a-=margin;b+=margin;
            if(!TestAabbAgainstAabb2(lo,hi,a,b))continue;
            struct NearbyTriangle : btTriangleCallback {
                btVector3 center;
                btScalar radius2;
                bool found=false;
                void processTriangle(btVector3* t,int,int) override {
                    if(!found)found=(Nearest(center,t[0],t[1],t[2])-center).length2()<=radius2;
                }
            } nearby;
            nearby.center=(a+b)*.5f;
            nearby.radius2=(b-nearby.center).length2();
            mesh.processAllTriangles(&nearby,a,b);
            if(nearby.found){
                entry.body->activate(true);
            }
        }
    }
    void Drop(int hand){auto& g=grips[hand];if(g.constraint)world.removeConstraint(g.constraint.get());g.constraint.reset();g.id=0;g.carryVelocity={0,0,0};}
    ~Impl(){for(auto& r:ragdolls)for(auto& j:r.second.joints)world.removeConstraint(j.get());ragdolls.clear();for(int h=0;h<2;++h)Drop(h);for(auto* map:{&bodies,&statics})for(auto& e:*map)world.removeRigidBody(e.second.body.get());}
};
World::World():impl(new Impl){}World::~World()=default;
World& Live(){static World instance;return instance;}
static void BlastRigidBody(btRigidBody* body,const btVector3& origin,float radius,float impulse){
    if(!body||body->isStaticOrKinematicObject())return;
    auto delta=body->getCenterOfMassPosition()-origin;
    const float distance=delta.length();
    if(distance>=radius)return;
    if(distance<.00001f)delta={0,1,0};else delta/=distance;
    body->activate(true);
    body->applyCentralImpulse(delta*(impulse*(1-distance/radius)));
}
void World::BlastBody(uint64_t id,const V& center,float radius,float impulse){
    if(!Finite(center)||!std::isfinite(radius)||radius<=0||!std::isfinite(impulse)||impulse<=0)return;
    const auto found=impl->bodies.find(id);
    if(found!=impl->bodies.end())BlastRigidBody(found->second.body.get(),B(center),radius,impulse);
}
void World::Blast(const V& center,float radius,float impulse){
    if(!Finite(center)||!std::isfinite(radius)||radius<=0||!std::isfinite(impulse)||impulse<=0)return;
    const btVector3 origin=B(center);
    for(auto& entry:impl->bodies)BlastRigidBody(entry.second.body.get(),origin,radius,impulse);
}
void World::RemoveStatic(uint64_t id){auto i=impl->statics.find(id);if(i==impl->statics.end())return;if(fqperf::capture.recording)++fqperf::capture.current.staticRemoved;impl->WakeNearMesh(i->second);impl->world.removeRigidBody(i->second.body.get());impl->statics.erase(i);}
void World::ClearStatics(){while(!impl->statics.empty())RemoveStatic(impl->statics.begin()->first);}
void World::Static(uint64_t id,const std::vector<Triangle>& triangles){
    if(triangles.empty()){RemoveStatic(id);return;}
    // An unwelded, three-component Bullet mesh stores each triangle in input
    // order. Compare the resident vertices directly, with no second mesh cache.
    static_assert(sizeof(Triangle)==9*sizeof(float));
    const auto existing=impl->statics.find(id);
    if(existing!=impl->statics.end()){
        const auto& mesh=existing->second.mesh->getIndexedMeshArray()[0];
        if(mesh.m_vertexType==PHY_FLOAT && size_t(mesh.m_numTriangles)==triangles.size() &&
           std::memcmp(mesh.m_vertexBase,triangles.data(),triangles.size()*sizeof(Triangle))==0){
            if(fqperf::capture.recording)++fqperf::capture.current.staticReused;
            return;
        }
    }
    Entry e;e.mesh.reset(new btTriangleMesh(true,false));
    for(const auto& t:triangles)e.mesh->addTriangle(B(t.a),B(t.b),B(t.c),false);
    e.shape.reset(new btBvhTriangleMeshShape(e.mesh.get(),true));e.shape->setMargin(.001f);
    btRigidBody::btRigidBodyConstructionInfo info(0,nullptr,e.shape.get());e.body.reset(new btRigidBody(info));
    e.body->setFriction(.5f);
    // Scenery is immutable until removed or replaced. Only loose objects (2)
    // and ragdolls / capsule sweeps (4) need to collide with it.
    RemoveStatic(id);
    if(fqperf::capture.recording)++fqperf::capture.current.staticBuilt;
    impl->world.addRigidBody(e.body.get(),1,2|4);
    impl->statics.emplace(id,std::move(e));
    // Newly published/moving support must wake resting nearby bodies.
    impl->WakeNearMesh(impl->statics.at(id));
}
bool World::Has(uint64_t id)const{return impl->bodies.count(id)!=0;}
bool World::Add(uint64_t id,const Asset& asset,const M& pose,PropKind kind){
    if(Has(id))return true;
    if(!id||asset.hulls.empty()||!Finite(pose)||!std::isfinite(asset.material.mass)||asset.material.mass<=0)return false;
    for(const auto& hull:asset.hulls)for(const auto& p:hull)if(!Finite(p))return false;
    for(const auto& t:asset.surface)if(!Finite(t.a)||!Finite(t.b)||!Finite(t.c))return false;
    const auto& properties=asset.material;
    for(float x:{properties.friction,properties.restitution,properties.linearDamping,properties.angularDamping})if(!std::isfinite(x))return false;
    Entry e;auto compound=std::make_unique<btCompoundShape>();
    const auto& m=asset.material;btVector3 inertia=B(m.inertia);
    if(m.tensor[0]>0&&m.tensor[4]>0&&m.tensor[8]>0){
        btMatrix3x3 tensor(m.tensor[0],m.tensor[1],m.tensor[2],m.tensor[3],m.tensor[4],m.tensor[5],m.tensor[6],m.tensor[7],m.tensor[8]),axes;
        tensor.diagonalize(axes,1e-6f,32);
        if(tensor[0][0]>0&&tensor[1][1]>0&&tensor[2][2]>0){e.principal.setBasis(axes);inertia={tensor[0][0],tensor[1][1],tensor[2][2]};}
    }
    for(const auto& points:asset.hulls){if(points.size()<4)continue;
        auto hull=std::make_unique<btConvexHullShape>();hull->setMargin(.001f);
        btVector3 lo(B(points.front())),hi(lo);
        for(const auto& point:points){
            const auto p=B(point);
            lo.setMin(p);hi.setMax(p);
            e.sweepRadius=std::max(e.sweepRadius,float(p.length()));
            hull->addPoint(e.principal.invXform(p),false);
        }
        const auto extent=hi-lo;
        e.discreteTravelLimit=std::min(e.discreteTravelLimit,float(extent[extent.minAxis()])*.125f);
        hull->recalcLocalAabb();compound->addChildShape(btTransform::getIdentity(),hull.get());e.children.push_back(std::move(hull));
    }
    if(e.children.empty())return false;
    if(!asset.surface.empty()){
        e.visualMesh.reset(new btTriangleMesh);
        // This is a query-only triangle mesh. Identical vertices do not need
        // shared indices; avoid Bullet's linear duplicate scan for every point.
        for(const auto& t:asset.surface)e.visualMesh->addTriangle(B(t.a),B(t.b),B(t.c),false);
        e.visualShape.reset(new btBvhTriangleMeshShape(e.visualMesh.get(),true));
    }
    e.shape=std::move(compound);
    if(inertia.x()<=0||inertia.y()<=0||inertia.z()<=0)e.shape->calculateLocalInertia(m.mass,inertia);
    btCollisionShape* collision=e.children.size()==1?e.children[0].get():e.shape.get();
    btRigidBody::btRigidBodyConstructionInfo info(m.mass,nullptr,collision,inertia);
    info.m_friction=std::clamp(m.friction,0.f,2.f);info.m_restitution=std::clamp(m.restitution,0.f,1.f);
    info.m_linearDamping=std::clamp(m.linearDamping,0.f,1.f);info.m_angularDamping=std::clamp(m.angularDamping,0.f,1.f);
    e.body.reset(new btRigidBody(info));e.body->setWorldTransform(B(pose)*e.principal);e.body->setInterpolationWorldTransform(B(pose)*e.principal);
    btVector3 lo,hi;e.shape->getAabb(btTransform::getIdentity(),lo,hi);const auto half=(hi-lo)*.5f;
    const float thin=std::max(.002f,float(std::min({half.x(),half.y(),half.z()})));
    e.body->setCcdMotionThreshold(thin*.5f);e.body->setCcdSweptSphereRadius(thin*.8f);
    e.selectiveSweep=kind!=PropKind::Pickup;
    e.debris=kind==PropKind::Debris;
    if(kind==PropKind::PushableScenery)e.body->setUserIndex(1);
    RemoveStatic(id);
    auto& stored=impl->bodies.emplace(id,std::move(e)).first->second;
    stored.body->setUserPointer(&stored);
    impl->world.addRigidBody(stored.body.get(),2,short(-1));return true;
}
void World::Remove(uint64_t id){auto i=impl->bodies.find(id);if(i==impl->bodies.end())return;for(int h=0;h<2;++h)if(impl->grips[h].id==id)impl->Drop(h);impl->world.removeRigidBody(i->second.body.get());impl->bodies.erase(i);}
void World::ClearBodies(){for(auto& rag:impl->ragdolls)for(auto& j:rag.second.joints)impl->world.removeConstraint(j.get());impl->ragdolls.clear();for(int h=0;h<2;++h)impl->Drop(h);for(auto& b:impl->bodies)impl->world.removeRigidBody(b.second.body.get());impl->bodies.clear();}
bool World::Pose(uint64_t id,M& pose,V* velocity,V* angular)const{auto i=impl->bodies.find(id);if(i==impl->bodies.end())return false;const auto& b=*i->second.body;pose=A(b.getWorldTransform()*i->second.principal.inverse());if(velocity)*velocity=A(b.getLinearVelocity());if(angular)*angular=A(b.getAngularVelocity());return true;}
void World::Place(uint64_t id,const M& pose,const V& velocity,const V& angular){auto i=impl->bodies.find(id);if(i==impl->bodies.end()||!Finite(pose))return;auto& b=*i->second.body;b.setWorldTransform(B(pose)*i->second.principal);b.setInterpolationWorldTransform(B(pose)*i->second.principal);b.setLinearVelocity(B(velocity));b.setAngularVelocity(B(angular));b.activate(true);impl->world.updateSingleAabb(&b);}
bool World::Closest(uint64_t id,const V& point,V& surface,V& normal,float& distance)const{
    const auto i=impl->bodies.find(id);if(i==impl->bodies.end()||!Finite(point))return false;
    if(i->second.visualShape){
        const auto model=i->second.body->getWorldTransform()*i->second.principal.inverse();const auto local=model.invXform(B(point));
        SurfaceQuery query(local,.2f);const btVector3 reach(.2f,.2f,.2f);i->second.visualShape->processAllTriangles(&query,local-reach,local+reach);
        if(query.found){surface=A(model*query.best);normal=A(model.getBasis()*query.normal);distance=std::sqrt(query.distance2);return true;}
    }
    btSphereShape probe(0);probe.setMargin(0);bool found=false;float best=1e30f;
    for(const auto& child:i->second.children){
        btVoronoiSimplexSolver simplex;btGjkEpaPenetrationDepthSolver penetration;
        btGjkPairDetector detector(&probe,static_cast<btConvexShape*>(child.get()),&simplex,&penetration);
        btDiscreteCollisionDetectorInterface::ClosestPointInput input;input.m_transformA=btTransform::getIdentity();input.m_transformA.setOrigin(B(point));input.m_transformB=i->second.body->getWorldTransform();
        btPointCollector result;detector.getClosestPoints(input,result,nullptr);
        if(result.m_hasResult&&result.m_distance<best){found=true;best=result.m_distance;surface=A(result.m_pointInWorld);normal=A(result.m_normalOnBInWorld);}
    }
    distance=best;return found;
}
bool Surface(const Asset& asset,const M& pose,const V& point,V& surface,V& normal,float& distance){
    if(!Finite(pose)||!Finite(point))return false;
    if(!asset.surface.empty()){
        const auto transform=B(pose);SurfaceQuery query(transform.invXform(B(point)),.2f);
        for(const auto& t:asset.surface){btVector3 triangle[3]{B(t.a),B(t.b),B(t.c)};query.processTriangle(triangle,0,0);}
        if(query.found){surface=A(transform*query.best);normal=A(transform.getBasis()*query.normal);distance=std::sqrt(query.distance2);return true;}
        return false;
    }
    btSphereShape probe(0);probe.setMargin(0);bool found=false;float best=1e30f;
    for(const auto& vertices:asset.hulls){btConvexHullShape hull;hull.setMargin(.001f);for(const auto& p:vertices)hull.addPoint(B(p),false);hull.recalcLocalAabb();
        btVoronoiSimplexSolver simplex;btGjkEpaPenetrationDepthSolver penetration;btGjkPairDetector detector(&probe,&hull,&simplex,&penetration);
        btDiscreteCollisionDetectorInterface::ClosestPointInput input;input.m_transformA=btTransform::getIdentity();input.m_transformA.setOrigin(B(point));input.m_transformB=B(pose);
        btPointCollector result;detector.getClosestPoints(input,result,nullptr);
        if(result.m_hasResult&&result.m_distance<best){found=true;best=result.m_distance;surface=A(result.m_pointInWorld);normal=A(result.m_normalOnBInWorld);}
    }distance=best;return found;
}
bool World::Intersects(uint64_t id,const V& point,float radius)const{
    const auto i=impl->bodies.find(id);if(i==impl->bodies.end())return false;
    if(i->second.visualShape){
        const auto model=i->second.body->getWorldTransform()*i->second.principal.inverse();const auto local=model.invXform(B(point));
        SurfaceQuery query(local,radius);const btVector3 reach(radius,radius,radius);
        i->second.visualShape->processAllTriangles(&query,local-reach,local+reach);return query.found;
    }
    const auto* bounds=i->second.body->getBroadphaseHandle();
    for(int a=0;a<3;++a)if(point[a]<bounds->m_aabbMin[a]-radius||point[a]>bounds->m_aabbMax[a]+radius)return false;
    V p,n;float d;return Closest(id,point,p,n,d)&&d<radius;
}
bool World::Grab(uint64_t id,int hand,const M& palm,const V& surface){
    if(hand<0||hand>1||!Has(id)||!Finite(palm)||Held(1-hand)==id)return false;
    impl->Drop(hand);auto& b=*impl->bodies.at(id).body;auto& g=impl->grips[hand];g.id=id;
    btTransform frame=B(palm);frame.setOrigin(B(surface));g.anchor=b.getWorldTransform().inverse()*frame;g.offset=B(palm).inverse()*frame;
    g.constraint.reset(new btGeneric6DofSpring2Constraint(b,g.anchor));
    g.target=frame;g.constraint->setFrames(frame,g.anchor);
    // Velocity servos damp the grab without a mass-dependent explicit spring.
    // Finite mass/inertia-scaled effort lets collision contacts win when the
    // tracked hand is beyond a wall, instead of an unlimited locked attachment
    // fighting the contact solver and eventually punching through a corner.
    g.constraint->setLinearLowerLimit({1,1,1});g.constraint->setLinearUpperLimit({-1,-1,-1});
    g.constraint->setAngularLowerLimit({1,1,1});g.constraint->setAngularUpperLimit({-1,-1,-1});
    const float mass=1.f/b.getInvMass();
    for(int axis=0;axis<6;++axis){
        g.constraint->enableMotor(axis,true);g.constraint->setServo(axis,true);g.constraint->setServoTarget(axis,0);
        g.constraint->setTargetVelocity(axis,axis<3?4.f:20.f);
        g.constraint->setParam(BT_CONSTRAINT_ERP,.55f,axis);
        const float inverseEffectiveMass=axis<3?b.getInvMass():b.getInvInertiaDiagLocal()[axis-3];
        g.constraint->setParam(BT_CONSTRAINT_CFM,.0001f*inverseEffectiveMass,axis);
        const float effortMass=axis<3?mass:(inverseEffectiveMass>0?1.f/inverseEffectiveMass:0.f)+mass*g.anchor.getOrigin().length2();
        g.constraint->setMaxMotorForce(axis,effortMass*(axis<3?120.f:400.f));
    }
    impl->world.addConstraint(g.constraint.get(),true);b.setActivationState(DISABLE_DEACTIVATION);return true;
}
void World::Target(int hand,const M& palm){if(hand<0||hand>1||!Finite(palm))return;auto& g=impl->grips[hand];if(!g.constraint)return;g.target=B(palm)*g.offset;}
void World::Release(int hand,const V* velocity,const V* angular){if(hand<0||hand>1)return;auto id=Held(hand);const auto carry=impl->grips[hand].carryVelocity;impl->Drop(hand);auto i=impl->bodies.find(id);if(i==impl->bodies.end())return;auto& b=*i->second.body;b.forceActivationState(ACTIVE_TAG);b.activate(true);if(velocity)b.setLinearVelocity(B(*velocity));else b.setLinearVelocity(b.getLinearVelocity()+carry);if(angular)b.setAngularVelocity(B(*angular));}
uint64_t World::Held(int hand)const{return hand>=0&&hand<2?impl->grips[hand].id:0;}
bool World::GripPoint(int hand,V& point)const{auto id=Held(hand);auto i=impl->bodies.find(id);if(i==impl->bodies.end())return false;point=A((i->second.body->getWorldTransform()*impl->grips[hand].anchor).getOrigin());return true;}
bool World::GripPalm(int hand,M& palm)const{auto id=Held(hand);auto i=impl->bodies.find(id);if(i==impl->bodies.end())return false;const auto& g=impl->grips[hand];palm=A(i->second.body->getWorldTransform()*g.anchor*g.offset.inverse());return true;}
void World::TargetBody(uint64_t id,const M& pose){if(!Finite(pose))return;for(auto& g:impl->grips)if(g.id==id&&g.constraint)g.target=B(pose)*impl->bodies.at(id).principal*g.anchor;}
// Artificial locomotion carries attached objects; controller-relative motion
// still goes through the finite-effort grip solver. Sweep the same convex hulls
// as normal integration, so transport cannot pull a held gun through a wall.
void World::MoveHeld(const M& previousApp,const M& currentApp,float seconds){
    if(!Finite(previousApp)||!Finite(currentApp)||!std::isfinite(seconds)||seconds<=0)return;
    if(previousApp==currentApp){for(auto& grip:impl->grips)grip.carryVelocity={0,0,0};return;}
    const auto delta=B(currentApp)*B(previousApp).inverse();
    for(int hand=0;hand<2;++hand){
        auto& grip=impl->grips[hand];
        auto found=impl->bodies.find(grip.id);if(!grip.constraint||found==impl->bodies.end())continue;
        auto& entry=found->second;auto& body=*entry.body;
        const auto from=body.getWorldTransform(),to=delta*from;
        body.setWorldTransform(to);body.setInterpolationWorldTransform(to);
        body.setLinearVelocity(delta.getBasis()*body.getLinearVelocity());
        body.setAngularVelocity(delta.getBasis()*body.getAngularVelocity());
        const auto other=impl->bodies.find(impl->grips[1-hand].id);
        impl->ClipMotion(entry,from,to,other==impl->bodies.end()?nullptr:other->second.body.get());
        const auto actual=body.getWorldTransform();
        grip.carryVelocity=(actual.getOrigin()-from.getOrigin())/seconds;
        grip.target=delta*grip.target;grip.constraint->setFrames(grip.target,grip.anchor);
        impl->world.updateSingleAabb(&body);body.activate(true);
    }
}
void World::SleepRagdoll(uint32_t actor){auto i=impl->ragdolls.find(actor);if(i==impl->ragdolls.end())return;i->second.ResetRest();for(auto id:i->second.bodies){auto& b=*impl->bodies.at(id).body;b.setLinearVelocity({0,0,0});b.setAngularVelocity({0,0,0});b.forceActivationState(ISLAND_SLEEPING);}}
bool World::RagdollRoot(uint32_t actor,V& position,V& velocity)const{
 const auto rig=impl->ragdolls.find(actor);
 if(rig==impl->ragdolls.end())return false;
 const auto& body=*impl->bodies.at(rig->second.bodies.front()).body;
 position=A(body.getCenterOfMassPosition());velocity=A(body.getLinearVelocity());return true;
}
void World::RagdollRestState(uint32_t actor,bool& supported,float& quietSeconds)const{
 const auto rig=impl->ragdolls.find(actor);
 supported=false;quietSeconds=0;
 if(rig==impl->ragdolls.end())return;
 quietSeconds=rig->second.quietSeconds;
 for(auto id:rig->second.bodies)supported|=impl->bodies.at(id).supported;
}
bool World::StaticFloor(const V& from,float bottom,float& height)const{
 if(!(bottom<from[1]))return false;
 auto start=B(from),end=start;end.setY(bottom);
 struct FloorRay : btCollisionWorld::ClosestRayResultCallback {
  using ClosestRayResultCallback::ClosestRayResultCallback;
  btScalar addSingleResult(btCollisionWorld::LocalRayResult& result,bool worldSpace)override{
   const auto normal=worldSpace?result.m_hitNormalLocal:
       result.m_collisionObject->getWorldTransform().getBasis()*result.m_hitNormalLocal;
   if(normal.y()<=.3f)return m_closestHitFraction;
   return ClosestRayResultCallback::addSingleResult(result,worldSpace);
  }
 } hit(start,end);
 hit.m_collisionFilterGroup=4;hit.m_collisionFilterMask=1;
 impl->world.rayTest(start,end,hit);
 if(!hit.hasHit())return false;
 height=hit.m_hitPointWorld.y();return true;
}
bool World::RecoverRagdollBelowWorld(uint32_t actor,const V& anchor){
 // Only recover an escaped rig when every limb is below every resident
 // static collider. Lower storeys and normal ledge falls stay simulated.
 const auto rig=impl->ragdolls.find(actor);
 if(rig==impl->ragdolls.end()||impl->statics.empty())return false;
 float top=-INFINITY,bottom=INFINITY;
 btVector3 lo,hi;
 for(auto id:rig->second.bodies){
  impl->bodies.at(id).body->getAabb(lo,hi);
  top=std::max(top,float(hi.y()));bottom=std::min(bottom,float(lo.y()));
 }
 for(const auto& row:impl->statics){
  row.second.body->getAabb(lo,hi);
  if(top>=lo.y()-.25f)return false;
 }
 V root,velocity;RagdollRoot(actor,root,velocity);
 float floor;
 if(!StaticFloor({root[0],anchor[1]+1.f,root[2]},top,floor))return false;
 for(auto id:rig->second.bodies){
  auto& body=*impl->bodies.at(id).body;
  auto pose=body.getWorldTransform();pose.getOrigin()[1]+=floor+.015f-bottom;
  body.setCenterOfMassTransform(pose);body.setInterpolationWorldTransform(pose);
  body.setLinearVelocity({0,0,0});body.setAngularVelocity({0,0,0});body.clearForces();
  body.activate(true);impl->world.updateSingleAabb(&body);
 }
 rig->second.ResetRest();return true;
}
bool World::RagdollSleeping(uint32_t actor)const{
 const auto i=impl->ragdolls.find(actor);if(i==impl->ragdolls.end())return false;
 for(auto id:i->second.bodies)if(impl->bodies.at(id).body->isActive())return false;
 return true;
}
bool World::HasRagdoll(uint32_t actor)const{return impl->ragdolls.count(actor)!=0;}
std::vector<uint32_t> World::RagdollActors()const{std::vector<uint32_t> ids;for(const auto& e:impl->ragdolls)ids.push_back(e.first);return ids;}
void World::RemoveRagdoll(uint32_t actor){
 auto i=impl->ragdolls.find(actor);if(i==impl->ragdolls.end())return;
 for(auto& j:i->second.joints)impl->world.removeConstraint(j.get());
 i->second.joints.clear();
 for(auto id:i->second.bodies)Remove(id);
 impl->ragdolls.erase(i);
}
bool World::RagdollPose(uint32_t actor,std::vector<M>& bones,bool* sleeping,std::vector<V>* linear,std::vector<V>* angular)const{
 const auto i=impl->ragdolls.find(actor);if(i==impl->ragdolls.end())return false;
 bones.resize(i->second.bodies.size());if(linear)linear->resize(bones.size());if(angular)angular->resize(bones.size());bool asleep=true;
 for(size_t k=0;k<bones.size();++k){const auto id=i->second.bodies[k];if(!Pose(id,bones[k],linear?&(*linear)[k]:nullptr,angular?&(*angular)[k]:nullptr))return false;asleep&=!impl->bodies.at(id).body->isActive();}
 if(sleeping)*sleeping=asleep;return true;
}
bool World::SetRagdollMotion(uint32_t actor,const std::vector<V>& linear,const std::vector<V>& angular){
 const auto i=impl->ragdolls.find(actor);if(i==impl->ragdolls.end()||linear.size()!=i->second.bodies.size()||angular.size()!=linear.size())return false;
 for(size_t n=0;n<linear.size();++n)if(!Finite(linear[n])||!Finite(angular[n]))return false;
 i->second.ResetRest(); // A restored or pushed rig must earn rest again.
 for(size_t n=0;n<linear.size();++n){auto& body=*impl->bodies.at(i->second.bodies[n]).body;body.setLinearVelocity(B(linear[n]));body.setAngularVelocity(B(angular[n]));body.activate(true);}return true;
}
bool World::AddRagdoll(uint32_t actor,const fo3rag::Definition& asset,const std::vector<M>& poses,float scale,const V& velocity,const std::vector<float>& bodyScales){
 if(HasRagdoll(actor))return true;
 if(!actor||asset.bodies.size()<2||asset.bodies.size()>64||asset.joints.size()+1!=asset.bodies.size()||poses.size()!=asset.bodies.size()||!std::isfinite(scale)||scale<=0||scale>1||!Finite(velocity))return false;
 if(!bodyScales.empty()&&bodyScales.size()!=poses.size())return false;
 for(float s:bodyScales)if(!std::isfinite(s)||s<=0||s>1)return false;
 for(const auto& p:poses)if(!Finite(p))return false;
 for(const auto& j:asset.joints)if(j.a>=poses.size()||j.b>=poses.size()||j.a==j.b||!Finite(j.frameA)||!Finite(j.frameB)||!Finite(j.minimum)||!Finite(j.maximum))return false;
 impl->ragdolls.emplace(actor,Impl::Ragdoll{});auto& rag=impl->ragdolls.at(actor);
 for(size_t n=0;n<asset.bodies.size();++n){
  const auto& d=asset.bodies[n];const uint64_t id=(uint64_t{1}<<62)|(uint64_t(actor)<<8)|n;
  if(Has(id)||d.mass<=0||!std::isfinite(d.mass)||!Finite(d.a)||!Finite(d.b)||!Finite(d.center)||!std::isfinite(d.radius)||d.radius<=0){RemoveRagdoll(actor);return false;}
  const float bodyScale=bodyScales.empty()?scale:bodyScales[n];
  Entry e;e.ragdollActor=actor;e.ragdollBone=n;e.ragdollScale=bodyScale;e.ragdollThinRadius=d.radius*bodyScale;e.principal.setOrigin(B(d.center)*bodyScale);
  btVector3 inertia(d.inertia[0]*bodyScale*bodyScale,d.inertia[4]*bodyScale*bodyScale,d.inertia[8]*bodyScale*bodyScale);
  if(inertia.x()>0&&inertia.y()>0&&inertia.z()>0){btMatrix3x3 tensor(d.inertia[0],d.inertia[1],d.inertia[2],d.inertia[3],d.inertia[4],d.inertia[5],d.inertia[6],d.inertia[7],d.inertia[8]),axes;for(int r=0;r<3;++r)tensor[r]*=bodyScale*bodyScale;tensor.diagonalize(axes,1e-6f,32);if(tensor[0][0]>0&&tensor[1][1]>0&&tensor[2][2]>0){e.principal.setBasis(axes);inertia={tensor[0][0],tensor[1][1],tensor[2][2]};}}
  auto compound=std::make_unique<btCompoundShape>();
  const auto addCapsule=[&](const fo3rag::Capsule& shape){
   const auto a=B(shape.a)*bodyScale,b=B(shape.b)*bodyScale,axis=b-a;
   const float radius=shape.radius*bodyScale;
   const auto center=e.principal.getOrigin();
   e.ragdollRadius=std::max(e.ragdollRadius,std::max((a-center).length(),(b-center).length())+radius);
   e.ragdollThinRadius=std::min(e.ragdollThinRadius,radius);
   auto capsule=std::make_unique<btCapsuleShape>(shape.radius*bodyScale,axis.length());capsule->setMargin(.001f);
   auto local=btTransform::getIdentity();local.setOrigin((a+b)*.5f);
   if(axis.length2()>1e-10f)local.setRotation(shortestArcQuat(btVector3(0,1,0),axis.normalized()));
   compound->addChildShape(e.principal.inverse()*local,capsule.get());
   e.children.push_back(std::move(capsule));
  };
  addCapsule({d.a,d.b,d.radius});
  for(const auto& shape:d.extraCapsules){
   if(!Finite(shape.a)||!Finite(shape.b)||!std::isfinite(shape.radius)||shape.radius<=0){RemoveRagdoll(actor);return false;}
   addCapsule(shape);
  }
  e.shape=std::move(compound);
  // Authored full inertia is rotated into its principal frame above.
  if(inertia.x()<=0||inertia.y()<=0||inertia.z()<=0)e.shape->calculateLocalInertia(d.mass,inertia);
  btRigidBody::btRigidBodyConstructionInfo info(d.mass,nullptr,e.shape.get(),inertia);
  info.m_friction=std::clamp(d.friction,0.f,2.f);info.m_restitution=std::clamp(d.restitution,0.f,1.f);
  info.m_linearDamping=std::clamp(d.linearDamping,0.f,1.f);info.m_angularDamping=std::clamp(d.angularDamping,0.f,1.f);
  e.body=std::make_unique<btRigidBody>(info);const auto pose=B(poses[n])*e.principal;e.body->setWorldTransform(pose);e.body->setInterpolationWorldTransform(pose);e.body->setLinearVelocity(B(velocity));
  e.body->setSleepingThresholds(.06f,.25f);e.body->setCcdMotionThreshold(d.radius*bodyScale*.5f);e.body->setCcdSweptSphereRadius(d.radius*bodyScale*.8f);
  for(size_t other=0;other<rag.bodies.size();++other){
   if(d.collideWithSelf&&asset.bodies[other].collideWithSelf)continue;
   auto& sibling=*impl->bodies.at(rag.bodies[other]).body;
   sibling.setIgnoreCollisionCheck(e.body.get(),true);
   e.body->setIgnoreCollisionCheck(&sibling,true);
  }
  e.body->setUserIndex(2);
  auto& stored=impl->bodies.emplace(id,std::move(e)).first->second;
  stored.body->setUserPointer(&stored);
  impl->world.addRigidBody(stored.body.get(),4,7);rag.bodies.push_back(id);
 }
 for(const auto& d:asset.joints){
  auto& a=impl->bodies.at(rag.bodies[d.a]);auto& b=impl->bodies.at(rag.bodies[d.b]);
  auto frame=[&](const M& source,const Entry& e){auto m=source;for(int k=0;k<3;++k)m[12+k]*=e.ragdollScale;return e.principal.inverse()*B(m);};
  const auto fa=frame(d.frameA,a),fb=frame(d.frameB,b);std::unique_ptr<btTypedConstraint> joint;
  const float torque=std::max(0.f,d.friction)*49*scale*scale;
  if(d.hinge){auto h=std::make_unique<btHingeConstraint>(*a.body,*b.body,fa,fb,true);h->setLimit(d.minimum[2],d.maximum[2]);if(torque>0)h->enableAngularMotor(true,0,torque/120.f);joint=std::move(h);}
  else{
   // Bullet angular box uses the authored twist/plane/cone extrema. Havok's
   // coupled cone surface and feedback motors are not claimed numerically equal.
   auto h=std::make_unique<btGeneric6DofSpring2Constraint>(*a.body,*b.body,fa,fb,RO_XYZ);
   h->setLinearLowerLimit({0,0,0});h->setLinearUpperLimit({0,0,0});h->setAngularLowerLimit(B(d.minimum));h->setAngularUpperLimit(B(d.maximum));
   for(int k=0;k<3;++k){h->enableMotor(3+k,torque>0);h->setTargetVelocity(3+k,0);h->setMaxMotorForce(3+k,torque);}joint=std::move(h);
  }
  // Converge limb pivots within one tick, including impacts on stair risers.
  joint->setOverrideNumSolverIterations(24);
  if(d.hinge)joint->setParam(BT_CONSTRAINT_ERP,.6f);
  else for(int axis=0;axis<3;++axis)joint->setParam(BT_CONSTRAINT_STOP_ERP,.6f,axis);
  impl->world.addConstraint(joint.get(),true);rag.joints.push_back(std::move(joint));
 }
 return true;
}
void World::Step(float seconds){
    if(!(seconds>0)||!std::isfinite(seconds))return;
    if (!impl->grips[0].constraint&&!impl->grips[1].constraint&&
        std::none_of(impl->bodies.begin(),impl->bodies.end(),[](const auto& entry){return entry.second.body->isActive();})) {
        // No moving bodies or active constraints: no physics work this frame.
        impl->accumulated = 0;
        return;
    }
    impl->accumulated+=std::min(seconds,MaxFrameSeconds);constexpr float dt=1.f/120.f;
    // Preserve the fractional tick across frames. Four ticks cover real time
    // down to 30 fps and bound catch-up work after a long render frame.
    const int overdue=int((impl->accumulated+1e-7f)/dt)-4;
    if(overdue>0){
        impl->accumulated-=overdue*dt;
        if(fqperf::capture.recording)fqperf::capture.current.physicsDiscardedTicks+=overdue;
    }
    const auto heldEntry=[&](int hand)->const Entry* {
        const auto& grip=impl->grips[hand];
        return grip.constraint?&impl->bodies.at(grip.id):nullptr;
    };
    const auto* left=heldEntry(0);
    const auto* right=heldEntry(1);
    while(impl->accumulated+1e-7f>=dt){
        FQ_PERF_SCOPE(RigidTick);
        impl->accumulated-=dt;
        auto& previous=impl->previous;previous.clear();
        for(auto& entry:impl->bodies)if(!entry.second.ragdollActor&&entry.second.body->isActive())previous.push_back({&entry.second,entry.second.body->getWorldTransform()});
        for(auto& grip:impl->grips)if(grip.constraint)grip.constraint->setFrames(grip.target,grip.anchor);
        auto& active=impl->activeRagdolls;active.clear();
        for(const auto& row:impl->ragdolls)if(!RagdollSleeping(row.first))active.push_back(row.first);
        auto& frame=fqperf::capture.current;
        fqperf::BulletTick* sample=nullptr;
        if(fqperf::capture.recording && frame.bulletTickCount<frame.bulletTicks.size()){
            sample=&frame.bulletTicks[frame.bulletTickCount++];
            for(const auto& row:impl->bodies){
                const auto& entry=row.second;
                if(!entry.body->isActive())continue;
                ++sample->awakeBodies;
                if(entry.ragdollActor)++sample->awakeLimbs;
                else if(entry.selectiveSweep&&entry.body->getUserIndex()!=1)++sample->awakeDebris;
            }
        }
        impl->solver.tick=sample;
        const double before=sample?frame.us[fqperf::RigidSolve]:0;
        {
            FQ_PERF_SCOPE(RigidSolve);
            impl->world.stepSimulation(dt,0);
        }
        impl->solver.tick=nullptr;
        if(sample)sample->stepUs=frame.us[fqperf::RigidSolve]-before;
        // Bullet's swept sphere protects linear COM motion. Sweep each authored
        // convex child as well so a fast-spinning thin plate/weapon cannot rotate
        // through a floor between ticks, including compound bodies.
        for(const auto& state:previous){
            auto& body=*state.first->body;const auto from=state.second,to=body.getWorldTransform();
            if(state.first->selectiveSweep&&state.first!=left&&state.first!=right){
                // The quaternion difference gives a conservative upper bound
                // on rotational point travel, also for an off-centre child.
                const auto a=from.getRotation(),b=to.getRotation();
                const auto diff=a.dot(b)<0?a+b:a-b;
                const float travel=(to.getOrigin()-from.getOrigin()).length()
                    +2.f*state.first->sweepRadius*diff.length();
                if(travel<state.first->discreteTravelLimit){
                    if(fqperf::capture.recording)++fqperf::capture.current.propSweepsSkipped;
                    continue;
                }
            }
            FQ_PERF_SCOPE(RigidBodySweep);
            impl->ClipMotion(*state.first,from,to);
        }
        // Malleable/motor constraints can keep individual Bullet bodies awake
        // indefinitely at sub-centimetre contact jitter. Sleep the whole island
        // after two seconds of external support and bounded limb displacement.
        const bool awakeDebris=std::any_of(previous.begin(),previous.end(),[](const auto& item){return item.first->debris;});
        if(!active.empty()||awakeDebris){
            for(auto& row:impl->bodies){
                auto& e=row.second;
                e.supported=e.staticSupport=e.externalContact=false;
            }
            for(int i=0;i<impl->dispatcher.getNumManifolds();++i){
                const auto* manifold=impl->dispatcher.getManifoldByIndexInternal(i);
                const auto* a=manifold->getBody0();const auto* b=manifold->getBody1();
                if(a->getUserIndex()==2&&b->getUserIndex()==2&&
                   static_cast<Entry*>(a->getUserPointer())->ragdollActor==static_cast<Entry*>(b->getUserPointer())->ragdollActor)continue;
                for(int j=0;j<manifold->getNumContacts();++j){
                    const auto& point=manifold->getContactPoint(j);
                    if(point.getDistance()>=.005f)continue;
                    auto contact=[](const btCollisionObject* object,const btCollisionObject* other,bool supporting){
                        auto* entry=static_cast<Entry*>(object->getUserPointer());
                        if(!entry)return;
                        entry->supported|=supporting;
                        if(!entry->ragdollActor)return;
                        const bool fixed=other->isStaticObject()&&!other->isKinematicObject();
                        entry->staticSupport|=supporting&&fixed;
                        entry->externalContact|=!fixed&&other->isActive();
                    };
                    contact(a,b,point.m_normalWorldOnB.y()>.3f);
                    contact(b,a,point.m_normalWorldOnB.y()<-.3f);
                }
            }
            for(const auto& item:previous){
                auto& entry=*item.first;
                if(!entry.debris)continue;
                auto& body=*entry.body;
                const auto& pose=body.getWorldTransform();
                if(sample&&entry.supported)++sample->supportedDebris;
                // Compare to a fixed pose over the entire quiet interval so a
                // slow slide cannot accumulate time from tiny per-tick deltas.
                if(!entry.supported||&entry==left||&entry==right||!body.isActive()){
                    entry.quietSeconds=0;
                    continue;
                }
                const float travel=(pose.getOrigin()-entry.restPose.getOrigin()).length()
                    +entry.sweepRadius*pose.getRotation().angleShortestPath(entry.restPose.getRotation());
                if(entry.quietSeconds==0||travel>.008f){
                    entry.restPose=pose;
                    entry.quietSeconds=dt;
                    continue;
                }
                if(sample)++sample->quietDebris;
                entry.quietSeconds+=dt;
                if(entry.quietSeconds>=2){
                    body.setLinearVelocity({0,0,0});body.setAngularVelocity({0,0,0});
                    body.forceActivationState(ISLAND_SLEEPING);
                    entry.quietSeconds=0;
                }
            }
            for(auto actor:active){
                auto& rag=impl->ragdolls.at(actor);
                const bool reset=rag.restPose.empty();
                if(reset)rag.restPose.resize(rag.bodies.size());
                // Keep the strict rest test. In parallel measure a longer,
                // fixed window for joint jitter against static scenery.
                // Never follow a drifting pose by moving the window each tick.
                bool settled=!reset,supported=false,fixed=false,disturbed=false;
                bool bounded=!rag.boundedPose.empty();
                for(size_t i=0;i<rag.bodies.size();++i){
                    const auto& e=impl->bodies.at(rag.bodies[i]);const auto& pose=e.body->getWorldTransform();
                    supported|=e.supported;
                    fixed|=e.staticSupport;
                    disturbed|=e.externalContact||&e==left||&e==right;
                    if(bounded){
                        const auto& anchor=rag.boundedPose[i];
                        const float travel=(pose.getOrigin()-anchor.getOrigin()).length();
                        const float turn=pose.getRotation().angleShortestPath(anchor.getRotation())*e.ragdollRadius;
                        // Metres. Keep the root tight and allow distal joint
                        // chatter only while every link remains in its envelope.
                        bounded=travel<=(i==0?.018f:.045f)&&travel+turn<=.065f;
                    }
                    if(!reset && ((pose.getOrigin()-rag.restPose[i].getOrigin()).length()+
                       pose.getRotation().angleShortestPath(rag.restPose[i].getRotation())*e.ragdollRadius>.018f))settled=false;
                }
                if(sample){
                    ++sample->activeRigs;
                    if(supported)++sample->supportedRigs;
                    if(settled&&supported)++sample->quietRigs;
                }
                if(!settled||!supported){
                    for(size_t i=0;i<rag.bodies.size();++i)rag.restPose[i]=impl->bodies.at(rag.bodies[i]).body->getWorldTransform();
                    rag.quietSeconds=0;
                }else rag.quietSeconds+=dt;
                if(!fixed||disturbed){
                    rag.boundedPose.clear();rag.boundedSeconds=0;
                }else if(!bounded){
                    rag.boundedPose.resize(rag.bodies.size());
                    for(size_t i=0;i<rag.bodies.size();++i)
                        rag.boundedPose[i]=impl->bodies.at(rag.bodies[i]).body->getWorldTransform();
                    rag.boundedSeconds=0;
                }else rag.boundedSeconds+=dt;
                if(rag.quietSeconds>=2)SleepRagdoll(actor);
                else if(rag.boundedSeconds>=2.5f){
                    if(fqperf::capture.recording){
                        ++frame.ragdollBoundedSleeps;frame.ragdollSleepRef=actor;
                    }
                    SleepRagdoll(actor);
                }
            }
        }

    }
}

bool World::CanExpandCapsule(const V& feet,float radius,float oldHeight,float newHeight)const{
 if(newHeight<=oldHeight)return true;
 // Inset the head sweep slightly so a tangent wall contact cannot block standing.
 btSphereShape shape(std::max(.01f,radius-.005f));auto from=btTransform::getIdentity(),to=from;
 from.setOrigin(B(feet)+btVector3(0,std::max(radius,oldHeight-radius),0));to.setOrigin(B(feet)+btVector3(0,newHeight-radius,0));
 struct Upward:btCollisionWorld::ClosestConvexResultCallback {
     using ClosestConvexResultCallback::ClosestConvexResultCallback;
     const btCollisionObject* held[2]{};
     bool needsCollision(btBroadphaseProxy* proxy)const override{
         return proxy->m_clientObject!=held[0]&&proxy->m_clientObject!=held[1]&&
             ClosestConvexResultCallback::needsCollision(proxy);
     }
     btScalar addSingleResult(btCollisionWorld::LocalConvexResult& r,bool world)override{
         const auto normal=world?r.m_hitNormalLocal:r.m_hitCollisionObject->getWorldTransform().getBasis()*r.m_hitNormalLocal;
         if(normal.y()>=-.01f)return 1;
         return ClosestConvexResultCallback::addSingleResult(r,world);
     }
 }hit(from.getOrigin(),to.getOrigin());
 for(int hand=0;hand<2;++hand){
     const auto entry=impl->bodies.find(Held(hand));
     if(entry!=impl->bodies.end())hit.held[hand]=entry->second.body.get();
 }
 hit.m_collisionFilterGroup=4;hit.m_collisionFilterMask=3;
 impl->world.convexSweepTest(&shape,from,to,hit,.001f);return !hit.hasHit();
}
bool World::SweepCapsule(const V& from,const V& to,float radius,float height,V& resolved,V& normal,float minimumUpNormal,float contactSeconds,bool playerPush,bool ignoreHeld)const{
    btCapsuleShape capsule(radius,std::max(0.f,height-2*radius));capsule.setMargin(.001f);
    btTransform a=btTransform::getIdentity(),b=a;a.setOrigin(B(from)+btVector3(0,height*.5f,0));b.setOrigin(B(to)+btVector3(0,height*.5f,0));
    struct SupportHit:btCollisionWorld::ClosestConvexResultCallback{
        float minimum;bool propsOnly=false;
        const btCollisionObject* ignored[2]{};
        bool needsCollision(btBroadphaseProxy* proxy)const override{
            return proxy->m_clientObject!=ignored[0]&&proxy->m_clientObject!=ignored[1]&&
                ClosestConvexResultCallback::needsCollision(proxy)&&
                (!propsOnly||static_cast<const btCollisionObject*>(proxy->m_clientObject)->getUserIndex()==1);
        }
        SupportHit(const btVector3& from,const btVector3& to,float threshold):ClosestConvexResultCallback(from,to),minimum(threshold){}
        btScalar addSingleResult(btCollisionWorld::LocalConvexResult& result,bool world)override{
            const auto n=world?result.m_hitNormalLocal:result.m_hitCollisionObject->getWorldTransform().getBasis()*result.m_hitNormalLocal;
            // A nearer rail/vertical edge must not hide the floor from a
            // support query. Other sweep callers retain the unfiltered path.
            if(n.y()<minimum)return 1;
            return ClosestConvexResultCallback::addSingleResult(result,world);
        }
    }hit(a.getOrigin(),b.getOrigin(),minimumUpNormal);
    hit.propsOnly=playerPush;
    if(ignoreHeld)for(int hand=0;hand<2;++hand){
        auto entry=impl->bodies.find(Held(hand));
        if(entry!=impl->bodies.end())hit.ignored[hand]=entry->second.body.get();
    }
    hit.m_collisionFilterGroup=4;hit.m_collisionFilterMask=3;
    impl->world.convexSweepTest(&capsule,a,b,hit,.001f);
    if(!hit.hasHit()){resolved=to;normal={};return false;}
    // Contact sweeps can transfer momentum. A nearer fixed surface naturally
    // blocks the push. The off-centre impulse also turns an authored prop.
    if(contactSeconds>0&&contactSeconds<=.1f&&hit.m_hitCollisionObject->getUserIndex()==1){
        auto* body=btRigidBody::upcast(const_cast<btCollisionObject*>(hit.m_hitCollisionObject));
        const auto inward=-hit.m_hitNormalWorld;
        const auto lever=hit.m_hitPointWorld-body->getCenterOfMassPosition();
        const auto speed=(B(to)-B(from)).dot(inward)/contactSeconds-body->getVelocityInLocalPoint(lever).dot(inward);
        if(speed>.01f){
            const float effectiveMass=1.f/(1.f/(playerPush?65.f:3.f)+body->computeImpulseDenominator(hit.m_hitPointWorld,inward));
            body->activate(true);body->applyImpulse(inward*(std::min(3.f,float(speed))*effectiveMass),lever);
        }
    }
    normal=A(hit.m_hitNormalWorld);resolved=A(B(from).lerp(B(to),std::max(0.f,float(hit.m_closestHitFraction)-.001f)));return true;
}
} // namespace fo3rigid
