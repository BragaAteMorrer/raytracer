#include "material/lambert_shader.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "geometry/plane.h"
#include "render/camera.h"
#include "render/sequential_render.h"
#include "render/tracer.h"
#include "background/solid_background.h"
#include "output/png_saver.h"
#include <png.h>
#include <cstdio>
#include <jpeglib.h>
#include "output/jpeg_saver.h"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <memory>
#include <numbers>
#include <vector>

void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
void expectNear(double a, double b) { check(std::abs(a-b) < 1e-9, "Unexpected numeric result"); }
int main() {
    try {
        const Vector a(1,2,3), b(4,5,6);
        expectNear((a+b).z(),9); expectNear((a-b).x(),-3); expectNear((a*2).y(),4);
        expectNear(a.dot(b),32); expectNear(Vector(3,4,0).normalised().x(),0.6);
        const auto red = std::make_shared<LambertShader>(Colour(1,0,0));
        const Vector cross = Vector(1,0,0).cross(Vector(0,1,0));
        expectNear(cross.z(),1);
        const Triangle triangle(Vector(0,0,5),Vector(0,2,5),Vector(2,0,5),red);
        auto th = triangle.hit(Ray(Vector(.5,.5,0),Vector(0,0,2)));
        check(th.has_value(),"Triangle hit missing"); expectNear(th->t,2.5); expectNear(th->point.z(),5); expectNear(th->normal.z(),-1);
        check(!triangle.hit(Ray(Vector(2,2,0),Vector(0,0,1))),"Triangle miss failed");
        check(!triangle.hit(Ray(Vector(.5,.5,6),Vector(0,0,1))),"Triangle behind ray accepted");
        check(!triangle.hit(Ray(Vector(0,0,0),Vector(1,0,0))),"Parallel triangle hit");
        check(triangle.hit(Ray(Vector(0,0,0),Vector(0,0,1))).has_value(),"Triangle vertex missed");
        bool degenerateRejected = false;
        try { Triangle degenerate(Vector(0,0,5),Vector(1,1,5),Vector(2,2,5),red); } catch (const std::invalid_argument&) { degenerateRejected = true; }
        check(degenerateRejected,"Degenerate triangle accepted");
        const Sphere sphere(Vector(0,0,10),5,red);
        auto h = sphere.hit(Ray(Vector(0,0,0),Vector(0,0,2)));
        check(h.has_value(),"Sphere hit missing"); expectNear(h->t,2.5); expectNear(h->normal.z(),-1);
        check(!sphere.hit(Ray(Vector(6,0,0),Vector(0,0,1))),"Sphere miss failed");
        const Plane plane(Vector(0,0,0),Vector(0,1,0),red);
        check(!plane.hit(Ray(Vector(0,1,0),Vector(0,0,1))),"Parallel plane hit");
        const auto floor = plane.hit(Ray(Vector(0,1,0),Vector(0,-1,0)));
        check(floor.has_value(),"Plane hit missing"); expectNear(floor->t,1);
        Scene scene(Light(Vector(0,0,-1), Colour(1,1,1)));
        scene.add(std::make_unique<Sphere>(Vector(0,0,6),5,red));
        // A 5-unit-wide screen one unit ahead on a 5x3 image: half-height 1.5.
        Camera camera(Vector(0,0,-1),Vector(0,0,0),Vector(0,1,0),2*std::atan(1.5)*180/std::numbers::pi);
        expectNear(camera.rayThroughPixel(0,2,5,3).direction().z(),1);
        const SolidBackground black(Colour(0,0,0));
        const auto image = SequentialRender().render(camera,Tracer(scene,black),5,3);
        expectNear(image.pixel(2,1).r(),1); expectNear(image.pixel(0,0).r(),0);
        PngSaver().save(image,"smoke.png");
        png_image decoded{}; decoded.version = PNG_IMAGE_VERSION;
        check(png_image_begin_read_from_file(&decoded,"smoke.png") != 0,"PNG decode header failed");
        check(decoded.width==5 && decoded.height==3,"PNG size mismatch");
        decoded.format=PNG_FORMAT_RGB;
        std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(decoded));
        check(png_image_finish_read(&decoded,nullptr,pixels.data(),0,nullptr)!=0,"PNG decode failed");
        png_image_free(&decoded); std::filesystem::remove("smoke.png");
        check(pixels[(1*5+2)*3]==255,"PNG centre pixel not red");
        Image sample(16,16);
        for(int y=0;y<16;++y) for(int x=0;x<16;++x) sample.setPixel(x,y,Colour(1,0,0));
        JpegSaver(95).save(sample,"smoke.jpg");
        FILE* file = std::fopen("smoke.jpg","rb"); check(file != nullptr,"JPEG not written");
        jpeg_decompress_struct decoder{}; jpeg_error_mgr error{}; decoder.err=jpeg_std_error(&error);
        jpeg_create_decompress(&decoder); jpeg_stdio_src(&decoder,file);
        check(jpeg_read_header(&decoder,TRUE)==JPEG_HEADER_OK,"JPEG header invalid");
        decoder.out_color_space=JCS_RGB; jpeg_start_decompress(&decoder);
        check(decoder.output_width==16 && decoder.output_height==16,"JPEG dimensions mismatch");
        std::vector<unsigned char> scanline(decoder.output_width*3);
        while(decoder.output_scanline<decoder.output_height) {
            JSAMPROW row=scanline.data(); jpeg_read_scanlines(&decoder,&row,1);
            check(scanline[0]>=245 && scanline[1]<=10 && scanline[2]<=10,"JPEG RGB mismatch");
        }
        jpeg_finish_decompress(&decoder); jpeg_destroy_decompress(&decoder); std::fclose(file);
        std::filesystem::remove("smoke.jpg");
        std::cout << "Vector, sphere, plane, triangle, camera, rendering, PNG and JPEG OK\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
