// parked/ios (not part of the product): fills an iPhone's screen with a colour by wgpu-native, called directly. The colour goes
// round with time; a finger on the screen chooses it by where it is. Compiled without ARC.
// What it finds is written with NSLog: the graphics card, its limits, and how long pictures take.
#import <QuartzCore/QuartzCore.h>
#import <UIKit/UIKit.h>

#include <math.h>

#include "webgpu/webgpu.h"
#include "webgpu/wgpu.h"

static WGPUInstance instance;
static WGPUAdapter adapter;
static WGPUDevice device;
static WGPUQueue queue;

static NSString *said(WGPUStringView v) {
  return [[[NSString alloc] initWithBytes:v.data ? v.data : "" length:v.data ? (v.length == WGPU_STRLEN ? strlen(v.data) : v.length) : 0
                                 encoding:NSUTF8StringEncoding] autorelease];
}
static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter got, WGPUStringView why, void *a, void *b) {
  (void)a, (void)b;
  if (status == WGPURequestAdapterStatus_Success) adapter = got;
  else NSLog(@"colour: no adapter: %@", said(why));
}
static void on_device(WGPURequestDeviceStatus status, WGPUDevice got, WGPUStringView why, void *a, void *b) {
  (void)a, (void)b;
  if (status == WGPURequestDeviceStatus_Success) device = got;
  else NSLog(@"colour: no device: %@", said(why));
}
static void on_error(WGPUDevice const *d, WGPUErrorType type, WGPUStringView why, void *a, void *b) {
  (void)d, (void)a, (void)b;
  NSLog(@"colour: error %d: %@", (int)type, said(why));
}

@interface ColourView : UIView
@end

@implementation ColourView {
  WGPUSurface surface;
  CADisplayLink *link;
  CGSize pixels;
  BOOL touched;
  CGPoint finger;
  CFTimeInterval began, spent, first;
  long pictures, missed;
}
+ (Class)layerClass {
  return [CAMetalLayer class];
}

- (BOOL)open {
  WGPUInstanceExtras extras = {.chain = {.sType = (WGPUSType)WGPUSType_InstanceExtras}, .backends = WGPUInstanceBackend_Metal};
  WGPUInstanceDescriptor id = {.nextInChain = &extras.chain};
  instance = wgpuCreateInstance(&id);
  WGPUSurfaceSourceMetalLayer from = {.chain = {.sType = WGPUSType_SurfaceSourceMetalLayer}, .layer = self.layer};
  WGPUSurfaceDescriptor sd = {.nextInChain = &from.chain};
  surface = wgpuInstanceCreateSurface(instance, &sd);
  WGPURequestAdapterOptions ao = {.compatibleSurface = surface};
  wgpuInstanceRequestAdapter(instance, &ao,
                             (WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_adapter});
  if (!adapter) return NO;
  WGPUAdapterInfo info = {0};
  wgpuAdapterGetInfo(adapter, &info);
  NSLog(@"colour: card %@, %@, kind %d, backend %d", said(info.device), said(info.description), (int)info.adapterType, (int)info.backendType);
  wgpuAdapterInfoFreeMembers(info);
  WGPULimits has = {0};
  wgpuAdapterGetLimits(adapter, &has);
  NSLog(@"colour: limits: texture %u, uniform buffers a stage %u, storage buffers a stage %u, offsets of uniforms %u, of storage %u, "
        @"buffer %llu, groups %u",
        has.maxTextureDimension2D, has.maxUniformBuffersPerShaderStage, has.maxStorageBuffersPerShaderStage,
        has.minUniformBufferOffsetAlignment, has.minStorageBufferOffsetAlignment, has.maxBufferSize, has.maxBindGroups);
  WGPUDeviceDescriptor dd = {.requiredLimits = &has, .uncapturedErrorCallbackInfo = {.callback = on_error}};
  wgpuAdapterRequestDevice(adapter, &dd,
                           (WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_device});
  if (!device) return NO;
  queue = wgpuDeviceGetQueue(device);
  WGPUSurfaceCapabilities can = {0};
  wgpuSurfaceGetCapabilities(surface, adapter, &can);
  NSMutableString *formats = [NSMutableString string];
  for (size_t i = 0; i < can.formatCount; i++) [formats appendFormat:@" %d", (int)can.formats[i]];
  NSLog(@"colour: the surface's formats:%@", formats);
  wgpuSurfaceCapabilitiesFreeMembers(can);
  return YES;
}

