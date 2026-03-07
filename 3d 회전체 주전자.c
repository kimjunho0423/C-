#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

#define W 80
#define H 22
#define PIXELS (W*H)

static float zbuf[PIXELS];
static char  cbuf[PIXELS];

// Light direction (normalized)
static const float LX = 0.5f, LY = 0.7f, LZ = 0.5f;

static void project_and_draw(
    float px, float py, float pz,
    float nx, float ny, float nz,
    float camDist)
{
    float D = 1.0f / (pz + camDist);
    int x = (int)(W/2 + 30 * px * D);
    int y = (int)(H/2 - 14 * py * D);
    if (x < 0 || x >= W || y < 0 || y >= H) return;
    int o = x + W * y;
    if (D > zbuf[o]) {
        zbuf[o] = D;
        float lum = nx*LX + ny*LY + nz*LZ;
        if (lum < 0) lum = 0;
        int N = (int)(lum * 11.99f);
        if (N > 11) N = 11;
        cbuf[o] = ".,-~:;=!*#$@"[N];
    }
}

static void rotate_point(float *x, float *y, float *z,
                          float cosA, float sinA,
                          float cosB, float sinB)
{
    // rotate around Z by A
    float tx = *x*cosA - *y*sinA;
    float ty = *x*sinA + *y*cosA;
    float tz = *z;
    // rotate around X by B
    *x = tx;
    *y = ty*cosB - tz*sinB;
    *z = ty*sinB + tz*cosB;
}

// Teapot body profile: r(t), y(t) for t in [0,1]
// Models a squat teapot body
static void body_profile(float t, float *r, float *h) {
    // t=0 bottom, t=1 top
    // Use a simple polynomial profile
    float y = -1.2f + 2.4f * t;
    float rr;
    if (t < 0.1f) {
        // flat bottom disk
        rr = 0.5f * t / 0.1f;
    } else if (t < 0.5f) {
        // belly out
        float s = (t - 0.1f) / 0.4f;
        rr = 0.5f + 0.6f * sinf(s * (float)M_PI);
    } else if (t < 0.85f) {
        // narrow toward neck
        float s = (t - 0.5f) / 0.35f;
        rr = 1.1f - 0.7f * s;
    } else {
        // small lip/rim
        float s = (t - 0.85f) / 0.15f;
        rr = 0.4f + 0.15f * sinf(s * (float)M_PI);
    }
    *r = rr;
    *h = y;
}

