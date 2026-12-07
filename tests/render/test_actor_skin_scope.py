from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'app/src/main/cpp'
class Scope(unittest.TestCase):
    def test_cell_handoff_namespace_is_global_before_runtime_includes(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        # This public namespace header is also included by an internal .inc.
        # Its first inclusion must precede the runtime's anonymous namespace.
        self.assertLess(core.index('#include "scripting/fo3-script-cell-handoff.h"'),core.index('namespace {'))

    def test_response_policy_namespace_is_global_before_runtime_includes(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        self.assertLess(core.index('#include "npc/fo3-response-animation.h"'),core.index('namespace {'))

    def test_actor_cache_preserves_authored_roots(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        build=core.split('bool BuildCpuObjects(',1)[1].split('float*',1)[0]
        self.assertIn('Fo3UsesPlacedReferenceRoot(placement.baseRecordType)',build)
        self.assertIn('"|reference-root" : "|authored-root"',build)
        self.assertIn('meshes, requireComplete, referenceRoot, animatedVisibility',build)

    def test_draws_do_not_prepare_poses(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        player=core.split('void Q210RenderPlayerBody(',1)[1].split('void QActorPrepareStereoFrame()',1)[0]
        self.assertNotIn('Q211UpdatePlayerRig(',player)
        self.assertNotIn('Q210EnsurePlayerBody()',player)
        npc=(ROOT/'npc/fo3-npc-runtime.inc').read_text().split('void Q230RenderNpcActors(',1)[1]
        self.assertNotIn('Q230UpdateActor(',npc)
        loop=(ROOT/'core/fo3-runtime-loop.inc').read_text()
        self.assertLess(loop.index('QActorPrepareStereoFrame();'),loop.index('rendered = RenderEye(eye'))
    def test_player_final_pose_follows_physics(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        prepare=core.split('void QActorPrepareStereoFrame()',1)[1]
        self.assertIn('if(ready)Q211UpdatePlayerRig(true);',prepare)
        self.assertIn('if(left&&weaponPose)WeaponLeftHandPose(palm,hand);',core)
        self.assertIn('leftAcrossRoot,leftPalmRoot,q220LeftBasisReady,finalPose)',core)
        rig=core.split('void Q211UpdatePlayerRig(',1)[1].split('void Q210DeletePlayerBody',1)[0]
        self.assertIn('if(!finalPose)return target;',rig)
        self.assertIn('beforeSolve={gVrArmState[0],gVrArmState[1]}',rig)
        self.assertIn('if(finalPose){\n    const auto fingerStarted',rig)
        step=core.split('void Q223AdvanceDynamicBodies()',1)[1].split('bool Q220FindNearestLooseRef',1)[0]
        self.assertLess(step.index('world.Target(hand,palm)'),step.index('world.Step(seconds)'))
        loop=(ROOT/'core/fo3-runtime-loop.inc').read_text()
        self.assertLess(loop.index('WeaponUpdate(gameplaySeconds'),loop.index('QActorPrepareStereoFrame();'))
    def test_gpu_updates_only_palettes(self):
        helper=(ROOT/'rendering/actor-gpu-skin.inc').read_text()
        branch=helper.split('void QActorUploadSkin(',1)[1].split('} else {',1)[0]
        self.assertIn('glTexSubImage2D(',branch)
        self.assertNotIn('glBufferSubData',branch)
        self.assertNotIn('skin.bind',branch)
        player=(ROOT/'core/fo3-runtime.cpp').read_text().split('void Q211UpdatePlayerRig(',1)[1].split('void Q210DeletePlayerBody',1)[0]
        self.assertNotIn('for (size_t v',player)
        self.assertNotIn('glBufferSubData',player)
        npc=(ROOT/'npc/fo3-npc-runtime.inc').read_text().split('void Q230UpdateActor(',1)[1].split('void Q230RenderNpcActors',1)[0]
        self.assertNotIn('positionsGame',npc)
        self.assertNotIn('glBufferSubData',npc)
    def test_initial_static_sharing_is_scene_independent(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        sharing=core.split('bool Q2017CanShareGeometry(',1)[1].split('bool Q2017TryReuseSharedGeometry',1)[0]
        self.assertNotIn('gExteriorStreamingActiveQ1890',sharing)
        for guard in ('"STAT"','"SCOL"','"TREE"','!gpu.alphaBlend','!gpu.decalQ1170','!gpu.externalEmittanceFlagQ1380','!gpu.q1990NativeLod'):
            self.assertIn(guard,sharing)
        eligibility=core.split('const char* Q2017InstancingRejection(',1)[1].split('struct Q2017InstanceBatch',1)[0]
        self.assertIn('gExteriorStreamingActiveQ1890',eligibility)
        self.assertIn('if (object.q220LooseObject) return "loose-object"',eligibility)
    def test_runtime_limits_and_cleanup(self):
        helper=(ROOT/'rendering/actor-gpu-skin.inc').read_text()
        for limit in ('GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS','GL_MAX_TEXTURE_SIZE','GL_MAX_VERTEX_ATTRIBS'):
            self.assertIn(limit,helper)
        self.assertIn('glDeleteBuffers(1,&object.skinAttributes)',helper)
        self.assertIn('glDeleteTextures(1,&object.skinPalette)',helper)
        self.assertIn('palette.size()',helper)
        self.assertIn('debug.falloutquest.cpu_skin',helper)
if __name__=='__main__':unittest.main()
