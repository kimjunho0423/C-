#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

// ── 클라인 병 (Thierry Dugnolle 공식) ────────────────────────
//
//  참고 이미지와 동일한 "병" 모양을 내는 파라미터화.
//  원점 기준으로:
//    - 위쪽: 큰 구형 몸통 (입구가 위를 향함)
//    - 아래쪽: 좁은 목이 내려오다가 U턴 후 몸통 옆구리로 진입
//    - 연결부: 몸통 안쪽으로 들어가 입구와 이어짐
//
//  u ∈ [0, 2π) : 병을 세로로 한 바퀴 (위 입구 → 몸통 → 목 → 연결)
//  v ∈ [0, 2π) : 단면 원
//
//  핵심 수식:
//
//  공통:
//    a = 6·cos(u)·(1 + sin(u))
//    b = 16·sin(u)
//
//  u ∈ [0, π):   "바깥면" ? 몸통과 위쪽
//    px =  a + 4·(1 - cos(u)/2)·cos(u)·cos(v)
//    py =  b + 4·(1 - cos(u)/2)·sin(u)·cos(v)    ← 원래 공식
//    pz =  4·(1 - cos(u)/2)·sin(v)
//
//  u ∈ [π, 2π):  "안면" ? 목이 뚫고 들어오는 부분
//    px =  a + 4·(1 - cos(u)/2)·cos(v+π)
//    py =  b
//    pz =  4·(1 - cos(u)/2)·sin(v)
//
//  전체를 0.13 으로 스케일 다운하면 80×22 화면에 꽉 참
// ─────────────────────────────────────────────────────────────

static void klein_pt(float u, float v,
                     float *ox, float *oy, float *oz)
{
    const float PI = 3.14159265f;
    float cu = cosf(u), su = sinf(u);
    float cv = cosf(v), sv = sinf(v);
    float r  = 4.0f * (1.0f - cu * 0.5f);   // 단면 반지름 r(u)

    float px, py, pz;

    if (u < PI) {
        px =  6.0f*cu*(1.0f + su)  +  r*cu*cv;
        py =  16.0f*su              +  r*su*cv;
        pz =  r*sv;
    } else {
        px =  6.0f*cu*(1.0f + su)  +  r*cosf(v + PI);
        py =  16.0f*su;
        pz =  r*sv;
    }

    // 중심 y 보정 (병을 화면 중앙에)
    py -= 1.0f;

    // 80×22 도넛 화면 스케일
    *ox = px * 0.13f;
    *oy = py * 0.13f;
    *oz = pz * 0.13f;
}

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
        const float eps = 0.002f;

        for (u = 0.0f; u < 6.2832f; u += 0.025f) {
            for (v = 0.0f; v < 6.2832f; v += 0.040f) {

                float px, py, pz;
                float pu_x, pu_y, pu_z;
                float pv_x, pv_y, pv_z;

                klein_pt(u,      v,     &px,   &py,   &pz  );
                klein_pt(u+eps,  v,     &pu_x, &pu_y, &pu_z);
                klein_pt(u,      v+eps, &pv_x, &pv_y, &pv_z);

                float dux = (pu_x-px)/eps, duy = (pu_y-py)/eps, duz = (pu_z-pz)/eps;
                float dvx = (pv_x-px)/eps, dvy = (pv_y-py)/eps, dvz = (pv_z-pz)/eps;

                float nx = duy*dvz - duz*dvy;
                float ny = duz*dvx - dux*dvz;
                float nz = dux*dvy - duy*dvx;
                float nl = sqrtf(nx*nx + ny*ny + nz*nz);
                if (nl < 1e-6f) continue;
                nx/=nl; ny/=nl; nz/=nl;

                // ── 회전 (도넛과 동일) ─────────────────────────
                float tx, ty, tz;
                tx = px*cA + pz*sA;  tz = -px*sA + pz*cA;  px=tx; pz=tz;
                tx = nx*cA + nz*sA;  tz = -nx*sA + nz*cA;  nx=tx; nz=tz;

                ty = py*cB - pz*sB;  tz = py*sB + pz*cB;  py=ty; pz=tz;
                ty = ny*cB - nz*sB;  tz = ny*sB + nz*cB;  ny=ty; nz=tz;

                // ── 투영 (도넛과 동일) ─────────────────────────
                float D = 1.0f / (pz + 5.0f);
                int x = (int)(40 + 30.0f * px * D);
                int y = (int)(12 + 15.0f * py * D);
                int o = x + 80 * y;

                if (y>=0 && y<22 && x>=0 && x<80 && D > z[o]) {
                    z[o] = D;
                    // 도넛과 동일한 밝기 계산
                    int N = 8 * ((ny*0.7f + nz*0.5f + nx*0.3f + 1.0f) * 0.5f * 1.0f);
                    b[o] = ".,-~:;=!*#$@"[N > 11 ? 11 : N < 0 ? 0 : N];
                }
            }
        }

        printf("\x1b[H");
        int k;
        for (k = 0; k < 1761; k++)
            putchar(k % 80 ? b[k] : 10);

        A += 0.028f;
        B += 0.010f;
        usleep(30000);
    }
    return 0;
}
