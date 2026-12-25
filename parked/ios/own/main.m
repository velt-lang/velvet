// parked/ios (not part of the product): the same through our own packages/gpu/native (gpu.h, wgpu.c, mac/metal.m), as Velt calls
// it, only without Velt: a clear colour that goes round with time and a triangle in it that turns, from a storage buffer.
// Then a range of a buffer that begins at 64 is tried, as the library allows it and the simulator is said not to.
#import <QuartzCore/QuartzCore.h>
#import <UIKit/UIKit.h>

#include <math.h>
#include <string.h>

#include "../../../packages/gpu/native/gpu.h"

static const char shader[] =
    "@group(0) @binding(0) var<storage, read> turn: array<f32>;\n"
    "@vertex fn corner(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f {\n"
    "  let a = turn[0] + f32(i) * 2.0943951;\n"
    "  return vec4f(0.7 * cos(a), 0.7 * sin(a) * turn[1], 0.0, 1.0);\n"
    "}\n"
    "@fragment fn colour() -> @location(0) vec4f { return vec4f(1.0, 1.0, 1.0, 1.0); }\n";

@interface OwnView : UIView
@end

@implementation OwnView {
  vgpu_surface *surface;
  vgpu_shader *program;
  vgpu_pipeline *pipeline;
  vgpu_buffer *numbers;
  vgpu_bindings *bound, *late;
  CADisplayLink *link;
  CGSize pixels;
  CFTimeInterval began;
  long pictures;
}
+ (Class)layerClass {
  return [CAMetalLayer class];
}

- (BOOL)failed:(NSString *)what {
  NSLog(@"own: %@: %s", what, vgpu_error());
  return NO;
}
- (BOOL)open {
  // (`vgpu_open("")` looks in a Mac's places. An iPhone's app has its libraries in Frameworks, right beside the program.)
  NSString *library = [NSBundle.mainBundle.privateFrameworksPath stringByAppendingPathComponent:@"libwgpu_native.dylib"];
  if (vgpu_open("")) NSLog(@"own: not found by itself: %s", vgpu_error());
  if (vgpu_open(library.fileSystemRepresentation)) return [self failed:@"open"];
  NSLog(@"own: %s, %d storage buffers a shader, %lld bytes held", vgpu_adapter_name(), vgpu_most_buffers(), vgpu_memory());
  if (!(surface = vgpu_surface_new(self.layer))) return [self failed:@"surface"];
  if (!(program = vgpu_shader_new(shader, strlen(shader)))) return [self failed:@"shader"];
  vgpu_pipeline_desc d = {.color_format = VGPU_FORMAT_BGRA8, .samples = 1};
  if (!(pipeline = vgpu_pipeline_new(program, "corner", "colour", &d))) return [self failed:@"pipeline"];
  if (!(numbers = vgpu_buffer_new(1024, VGPU_BUFFER_STORAGE))) return [self failed:@"buffer"];
  vgpu_binding first = {.slot = 0, .kind = VGPU_BIND_BUFFER, .resource = numbers, .offset = 0, .size = 16};
  if (!(bound = vgpu_bindings_new(pipeline, 0, &first, 1))) return [self failed:@"bindings"];
  vgpu_binding second = first;
  second.offset = 64;
  if (!(late = vgpu_bindings_new(pipeline, 0, &second, 1))) NSLog(@"own: a range at 64: %s", vgpu_error());
  else NSLog(@"own: a range at 64 is taken when it is made");
  return YES;
}

- (void)didMoveToWindow {
  [super didMoveToWindow];
  [link invalidate];
  link = nil;
  if (!self.window || (!surface && ![self open])) return;
  began = CACurrentMediaTime();
  link = [CADisplayLink displayLinkWithTarget:self selector:@selector(picture:)];
  [link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}
- (void)layoutSubviews {
  [super layoutSubviews];
  CGFloat scale = self.window ? self.window.screen.nativeScale : 1;
  CGSize now = CGSizeMake(round(self.bounds.size.width * scale), round(self.bounds.size.height * scale));
  if (!surface || now.width < 1 || now.height < 1 || CGSizeEqualToSize(now, pixels)) return;
  self.layer.contentsScale = scale;
  if (vgpu_surface_configure(surface, (int32_t)now.width, (int32_t)now.height, VGPU_FORMAT_BGRA8, 1, 2, 0)) {
    [self failed:@"configure"];
    return;
  }
  pixels = now;
}

- (void)picture:(CADisplayLink *)l {
  if (!pipeline || pixels.width < 1 || UIApplication.sharedApplication.applicationState == UIApplicationStateBackground) return;
  CFTimeInterval time = CACurrentMediaTime() - began;
  CGFloat r, g, b;
  [[UIColor colorWithHue:fmod(time / 12, 1) saturation:0.7 brightness:0.6 alpha:1] getRed:&r green:&g blue:&b alpha:NULL];
  // After five seconds the numbers are read from 64 on, if that was taken: the triangle stands still if it goes wrong.
  BOOL from64 = late && time > 5;
  float turn[4] = {(float)time, (float)(pixels.width / pixels.height), 0, 0}, still[4] = {0, 0.2f, 0, 0};
  vgpu_buffer_write(numbers, from64 ? 64 : 0, turn, sizeof turn);
  if (from64) vgpu_buffer_write(numbers, 0, still, sizeof still);
  vgpu_texture *frame = vgpu_surface_acquire(surface);
  if (!frame) return;
  vgpu_pass_desc pass = {.color = frame, .clear = 1, .r = r, .g = g, .b = b, .a = 1};
  vgpu_pass_begin(&pass);
  vgpu_pass_pipeline(pipeline);
  vgpu_pass_bind(0, from64 ? late : bound);
  vgpu_pass_draw(3, 1, 0, 0);
  vgpu_pass_end();
  if (vgpu_submit() && pictures < 3) [self failed:@"submit"];
  vgpu_surface_present(surface);
  pictures++;
  if (pictures == 1 || pictures % 300 == 0)
    NSLog(@"own: %ld pictures, %.2f ms from one to the next, %lld faults, %lld bytes held, range at %d", pictures,
          1000 * time / pictures, vgpu_error_count(), vgpu_memory(), from64 ? 64 : 0);
}
@end

@interface OwnScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, retain) UIWindow *window;
@end
@implementation OwnScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
  self.window = [[[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene] autorelease];
  UIViewController *all = [[[UIViewController alloc] init] autorelease];
  all.view = [[[OwnView alloc] initWithFrame:self.window.bounds] autorelease];
  self.window.rootViewController = all;
  [self.window makeKeyAndVisible];
}
@end

@interface OwnApp : UIResponder <UIApplicationDelegate>
@end
@implementation OwnApp
@end

int main(int argc, char **argv) {
  @autoreleasepool {
    return UIApplicationMain(argc, argv, nil, NSStringFromClass([OwnApp class]));
  }
}
