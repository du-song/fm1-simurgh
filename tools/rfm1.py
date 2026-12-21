# SPDX-License-Identifier: AGPL-3.0-only
"""Build a RemoteFM1 module and play the packaged file in FM1VST's wasm3 runner."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

name = 'Simurgh'
module = 'simurgh'
version = '1.1.1'
revision = 'b76c291adecb616d6e66bad3b4e080fc0e947db2'
out = Path('build/rfm1')
out.mkdir(parents=True, exist_ok=True)
zig = os.environ.get('ZIG', 'zig')
os.environ['ZIG_GLOBAL_CACHE_DIR'] = str(out.resolve() / 'zig-cache')


def run(*args):
    subprocess.run(args, check=True)


def output(*args):
    return subprocess.check_output(args, text=True).strip()


vst = Path(os.environ.get('FM1VST', out / revision))
if 'FM1VST' not in os.environ and not vst.exists():
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        run('git', 'init', '-q', tmp)
        run('git', '-C', tmp, 'fetch', '--depth=1', 'https://github.com/Quixotic7/FM1VST.git', revision)
        run('git', '-C', tmp, 'checkout', '-q', '--detach', revision)
        Path(tmp).rename(vst)
if output('git', '-C', vst, 'rev-parse', 'HEAD') != revision:
    sys.exit(f'Expected FM1VST at {revision}')

tools = vst / 'tools'
common = vst / 'core-glue/common'
w3 = vst / 'third_party/wasm3/source'
runner = out / 'rfm1_run'
wasm = out / f'{module}.wasm'
desc = out / 'descriptor.json'
package = out / f'{module}-{version}.rfm1'
metadata = 'RemoteFM1Metadata.json'
units = 'bind code compile core emit env exec function info module optimize parse'
run(os.environ.get('CC', 'cc'), '-std=gnu11', '-O3', '-w', '-fomit-frame-pointer',
    '-I', w3, '-I', vst / 'core-api', tools / 'rfm1_run/rfm1_run.c',
    *(w3 / f'm3_{u}.c' for u in units.split()), '-lm', '-o', runner)
run(sys.executable, tools / 'rfm1_labels.py', 'header', '--metadata', metadata,
    '--out', out / 'rfm1_meta_labels.h')

commit = output('git', 'rev-parse', 'HEAD')
repo = f'https://github.com/du-song/fm1-{module}'
defines = {'FM1CORE_ID': module, 'FM1CORE_NAME': name, 'FM1CORE_VERSION': version,
           'FM1CORE_SOURCE': f'{repo}@{commit}'}
run(zig, 'cc', '-target', 'wasm32-wasi', '-mexec-model=reactor', '-O3', '-std=gnu11',
    '-DFM1CORE_RFM1=1', '-DRFM1_META', *(f'-D{k}="{v}"' for k, v in defines.items()),
    '-I', vst / 'core-api', '-I', common, '-I', out, '-Isrc', '-Ibuild',
    '-Wl,-z,stack-size=1048576', '-Wl,--strip-all', '-Wl,--initial-memory=0x800000',
    '-Wl,--max-memory=0x800000', '-o', wasm, 'src/rfm1.c', common / 'rfm1_shim.c')
run(runner, '--describe', '--out', desc, wasm)

dirty = ' (local changes)' if output('git', 'status', '--porcelain') else ''
credits = out / 'credits.txt'
credits.write_text(f'{name} by Song Du\n{repo}/tree/{commit}{dirty}\n'
                   f'RemoteFM1 panel and module shim from FM1VST by Quixotic7\n'
                   f'https://github.com/Quixotic7/FM1VST/tree/{revision}\n\n'
                   + Path('CREDITS.md').read_text() + '\n' + Path('assets/field.csv').read_text())
run(sys.executable, tools / 'rfm1_pack.py', '--wasm', wasm, '--describe', desc,
    '--out', package, '--author', 'Song Du', '--built-by', name + ', Zig ' + output(zig, 'version') + dirty,
    '--skin-metadata', metadata, '--credits-file', credits,
    '--license-file', 'AGPL-3.0-only=LICENSE', '--license-file', f'GPL-3.0-only={vst / "LICENSE"}')
run(sys.executable, tools / 'rfm1_check.py', '--run', runner, package)
run(runner, package)

# Play without the runner's default chord, so it cannot change the valley.
scenario = [runner, '--frame-ms', '33', '--settle', '1500', '--seconds', '1', '--keys', 'none']
log = output(*scenario, '--readouts', '--press', 'PLAY@100', '--key', '25@200',
             '--turn', 'PRESETS@300:1', '--press', 'SEQ@400', '--press', 'FX@500',
             '--press', 'FX@600', '--press', 'FX@700', '--press', 'EDIT@800',
             '--expect-ui', 'LOVE SONG PLAY JOURNEY', package)
print(log)
for labels in ['MUSIC FIELD ECHO HUMAN', 'ROOT LIGHT TIDE BLOOM', 'PULSE RATE DRIFT RANGE',
               'MIN_MS MAX_MS REPEAT TONE', 'BIRDS RATE FAR REPLY']:
    row = ' '.join(f'"{label}"' for label in labels.split()).replace('_', ' ')
    if row not in log:
        sys.exit(f'Missing knob labels: {row}')
run(*scenario, '--midi', '90307f@1400', '--midi', '803000@2100', '--expect-ui', 'PLAY', package)
run(*scenario, '--press', 'PLAY@100', '--press', 'PLAY@500', '--key', '0@1600',
    '--expect-ui', 'STOP', '--min-rms', '0', package)
