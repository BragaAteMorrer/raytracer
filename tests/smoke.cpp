#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "geometry/plane.h"
#include "render/camera.h"
#include "output/png_saver.h"
#include <png.h>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <memory>
#include <vector>

void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
void near(double a, double b) { check(std::abs(a-b) < 1e-9, "Unexpected numeric result"); }
int main() {
    try {
        const Vector a(1,2,3), b(4,5,6);
        near((a+b).z(),9); near((a-b).x(),-3); near((a*2).y(),4);
        near(a.dot(b),32); near(Vector(3,4,0).normalised().x(),0.6);
        const Material red(Colour(1,0,0));
        const Vector cross = Vector(1,0,0).cross(Vector(0,1,0));
        near(cross.z(),1);
        const Triangle triangle(Vector(0,0,5),Vector(0,2,5),Vector(2,0,5),red);
        auto th = triangle.hit(Ray(Vector(.5,.5,0),Vector(0,0,2)));
        check(th.has_value(),"Triangle hit missing"); near(th->t,2.5); near(th->point.z(),5); near(th->normal.z(),-1);
        check(!triangle.hit(Ray(Vector(2,2,0),Vector(0,0,1))),"Triangle miss failed");
        check(!triangle.hit(Ray(Vector(.5,.5,6),Vector(0,0,1))),"Triangle behind ray accepted");
        check(!triangle.hit(Ray(Vector(0,0,0),Vector(1,0,0))),"Parallel triangle hit");
        check(triangle.hit(Ray(Vector(0,0,0),Vector(0,0,1))).has_value(),"Triangle vertex missed");
        bool degenerateRejected = false;
        try { Triangle degenerate(Vector(0,0,5),Vector(1,1,5),Vector(2,2,5),red); } catch (const std::invalid_argument&) { degenerateRejected = true; }
        check(degenerateRejected,"Degenerate triangle accepted");
        const Sphere sphere(Vector(0,0,10),5,red);
        auto h = sphere.hit(Ray(Vector(0,0,0),Vector(0,0,2)));
        check(h.has_value(),"Sphere hit missing"); near(h->t,2.5); near(h->normal.z(),-1);
        check(!sphere.hit(Ray(Vector(6,0,0),Vector(0,0,1))),"Sphere miss failed");
        const Plane plane(Vector(0,0,0),Vector(0,1,0),red);
        check(!plane.hit(Ray(Vector(0,1,0),Vector(0,0,1))),"Parallel plane hit");
        const auto floor = plane.hit(Ray(Vector(0,1,0),Vector(0,-1,0)));
        check(floor.has_value(),"Plane hit missing"); near(floor->t,1);
        Scene scene(Vector(0,0,-1));
        scene.add(std::make_unique<Sphere>(Vector(0,0,6),5,red));
        Camera camera(Vector(0,0,-1),Vector(0,0,0),5);
        near(camera.rayThroughPixel(0,2,5,3).direction().z(),1);
        const auto image = camera.render(scene,5,3);
        near(image.pixel(2,1).r(),1); near(image.pixel(0,0).r(),0);
        PngSaver().save(image,"smoke.png");
        png_image decoded{}; decoded.version = PNG_IMAGE_VERSION;
        check(png_image_begin_read_from_file(&decoded,"smoke.png") != 0,"PNG decode header failed");
        check(decoded.width==5 && decoded.height==3,"PNG size mismatch");
        decoded.format=PNG_FORMAT_RGB;
        std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(decoded));
        check(png_image_finish_read(&decoded,nullptr,pixels.data(),0,nullptr)!=0,"PNG decode failed");
        png_image_free(&decoded); std::filesystem::remove("smoke.png");
        check(pixels[(1*5+2)*3]==255,"PNG centre pixel not red");
        std::cout << "Vector, sphere, plane, camera, rendering and PNG OK\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
