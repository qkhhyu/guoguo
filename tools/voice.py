"""把界面要念的句子、自带故事的名字和正文合成语音，打包成 build/voice.bin，和固件一起烧进板子。

python tools/voice.py

用 Windows 自带的中文语音合成，只写文件，不会出声。只适合自己家用；给别人用要换成真人录音。
想换某一句：把录音放到存储卡的 /guoguo/say/<编号>.mp3，板子会优先用它。编号用 python tools/voice.py --list 查。
  "SND2" u32 条数；每条 {u32 句子的哈希, u32 偏移, u32 字节数}；声音是 16 kHz 单声道，压缩的办法见 adpcm.c
"""
import array
import itertools
import json
import os
import re
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'build/voice'
ENCODER = ROOT / 'tools/adpcm.c'
RATE = 16000
PARTITION = 4 << 20


def fnv1a(text):
    """和 firmware/board/media_player.cc 的 Hash 一致"""
    h = 2166136261
    for b in text.encode('utf-8'):
        h = ((h ^ b) * 16777619) & 0xFFFFFFFF
    return h


def phrases():
    """界面会念的全部句子，直接从 C 源码里收集"""
    colors = re.findall(r'"(\S+?)"', re.search(r'NAME\[\] = \{(.+?)\}', (ROOT / 'ui/app_game.c').read_text('utf-8')).group(1))
    out = []
    for f in ('theme.c', 'builtin.c', 'app_home.c', 'app_story.c', 'app_stars.c', 'app_garden.c', 'app_game.c', 'app_media.c', 'core.c'):
        code = re.sub(r'/\*.*?\*/', '', (ROOT / 'ui' / f).read_text('utf-8'), flags=re.S)
        code = re.sub(r'"\s*\n\s*"', '', code)      # C 里分几行写的长句子，接成一句
        for s in re.findall(r'"((?:[^"\\]|\\.)*)"', code):
            if not re.search(r'[\u4e00-\u9fff]', s) or s in colors or (f == 'theme.c' and re.fullmatch(r'小..', s)):
                continue
            n = s.count('%s')
            out += [s.replace('%s', '{}').format(*c) for c in itertools.permutations(colors, n)] if n else [s]
    return list(dict.fromkeys(out))


def speak(jobs, rate):
    """用 Windows 自带语音合成单声道 WAV，已有的跳过。jobs: [(文字, 文件)]"""
    jobs = [(t, str(p)) for t, p in jobs if not p.exists()]
    if not jobs:
        return
    if sys.platform != 'win32':
        sys.exit('语音合成要在 Windows 上运行')
    todo = ROOT / 'build/speak.json'
    todo.write_text(json.dumps([{'t': t, 'p': p} for t, p in jobs], ensure_ascii=False), 'utf-8-sig')
    ps = f'''
Add-Type -AssemblyName System.Speech
$s = New-Object System.Speech.Synthesis.SpeechSynthesizer
$v = $s.GetInstalledVoices() | Where-Object {{ $_.Enabled -and $_.VoiceInfo.Culture.Name -eq 'zh-CN' }} | Select-Object -First 1
if (-not $v) {{ Write-Output '没有安装中文语音'; exit 2 }}
$s.SelectVoice($v.VoiceInfo.Name); $s.Rate = -1
$f = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo({rate}, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
foreach ($j in (Get-Content -Raw -Encoding UTF8 '{todo}' | ConvertFrom-Json)) {{ $s.SetOutputToWaveFile($j.p, $f); $s.Speak($j.t) }}
$s.SetOutputToNull(); Write-Output ('语音：' + $v.VoiceInfo.Name)'''
    r = subprocess.run(['powershell.exe', '-NoProfile', '-Command', ps], capture_output=True)
    print(r.stdout.decode('gbk', 'replace').strip() or r.stderr.decode('gbk', 'replace')[:400])
    if r.returncode:
        sys.exit(1)


def compile_c(source, exe, *options):
    """用 .deps 里的 zig 编译。源文件没变就跳过"""
    if exe.exists() and exe.stat().st_mtime > source.stat().st_mtime:
        return
    exe.parent.mkdir(parents=True, exist_ok=True)
    cache = str(ROOT / '.deps/zig-cache')
    subprocess.run([str(ROOT / '.deps/zig/ziglang/zig.exe'), 'c++' if source.suffix == '.cc' else 'cc', '-O2', '-Wall', *options, str(source), '-o', str(exe)],
                   check=True, env={**os.environ, 'ZIG_GLOBAL_CACHE_DIR': cache, 'ZIG_LOCAL_CACHE_DIR': cache})


def encode(clips):
    """压缩几段声音，见 adpcm.c。clips: [(采样, 存到哪个文件)]"""
    if not clips:
        return
    exe = OUT / 'adpcm.exe'
    compile_c(ENCODER, exe)
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        raws = [Path(tmp) / str(i) for i in range(len(clips))]
        for raw, (pcm, _) in zip(raws, clips):
            raw.write_bytes(pcm.tobytes())
        jobs = [str(a) for raw, (_, file) in zip(raws, clips) for a in (raw, file)]
        subprocess.run([str(exe), *jobs], check=True)


def samples(path):
    """读 WAV，去掉头尾的静音"""
    with wave.open(str(path)) as w:
        assert (w.getnchannels(), w.getsampwidth(), w.getframerate()) == (1, 2, RATE), path
        pcm = array.array('h', w.readframes(w.getnframes()))
    loud = [i for i in range(0, len(pcm), 80) if max(map(abs, pcm[i:i + 80])) > 160]
    return pcm[max(0, loud[0] - 800):loud[-1] + 2400] if loud else pcm


def main():
    todo = phrases()
    if '--list' in sys.argv:
        print('\n'.join(f'{fnv1a(t):08x}  {t}' for t in todo))
        return
    OUT.mkdir(parents=True, exist_ok=True)
    speak([(t, OUT / f'{fnv1a(t):08x}.wav') for t in todo], RATE)
    files = {fnv1a(t): OUT / f'{fnv1a(t):08x}.adpcm' for t in todo}
    old = lambda f: not f.exists() or f.stat().st_mtime < max(f.with_suffix('.wav').stat().st_mtime, ENCODER.stat().st_mtime)
    encode([(samples(f.with_suffix('.wav')), f) for f in files.values() if old(f)])
    clips = {h: f.read_bytes() for h, f in files.items()}
    assert len(clips) == len(todo), '有两句话的哈希撞了，改一个字'
    offset = 8 + 12 * len(clips)
    table, data = b'', b''
    for h, clip in sorted(clips.items()):
        table += struct.pack('<III', h, offset + len(data), len(clip))
        data += clip
    pack = b'SND2' + struct.pack('<I', len(clips)) + table + data
    if len(pack) > PARTITION:
        sys.exit(f'语音包 {len(pack) / 1048576:.2f} MB，超过板子上 4 MB 的分区')
    file = ROOT / 'build/voice.bin'
    if not file.exists() or file.read_bytes() != pack:
        file.write_bytes(pack)
    print(f'语音包 {len(clips)} 句，{len(data) / 5 * 8 / RATE:.0f} 秒，{len(pack) / 1048576:.2f} MB，占分区 {len(pack) * 100 // PARTITION}%')


if __name__ == '__main__':
    main()
