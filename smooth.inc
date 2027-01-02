/* GNU GPL version 3 with the VisualC Runtime Exception. See LICENSE-EXCEPTION. */
/* Shapes with smooth edges. GDI sets every pixel either on or off, which
   leaves steps along curves and slanted lines. Here each pixel is mixed by how
   much of it the shape covers. Straight edges stay exactly as sharp as before. */
#pragma once
#include <math.h>
#pragma comment(lib,"msimg32.lib")
typedef struct { float x,y; } Spot;
#define NO_FILL ((COLORREF)-1)
static HDC smoothDC;
static DWORD *smoothBits;
static int smoothWide,smoothHigh;
/* A transparent sheet of pixels, kept for the next shape. */
static DWORD *smooth_sheet(int w,int h) {
    if(w<1 || h<1 || w>8192 || h>8192) return NULL;
    if(!smoothDC) smoothDC=CreateCompatibleDC(NULL);
    if(w>smoothWide || h>smoothHigh) {
        int wide=max(w,smoothWide),high=max(h,smoothHigh); void *bits=NULL; BITMAPINFO b={0};
        b.bmiHeader.biSize=sizeof b.bmiHeader; b.bmiHeader.biWidth=wide; b.bmiHeader.biHeight=-high; b.bmiHeader.biPlanes=1; b.bmiHeader.biBitCount=32;
        HBITMAP next=CreateDIBSection(smoothDC,&b,DIB_RGB_COLORS,&bits,NULL,0);
        if(!next) return NULL;
        HGDIOBJ old=SelectObject(smoothDC,next); if(smoothBits) DeleteObject(old);
        smoothBits=bits; smoothWide=wide; smoothHigh=high;
    }
    GdiFlush(); return smoothBits;
}
static float smooth_part(float v) { return v<0?0:v>1?1:v; }
/* Two inks over each other: how much of the pixel belongs to either one. */
static DWORD smooth_pixel(COLORREF a,float pa,COLORREF b,float pb) {
    float red=GetRValue(a)*pa+GetRValue(b)*pb,green=GetGValue(a)*pa+GetGValue(b)*pb,blue_=GetBValue(a)*pa+GetBValue(b)*pb;
    return (DWORD)((pa+pb)*255+.5f)<<24|(DWORD)(red+.5f)<<16|(DWORD)(green+.5f)<<8|(DWORD)(blue_+.5f);
}
static void smooth_show(HDC dc,int x,int y,int w,int h) {
    AlphaBlend(dc,x,y,w,h,smoothDC,0,0,w,h,(BLENDFUNCTION){AC_SRC_OVER,0,255,AC_SRC_ALPHA});
}
/* Distance from a point to the edge of the shape, negative inside. */
static float smooth_box_edge(float px_,float py_,float hw,float hh,float r) {
    float qx=fabsf(px_)-hw+r,qy=fabsf(py_)-hh+r,ox_=max(qx,0),oy_=max(qy,0);
    return min(max(qx,qy),0)+sqrtf(ox_*ox_+oy_*oy_)-r;
}
static float smooth_oval_edge(float px_,float py_,float rx,float ry) {
    if(rx<=0 || ry<=0) return 1;
    float ax=px_/rx,ay=py_/ry,k=sqrtf(ax*ax+ay*ay),bx=ax/rx,by=ay/ry,g=sqrtf(bx*bx+by*by);
    return g>0?k*(k-1)/g:-min(rx,ry);
}
static void smooth_shape(HDC dc,int x,int y,int w,int h,float radius,int oval,COLORREF fill,COLORREF border,float width) {
    DWORD *bits=smooth_sheet(w,h); float hw=w/2.f,hh=h/2.f; if(!bits) return;
    radius=min(radius,min(hw,hh)); DWORD inside=fill==NO_FILL?0:smooth_pixel(fill,1,fill,0);
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) {
        float px_=i+.5f-hw,py_=j+.5f-hh; DWORD *at=bits+j*smoothWide+i;
        float out=oval?smooth_oval_edge(px_,py_,hw,hh):smooth_box_edge(px_,py_,hw,hh,radius);
        if(!oval && out<-width-1) { *at=inside; continue; }
        float in=oval?smooth_oval_edge(px_,py_,hw-width,hh-width):out+width,all=smooth_part(.5f-out),middle=min(all,smooth_part(.5f-in));
        *at=smooth_pixel(border,all-middle,fill==NO_FILL?border:fill,fill==NO_FILL?0:middle);
    }
    smooth_show(dc,x,y,w,h);
}
static inline void smooth_round(HDC dc,int x,int y,int w,int h,int round,COLORREF fill,COLORREF border,int width) {
    smooth_shape(dc,x,y,w,h,round/2.f,0,fill,border,(float)width);
}
static inline void smooth_oval(HDC dc,int x,int y,int w,int h,COLORREF fill,COLORREF border,int width) {
    smooth_shape(dc,x,y,w,h,0,1,fill,border,(float)width);
}
/* A line through all points with round ends. A closed one is filled. */
static inline void smooth_line(HDC dc,const Spot *p,int n,float width,COLORREF c,int closed) {
    float l=p[0].x,t=p[0].y,r=l,b=t; if(n<2) return;
    for(int i=1;i<n;i++) { l=min(l,p[i].x); r=max(r,p[i].x); t=min(t,p[i].y); b=max(b,p[i].y); }
    int x=(int)floorf(l-width/2-1),y=(int)floorf(t-width/2-1),w=(int)ceilf(r+width/2+1)-x,h=(int)ceilf(b+width/2+1)-y;
    DWORD *bits=smooth_sheet(w,h); if(!bits) return;
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) {
        float cx=x+i+.5f,cy=y+j+.5f,best=1e9f; int in=0;
        for(int k=0;k<n-!closed;k++) {
            Spot a=p[k],e=p[(k+1)%n]; float dx=e.x-a.x,dy=e.y-a.y,len=dx*dx+dy*dy,at=len>0?smooth_part(((cx-a.x)*dx+(cy-a.y)*dy)/len):0;
            float ex=cx-a.x-at*dx,ey=cy-a.y-at*dy; best=min(best,ex*ex+ey*ey);
            if((a.y>cy)!=(e.y>cy) && cx<a.x+(cy-a.y)*dx/dy) in=!in;
        }
        float d=sqrtf(best); if(closed && in) d=-d;
        float part=smooth_part(width/2+.5f-d); bits[j*smoothWide+i]=smooth_pixel(c,part,c,0);
    }
    smooth_show(dc,x,y,w,h);
}
/* A small open arrow around its middle: 0 down, 1 up, 2 left, 3 right. */
static inline void smooth_arrow(HDC dc,float x,float y,float n,int way,COLORREF c) {
    float s=n/2; Spot p[3]={{-n,-s},{0,s},{n,-s}};
    for(int i=0;i<3;i++) {
        float u=p[i].x,v=p[i].y; if(way&1) v=-v;
        p[i]=way<2?(Spot){x+u,y+v}:(Spot){x-v,y+u};
    }
    smooth_line(dc,p,3,max(1.2f,n*.38f),c,0);
}
/* A filled triangle with slightly rounded corners, as on scroll bars. */
static inline void smooth_triangle(HDC dc,float x,float y,float n,int way,COLORREF c) {
    float s=n*.55f; Spot p[3]={{-n,-s},{0,s},{n,-s}};
    for(int i=0;i<3;i++) {
        float u=p[i].x,v=p[i].y; if(way&1) v=-v;
        p[i]=way<2?(Spot){x+u,y+v}:(Spot){x-v,y+u};
    }
    smooth_line(dc,p,3,n*.3f,c,1);
}
