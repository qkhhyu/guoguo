// 把录音压成每个采样 5 位，给 tools/voice.py 用。解码在 firmware/board/media_player.cc 的 Adpcm。
// 用法：adpcm 录音 结果 [录音 结果 ...]。录音是 16 kHz 单声道的 16 位采样，没有文件头
// 结果：头两个字节是它有多响，后面每 5 个字节是 8 个采样，低位在前
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define RATE 16000
#define DEPTH 3      /* 往后看几个采样。再多看，慢几倍也好不了多少 */

static const int STEP[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int INDEX[16] = {-1, -1, -1, -1, -1, -1, -1, -1, 1, 2, 4, 6, 8, 10, 13, 16};

typedef struct { int value, index; } state_t;
static int clamp(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static state_t decode(state_t s, int code)
{
    const int size = code & 15, delta = STEP[s.index] * (2 * size + 1) >> 4;
    return (state_t){clamp(code & 16 ? s.value - delta : s.value + delta, -32768, 32767), clamp(s.index + INDEX[size], 0, 88)};
}

/* 只看眼前这个采样，声音突然变大时会跟不上，听着就是破音。所以往后多看几个，挑误差加起来最小的走法 */
static double best(state_t s, const short *x, int left, int depth, double limit, int *code)
{
    if (!depth || !left) return 0;
    const int d = x[0] - s.value, sign = d < 0 ? 16 : 0, near = clamp(abs(d) * 8 / STEP[s.index], 0, 15);
    double low = limit;
    for (int size = near > 0 ? near - 1 : 0; size <= near + 2 && size < 16; size++) {
        const state_t next = decode(s, sign | size);
        const double e = (double)(next.value - x[0]) * (next.value - x[0]);
        if (e >= low) continue;
        const double all = e + best(next, x + 1, left - 1, depth - 1, low - e, NULL);
        if (all >= low) continue;
        low = all;
        if (code) *code = sign | size;
    }
    return low;
}

/* 有声音的部分的有效值。算法和 firmware/board/louder.h 一致：去掉低音，每 5 毫秒一块，比平时低 25 dB 的算停顿 */
static int loudness(const short *x, int n)
{
    enum { BLOCK = RATE / 200 };
    const double w = 2 * 3.14159265358979 * 180 / RATE, a = sin(w) / sqrt(2), b = (1 + cos(w)) / 2 / (1 + a), a1 = -2 * cos(w) / (1 + a), a2 = (1 - a) / (1 + a);
    const int blocks = n / BLOCK;
    double *e = calloc(blocks + 1, sizeof *e), z1 = 0, z2 = 0, level = 0;
    for (int i = 0; i < blocks * BLOCK; i++) {
        const double y = b * x[i] + z1;
        z1 = -2 * b * x[i] - a1 * y + z2;
        z2 = b * x[i] - a2 * y;
        e[i / BLOCK] += y * y / BLOCK;
        if (e[i / BLOCK] > level) level = e[i / BLOCK];
    }
    for (int k = 0; k < 20; k++) {
        double sum = 0;
        int count = 0;
        for (int i = 0; i < blocks; i++) if (e[i] > level * 0.003) sum += e[i], count++;
        if (count) level = sum / count;
    }
    free(e);
    return (int)sqrt(level);
}

int main(int argc, char **argv)
{
    static short x[RATE * 600 + 8];
    for (int f = 1; f + 1 < argc; f += 2) {
        FILE *in = fopen(argv[f], "rb"), *out = fopen(argv[f + 1], "wb");
        if (!in || !out) { fprintf(stderr, "打不开 %s\n", argv[!in ? f : f + 1]); return 1; }
        int n = (int)fread(x, 2, RATE * 600, in);
        const int loud = loudness(x, n);
        while (n % 8) x[n++] = 0;
        fputc(loud & 255, out);
        fputc(loud >> 8, out);
        state_t s = {0, 0};
        unsigned long long bits = 0;
        for (int i = 0; i < n; i++) {
            int code = 0;
            best(s, x + i, n - i, DEPTH, 1e300, &code);
            s = decode(s, code);
            bits |= (unsigned long long)code << i % 8 * 5;
            if (i % 8 < 7) continue;
            fwrite(&bits, 1, 5, out);
            bits = 0;
        }
        fclose(in);
        if (fclose(out)) return 1;
    }
    return 0;
}
