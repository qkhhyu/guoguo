"""把界面要念的句子、自带故事的名字和正文合成语音，打包成 build/voice.bin，和固件一起烧进板子。

python tools/voice.py

用 Windows 自带的中文语音合成，只写文件，不会出声。只适合自己家用；给别人用要换成真人录音。
想换某一句：把录音放到存储卡的 /guoguo/say/<编号>.mp3，板子会优先用它。编号用 python tools/voice.py --list 查。
  "SND1" u32 条数；每条 {u32 句子的哈希, u32 偏移, u32 字节数}；声音是 16 kHz 单声道 IMA ADPCM，低 4 位在前
"""
import array
import itertools
import json
import re
import struct
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / 'build/voice'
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
    for f in ('theme.c', 'builtin.c', 'app_home.c', 'app_story.c', 'app_garden.c', 'app_game.c', 'app_media.c', 'core.c'):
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


STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
        337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
        5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]


def encode(pcm):
    """IMA ADPCM：每个采样存 4 位。解码在 media_player.cc 的 Adpcm"""
    value = index = 0
    nibbles = bytearray()
    for s in pcm:
        step, diff, code = STEP[index], s - value, 0
        if diff < 0:
            code, diff = 8, -diff
        delta = step >> 3
        for bit in (4, 2, 1):
            if diff >= step:
                code |= bit
                diff -= step
                delta += step
            step >>= 1
        value = max(-32768, min(32767, value - delta if code & 8 else value + delta))
        index = max(0, min(88, index + (-1 if code & 7 < 4 else (code & 7) * 2 - 6)))
        nibbles.append(code)
    if len(nibbles) & 1:
        nibbles.append(0)
    return bytes(a | b << 4 for a, b in zip(nibbles[::2], nibbles[1::2]))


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
    clips = {}
    for t in todo:
        wav = OUT / f'{fnv1a(t):08x}.wav'
        packed = wav.with_suffix('.adpcm')
        if not packed.exists() or packed.stat().st_mtime < wav.stat().st_mtime:
            packed.write_bytes(encode(samples(wav)))
        clips[fnv1a(t)] = packed.read_bytes()
    assert len(clips) == len(todo), '有两句话的哈希撞了，改一个字'
    offset = 8 + 12 * len(clips)
    table, data = b'', b''
    for h, clip in sorted(clips.items()):
        table += struct.pack('<III', h, offset + len(data), len(clip))
        data += clip
    pack = b'SND1' + struct.pack('<I', len(clips)) + table + data
    if len(pack) > PARTITION:
        sys.exit(f'语音包 {len(pack) / 1048576:.2f} MB，超过板子上 4 MB 的分区')
    file = ROOT / 'build/voice.bin'
    if not file.exists() or file.read_bytes() != pack:
        file.write_bytes(pack)
    print(f'语音包 {len(clips)} 句，{len(data) * 2 / RATE:.0f} 秒，{len(pack) / 1048576:.2f} MB，占分区 {len(pack) * 100 // PARTITION}%')


if __name__ == '__main__':
    main()
