// Mobius Strip ? ASCII 3D (C)
// 도넛 코드와 동일한 화면 세팅 (80x22, scale 30/15, cam 5)
//
// Build: gcc -O2 -o mobius mobius.c -lm
// Run:   ./mobius

#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

int main() {
    float A = 0, B = 0;
    float z[1760];
    char  b[1760];

    printf("\x1b[2J");

    for (;;) {
        memset(b, 32, 1760);
        memset(z,  0, 7040);

        float cA = cosf(A), sA = sinf(A);
        float cB = cosf(B), sB = sinf(B);

        float u, v;
        for (u = 0.0f; u < 6.2832f; u += 0.010f) {
            float cu2 = cosf(u * 0.5f), su2 = sinf(u * 0.5f);
            float cu  = cosf(u),        su  = sinf(u);

            for (v = -1.5f; v <= 1.5f; v += 0.05f) {
                // ── 뫼비우스 표면 좌표 ──────────────────────
                // R=2 로 도넛과 비슷한 크기
                float R  = 2.0f;
                float r  = R + v * cu2;
                float px = r * cu;
                float py = r * su;
                float pz = v * su2;

                // ── 법선 (∂p/∂u × ∂p/∂v) ────────────────────
                float dux = -su*r  + cu*(-v*su2*0.5f);
                float duy =  cu*r  + su*(-v*su2*0.5f);
                float duz =  v*cu2*0.5f;

                float dvx = cu2*cu;
                float dvy = cu2*su;
                float dvz = su2;

                float nx = duy*dvz - duz*dvy;
                float ny = duz*dvx - dux*dvz;
                float nz = dux*dvy - duy*dvx;
                float nl = sqrtf(nx*nx + ny*ny + nz*nz);
                if (nl < 1e-6f) continue;
                nx/=nl; ny/=nl; nz/=nl;

                // ── 회전 (도넛과 동일한 방식) ─────────────────
                // Y축 회전 (A)
                float tx = px*cA + pz*sA;
                float tz = -px*sA + pz*cA;
                px = tx; pz = tz;
                float tnx = nx*cA + nz*sA;
                float tnz = -nx*sA + nz*cA;
                nx = tnx; nz = tnz;

                // X축 회전 (B)
                float ty  = py*cB - pz*sB;
                tz        = py*sB + pz*cB;
                py = ty; pz = tz;
                float tny  = ny*cB - nz*sB;
                tnz        = ny*sB + nz*cB;
                ny = tny; nz = tnz;

                // ── 투영 (도넛과 동일: scale 30/15, cam 5) ────
                float D = 1.0f / (pz + 5.0f);
                int x = (int)(40 + 30.0f * px * D);
                int y = (int)(12 + 15.0f * py * D);
                int o = x + 80 * y;

                if (y >= 0 && y < 22 && x >= 0 && x < 80 && D > z[o]) {
                    z[o] = D;
                    // 도넛과 동일한 밝기 계산 방식
                    float lum = nx*0.7f + ny*0.5f + nz*0.4f;
                    int N = (int)(lum * 8.0f);
                    if (N < 0) N = 0;
                    if (N > 11) N = 11;
                    b[o] = ".,-~:;=!*#$@"[N];
                }
            }
        }

        printf("\x1b[H");
        int k;
        for (k = 0; k < 1761; k++) {
            putchar(k % 80 ? b[k] : 10);
        }

        A += 0.020f;
        B += 0.007f;
        usleep(30000);
    }
    return 0;
}

