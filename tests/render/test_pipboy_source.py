"""Integration contracts that pure device policy and GL tests cannot observe."""
from pathlib import Path
import re
import unittest
ROOT=Path(__file__).resolve().parents[2]/'app/src/main/cpp'
class Pipboy(unittest.TestCase):
    def test_input_precedes_world_activation_and_eyes(self):
        loop=(ROOT/'core/fo3-runtime-loop.inc').read_text()
        frame=loop.split('void RenderFrame()',1)[1].split('bool RenderEye(',1)[0]
        self.assertLess(frame.index('UpdateFo3Pipboy('),frame.index('gPipInput.WorldA('))
        self.assertLess(frame.index('fo3pipui::Render('),frame.index('rendered = RenderEye(eye'))
        self.assertEqual(frame.count('UpdateFo3Pipboy('),1)
        self.assertIn('Fo3PipboyFocus()?0:lootScrollY_',loop)
        self.assertIn('gPipActivation.phase==fo3pip::Phase::Candidate',loop)
    def test_location_and_travel_publication_boundaries(self):
        runtime=(ROOT/'ui/pipboy/fo3-pipboy-runtime.inc').read_text()
        self.assertIn('TrackLocations(world,gameX,gameY,gameZ)',runtime)
        self.assertIn('!IsFo3LoadingVisible()&&gVrHeadTracking.valid&&!session->saveBlocked',runtime)
        self.assertNotIn('floor(m.second.x / 4096)',runtime)
        request=runtime.split('bool RequestFo3MapTravel(',1)[1].split('void UpdateFo3Pipboy(',1)[0]
        self.assertIn('player.CanFastTravel(',request)
        self.assertIn('IsFo3PlayerGrounded()',request)
        self.assertIn('fo3npc::Activity::Combat',request)
        self.assertIn('sNoFastTravelHostileActorsNear',request)
        self.assertNotIn('AdvanceGameHours',request)
        self.assertNotIn('ResetFo3Pipboy()',request) # A latch survives confirmation/loading.
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        commit=core.split('if (prepared.playerSession) {',1)[1].split('markFinalization("flush-player-state")',1)[0]
        for step in ('AdvanceGameHours(request.travelHours)', 'AcknowledgePlayerMove()', 'CompleteFo3CellTransitionQ74('):
            self.assertLess(commit.index(step),commit.index('SaveFo3Arrival(request)'))
        self.assertEqual(core.count('SaveFo3Arrival(request)'), 1)
        self.assertEqual(core.count('gPlayerSession->Flush('), 1)
        checkpoint=core.split('void SaveFo3Arrival(',1)[1].split('void FlushFo3DeferredPlayerState()',1)[0]
        for guard in ('!IsFo3LoadingVisible()', '!gSceneLoad.active', '!gSceneReady', 'request.preserveView',
                      'gSceneLoad.deathReload', 'gSceneLoad.boot && !gFo3StartupNew', 'Fo3PlayerDead()', 'Fo3ResidentFrameBlocked()'):
            self.assertLess(checkpoint.index(guard), checkpoint.index('gPlayerSession->Flush('))
        self.assertIn('request.x,request.y,request.z,request.rz,true',checkpoint)
        self.assertLess(checkpoint.index('gPlayerSession->Flush('),checkpoint.index('fo3title::WritePose('))
        loop=(ROOT/'core/fo3-runtime-loop.inc').read_text()
        for old in ('nextScriptSave', 'scriptSaveDirty', 'gFo3SavePose', 'SaveFo3Arrival(', '->Flush('):
            self.assertNotIn(old,loop)
        abort=core.split('void AbortFo3SceneLoad(const char* reason) {',1)[1].split('bool BeginFo3SceneLoad(',1)[0]
        self.assertNotIn('AdvanceGameHours',abort)
        menu=(ROOT/'ui/pipboy/fo3-pipboy-data-pages.h').read_text()
        self.assertNotIn('menu.selectedMarker =',menu) # Selection is gameplay input state, not rendering.
        self.assertIn('menu.travelPrompt',menu)

    def test_authoritative_solved_mount(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        self.assertIn('UpdateFo3PipboyMount(q213LeftPose);',core)
        mount=core.split('void UpdateFo3PipboyMount(',1)[1].split('#include "ui/pipboy/fo3-pipboy-runtime.inc"',1)[0]
        self.assertIn('pose.foreTwist',mount)
        self.assertNotIn('pose.handDelta',mount)
        self.assertNotIn('gQ218LeftHandQuat',mount)
        self.assertIn('gPipBind',mount);self.assertIn('gQ210PlayerRoot',mount)
    def test_math_helpers_are_wired_to_xr(self):
        loop=(ROOT/'core/fo3-runtime-loop.inc').read_text()
        self.assertIn('gripHandTracked_[hand]=gripTracking.tracked',loop)
        self.assertIn('gVrLeftGripTracking={gripHandPoseValid_[0],gripHandTracked_[0]}',loop)
        self.assertIn('gVrPipTracking.Step(',loop)
        self.assertIn('fo3vr::CentreOrientation(',loop)
        self.assertIn('MatrixFromPose(q210VirtualHead)',loop)
        sync=loop.split('void SyncInput(',1)[1].split('void UpdatePlayer(',1)[0]
        self.assertLess(sync.index('gripHandTracked_={};pipLeftAimTracked_=false'),sync.index('xrSyncActions('))
        self.assertIn('handPoseValid_[hand]=gripHandPoseValid_[hand]=false',sync)
    def test_bsa_prefixed_pipboy_path_is_classified(self):
        core=(ROOT/'core/fo3-runtime.cpp').read_text()
        self.assertIn('const bool pipboy=Q210EndsWithInsensitive(',core)
        self.assertIn('"pipboy3000\\\\pipboyarm.nif"',core)
        self.assertNotIn('const bool pipboy=fo3appearance::SameModel(path,"PipBoy3000/PipBoyArm.NIF")',core)
    def test_crt_and_click(self):
        loop=(ROOT/'core/fo3-runtime-loop.inc').read_text()
        self.assertIn('/user/hand/left/input/thumbstick/click',loop)
        self.assertIn('{pipExpandAction_, leftStickClick}',loop)
        self.assertIn('{sneakAction_, rightStickClick}',loop)
        self.assertIn('fo3pipui::RenderExpanded(panel.m)',loop)
        # The GLES and Vulkan build systems extract the two raw shader bodies.
        # Keep the same transfer function on the wrist and projected panel.
        def crt(path):
            src=(ROOT/path).read_text()
            return src.split('vec3 pipDisplay(',1)[1].split('}',1)[0]
        self.assertEqual(crt('core/fo3-runtime.cpp'),crt('ui/interaction/fo3-interaction-hud-assets.h'))
    def test_no_steady_queries_or_pause(self):
        ui=(ROOT/'ui/pipboy/fo3-pipboy-renderer.h').read_text()
        render=ui.split('inline void Render(',1)[1].split('inline void Shutdown(',1)[0]
        self.assertNotRegex(render,r'\bgl(?:Get\w*|IsEnabled)\s*\(')
        self.assertIn('menu.NeedsRedraw(focus)',render)
        self.assertNotIn('glGen',render)
        self.assertIn('r.renderQueries = fqgl::counters.queries - queries',render)
        state=(ROOT/'ui/pipboy/fo3-pipboy-state.h').read_text()
        self.assertNotIn('paused',state.lower())
    def test_original_semantics_not_block_selector(self):
        mesh=(ROOT/'ui/pipboy/fo3-pipboy-mesh.h').read_text()
        self.assertIn('pipboyscreen:0',mesh);self.assertIn('screen.dds',mesh)
        self.assertNotRegex(mesh,r'shapeBlock\s*==')
        self.assertIn('Player', (ROOT/'ui/pipboy/fo3-pipboy-state.h').read_text())
if __name__=='__main__':unittest.main()
