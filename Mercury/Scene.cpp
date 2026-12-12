// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <new>
#include <math.h>
#include <algorithm>
#include <string.h>

namespace demo {
static float clamp(float x,float a,float b) { return std::max(a,std::min(b,x)); }
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}

bool Scene::begin(int w,int h) {
    if (w<W*2/3 || w>2*W || h<H*2/3 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=0;
    field_.reset(new(std::nothrow) uint16_t[NX*NY]);
    if (!field_) return false;
    spin_=1;
    for (int i=0;i<14;i++) {
        float a=i*2.399963f,r=4+float((i*7)%13);
        drops_[i]={120+78*cosf(a),67+43*sinf(a),r,32*sinf(a),-45*cosf(a)};
    }
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    gx_=clamp(x*config::TiltGain,-1,1);
    gy_=clamp(y*config::TiltGain,-1,1);
}
void Scene::action() {
    if (paused_) return;
    spin_=-spin_;
    for (int i=0;i<14;i++) {
        float a=i*2.399963f;
        drops_[i].vx=210*cosf(a)*spin_;
        drops_[i].vy=175*sinf(a)*spin_;
    }
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        carry_+=std::min(dt,uint32_t(500));
        while (carry_>=25) { carry_-=25; tick_=(tick_+1)%120000; step(); }
    }
    draw();
}
void Scene::step() {
    // Surface attraction at short range and soft repulsion at the centres.
    for (int i=0;i<14;i++) for (int j=0;j<i;j++) {
        Drop& a=drops_[i]; Drop& b=drops_[j];
        float x=a.x-b.x,y=a.y-b.y,d=sqrtf(x*x+y*y+.1f),r=a.r+b.r;
        if (d>=1.55f*r) continue;
        float force=(r*.88f-d)*(d<r*.88f?2.3f:.23f)/d;
        float w=b.r*b.r/(a.r*a.r+b.r*b.r);
        a.vx+=force*x*w; a.vy+=force*y*w;
        b.vx-=force*x*(1-w); b.vy-=force*y*(1-w);
    }
    int index=0;
    for (auto& b:drops_) {
        float a=tick_*.024f+index*2.4f;
        b.vx=(b.vx+gx_*6+1.25f*cosf(a))*.975f;
        b.vy=(b.vy+gy_*6+1.25f*sinf(a))*.975f;
        b.x+=b.vx*.025f;
        b.y+=b.vy*.025f;
        float x=clamp(b.x,b.r+6,W-b.r-6),y=clamp(b.y,b.r+6,H-b.r-6);
        if (x!=b.x) b.vx*=-.79f;
        if (y!=b.y) b.vy*=-.79f;
        b.x=x; b.y=y; ++index;
    }
}
void Scene::draw() {
    // Accumulate finite-support kernels on a half-resolution grid.
    memset(field_.get(),0,NX*NY*sizeof(uint16_t));
    for (auto b:drops_) {
        float factor=1/(4.7f*b.r*b.r);
        int l=std::max(0,int(b.x/2-1.1f*b.r)),r=std::min(NX-1,int(b.x/2+1.1f*b.r));
        int top=std::max(0,int(b.y/2-1.1f*b.r)),bottom=std::min(NY-1,int(b.y/2+1.1f*b.r));
        for (int y=top;y<=bottom;y++) for (int x=l;x<=r;x++) {
            float u=x*2-b.x,v=y*2-b.y,f=1-(u*u+v*v)*factor;
            if (f>0) field_[y*NX+x]+=uint16_t(600*f*f*f);
        }
    }
    // Approximate a polished curved surface with field gradients and
    // reflections of a dark horizon, bright sky and two strip lights.
    for (int j=0;j<H;j++) for (int i=0;i<W;i++) {
        int a=i&1,b=j&1;
        auto p=field_.get()+(j/2)*NX+i/2;
        int f=((2-a)*(2-b)*p[0]+a*(2-b)*p[1]+(2-a)*b*p[NX]+a*b*p[NX+1])/4;
        int edge=std::min(std::min(i,W-i-1),std::min(j,H-j-1));
        int v=13+(135-j)/10+((i+j)%3)*2;
        if (edge<5) v=edge==1?85:edge==3?6:34;
        if (j%16==0 && i%16==0) v+=18;
        if (f>30) v=v/2+std::max(0,30-abs(f-265)/3);
        uint16_t c=rgb(v*2/3,v,v+10);
        if (f>=285) {
            int dx=p[1]+p[NX+1]-p[0]-p[NX];
            int dy=p[NX]+p[NX+1]-p[0]-p[1];
            float inv=1/sqrtf(float(dx*dx+dy*dy)+1.f);
            float slope=clamp((630-f)/345.f,.03f,1.f);
            float nx=dx*inv*slope,ny=dy*inv*slope;
            int l=ny>0?int(85+162*ny):int(25-105*ny);
            if (ny<.14f && ny>-.08f) l=17;
            if (slope>.86f) l=int(235-(slope-.86f)*1350);
            float sx=nx-.37f,sy=ny-.39f;
            int gleam=int(std::max(0.f,240-3400*(sx*sx+sy*sy)));
            if (fabsf(nx+.6f)<.058f && ny>-.15f) gleam+=166;
            if (theme_==0) c=rgb(l*9/10+gleam,l+gleam,l+19+gleam);
            if (theme_==1) c=rgb(l*5/4+gleam,l*4/5+gleam,l/3+gleam);
            if (theme_==2) c=rgb(l/3+gleam,l+gleam,l*5/4+gleam);
        }
        pixels_[j*W+i]=c;
    }
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
}
