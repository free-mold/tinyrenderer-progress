// Course project adaptation of Dmitry V. Sokolov's TinyRenderer; see LICENSE.txt.
#include <fstream>
#include <sstream>
#include "model.h"


#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_TGA
#include "third_party/stb_image.h"
#include <algorithm>
#include <stdexcept>

namespace {
std::string relative_to(const std::string& file, const std::string& ref) {
    if (ref.empty()) throw std::runtime_error("Missing asset name in "+file);
    if (ref[0]=='/' || ref[0]=='\\' || (ref.size()>1 && ref[1]==':')) return ref;
    return file.substr(0,file.find_last_of("/\\")+1)+ref;
}
std::string rest(std::istringstream& in) {
    std::string s; std::getline(in >> std::ws,s);
    auto end=s.find_last_not_of(" \t\r");
    return s.substr(0,end+1);
}
int index_of(std::string s,int count) {
    std::size_t used; int i=std::stoi(s,&used);
    int index=i>0 ? i-1 : count+i;
    if (used!=s.size() || i==0 || index<0 || index>=count) throw std::runtime_error("Invalid OBJ index: "+s);
    return index;
}
}

TGAColor Material::sample(vec2 uv) const {
    TGAColor color{255,255,255,255};
    if (texture.width()) {
        auto coord=[](double v,int n){return std::clamp(int(v*n),0,n-1);};
        color=texture.get(coord(uv.x,texture.width()),coord(uv.y,texture.height()));
    }
    for(int c=0;c<3;++c) color[c]=std::lround(color[c]*std::clamp(kd[2-c],0.,1.));
    return color;
}

void Model::load_mtl(const std::string& path) {
    std::ifstream file(path);
    if(!file) throw std::runtime_error("Cannot open MTL: "+path);
    Material* active=nullptr;
    std::string line;
    while(std::getline(file,line)) {
        std::istringstream in(line.substr(0,line.find('#')));
        std::string key; in>>key;
        if(key=="newmtl") active=&materials[rest(in)];
        else if(active && key=="Kd") {
            if(!(in>>active->kd.x>>active->kd.y>>active->kd.z)) throw std::runtime_error("Invalid Kd in "+path);
        } else if(active && key=="map_Kd") {
            auto filename=relative_to(path,rest(in));
            int w,h,channels;
            auto* rgb=stbi_load(filename.c_str(),&w,&h,&channels,3);
            if(!rgb) throw std::runtime_error("Cannot decode map_Kd: "+filename);
            active->texture=TGAImage(w,h,TGAImage::RGB);
            for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                auto* v=rgb+3*(y*w+x);
                active->texture.set(x,y,{v[2],v[1],v[0],255});
            }
            stbi_image_free(rgb);
        }
    }
}

Model::Model(const std::string filename) {
    std::ifstream file(filename);
    if(!file) throw std::runtime_error("Cannot open OBJ: "+filename);
    std::string line,active_name;
    std::vector<std::string> names;
    while(std::getline(file,line)) {
        std::istringstream in(line.substr(0,line.find('#')));
        std::string key; in>>key;
        if(key=="mtllib") load_mtl(relative_to(filename,rest(in)));
        else if(key=="usemtl") active_name=rest(in);
        else if(key=="v" || key=="vn") {
            vec4 v{0,0,0,key=="v" ? 1. : 0.};
            if(!(in>>v.x>>v.y>>v.z)) throw std::runtime_error("Invalid vertex in "+filename);
            if(key=="v") verts.push_back(v); else norms.push_back(normalized(v));
        } else if(key=="vt") {
            vec2 uv{};
            if(!(in>>uv.x>>uv.y)) throw std::runtime_error("Invalid UV in "+filename);
            tex.push_back({uv.x,1-uv.y});
        } else if(key=="f") {
            std::string token; int count=0;
            while(in>>token) {
                auto a=token.find('/'), b=token.find('/',a+1);
                if(a==token.npos || b==token.npos) throw std::runtime_error("Expected face v/vt/vn in "+filename);
                facet_vrt.push_back(index_of(token.substr(0,a),verts.size()));
                facet_tex.push_back(index_of(token.substr(a+1,b-a-1),tex.size()));
                facet_nrm.push_back(index_of(token.substr(b+1),norms.size()));
                ++count;
            }
            if(count!=3) throw std::runtime_error("Expected triangular OBJ in "+filename);
            names.push_back(active_name);
        }
    }
    bool needs_legacy=false;
    static const Material plain{};
    for(const auto& name:names) {
        if(name.empty()) {
            face_materials.push_back(materials.empty()? nullptr : &plain);
            needs_legacy |= materials.empty();
        } else {
            auto it=materials.find(name);
            if(it==materials.end()) throw std::runtime_error("Unknown usemtl: "+name);
            face_materials.push_back(&it->second);
        }
    }
    std::cerr << "# v# " << nverts() << " f# "  << nfaces() << std::endl;
    if (!needs_legacy) return;
    auto load_texture = [&filename](const std::string suffix, TGAImage &img) {
        size_t dot = filename.find_last_of(".");
        if (dot==std::string::npos) return;
        std::string texfile = filename.substr(0,dot) + suffix;
        std::cerr << "texture file " << texfile << " loading " << (img.read_tga_file(texfile.c_str()) ? "ok" : "failed") << std::endl;
    };
    load_texture("_diffuse.tga",    diffusemap );
    load_texture("_nm_tangent.tga", normalmap);
    load_texture("_spec.tga",       specularmap);
}

int Model::nverts() const { return verts.size(); }
int Model::nfaces() const { return facet_vrt.size()/3; }

vec4 Model::vert(const int i) const {
    return verts[i];
}

vec4 Model::vert(const int iface, const int nthvert) const {
    return verts[facet_vrt[iface*3+nthvert]];
}

vec4 Model::normal(const int iface, const int nthvert) const {
    return norms[facet_nrm[iface*3+nthvert]];
}

vec4 Model::normal(const vec2 &uv) const {
    TGAColor c = normalmap.get(uv[0]*normalmap.width(), uv[1]*normalmap.height());
    return normalized(vec4{(double)c[2],(double)c[1],(double)c[0],0}*2./255. - vec4{1,1,1,0});
}

vec2 Model::uv(const int iface, const int nthvert) const {
    return tex[facet_tex[iface*3+nthvert]];
}

const TGAImage& Model::diffuse()  const { return diffusemap;  }
const TGAImage& Model::specular() const { return specularmap; }

