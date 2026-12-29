// Spike S2: 10,000 rounded quads a frame in a real window, drawn through native/wgpu.c and by Metal
// itself. CPU: from the display's tick to after present was asked for. Latency: from the tick to
// the time the drawable reached the screen (MTLDrawable.presentedTime), for both.
// Usage: bench wgpu|metal [frames in flight] [quads] ; needs VELVET_WGPU_LIB.
#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <mach/mach_time.h>
#include "../../../packages/gpu/native/gpu.h"

typedef struct { float x, y, w, h, r, g, b, a, radius, pad[3]; } Quad;
#define FRAMES 360
#define WARM 60
static double cpu[FRAMES], tick_at[FRAMES + 8], shown[FRAMES + 8], acquire_ms[FRAMES];
static int frame_no, drawable_no, use_metal, latency = 2, quads = 10000;
static double started;

static const char *wgsl =
"struct Quad { rect: vec4f, color: vec4f, radius: f32, p0: f32, p1: f32, p2: f32 }\n"
"@group(0) @binding(0) var<storage, read> quads: array<Quad>;\n"
"@group(0) @binding(1) var<uniform> size: vec4f;\n"
"struct V { @builtin(position) pos: vec4f, @location(0) local: vec2f, @location(1) @interpolate(flat) i: u32 }\n"
"@vertex fn vs(@builtin(vertex_index) v: u32, @builtin(instance_index) i: u32) -> V {\n"
"  let q = quads[i]; let c = vec2f(f32(v & 1u), f32(v >> 1u)); let p = q.rect.xy + c * q.rect.zw;\n"
"  var o: V; o.pos = vec4f(p.x / size.x * 2.0 - 1.0, 1.0 - p.y / size.y * 2.0, 0.0, 1.0);\n"
"  o.local = (c - 0.5) * q.rect.zw; o.i = i; return o; }\n"
"@fragment fn fs(in: V) -> @location(0) vec4f {\n"
"  let q = quads[in.i]; let d = abs(in.local) - q.rect.zw * 0.5 + q.radius;\n"
"  let s = length(max(d, vec2f(0.0))) + min(max(d.x, d.y), 0.0) - q.radius;\n"
"  return q.color * q.color.a * clamp(0.5 - s, 0.0, 1.0); }\n";
static NSString *msl =
@"#include <metal_stdlib>\nusing namespace metal;\n"
"struct Quad { float4 rect; float4 color; float radius; float p0, p1, p2; };\n"
"struct V { float4 pos [[position]]; float2 local; uint i [[flat]]; };\n"
"vertex V vs(uint v [[vertex_id]], uint i [[instance_id]], device const Quad *quads [[buffer(0)]], constant float4 &size [[buffer(1)]]) {\n"
"  Quad q = quads[i]; float2 c = float2(v & 1, v >> 1); float2 p = q.rect.xy + c * q.rect.zw;\n"
"  V o; o.pos = float4(p.x / size.x * 2 - 1, 1 - p.y / size.y * 2, 0, 1); o.local = (c - 0.5) * q.rect.zw; o.i = i; return o; }\n"
"fragment float4 fs(V in [[stage_in]], device const Quad *quads [[buffer(0)]]) {\n"
"  Quad q = quads[in.i]; float2 d = abs(in.local) - q.rect.zw * 0.5 + q.radius;\n"
"  float s = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - q.radius;\n"
"  return q.color * q.color.a * clamp(0.5 - s, 0.0, 1.0); }\n";

@interface Layer : CAMetalLayer @end
@implementation Layer
- (id<CAMetalDrawable>)nextDrawable {
  id<CAMetalDrawable> d = [super nextDrawable];
  int n = drawable_no++;
  [d addPresentedHandler:^(id<MTLDrawable> x) { if (n < FRAMES + 8) shown[n] = x.presentedTime; }];
  return d;
}
@end

static int cmp(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return (x > y) - (x < y); }
static void row(const char *name, double *v, int n) {
  qsort(v, n, sizeof *v, cmp);
  printf("  %-22s median %6.3f  p95 %6.3f  max %6.3f ms\n", name, v[n / 2], v[n * 95 / 100], v[n - 1]);
}

