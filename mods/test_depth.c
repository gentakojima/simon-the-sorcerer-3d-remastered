/* Test the depth format selection on the host without DirectDraw installed. */
#include <stdint.h>
#include <assert.h>
#include <string.h>
#define WINAPI
#define SUCCEEDED(hr) ((hr)>=0)
enum { DDPF_ZBUFFER=1, DDPF_STENCILBUFFER=2, DDSCAPS_ZBUFFER=4, DDSD_PIXELFORMAT=8, D3DENUMRET_OK=1 };
static const int IID_IDirect3D3=23, IID_IDirect3DHALDevice=42;
typedef int HRESULT, IDirectDraw4, IDirect3D3, Surf, IUnknown;
typedef uint32_t DWORD;
typedef struct { DWORD dwSize, dwFlags, dwZBufferBitDepth, dwStencilBitDepth, dwZBitMask; } DDPIXELFORMAT;
typedef struct { DWORD dwFlags; struct { DWORD dwCaps; } ddsCaps; DDPIXELFORMAT ddpfPixelFormat; } DDSURFACEDESC2;
typedef HRESULT (*Offer)(DDPIXELFORMAT *,void *);
static IDirectDraw4 driver;
static IDirect3D3 device;
static Surf surface;
static DDPIXELFORMAT formats[8],attempts[8];
static int offered,called,queried,released,failQuery,failEnum,failSurfaces;
static HRESULT query(IDirectDraw4 *d,const int *id,void **result) {
    assert(d==&driver && *id==IID_IDirect3D3);
    queried++;
    if (failQuery) return -1;
    *result=&device;
    return 0;
}
static void IDirect3D3_Release(IDirect3D3 *d) {assert(d==&device);released++;}
static HRESULT IDirect3D3_EnumZBufferFormats(IDirect3D3 *d,const int *id,Offer fn,void *arg) {
    assert(d==&device && *id==IID_IDirect3DHALDevice);
    for (int i=0;i<offered;i++) assert(fn(&formats[i],arg)==D3DENUMRET_OK);
    return failEnum?-1:0;
}
static HRESULT create(IDirectDraw4 *d,DDSURFACEDESC2 *ds,Surf **out,IUnknown *owner) {
    assert(d==&driver && ds && out && called<8);
    attempts[called++]=ds->ddpfPixelFormat;
    if (called<=failSurfaces) return -1;
    if (owner) assert(called==1);
    *out=&surface;
    return 0;
}
static const struct {
    HRESULT (*QueryInterface)(IDirectDraw4 *,const int *,void **);
    HRESULT (*CreateSurface)(IDirectDraw4 *,DDSURFACEDESC2 *,Surf **,IUnknown *);
} dd4={query,create};
#include "recursos/plus/depth.h"

static void check(DDSURFACEDESC2 *request,IUnknown *owner,int count,int bits) {
    Surf *out=NULL;
    DDSURFACEDESC2 original=*request;
    called=queried=released=0;
    HRESULT result=createDisplaySurface(&driver,request,&out,owner);
    assert(memcmp(&original,request,sizeof original)==0);
    assert(count==called && bits==precisionBits(&attempts[count-1]));
    assert(released==(failQuery?0:queried));
    if (failSurfaces>=count) assert(result<0 && !out);
    else assert(result==0 && out==&surface);
}
int main(void) {
    DDPIXELFORMAT d16={sizeof d16,DDPF_ZBUFFER,16,0,65535};
    DDPIXELFORMAT d24={sizeof d24,DDPF_ZBUFFER,24,0,0xffffff};
    DDPIXELFORMAT z24x8={sizeof d24,DDPF_ZBUFFER,32,0,0xffffff};
    DDPIXELFORMAT d24s8={sizeof d24,DDPF_ZBUFFER|DDPF_STENCILBUFFER,32,8,0};
    DDPIXELFORMAT d32={sizeof d32,DDPF_ZBUFFER,32,0,0xffffffff};
    DDSURFACEDESC2 ds={DDSD_PIXELFORMAT,{DDSCAPS_ZBUFFER},d16};
    formats[offered++]=d16;
    formats[offered++]=(DDPIXELFORMAT){sizeof d16,0,32,0,~0u};
    formats[offered++]=(DDPIXELFORMAT){0,DDPF_ZBUFFER,32,0,~0u};
    deepBuffer=1;
    check(&ds,NULL,1,16);
    formats[offered++]=d24s8;
    formats[offered++]=d24;
    formats[offered++]=z24x8;
    check(&ds,NULL,1,24);
    assert(attempts[0].dwZBufferBitDepth==32 && attempts[0].dwFlags==DDPF_ZBUFFER);
    formats[offered++]=d32;
    check(&ds,NULL,1,32);
    failSurfaces=2;
    check(&ds,NULL,3,24);
    assert(attempts[2].dwZBufferBitDepth==24);
    failSurfaces=4;
    check(&ds,NULL,5,16);
    failSurfaces=5;
    check(&ds,NULL,5,16);
    failSurfaces=0;
    failEnum=1;check(&ds,NULL,1,16);assert(released==1);failEnum=0;
    failQuery=1;check(&ds,NULL,1,16);failQuery=0;
    IUnknown owner=0;
    check(&ds,&owner,1,16);assert(!queried);
    deepBuffer=0;check(&ds,NULL,1,16);assert(!queried);
    deepBuffer=1;ds.ddsCaps.dwCaps=0;
    check(&ds,NULL,1,16);assert(!queried);
    ds.ddsCaps.dwCaps=DDSCAPS_ZBUFFER;ds.dwFlags=0;
    check(&ds,NULL,1,16);assert(!queried);
    ds.dwFlags=DDSD_PIXELFORMAT;ds.ddpfPixelFormat=d24;
    check(&ds,NULL,1,24);assert(!queried);
    ds.ddpfPixelFormat=d16;ds.ddpfPixelFormat.dwFlags|=DDPF_STENCILBUFFER;
    check(&ds,NULL,1,16);assert(!queried);
    return 0;
}
