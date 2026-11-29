// Course project adaptation of Dmitry V. Sokolov's TinyRenderer; see LICENSE.txt.
#include <chrono>
#include "our_gl.h"
#include "model.h"

extern mat<4,4> ModelView, Perspective; // "OpenGL" state matrices and
extern std::vector<double> zbuffer;     // the depth buffer

struct PhongShader : IShader {
    const Model &model;
    const Material* material=nullptr;
    vec4 l;              // light direction in eye coordinates
    vec2  varying_uv[3]; // triangle uv coordinates, written by the vertex shader, read by the fragment shader
    vec4 varying_nrm[3]; // normal per vertex to be interpolated by the fragment shader
    vec4 tri[3];         // triangle in view coordinates

    PhongShader(const vec3 light, const Model &m) : model(m) {
        l = normalized((ModelView*vec4{light.x, light.y, light.z, 0.})); // transform the light vector to view coordinates
    }

    virtual vec4 vertex(const int face, const int vert) {
        if(vert==0) material=model.material(face);
        varying_uv[vert]  = model.uv(face, vert);
        varying_nrm[vert] = ModelView.invert_transpose() * model.normal(face, vert);
        vec4 gl_Position = ModelView * model.vert(face, vert);
        tri[vert] = gl_Position;
        return Perspective * gl_Position;                         // in clip coordinates
    }

    virtual std::pair<bool,TGAColor> fragment(const vec3 bar) const {
        if(material) {
            vec2 uv=varying_uv[0]*bar.x+varying_uv[1]*bar.y+varying_uv[2]*bar.z;
            vec4 normal=normalized(varying_nrm[0]*bar.x+varying_nrm[1]*bar.y+varying_nrm[2]*bar.z);
            auto color=material->sample(uv);
            double intensity=.4+std::max(0.,normal*l);
            for(int c=0;c<3;++c) color[c]=std::min(255.,color[c]*intensity);
            return {false,color};
        }
        mat<2,4> E = { tri[1]-tri[0], tri[2]-tri[0] };
        mat<2,2> U = { varying_uv[1]-varying_uv[0], varying_uv[2]-varying_uv[0] };
        mat<2,4> T = U.invert() * E;
        mat<4,4> D = {normalized(T[0]),  // tangent vector
                      normalized(T[1]),  // bitangent vector
                      normalized(varying_nrm[0]*bar[0] + varying_nrm[1]*bar[1] + varying_nrm[2]*bar[2]), // interpolated normal
                      {0,0,0,1}}; // Darboux frame
        vec2 uv = varying_uv[0] * bar[0] + varying_uv[1] * bar[1] + varying_uv[2] * bar[2];
        vec4 n = normalized(D.transpose() * model.normal(uv));
        vec4 r = normalized(n * (n * l)*2 - l);                   // reflected light direction
        double ambient  = .4;                                     // ambient light intensity
        double diffuse  = 1.*std::max(0., n * l);                 // diffuse light intensity
        double specular = (.5+2.*sample2D(model.specular(), uv)[0]/255.) * std::pow(std::max(r.z, 0.), 35);  // specular intensity, note that the camera lies on the z-axis (in eye coordinates), therefore simple r.z, since (0,0,1)*(r.x, r.y, r.z) = r.z
        TGAColor gl_FragColor = sample2D(model.diffuse(), uv);
        for (int channel : {0,1,2})
            gl_FragColor[channel] = std::min<int>(255, gl_FragColor[channel]*(ambient + diffuse + specular));
        return {false, gl_FragColor};                             // do not discard the pixel
    }
};

#ifdef PROJECT_EDGE_RASTERIZER
void rasterize_edges(const Triangle&, const IShader&, TGAImage&, bool);
#endif

int main(int argc, char** argv) try {
    const bool wireframe = argc > 1 && std::string(argv[1]) == "--wireframe";
    const int first_model = wireframe ? 2 : 1;
    if (argc <= first_model) {
        std::cerr << "Usage: " << argv[0] << " [--wireframe] obj/model.obj" << std::endl;
        return 1;
    }

    constexpr int width  = 800;      // output image size
    constexpr int height = 800;
    constexpr vec3  light{ 1, 1, 1}; // light source
    constexpr vec3    eye{-1, 0, 2}; // camera position
    constexpr vec3 center{ 0, 0, 0}; // camera direction
    constexpr vec3     up{ 0, 1, 0}; // camera up vector

    lookat(eye, center, up);                                   // build the ModelView   matrix
    init_perspective(norm(eye-center));                        // build the Perspective matrix
    init_viewport(width/16, height/16, width*7/8, height*7/8); // build the Viewport    matrix
    init_zbuffer(width, height);
    TGAImage framebuffer(width, height, TGAImage::RGB, {177, 195, 209, 255});

    double render_ms = 0;
    for (int m=first_model; m<argc; m++) {                    // iterate through all input objects
        Model model(argv[m]);                       // load the data
        PhongShader shader(light, model);
        const auto start = std::chrono::steady_clock::now();
        for (int f=0; f<model.nfaces(); f++) {      // iterate through all facets
            Triangle clip = { shader.vertex(f, 0),  // assemble the primitive
                              shader.vertex(f, 1),
                              shader.vertex(f, 2) };
#ifdef PROJECT_EDGE_RASTERIZER
            rasterize_edges(clip, shader, framebuffer, wireframe);
#else
            rasterize(clip, shader, framebuffer, wireframe);
#endif   // rasterize the primitive
        }
        render_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now()-start).count();
    }

    std::cout << "render_ms=" << render_ms << std::endl;
    framebuffer.write_tga_file(wireframe ? "wireframe.tga" : "reference_raw.tga",true,false);
    return 0;
} catch(const std::exception& e) { std::cerr << e.what() << std::endl; return 1; }
