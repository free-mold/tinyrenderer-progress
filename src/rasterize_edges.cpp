// Project rasterizer for the TinyRenderer camera, shader and TGA interfaces.
#include "our_gl.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

extern mat<4,4> Viewport;
extern std::vector<double> zbuffer;

namespace {
constexpr int subpixel = 256;
struct Point { std::int64_t x,y; };
std::int64_t edge(Point a, Point b, Point p) {
    return (b.x-a.x)*(p.y-a.y) - (b.y-a.y)*(p.x-a.x);
}
// With upward y and CCW winding, select the left or top half of a shared edge.
bool inclusive(Point a, Point b) {
    return b.y<a.y || (b.y==a.y && b.x<a.x);
}
}

void rasterize_edges(const Triangle& clip, const IShader& shader, TGAImage& frame, bool wire) {
    Point v[3];
    vec3 depth{}, reciprocal_w{};
    for (int i=0;i<3;++i) {
        if (!(clip[i].w>0)) return; // Eye-plane clipping is outside this fixed-view experiment.
        reciprocal_w[i]=1/clip[i].w;
        const vec4 ndc=clip[i]*reciprocal_w[i];
        const vec2 p=(Viewport*ndc).xy();
        if (!(std::abs(p.x)<1e6 && std::abs(p.y)<1e6)) return;
        v[i]={std::llround(p.x*subpixel),std::llround(p.y*subpixel)};
        depth[i]=ndc.z;
    }
    const auto area=edge(v[0],v[1],v[2]);
    if (area<=0) return;
    int xmin=frame.width(), ymin=frame.height(), xmax=-1, ymax=-1;
    for (auto p:v) {
        const double x=double(p.x)/subpixel-.5, y=double(p.y)/subpixel-.5;
        xmin=std::min(xmin,int(std::ceil(x))); xmax=std::max(xmax,int(std::floor(x)));
        ymin=std::min(ymin,int(std::ceil(y))); ymax=std::max(ymax,int(std::floor(y)));
    }
    double lengths[3]{};
    bool include[3];
    for (int i=0;i<3;++i) {
        auto a=v[(i+1)%3], b=v[(i+2)%3];
        include[i]=inclusive(a,b);
        if(wire) lengths[i]=subpixel*std::hypot(double(b.x-a.x),double(b.y-a.y));
    }
    for (int y=std::max(0,ymin);y<=std::min(frame.height()-1,ymax);++y)
        for (int x=std::max(0,xmin);x<=std::min(frame.width()-1,xmax);++x) {
            Point p{x*subpixel+subpixel/2,y*subpixel+subpixel/2};
            vec3 weights{};
            bool covered=true, outline=false;
            for (int i=0;i<3;++i) {
                auto e=edge(v[(i+1)%3],v[(i+2)%3],p);
                if (e<0 || (e==0 && !include[i])) { covered=false; break; }
                weights[i]=double(e)/area;
                if(wire && e<.7*lengths[i]) outline=true;
            }
            if (!covered) continue;
            const int index=y*frame.width()+x;
            const double z=weights*depth;
            if (z<=zbuffer[index]) continue;
            TGAColor color;
            if(wire) color=outline ? TGAColor{68,54,34,255} : TGAColor{235,239,240,255};
            else {
                vec3 corrected{};
                for(int i=0;i<3;++i) corrected[i]=weights[i]*reciprocal_w[i];
                auto pixel=shader.fragment(corrected/(corrected.x+corrected.y+corrected.z));
                if(pixel.first) continue;
                color=pixel.second;
            }
            frame.set(x,y,color);
            zbuffer[index]=z;
        }
}
