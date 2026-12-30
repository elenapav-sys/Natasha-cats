from pathlib import Path
import base64,json,subprocess,os,sys
os.chdir(Path(__file__).resolve().parent)
Path('build').mkdir(exist_ok=True)
if '--pack-only' not in sys.argv:
    subprocess.run([os.getenv('EMXX','em++'),'-std=c++17','-DPLATFORM_WEB','-Iarctic','-O3','-fno-exceptions','-ffunction-sections','game.cpp','arctic/engine/easy_sprite.cpp','arctic/engine/easy_sprite_instance.cpp','-sSINGLE_FILE=1','-sMODULARIZE=1','-sEXPORT_NAME=ArcticGame','-sENVIRONMENT=web','-sINITIAL_MEMORY=67108864','-sEXPORTED_RUNTIME_METHODS=HEAPU8','-o','build/core.js'],check=True)
images={}
for f in [Path("room.jpg"),*sorted(Path('art').glob('*'))]:
    kind='jpeg' if f.suffix=='.jpg' else 'png'
    images[f.stem]='data:image/'+kind+';base64,'+base64.b64encode(f.read_bytes()).decode()
notice='Arctic Engine — https://arcticengine.com/\n'+''.join(Path('arctic/engine/'+f).read_text().split('#include')[0] for f in ['easy_sprite.cpp','easy_sprite_instance.cpp'])
html=Path('template.html').read_text().replace('/*LICENSE*/','/*'+notice+'*/').replace('GRAPHICS',Path('sprites.js').read_text()).replace('GAME',Path('browser.js').read_text().replace('ARTWORK',json.dumps(images))).replace('CORE',Path('build/core.js').read_text())
Path('Natasha.html').write_text(html)