@interface View : NSView { @public
  Quad *data; vgpu_surface *surface; vgpu_buffer *buffer, *uniform; vgpu_pipeline *pipe; vgpu_bindings *binds;
  id<MTLDevice> dev; id<MTLCommandQueue> queue; id<MTLRenderPipelineState> state; id<MTLBuffer> buf[3];
  dispatch_semaphore_t flight; int pw, ph; }
@end
@implementation View
- (CALayer *)makeBackingLayer { return [Layer layer]; }
- (void)setup {
  data = calloc(quads, sizeof *data);
  Layer *layer = (Layer *)self.layer;
  double scale = self.window.backingScaleFactor;
  layer.contentsScale = scale;
  pw = self.bounds.size.width * scale; ph = self.bounds.size.height * scale;
  float size[4] = {pw, ph, 0, 0};
  double t = CACurrentMediaTime();
  if (use_metal) {
    dev = MTLCreateSystemDefaultDevice(); queue = [dev newCommandQueue];
    layer.device = dev; layer.pixelFormat = MTLPixelFormatBGRA8Unorm; layer.drawableSize = CGSizeMake(pw, ph);
    layer.maximumDrawableCount = latency < 2 ? 2 : 3;
    NSError *e = nil; id<MTLLibrary> lib = [dev newLibraryWithSource:msl options:nil error:&e];
    if (!lib) { NSLog(@"%@", e); exit(1); }
    MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
    d.vertexFunction = [lib newFunctionWithName:@"vs"]; d.fragmentFunction = [lib newFunctionWithName:@"fs"];
    d.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm; d.colorAttachments[0].blendingEnabled = YES;
    d.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorOne;
    d.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    state = [dev newRenderPipelineStateWithDescriptor:d error:&e];
    for (int i = 0; i < 3; i++) buf[i] = [dev newBufferWithLength:quads * sizeof(Quad) options:MTLResourceStorageModeShared];
    flight = dispatch_semaphore_create(latency);
  } else {
    if (vgpu_open(getenv("VELVET_WGPU_LIB"), NULL)) { printf("%s\n", vgpu_error()); exit(1); }
    printf("  adapter %s, device open after %.1f ms\n", vgpu_adapter_name(), (CACurrentMediaTime() - t) * 1e3);
    surface = vgpu_surface_new((__bridge void *)layer);
    vgpu_surface_configure(surface, pw, ph, VGPU_FORMAT_BGRA8, 1, latency);
    buffer = vgpu_buffer_new(quads * sizeof(Quad), VGPU_BUFFER_STORAGE);
    uniform = vgpu_buffer_new(16, VGPU_BUFFER_UNIFORM); vgpu_buffer_write(uniform, 0, size, 16);
    vgpu_shader *s = vgpu_shader_new(wgsl, strlen(wgsl));
    if (!s) { printf("%s\n", vgpu_error()); exit(1); }
    vgpu_pipeline_desc d = {VGPU_FORMAT_BGRA8, VGPU_BLEND_PREMULTIPLIED, 0, 0, 0, 0, 1, 1};
    pipe = vgpu_pipeline_new(s, "vs", "fs", &d);
    if (!pipe) { printf("%s\n", vgpu_error()); exit(1); }
    vgpu_binding b[] = {{0, VGPU_BIND_BUFFER, buffer, 0, 0}, {1, VGPU_BIND_BUFFER, uniform, 0, 0}};
    binds = vgpu_bindings_new(pipe, 0, b, 2);
  }
  printf("  setup, shaders and pipeline: %.1f ms\n", (CACurrentMediaTime() - t) * 1e3);
}
- (void)tick:(CADisplayLink *)link {
  double t0 = CACurrentMediaTime();
  for (int i = 0; i < quads; i++) {
    float f = i * 0.37f + frame_no * 0.02f;
    data[i] = (Quad){(i % 125) * (pw / 125.f) + 4 * sinf(f), (i / 125) * (ph / 80.f), 14, 18, .2f + .5f * (i % 7) / 7, .5f, .9f, .8f, 4, {0}};
  }
  double t1 = CACurrentMediaTime(), t2;
  if (use_metal) {
    @autoreleasepool {
      dispatch_semaphore_wait(flight, DISPATCH_TIME_FOREVER);
      id<CAMetalDrawable> d = [(CAMetalLayer *)self.layer nextDrawable]; t2 = CACurrentMediaTime();
      id<MTLBuffer> b = buf[frame_no % 3]; memcpy(b.contents, data, quads * sizeof(Quad));
      id<MTLCommandBuffer> c = [queue commandBuffer];
      MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor renderPassDescriptor];
      p.colorAttachments[0].texture = d.texture; p.colorAttachments[0].loadAction = MTLLoadActionClear;
      p.colorAttachments[0].storeAction = MTLStoreActionStore;
      id<MTLRenderCommandEncoder> e = [c renderCommandEncoderWithDescriptor:p];
      float size[4] = {pw, ph, 0, 0};
      [e setRenderPipelineState:state]; [e setVertexBuffer:b offset:0 atIndex:0]; [e setFragmentBuffer:b offset:0 atIndex:0];
      [e setVertexBytes:size length:16 atIndex:1];
      [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:quads];
      [e endEncoding]; [c presentDrawable:d];
      dispatch_semaphore_t f = flight; [c addCompletedHandler:^(id<MTLCommandBuffer> x) { dispatch_semaphore_signal(f); }];
      [c commit];
    }
  } else {
    vgpu_texture *t = vgpu_surface_acquire(surface); t2 = CACurrentMediaTime();
    if (!t) return;
    vgpu_buffer_write(buffer, 0, data, quads * sizeof(Quad));
    vgpu_pass_desc p = {.color = t, .clear = 1, .a = 1};
    vgpu_pass_begin(&p); vgpu_pass_pipeline(pipe); vgpu_pass_bind(0, binds); vgpu_pass_draw(4, quads, 0, 0); vgpu_pass_end();
    vgpu_submit(); vgpu_surface_present(surface);
  }
  double t3 = CACurrentMediaTime();
  tick_at[frame_no] = t0; acquire_ms[frame_no] = (t2 - t1) * 1e3; cpu[frame_no] = (t3 - t2) * 1e3;
  if (frame_no == 0) printf("  first frame submitted %.0f ms after start\n", (t3 - started) * 1e3);
  if (++frame_no == FRAMES) {
    [link invalidate];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
      static double lat[FRAMES], gap[FRAMES]; int n = 0, g = 0, missing = 0;
      for (int i = WARM; i < FRAMES; i++) {
        if (shown[i] > 0) lat[n++] = (shown[i] - tick_at[i]) * 1e3; else missing++;
        if (shown[i] > 0 && shown[i - 1] > 0) gap[g++] = (shown[i] - shown[i - 1]) * 1e3;
      }
      printf("  display interval %.2f ms, %d frames never shown, errors %lld\n", link.duration * 1e3, missing, (long long)vgpu_error_count());
      row("upload+encode+present", cpu + WARM, FRAMES - WARM); row("wait for drawable", acquire_ms + WARM, FRAMES - WARM);
      if (n) row("tick to screen", lat, n);
      if (g) row("between frames", gap, g);
      exit(0);
    });
  }
}
@end
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  use_metal = argc > 1 && !strcmp(argv[1], "metal"); if (argc > 2) latency = atoi(argv[2]); if (argc > 3) quads = atoi(argv[3]);
  started = CACurrentMediaTime();
  printf("%s, %d in flight, %d quads\n", use_metal ? "metal" : "wgpu", latency, quads);
  [NSApplication sharedApplication]; [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
  NSWindow *win = [[NSWindow alloc] initWithContentRect:NSMakeRect(100, 100, 1000, 700) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
  View *v = [[View alloc] initWithFrame:NSMakeRect(0, 0, 1000, 700)]; v.wantsLayer = YES; win.contentView = v;
  win.level = NSStatusWindowLevel; // seen whatever is open: an occluded window presents nothing
  win.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary;
  [win makeKeyAndOrderFront:nil]; [win orderFrontRegardless]; [NSApp activate]; [v setup];
  CADisplayLink *l = [v displayLinkWithTarget:v selector:@selector(tick:)]; [l addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 20 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{ printf("  timed out at frame %d\n", frame_no); exit(2); });
  [NSApp run];
}
