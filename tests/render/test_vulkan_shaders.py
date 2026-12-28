"""Compile/link the canonical production material ports and check their ABI."""
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('vkbuild',ROOT/'tools/build_vulkan_shaders.py')
vkbuild=importlib.util.module_from_spec(spec);spec.loader.exec_module(vkbuild)
class VulkanShaders(unittest.TestCase):
    def test_solid_variants_preserve_material_and_remove_only_inactive_guards(self):
        for name in ('world','terrain','terrain_fused'):
            original=vkbuild.port(vkbuild.sources()[name],name)[0][1]
            solid=vkbuild.no_discard_fragment(original,name)
            self.assertNotIn('discard;',solid)
            self.assertIn('textureGrad(normalMap' if name=='terrain_fused' else 'texture(uNormalGloss',solid)
            self.assertIn('uLocalLightPosRadius',solid)
            self.assertIn('lit = mix(lit, uFogColor, fogFactor)',solid)
            self.assertEqual(original.split('void main()')[0],solid.split('void main()')[0])
            with self.assertRaises(ValueError):
                vkbuild.no_discard_fragment(original+'\nvoid unexpected(){discard;}',name)
    def test_material_abi_and_stereo(self):
        for name,pair in vkbuild.sources().items():
            converted,fields,samplers,size=vkbuild.port(pair,name)
            self.assertLessEqual(size,16384)
            last=0
            for field,offset,length,typ,count in fields:
                self.assertEqual(offset%16,0)
                self.assertGreaterEqual(offset,last);last=offset+length
            self.assertEqual(max(16,last),size)
            if name in ('ui','notification','loading'):
                self.assertIn('fqClipFromLeft[gl_ViewIndex]*uMvp',converted[0])
                self.assertIn('(fqClip.z+fqClip.w)*0.5',converted[0]);continue
            if name in ('adapt','copy','bright','blur','post'):
                self.assertIn('gl_VertexIndex',converted[0])
                self.assertNotIn('gl_VertexID',converted[0])
                self.assertIn('sampler2DArray',converted[1])
                if name=='adapt':self.assertIn('vec3(uv,0.0)',converted[1])
                else:self.assertIn('float(gl_ViewIndex)',converted[1])
                continue
            if name=='water':
                self.assertIn('float(gl_ViewIndex)',converted[1])
                self.assertIn('sampler2DArray uSceneDepth',converted[1])
                self.assertIn('vec2(displacedNdc.x, -displacedNdc.y)',converted[1])
                self.assertIn('fqEye[gl_ViewIndex].xyz',converted[1])
                self.assertIn('(fqClip.z+fqClip.w)*0.5',converted[0]);continue
            if name=='sky':
                self.assertIn('fqSkyViewProjection[gl_ViewIndex]',converted[0]);continue
            self.assertIn('fqViewProjection[gl_ViewIndex]',converted[0])
            self.assertIn('(q1532Clip.z+q1532Clip.w)*0.5',converted[0])
            self.assertIn('-q1532Clip.y',converted[0])
            self.assertIn('fqEye[gl_ViewIndex].xyz',converted[1])
            self.assertTrue(samplers)
            # Original per-vertex FO3 fog stays in GL clip space, before remapping.
            self.assertIn('length(q1532Clip.xyz)',converted[0])
            if name=='terrain':self.assertNotIn('uPaintCount',converted[1])
            if name=='terrain_fused':
                legacy=vkbuild.port(vkbuild.sources()['terrain'],'terrain')
                self.assertEqual(fields[:len(legacy[1])],legacy[1])
                self.assertEqual(samplers[:len(legacy[2])],legacy[2])
                self.assertIn('layout(constant_id=3) const int fqPaintCount',converted[1])
                self.assertNotIn('Q239SharedLighting',converted[1])
                self.assertIn('uPaintCount',converted[1])
                self.assertIn('layout(location = 5) in vec3 aPaintAlpha',converted[0])
                self.assertEqual(len(samplers),9)
                self.assertIn('textureGrad(diffuseMap',converted[1])
                self.assertLess(converted[1].index('uvDx = dFdx'),converted[1].index('if (fqPaintCount == 0)'))
    def test_matte_pair(self):
        vertex,fragment=vkbuild.port(vkbuild.sources()['world'])[0]
        for stage in (vertex,fragment):
            self.assertEqual(stage.count('layout(constant_id=6) const bool fqMatte = false;'),1)
        self.assertIn('if (fqMatte)',vertex)
        self.assertEqual(fragment.count('if (!fqMatte && uInteriorMode != 0)'),2)
        self.assertIn('if (!fqMatte)',fragment)
        self.assertIn('lit += baseColor * localColor * localLambert * attenuation;',fragment)
    def test_compile_link_validate(self):
        compiler=os.environ.get('FQ_SHADER_COMPILER') or shutil.which('glslangValidator')
        self.assertIsNotNone(compiler,'Set FQ_SHADER_COMPILER or install glslang-tools')
        with tempfile.TemporaryDirectory() as temp:
            out=Path(temp);vkbuild.build(out,compiler)
            for name in vkbuild.sources():
                for stage in ['vert','frag']:
                    file=out/f'{name}.{stage}.spv'
                    self.assertEqual(file.read_bytes()[:4],b'\x03\x02\x23\x07')
                    if shutil.which('spirv-val'):
                        subprocess.run(['spirv-val','--target-env','vulkan1.1',str(file)],check=True)
                subprocess.run([compiler,'-V','--target-env','vulkan1.1','-l',str(out/f'{name}.vert'),str(out/f'{name}.frag'),'-o',str(out/f'{name}-linked.spv')],check=True)
            if shutil.which('spirv-opt') and shutil.which('spirv-dis'):
                # Check the specialisation actually removes work in both stages.
                for stage in ('vert','frag'):
                    costs=[]
                    for flag in ('false','true'):
                        binary=out/f'matte-{flag}-{stage}.spv'
                        subprocess.run(['spirv-opt','--set-spec-const-default-value',f'6:{flag}',
                            '--freeze-spec-const','--fold-spec-const-op-composite','-O',
                            str(out/f'world.{stage}.spv'),'-o',str(binary)],check=True)
                        code=subprocess.check_output(['spirv-dis',str(binary)],text=True)
                        costs.append(code.count('OpDot ') if stage=='vert' else code.count(' Pow '))
                    print(f'World {stage} full vs matte: {costs}',flush=True)
                    self.assertLess(costs[1],costs[0])
                for stage,op in [('vert','OpDot '),('frag','OpImageSample')]:
                    costs=[]
                    for tier in (0,2):
                        binary=out/f'distant-{tier}-{stage}.spv'
                        subprocess.run(['spirv-opt','--set-spec-const-default-value',
                            f'0:2 1:true 2:true 7:{tier}' if stage=='frag' else f'4:false 5:false 7:{tier}',
                            '--freeze-spec-const','--fold-spec-const-op-composite','-O',
                            str(out/f'world.{stage}.spv'),'-o',str(binary)],check=True)
                        code=subprocess.check_output(['spirv-dis',str(binary)],text=True)
                        costs.append(code.count(op))
                    print(f'World {stage} full vs distant {op}: {costs}',flush=True)
                    self.assertLess(costs[1],costs[0])
                counts={}
                for name,defaults in [('dynamic',[]),('unlit',['--set-spec-const-default-value','0:1 1:true 2:true'])]:
                    file=out/f'{name}-specialized.spv'
                    subprocess.run(['spirv-opt',*defaults,'--freeze-spec-const','--fold-spec-const-op-composite','-O',str(out/'world.frag.spv'),'-o',str(file)],check=True)
                    dis=subprocess.check_output(['spirv-dis',str(file)],text=True)
                    counts[name]=(dis.count('OpImageSample'),dis.count('OpExtInst '))
                self.assertLess(counts['unlit'][0],counts['dynamic'][0])
                self.assertLess(counts['unlit'][1],counts['dynamic'][1])
            for name in ('world','terrain','terrain_fused'):
                if shutil.which('spirv-val'):
                    subprocess.run(['spirv-val','--target-env','vulkan1.1',str(out/f'{name}_solid.frag.spv')],check=True)
                subprocess.run([compiler,'-V','--target-env','vulkan1.1','-l',str(out/f'{name}.vert'),str(out/f'{name}_solid.frag'),'-o',str(out/f'{name}-solid-linked.spv')],check=True)
                if shutil.which('spirv-dis'):
                    dis=subprocess.check_output(['spirv-dis',str(out/f'{name}_solid.frag.spv')],text=True)
                    self.assertNotIn('OpKill',dis)
            for name,vertex in [('world_split','world'),('world_solid_split','world'),('terrain_split','terrain'),('terrain_solid_split','terrain'),('sky_split','sky'),('water_split','water'),('terrain_fused_split','terrain_fused'),('terrain_fused_solid_split','terrain_fused'),('composition_split','post')]:
                file=out/f'{name}.frag.spv'
                if shutil.which('spirv-val'):
                    subprocess.run(['spirv-val','--target-env','vulkan1.1',str(file)],check=True)
                subprocess.run([compiler,'-V','--target-env','vulkan1.1','-l',str(out/f'{vertex}.vert'),str(out/f'{name}.frag'),'-o',str(out/f'{name}-linked.spv')],check=True)
            for name in ('static','dynamic'):
                paths=[out/f'motion_{name}_{stage}.{stage}' for stage in ('vert','frag')]
                for path in paths:
                    if shutil.which('spirv-val'):
                        subprocess.run(['spirv-val','--target-env','vulkan1.1',str(path)+'.spv'],check=True)
                subprocess.run([compiler,'-V','--target-env','vulkan1.1','-l',*map(str,paths),'-o',str(out/f'motion-{name}-linked.spv')],check=True)
if __name__=='__main__':unittest.main()
