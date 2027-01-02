#!/usr/bin/env python3
"""Build the one-file page. usage: build.py OUT.html  (env ZIG = zig binary, FONTS = folder with the woff2 files, WEIGHTS = other weights file)"""
import base64, os, subprocess, sys, pathlib
here = pathlib.Path(__file__).resolve().parent
out = pathlib.Path(sys.argv[1]).resolve()
work = out.parent / 'build'; work.mkdir(parents=True, exist_ok=True)
fonts = pathlib.Path(os.environ.get('FONTS', pathlib.Path(__file__).resolve().parent / 'fonts'))
zig = os.environ.get('ZIG', 'zig')
(work / 'weights.inc').write_text(','.join((here.parent / 'weights.txt').read_text().split()))
weights = pathlib.Path(os.environ.get('WEIGHTS', here.parent / 'weights.bin'))
search = (here.parent / 'search.hpp').exists() and weights.exists()
wasm = work / 'tigris.wasm'
subprocess.run([zig, 'c++', '-target', 'wasm32-wasi', '-mcpu=generic+simd128+bulk_memory', '-std=c++20', '-O3', '-fno-exceptions', '-fno-rtti', '-mexec-model=reactor',
  '-I', str(work), *(['-DUSE_SEARCH'] if search else []), '-Wl,--strip-all', str(here / 'tigris.cpp'), '-o', str(wasm)], check=True, env={**os.environ, 'ZIG_GLOBAL_CACHE_DIR': str(work / 'zc'), 'ZIG_LOCAL_CACHE_DIR': str(work / 'zl')})
if search: # stop here if the weights do not belong to this net.hpp
    test = "const x=new WebAssembly.Instance(new WebAssembly.Module(require('fs').readFileSync(process.argv[1])),{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;x._initialize&&x._initialize();const w=require('fs').readFileSync(process.argv[2]),p=x.inbuf(w.length);new Uint8Array(x.memory.buffer,p,w.length).set(w);process.exit(x.load(w.length)?0:1)"
    if subprocess.run(['node', '-e', test, str(wasm), str(weights)]).returncode: sys.exit('weights.bin does not fit net.hpp; nothing written')
b64 = lambda p: base64.b64encode(p.read_bytes()).decode()
html = (here / 'page.html').read_text()
parts = {'PLAYER': 'search' if search else 'bots', 'STYLE': (here / 'style.css').read_text(), 'ENGINE': (here / 'engine.js').read_text(), 'ART': (here / 'art.js').read_text(), 'WORDS': (here / 'words.js').read_text(), 'APP': (here / 'app.js').read_text(),
  'WASM': b64(wasm), 'WEIGHTS': b64(weights) if search else '',
  'PLAYFAIR': 'data:font/woff2;base64,' + b64(here.parents[3] / 'fonts/playfair-display-400.woff2'), 'INTER400': 'data:font/woff2;base64,' + b64(fonts / 'inter-Regular.woff2'), 'INTER600': 'data:font/woff2;base64,' + b64(fonts / 'inter-SemiBold.woff2')}
for k in ('PLAYER', 'STYLE', 'ENGINE', 'ART', 'WORDS', 'APP', 'WASM', 'WEIGHTS', 'PLAYFAIR', 'INTER400', 'INTER600'):
    html = html.replace('%%' + k + '%%', parts[k])
out.write_text(html)
print(out, len(html) // 1024, 'KB; player:', 'search.hpp' if search else 'bots.hpp')