int main() {
    float A = 0, B = 0.3f;
    printf("\x1b[2J");

    for (;;) {
        memset(cbuf, 32, PIXELS);
        memset(zbuf, 0, sizeof(zbuf));

        float cosA = cosf(A), sinA = sinf(A);
        float cosB = cosf(B), sinB = sinf(B);

        // ---- BODY (surface of revolution) ----
        float dt = 0.02f, dphi = 0.04f;
        float t, phi;
        for (t = 0; t <= 1.0f; t += dt) {
            float r0, h0, r1, h1;
            body_profile(t, &r0, &h0);
            body_profile(t + dt, &r1, &h1);

            for (phi = 0; phi < 6.2832f; phi += dphi) {
                float cp = cosf(phi), sp = sinf(phi);
                float cp2 = cosf(phi+dphi), sp2 = sinf(phi+dphi);

                // 4 corners of a quad patch
                float px = r0*cp, py = h0, pz = r0*sp;

                // normal: outward radial + slope component
                float dr = r1 - r0, dh = h1 - h0;
                float len = sqrtf(dr*dr + dh*dh);
                float nr = dh/len, nh = -dr/len;  // tangent rotated 90
                float nx = nr*cp, ny = nh, nz = nr*sp;
                float nl = sqrtf(nx*nx+ny*ny+nz*nz);
                nx/=nl; ny/=nl; nz/=nl;

                float qx=px, qy=py, qz=pz;
                float qnx=nx, qny=ny, qnz=nz;
                rotate_point(&qx,&qy,&qz,cosA,sinA,cosB,sinB);
                rotate_point(&qnx,&qny,&qnz,cosA,sinA,cosB,sinB);
                project_and_draw(qx, qy, qz, qnx, qny, qnz, 5.0f);
            }
        }

        // ---- SPOUT ----
        // Spout: a tube swept along a parabolic arc from the body side
        float su;
        int sphi;
        float SR = 0.12f; // tube radius
        for (su = 0; su <= 1.0f; su += 0.025f) {
            // centerline of spout
            float sc_x = 0.9f + su * 0.8f;
            float sc_y = -0.2f + su * 1.1f;
            float sc_z = 0.0f;
            // tangent
            float td_x = 0.8f, td_y = 1.1f, td_z = 0.0f;
            float tl = sqrtf(td_x*td_x+td_y*td_y+td_z*td_z);
            td_x/=tl; td_y/=tl; td_z/=tl;
            // make frame (n, b)
            float fn_x = -td_y, fn_y = td_x, fn_z = 0.0f;
            float fb_x = 0, fb_y = 0, fb_z = 1.0f;

            for (sphi = 0; sphi < 24; sphi++) {
                float a1 = sphi * 6.2832f / 24;
                float cp1 = cosf(a1), sp1 = sinf(a1);
                float px = sc_x + SR*(cp1*fn_x + sp1*fb_x);
                float py = sc_y + SR*(cp1*fn_y + sp1*fb_y);
                float pz = sc_z + SR*(cp1*fn_z + sp1*fb_z);
                float nx = cp1*fn_x + sp1*fb_x;
                float ny2 = cp1*fn_y + sp1*fb_y;
                float nz = cp1*fn_z + sp1*fb_z;
                rotate_point(&px,&py,&pz,cosA,sinA,cosB,sinB);
                rotate_point(&nx,&ny2,&nz,cosA,sinA,cosB,sinB);
                project_and_draw(px,py,pz,nx,ny2,nz,5.0f);
            }
        }

        // ---- HANDLE ----
        // Handle: a tube swept along a circular arc on the opposite side
        for (su = 0; su <= 1.0f; su += 0.025f) {
            float ang = su * (float)M_PI;
            float sc_x = -0.9f - 0.5f * sinf(ang);
            float sc_y = 0.4f - 0.8f * cosf(ang);
            float sc_z = 0.0f;
            // tangent
            float td_x = -0.5f * cosf(ang);
            float td_y =  0.8f * sinf(ang);
            float td_z = 0.0f;
            float tl = sqrtf(td_x*td_x+td_y*td_y+td_z*td_z);
            if (tl < 1e-5f) continue;
            td_x/=tl; td_y/=tl;
            float fn_x = -td_y, fn_y = td_x, fn_z = 0.0f;
            float fb_x = 0, fb_y = 0, fb_z = 1.0f;
            float HR = 0.1f;

            int hphi;
            for (hphi = 0; hphi < 20; hphi++) {
                float a1 = hphi * 6.2832f / 20;
                float cp1 = cosf(a1), sp1 = sinf(a1);
                float px = sc_x + HR*(cp1*fn_x + sp1*fb_x);
                float py = sc_y + HR*(cp1*fn_y + sp1*fb_y);
                float pz = sc_z + HR*(cp1*fn_z + sp1*fb_z);
                float nx = cp1*fn_x + sp1*fb_x;
                float ny2 = cp1*fn_y + sp1*fb_y;
                float nz = cp1*fn_z + sp1*fb_z;
                rotate_point(&px,&py,&pz,cosA,sinA,cosB,sinB);
                rotate_point(&nx,&ny2,&nz,cosA,sinA,cosB,sinB);
                project_and_draw(px,py,pz,nx,ny2,nz,5.0f);
            }
        }

        // ---- LID ----
        // Lid: small flattened torus on top
        float lu, lv;
        for (lu = 0; lu < 6.2832f; lu += 0.05f) {
            for (lv = 0; lv < 6.2832f; lv += 0.15f) {
                float R = 0.3f, r = 0.1f;
                float px = (R + r*cosf(lv)) * cosf(lu);
                float py = 1.2f + r * sinf(lv) * 0.4f;
                float pz = (R + r*cosf(lv)) * sinf(lu);
                float nx = cosf(lv)*cosf(lu);
                float ny2 = sinf(lv);
                float nz = cosf(lv)*sinf(lu);
                rotate_point(&px,&py,&pz,cosA,sinA,cosB,sinB);
                rotate_point(&nx,&ny2,&nz,cosA,sinA,cosB,sinB);
                project_and_draw(px,py,pz,nx,ny2,nz,5.0f);
            }
        }

        printf("\x1b[H");
        int k;
        for (k = 0; k < PIXELS; k++) {
            putchar(cbuf[k]);
            if ((k+1) % W == 0) putchar('\n');
        }

        A += 0.025f;
        usleep(30000);
    }
    return 0;
}

