from pathlib import Path
import shutil, os, subprocess, concurrent.futures, sys
os.chdir(Path(__file__).resolve().parent)
build=Path("build/web")
build.mkdir(parents=True,exist_ok=True)
em=os.environ.get("EMXX","em++")
flags=['-std=c++17','-DPLATFORM_WEB','-Iarctic','-O3','-pthread','-sWASM_WORKERS=1','-DNDEBUG','-fno-exceptions','-ffunction-sections','-fdata-sections','-w']
modules="""engine easy easy_sprite easy_sprite_instance easy_hw_sprite easy_hw_sprite_instance
arctic_math arctic_input arctic_mixer arctic_sound easy_sound easy_sound_instance
sound_handle log unicode transform3f gl_buffer gl_texture2d gl_program gl_framebuffer
gl_state gl_texture_cache mtq_fixed_block_queue
mtq_spmc_array mesh quaternion arctic_platform_pi_byteorder arctic_platform_pi_filesystem
arctic_platform_web arctic_platform_web_sound arctic_platform_web_video""".split()
def compile_unit(name):
    src=Path('arctic/engine',name+'.cpp') if name != 'game' else Path(name+'.cpp')
    obj=build/(name+'.o')
    dep=obj.with_suffix('.d')
    if obj.exists() and dep.exists():
        files=dep.read_text().replace('\\\n',' ').split()[1:]+['build.py']
        if all(Path(f).exists() and Path(f).stat().st_mtime<obj.stat().st_mtime for f in files):
            return str(obj)
    subprocess.run([em,*flags,'-MMD','-c',str(src),'-o',str(obj)],check=True)
    return str(obj)
with concurrent.futures.ThreadPoolExecutor(5) as pool:
    objects=list(pool.map(compile_unit,modules))
if '--engine' in sys.argv:sys.exit()
objects.append(compile_unit('game'))
out=Path('Natasha')
out.mkdir(exist_ok=True)
subprocess.run([em,*flags,*objects,'--preload-file','data',
    '-lidbfs.js','--pre-js','arctic/tools/web/app_data.js',
    '-sASYNCIFY','-sASYNCIFY_STACK_SIZE=262144','-sSTACK_SIZE=2097152',
    '-sPTHREAD_POOL_SIZE=2','-sAUDIO_WORKLET=1','-sINITIAL_MEMORY=1GB',
    '-sEXIT_RUNTIME=1','-o',str(out/'game.js')],check=True)
for path in Path('web').iterdir():
    if path.is_file():
        shutil.copy2(path,out/path.name)
shutil.copy2('NOTICE.txt',out/'NOTICE.txt')
shutil.copy2('arctic/LICENSE.txt',out/'Arctic-LICENSE.txt')
