#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

#define W      80
#define H      22
#define PIXELS (W*H)
static float zbuf[PIXELS];
static char  scr [PIXELS];

typedef struct { float x,y,z; } Vec3;
static Vec3 vsub (Vec3 a,Vec3 b){ return (Vec3){a.x-b.x,a.y-b.y,a.z-b.z};}
static Vec3 vscale(Vec3 a,float s){ return (Vec3){a.x*s,a.y*s,a.z*s};}
static Vec3 vadd3(Vec3 a,Vec3 b,Vec3 c){ return (Vec3){a.x+b.x+c.x,a.y+b.y+c.y,a.z+b.z+c.z};}
static float vdot(Vec3 a,Vec3 b){ return a.x*b.x+a.y*b.y+a.z*b.z;}
static Vec3 vcross(Vec3 a,Vec3 b){ return (Vec3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static Vec3 vnorm(Vec3 a){ float l=sqrtf(vdot(a,a)); return l>1e-6f?vscale(a,1.f/l):(Vec3){0,0,0};}
static Vec3 rotY(Vec3 v,float c,float s){ return (Vec3){ v.x*c+v.z*s,v.y,-v.x*s+v.z*c};}
static Vec3 rotX(Vec3 v,float c,float s){ return (Vec3){ v.x,v.y*c-v.z*s,v.y*s+v.z*c};}

static void raster_tri(Vec3 p0,Vec3 p1,Vec3 p2,Vec3 n,
                        float cA,float sA,float cB,float sB){
    static const Vec3 L={0.57f,0.57f,0.57f};
    p0=rotX(rotY(p0,cA,sA),cB,sB);
    p1=rotX(rotY(p1,cA,sA),cB,sB);
    p2=rotX(rotY(p2,cA,sA),cB,sB);
    n =rotX(rotY(n, cA,sA),cB,sB);
    float lum=vdot(vnorm(n),L);
    if(lum<0)lum=0;
    char ch=".,-~:;=!*#$@"[(int)(lum*11.99f)];
    int steps=50,si,ti;
    for(si=0;si<=steps;si++){
        for(ti=0;ti<=steps-si;ti++){
            float s=(float)si/steps,t=(float)ti/steps,w=1.f-s-t;
            Vec3 p=vadd3(vscale(p0,w),vscale(p1,s),vscale(p2,t));
            float D=1.f/(p.z+5.f);
            int x=(int)(40+30.f*p.x*D);
            int y=(int)(12+15.f*p.y*D);
            if(x<0||x>=W||y<0||y>=H)continue;
            int o=x+W*y;
            if(D>zbuf[o]){zbuf[o]=D;scr[o]=ch;}
        }
    }
}

static void draw_poly(Vec3 *verts,int *idx,int n,
                      float cA,float sA,float cB,float sB){
    Vec3 nm=vnorm(vcross(vsub(verts[idx[1]],verts[idx[0]]),
                         vsub(verts[idx[2]],verts[idx[0]])));
    int i;
    for(i=1;i<n-1;i++)
        raster_tri(verts[idx[0]],verts[idx[i]],verts[idx[i+1]],
                   nm,cA,sA,cB,sB);
}

int main(void){
    // ── 정20면체 좌표 ────────────────────────────────────────
    // 황금비 φ = (1+√5)/2 를 이용
    // 세 직교 황금 직사각형의 꼭짓점 12개:
    //   (0, ±1, ±φ)
    //   (±1, ±φ, 0)
    //   (±φ, 0, ±1)
    // 정12면체와 서로 쌍대(dual) 관계
    float phi=(1.f+sqrtf(5.f))*0.5f;
    float s=1.4f;

    Vec3 v[12]={
        { 0, s,s*phi},{ 0, s,-s*phi},
        { 0,-s,s*phi},{ 0,-s,-s*phi},
        { s,s*phi, 0},{ s,-s*phi, 0},
        {-s,s*phi, 0},{-s,-s*phi, 0},
        { s*phi, 0, s},{ s*phi, 0,-s},
        {-s*phi, 0, s},{-s*phi, 0,-s}
    };

    // 20개 정삼각형 면
    int f[20][3]={
        {0,4,6},{0,6,10},{0,10,2},{0,2,8},{0,8,4},
        {3,9,1},{3,1,11},{3,11,7},{3,7,5},{3,5,9},
        {4,8,9},{4,9,1},{4,1,6},
        {6,1,11},{6,11,10},
        {2,10,7},{2,7,5},{2,5,8},
        {9,8,5},{11,7,10}
    };

    float A=0,B=0.4f;
    printf("\x1b[2J\x1b[?25l");
    for(;;){
        memset(scr,32,PIXELS); memset(zbuf,0,sizeof(zbuf));
        float cA=cosf(A),sA=sinf(A),cB=cosf(B),sB=sinf(B);
        int i; for(i=0;i<20;i++) draw_poly(v,f[i],3,cA,sA,cB,sB);
        printf("\x1b[H");
        int k; for(k=0;k<PIXELS;k++){putchar(scr[k]);if((k+1)%W==0)putchar('\n');}
        printf("  [ 정20면체  Icosahedron ]  Ctrl+C to exit     ");
        fflush(stdout);
        A+=0.025f; B+=0.010f;
        usleep(30000);
    }
    return 0;
}
