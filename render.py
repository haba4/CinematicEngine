"""CE_002 candidate | Windows x64 | native Direct3D 11 + FFmpeg"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess as sp
from tempfile import TemporaryDirectory
from time import perf_counter


ROOT = Path(__file__).resolve().parent
PROFILES = {
    'preview': ('renderer.cpp', 'preview.hlsl', 'preview.hlsl', None, 1),
    'polar': ('south.cpp', 'south.hlsl', 'preview.hlsl', 'ATW', 32),
    'abyss': ('south.cpp', 'abyss.hlsl', 'abyss.hlsl', 'ABYSS', 256),
    'abyss_baseline': ('south.cpp', 'abyss.hlsl', 'abyss.hlsl', 'ABYSS', 256),
    'ice': ('south.cpp', 'ice.hlsl', 'ice.hlsl', 'ABYSS', 256),
    'coast': ('south.cpp', 'coast.hlsl', 'ice.hlsl', 'ABYSS', 256),
    'control': ('south.cpp', 'ice.hlsl', 'ice.hlsl', 'ABYSS', 256),
}
PASSES = {'guide': 0, 'clean': 0, 'wire': 1, 'depth': 2, 'ids': 3}


def sources(profile):
    if profile in ('coast', 'control'):
        return ROOT / 'profiles/ice/engine', ROOT / 'profiles/coast/film', ROOT / 'common'
    base = ROOT / 'profiles' / ('abyss' if profile == 'abyss_baseline' else profile)
    scene = ROOT / 'example' if profile in ('ice', 'abyss_baseline') else base / 'film'
    return base / 'engine', scene, ROOT / 'common'


def build(profile, engine, scene, common):
    unit, shader, runtime, _, _ = PROFILES[profile]
    flags = ['clang++', '-std=c++17', '-O3', '-mssse3', '-static']
    if profile == 'coast':
        flags.append('-DCE_COAST')
    digest = hashlib.sha256(sp.check_output(['clang++', '--version']))
    digest.update(Path(__file__).read_bytes())
    shader_dir = ROOT / 'profiles/coast/engine' if profile == 'coast' else engine
    digest.update((shader_dir / shader).read_bytes())
    for folder in (engine, scene, common):
        for path in sorted(folder.iterdir()):
            if path.suffix in ('.cpp', '.hpp'):
                digest.update(path.name.encode())
                digest.update(path.read_bytes())
    cache = ROOT / '.build' / profile / digest.hexdigest()[:16]
    cache.mkdir(parents=True, exist_ok=True)
    exe = cache / 'film.exe'
    if not exe.exists() or not (cache / 'Guide.dll').exists():
        sp.run([*flags, '-shared', engine / unit, '-o', 'Guide.dll', '-Wl,--out-implib,Guide.lib',
                '-ld3d11', '-ldxgi', '-ld3dcompiler'], check=True, cwd=cache)
        sp.run([*flags, '-I', engine, '-I', common, scene / 'film.cpp', '-o', exe, 'Guide.lib'],
               check=True, cwd=cache)
    shutil.copyfile(shader_dir / shader, cache / runtime)
    return exe


def verify(movie, count, fps):
    streams = json.loads(sp.check_output(['ffprobe', '-v', 'error', '-count_frames', '-of', 'json',
        '-show_entries', 'stream=codec_name,width,height,r_frame_rate,nb_read_frames,duration,'
        'color_space,color_transfer,color_primaries,pix_fmt', movie]))['streams']
    stream, = streams
    expected = dict(codec_name='h264', width=1920, height=1080, pix_fmt='yuv420p',
                    r_frame_rate=f'{fps}/1', nb_read_frames=str(count), color_space='bt709',
                    color_primaries='bt709', color_transfer='bt709')
    if any(stream.get(key) != value for key, value in expected.items()) or abs(float(stream['duration']) - count/fps) > .00001:
        raise RuntimeError(f'Unexpected stream: {stream}')
    sp.run(['ffmpeg', '-v', 'error', '-xerror', '-nostdin', '-i', movie, '-f', 'null', '-'], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile', choices=PROFILES)
    parser.add_argument('--start', type=int, default=0)
    parser.add_argument('--count', type=int, help='default: through end of film')
    parser.add_argument('--samples', type=int, help='default: 24 (1 for preview)')
    parser.add_argument('--pass', dest='layer', choices=PASSES, default='guide')
    parser.add_argument('--png', nargs='+', type=int, default=[], help='absolute frames from raw RGB')
    parser.add_argument('--out', type=Path, help='output .mp4, relative to current directory')
    parser.add_argument('--info', action='store_true', help='compile and list shots only')
    args = parser.parse_args()
    profile = args.profile
    _, _, _, prefix, limit = PROFILES[profile]
    samples = min(24, limit) if args.samples is None else args.samples
    if not 1 <= samples <= limit or (prefix and args.layer != 'guide'):
        parser.error(f'{profile}: samples 1..{limit}; passes only for preview')
    started = perf_counter()
    exe = build(profile, *sources(profile))
    listing = sp.check_output([exe], cwd=exe.parent).decode('utf-8').splitlines()
    fps = int(listing[0])
    total = sum(int(shot.split('\t')[0]) for shot in listing[1:])
    if args.info:
        print(f'{profile}: {total} frames, {fps} fps', *listing[1:], sep='\n')
        return
    count = total - args.start if args.count is None else args.count
    frames = sorted(set(args.png))
    if not (0 <= args.start < args.start + count <= total) or any(not args.start <= frame < args.start + count for frame in frames):
        parser.error(f'Frames outside selected range or film [0, {total})')
    output = (args.out or ROOT / 'renders' / f'{profile}.mp4').resolve()
    if output.suffix.lower() != '.mp4':
        parser.error('--out must end in .mp4')
    output.parent.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    if prefix:
        env.update({prefix + '_SAMPLES': str(samples), prefix + '_STEP': '1'})
    render = [exe, str(args.start), str(count), str(PASSES[args.layer]), str(int(args.layer == 'clean'))]
    with TemporaryDirectory(dir=output.parent) as scratch:
        directory = Path(scratch)
        movie = directory / 'movie.mp4'
        encode = ['ffmpeg', '-hide_banner', '-v', 'error', '-nostdin', '-y', '-f', 'rawvideo',
            '-framerate', str(fps), '-pixel_format', 'rgb24', '-video_size', '1920x1080', '-i', 'pipe:0',
            '-map', '0:v', '-vf', 'scale=in_range=full:out_range=tv:out_color_matrix=bt709:flags=lanczos+accurate_rnd,'
            'format=yuv420p,setparams=range=tv:color_primaries=bt709:color_trc=bt709:colorspace=bt709',
            '-an', '-c:v', 'libx264', '-preset', 'fast', '-crf', '14', '-colorspace', 'bt709', '-color_trc', 'bt709',
            '-color_primaries', 'bt709', '-movie_timescale', str(fps * 1000), '-movflags', '+faststart', movie]
        if frames:
            select = '+'.join(f'eq(n\\,{frame-args.start})' for frame in frames)
            encode.extend(['-map', '0:v', '-vf', 'select=' + select, '-fps_mode', 'passthrough',
                           '-start_number', '0', directory / '%05d.png'])
        ready = perf_counter()
        with sp.Popen(render, cwd=exe.parent, env=env, stdout=sp.PIPE) as gpu:
            try:
                sp.run(encode, stdin=gpu.stdout, check=True)
            finally:
                gpu.stdout.close()
            if gpu.wait():
                raise RuntimeError(f'D3D11 process failed: {gpu.returncode}')
        finished = perf_counter()
        verify(movie, count, fps)
        for index, frame in enumerate(frames):
            (directory / f'{index:05}.png').replace(output.with_name(f'{output.stem}_{frame:04}.png'))
        movie.replace(output)
    report = dict(profile=profile, name=output.name, start=args.start, count=count, fps=fps, samples=samples,
                  layer=args.layer, png=frames, build_seconds=round(ready-started, 3),
                  render_encode_seconds=round(finished-ready, 3), verify_seconds=round(perf_counter()-finished, 3))
    print(json.dumps(report), flush=True)


if __name__ == '__main__':
    main()
