// Exercise the same rasterize_edges function used by the camera renderer.
#include "our_gl.h"
#include <iostream>
void rasterize_edges(const Triangle&, const IShader&, TGAImage&, bool);
constexpr int size = 128;
const TGAColor background{245,245,245,255};
struct Solid : IShader {
    TGAColor color;
    explicit Solid(TGAColor c) : color(c) {}
    std::pair<bool,TGAColor> fragment(vec3) const override { return {false,color}; }
};
const Solid near_color({48,121,217,255}), far_color({160,92,41,255});
vec4 vertex(int x,int y,double z) { return {2.*x/size-1,2.*y/size-1,z,1}; }
TGAImage render(const Triangle& a,const Triangle& b,bool reverse,bool draw_a=true,bool draw_b=true) {
    init_zbuffer(size,size);
    TGAImage image(size,size,TGAImage::RGB,background);
    if(!reverse && draw_a) rasterize_edges(a,near_color,image,false);
    if(draw_b) rasterize_edges(b,far_color,image,false);
    if(reverse && draw_a) rasterize_edges(a,near_color,image,false);
    return image;
}
bool same(TGAColor a,TGAColor b) {return a[0]==b[0] && a[1]==b[1] && a[2]==b[2];}
int main() {
    init_viewport(0,0,size,size);
    Triangle near_tri{vertex(36,16,.75),vertex(116,46,.75),vertex(76,112,.75)};
    Triangle far_tri{vertex(8,40,.25),vertex(96,18,.25),vertex(47,118,.25)};
    auto nf=render(near_tri,far_tri,false), fn=render(near_tri,far_tri,true);
    auto near_only=render(near_tri,far_tri,false,true,false), far_only=render(near_tri,far_tri,false,false,true);
    Triangle bottom{vertex(16,16,0),vertex(112,16,0),vertex(112,112,0)};
    Triangle top{vertex(16,16,0),vertex(112,112,0),vertex(16,112,0)};
    auto lower=render(bottom,top,false,true,false), upper=render(bottom,top,false,false,true);
    auto square=render(bottom,top,false);
    int overlap=0,wrong=0,order_diff=0,gaps=0,duplicates=0,spill=0;
    for(int y=0;y<size;++y) for(int x=0;x<size;++x){
        if(!same(nf.get(x,y),fn.get(x,y))) ++order_diff;
        if(same(near_only.get(x,y),near_color.color) && same(far_only.get(x,y),far_color.color)){
            ++overlap;
            if(!same(nf.get(x,y),near_color.color)) ++wrong;
        }
        int hits=int(!same(lower.get(x,y),background))+int(!same(upper.get(x,y),background));
        if(x>=16 && x<112 && y>=16 && y<112){gaps+=hits==0; duplicates+=hits==2;}
        else spill+=hits!=0;
    }
    std::cout<<"overlap="<<overlap<<" wrong_depth="<<wrong<<" order_difference="<<order_diff
             <<" missing="<<gaps<<" double_covered="<<duplicates<<" outside="<<spill<<"\n";
    bool saved=nf.write_tga_file("near_first.tga",true,false) && fn.write_tga_file("far_first.tga",true,false)
        && square.write_tga_file("shared_edge.tga",true,false);
    return !saved || overlap==0 || wrong || order_diff || gaps || duplicates || spill;
}