- (void)didMoveToWindow {
  [super didMoveToWindow];
  [link invalidate];
  link = nil;
  if (!self.window) return;
  if (!surface && ![self open]) return;
  began = CACurrentMediaTime();
  link = [CADisplayLink displayLinkWithTarget:self selector:@selector(picture:)];
  [link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}

- (void)layoutSubviews {
  [super layoutSubviews];
  CGFloat scale = self.window ? self.window.screen.nativeScale : 1;
  CGSize now = CGSizeMake(round(self.bounds.size.width * scale), round(self.bounds.size.height * scale));
  if (!device || now.width < 1 || now.height < 1 || CGSizeEqualToSize(now, pixels)) return;
  pixels = now;
  UIEdgeInsets covered = self.safeAreaInsets;
  NSLog(@"colour: %g by %g pixels, scale %g; covered edges: top %g, left %g, bottom %g, right %g", now.width, now.height, scale,
        covered.top, covered.left, covered.bottom, covered.right);
  self.layer.contentsScale = scale;
  WGPUSurfaceConfiguration c = {.device = device, .format = WGPUTextureFormat_BGRA8Unorm, .usage = WGPUTextureUsage_RenderAttachment,
                                .width = (uint32_t)now.width, .height = (uint32_t)now.height,
                                .alphaMode = WGPUCompositeAlphaMode_Auto, .presentMode = WGPUPresentMode_Fifo};
  wgpuSurfaceConfigure(surface, &c);
}

- (void)picture:(CADisplayLink *)l {
  if (!device || pixels.width < 1 || UIApplication.sharedApplication.applicationState == UIApplicationStateBackground) return;
  CFTimeInterval start = CACurrentMediaTime(), time = start - began;
  CGFloat hue = fmod(time / 12, 1), light = 0.85, r, g, b;
  if (touched) {
    hue = fmin(fmax(finger.x / self.bounds.size.width, 0), 1);
    light = 1 - 0.8 * fmin(fmax(finger.y / self.bounds.size.height, 0), 1);
  }
  [[UIColor colorWithHue:hue saturation:0.7 brightness:light alpha:1] getRed:&r green:&g blue:&b alpha:NULL];
  WGPUSurfaceTexture t = {0};
  wgpuSurfaceGetCurrentTexture(surface, &t);
  if (t.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal && t.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
    if (missed++ == 0) NSLog(@"colour: no texture for a picture: %d", (int)t.status);
    pixels = CGSizeZero;
    [self setNeedsLayout];
    if (t.texture) wgpuTextureRelease(t.texture);
    return;
  }
  WGPUTextureView view = wgpuTextureCreateView(t.texture, NULL);
  WGPUCommandEncoder encoder = wgpuDeviceCreateCommandEncoder(device, NULL);
  WGPURenderPassColorAttachment to = {.view = view, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED, .loadOp = WGPULoadOp_Clear,
                                      .storeOp = WGPUStoreOp_Store, .clearValue = {r, g, b, 1}};
  WGPURenderPassDescriptor pd = {.colorAttachmentCount = 1, .colorAttachments = &to};
  WGPURenderPassEncoder pass = wgpuCommandEncoderBeginRenderPass(encoder, &pd);
  wgpuRenderPassEncoderEnd(pass);
  WGPUCommandBuffer commands = wgpuCommandEncoderFinish(encoder, NULL);
  wgpuQueueSubmit(queue, 1, &commands);
  wgpuSurfacePresent(surface);
  wgpuCommandBufferRelease(commands);
  wgpuRenderPassEncoderRelease(pass);
  wgpuCommandEncoderRelease(encoder);
  wgpuTextureViewRelease(view);
  wgpuTextureRelease(t.texture);
  spent += CACurrentMediaTime() - start;
  if (pictures++ == 0) {
    first = start;
    NSLog(@"colour: the first picture");
  } else if (pictures % 300 == 1) {
    NSLog(@"colour: %ld pictures, %.2f ms from one to the next, %.3f ms of the first thread for each, %ld missed", pictures,
          1000 * (start - first) / (pictures - 1), 1000 * spent / pictures, missed);
  }
}

- (void)touch:(NSSet<UITouch *> *)touches on:(BOOL)on {
  finger = [touches.anyObject locationInView:self];
  if (on != touched) NSLog(@"colour: finger %@ at %g, %g", on ? @"down" : @"up", finger.x, finger.y);
  touched = on;
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self touch:touches on:YES];
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self touch:touches on:YES];
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self touch:touches on:NO];
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self touch:touches on:NO];
}
@end

// The window belongs to the scene. Named in Info.plist: without a scene an app built with the SDK of iOS 27 doesn't start.
@interface ColourScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, retain) UIWindow *window;
@end
@implementation ColourScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
  if (![scene isKindOfClass:[UIWindowScene class]]) return;
  self.window = [[[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene] autorelease];
  UIViewController *all = [[[UIViewController alloc] init] autorelease];
  all.view = [[[ColourView alloc] initWithFrame:self.window.bounds] autorelease];
  self.window.rootViewController = all;
  [self.window makeKeyAndVisible];
}
- (void)sceneDidEnterBackground:(UIScene *)scene {
  NSLog(@"colour: in the background");
}
- (void)sceneWillEnterForeground:(UIScene *)scene {
  NSLog(@"colour: to the front");
}
@end

@interface ColourApp : UIResponder <UIApplicationDelegate>
@end
@implementation ColourApp
@end

int main(int argc, char **argv) {
  @autoreleasepool {
    return UIApplicationMain(argc, argv, nil, NSStringFromClass([ColourApp class]));
  }
}
