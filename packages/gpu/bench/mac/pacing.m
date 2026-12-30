// Where the time goes between the display link's tick and the screen (epic E2, task 3). It draws one
// moving frame per tick in a small window that never takes the keyboard, in several ways, in turns inside
// one run, so that whatever else the Mac does meets them all alike, and prints the parts of a frame.
// Usage: pacing [rounds] [load] [way …]; rounds: turns of every way; load: 0 a clear, else that many
// thousand quads. PACING_FRAMES=1 also prints every frame's refreshes. VELVET_WGPU_LIB names another wgpu-native than ours.
// bench/run.sh builds and runs it.
#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include "../../native/gpu.h"

enum { FRAMES = 60, WARM = 15, MOST = 40 }; // a turn is a second; the first quarter doesn't count

// How a way draws. `latency` 0: whatever the API does by itself. `late`: ms before the next refresh.
typedef struct {
  const char *name;
  int wgpu, drawables, no_sync, at_time, metal_link, latency, late, drain, ramp, pause, transaction, idle;
} Way;
static const Way ways[] = {
    {"wgpu-2", .wgpu = 1, .drawables = 3},               // what velvet does: 2 frames in flight
    {"wgpu-1", .wgpu = 1, .drawables = 2},
    {"wgpu-drain", .wgpu = 1, .drawables = 3, .drain = 1},
    {"metal-3", .drawables = 3},
    {"metal-2", .drawables = 2},
    {"pause-3", .drawables = 3, .pause = 1},             // the link paused and asked again in every tick
    {"nosync-3", .drawables = 3, .no_sync = 1},
    {"attime-3", .drawables = 3, .at_time = 1},
    {"txn-3", .drawables = 3, .transaction = 1},
    {"ramp-3", .drawables = 3, .ramp = 1},               // the second tick is left out, always
    {"drain-3", .drawables = 3, .drain = 1},             // a tick is left out when a frame came late
    {"drain-2", .drawables = 2, .drain = 1},
    {"drain-l12", .drawables = 3, .drain = 1, .late = 12},
    {"drain-l8", .drawables = 3, .drain = 1, .late = 8},
    {"drain-l4", .drawables = 3, .drain = 1, .late = 4},
    {"late-8", .drawables = 3, .late = 8},
    {"link-1", .drawables = 3, .metal_link = 1, .latency = 1},
    {"link-2", .drawables = 3, .metal_link = 1, .latency = 2},
    {"idle-3", .drawables = 3, .idle = 1},               // one frame at a time, 5 ticks apart
};
enum { WAYS = sizeof ways / sizeof *ways };

typedef struct {
  double vsync, tick, target, acquire, acquired, committed, gpu_start, gpu_end, shown;
} Frame;
// Written by Metal's handlers on their threads, read a moment after the last frame of a turn.
static Frame frames[WAYS][MOST][FRAMES];
static int left_out[WAYS][MOST];
static int chosen[WAYS], choices, rounds = 6, load, round_no, way_no, frame_no, ticks;
static int judged, resume, pause_for; // `queued`
static const Way *way;
static double period;
static double now(void) { return CACurrentMediaTime(); }

static Frame *current(void) { return &frames[chosen[way_no]][round_no][frame_no]; }

// Every drawable tells when it reached the screen, whoever asks for it: wgpu too.
@interface Layer : CAMetalLayer @end
@implementation Layer
- (id<CAMetalDrawable>)nextDrawable {
  id<CAMetalDrawable> d = [super nextDrawable];
  Frame *f = current();
  [d addPresentedHandler:^(id<MTLDrawable> x) { f->shown = x.presentedTime; }];
  return d;
}
@end

static NSString *const shader =
@"#include <metal_stdlib>\nusing namespace metal;\n"
"struct V { float4 pos [[position]]; float4 color; };\n"
"vertex V vs(uint v [[vertex_id]], uint i [[instance_id]], constant float &t [[buffer(0)]]) {\n"
"  float2 at = fract(float2(i * 0.618, i * 0.381) + t) * 2 - 1;\n"
"  return { float4(at + float2(v & 1, v >> 1) * 0.1, 0, 1), float4(0.2, 0.4, 0.8, 0.5) }; }\n"
"fragment float4 fs(V in [[stage_in]]) { return in.color; }\n";
static const char *const wgsl =
"@group(0) @binding(0) var<uniform> t: vec4f;\n"
"@vertex fn vs(@builtin(vertex_index) v: u32, @builtin(instance_index) i: u32) -> @builtin(position) vec4f {\n"
"  let at = fract(vec2f(f32(i) * 0.618, f32(i) * 0.381) + t.x) * 2.0 - 1.0;\n"
"  return vec4f(at + vec2f(f32(v & 1u), f32(v >> 1u)) * 0.1, 0.0, 1.0); }\n"
"@fragment fn fs() -> @location(0) vec4f { return vec4f(0.1, 0.2, 0.4, 0.5); }\n";

@interface Bench : NSObject <CAMetalDisplayLinkDelegate> { @public
  NSWindow *window; NSView *view; Layer *layer; CADisplayLink *link; CAMetalDisplayLink *metal_link;
  id<MTLDevice> device; id<MTLCommandQueue> queue; id<MTLRenderPipelineState> state;
  vgpu_surface *surface; vgpu_buffer *time; vgpu_pipeline *pipe; vgpu_bindings *binds; }
@end
@implementation Bench
- (void)turn {
  way = &ways[chosen[way_no]];
  frame_no = ticks = judged = resume = 0;
  pause_for = 4;
  // A layer of its own: nothing the way before left in a queue is in this one's.
  if (surface) vgpu_surface_free(surface);
  surface = NULL;
  layer = [Layer layer];
  layer.frame = view.bounds;
  layer.contentsScale = window.backingScaleFactor;
  [CATransaction begin];
  [CATransaction setDisableActions:YES];
  view.layer.sublayers = @[ layer ];
  [CATransaction commit];
  CGSize size = [view convertSizeToBacking:view.bounds.size];
  if (way->wgpu) {
    surface = vgpu_surface_new((__bridge void *)layer);
    vgpu_surface_configure(surface, (int)size.width, (int)size.height, VGPU_FORMAT_BGRA8, 1, way->drawables - 1, 0);
  } else {
    layer.device = device;
    layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    layer.drawableSize = size;
    layer.maximumDrawableCount = way->drawables;
    layer.displaySyncEnabled = !way->no_sync;
    layer.presentsWithTransaction = way->transaction;
  }
  if (way->metal_link) {
    metal_link = [[CAMetalDisplayLink alloc] initWithMetalLayer:layer];
    metal_link.delegate = self;
    metal_link.preferredFrameLatency = way->latency;
    [metal_link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
  } else {
    link = [view displayLinkWithTarget:self selector:@selector(tick:)];
    [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
  }
}
- (void)tick:(CADisplayLink *)l {
  if (frame_no >= FRAMES) return;
  period = l.targetTimestamp - l.timestamp;
  ticks++;
  if (way->idle && ticks % 5) return;
  if ((way->ramp && ticks == 2) || (way->drain && [self queued])) {
    if (frame_no >= WARM) left_out[chosen[way_no]][round_no]++;
    return;
  }
  if (way->pause) l.paused = YES;
  double t = now();
  Frame *f = current();
  *f = (Frame){.vsync = l.timestamp, .tick = t, .target = l.targetTimestamp};
  double at = l.targetTimestamp - way->late * 0.001 - t;
  if (way->late && at > 0) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(at * 1e9)), dispatch_get_main_queue(), ^{
      if (current() == f) [self draw:nil];
    });
  } else {
    [self draw:nil];
  }
  if (way->pause) l.paused = NO;
}
// Whether to leave this tick out because frames wait for each other. Two refreshes from the tick to the
// screen is the least there is; a frame that took three met another in the screen's queue, and so will
// every frame after it: one goes in and one comes out at each refresh. Leaving one out empties the queue.
// Judged by the last frame known to be shown, and again only by one drawn after that; where it doesn't
// help (the window server itself is late) it is tried ever more seldom.
- (BOOL)queued {
  for (int i = frame_no - 1; i >= judged; i--) {
    Frame *f = &frames[chosen[way_no]][round_no][i];
    if (f->shown <= 0) continue;
    if (f->shown - f->vsync < 2.5 * period) {
      pause_for = 4;
      return NO;
    }
    if (frame_no < resume) return NO;
    judged = frame_no;
    resume = frame_no + pause_for;
    pause_for = MIN(pause_for * 2, 240);
    return YES;
  }
  return NO;
}
- (void)metalDisplayLink:(CAMetalDisplayLink *)l needsUpdate:(CAMetalDisplayLinkUpdate *)u {
  if (frame_no >= FRAMES) return;
  Frame *f = current();
  double t = now();
  *f = (Frame){.vsync = u.targetTimestamp - period, .tick = t, .target = u.targetPresentationTimestamp};
  [u.drawable addPresentedHandler:^(id<MTLDrawable> x) { f->shown = x.presentedTime; }];
  [self draw:u.drawable];
}
- (void)draw:(id<CAMetalDrawable>)d {
  Frame *f = current();
  float t[4] = {frame_no * 0.01f};
  double at = f->target;
  f->acquire = now();
  if (way->wgpu) {
    vgpu_texture *x = vgpu_surface_acquire(surface);
    f->acquired = now();
    if (!x) return;
    vgpu_buffer_write(time, 0, t, 16);
    vgpu_pass_desc p = {.color = x, .clear = 1, .r = 0.1, .g = 0.1, .b = 0.1, .a = 1};
    vgpu_pass_begin(&p);
    if (load) {
      vgpu_pass_pipeline(pipe);
      vgpu_pass_bind(0, binds);
      vgpu_pass_draw(4, load * 1000, 0, 0);
    }
    vgpu_pass_end();
    vgpu_submit();
    vgpu_surface_present(surface);
  } else @autoreleasepool {
    if (!d) d = [layer nextDrawable];
    f->acquired = now();
    if (!d) return;
    id<MTLCommandBuffer> c = [queue commandBuffer];
    MTLRenderPassDescriptor *p = [MTLRenderPassDescriptor renderPassDescriptor];
    p.colorAttachments[0].texture = d.texture;
    p.colorAttachments[0].loadAction = MTLLoadActionClear;
    p.colorAttachments[0].clearColor = MTLClearColorMake(0.1, 0.1, 0.1, 1);
    p.colorAttachments[0].storeAction = MTLStoreActionStore;
    id<MTLRenderCommandEncoder> e = [c renderCommandEncoderWithDescriptor:p];
    if (load) {
      [e setRenderPipelineState:state];
      [e setVertexBytes:t length:4 atIndex:0];
      [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:load * 1000];
    }
    [e endEncoding];
    [c addCompletedHandler:^(id<MTLCommandBuffer> x) { f->gpu_start = x.GPUStartTime; f->gpu_end = x.GPUEndTime; }];
    if (way->at_time) [c presentDrawable:d atTime:at];
    else if (!way->transaction) [c presentDrawable:d];
    [c commit];
    if (way->transaction) {
      [c waitUntilScheduled];
      [d present];
    }
  }
  f->committed = now();
  if (++frame_no == FRAMES) {
    [link invalidate];
    [metal_link invalidate];
    link = nil;
    metal_link = nil;
    // The last ones are still on their way.
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 150 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{ [self next]; });
  }
}
- (void)next {
  if (++way_no == choices) { way_no = 0; round_no++; }
  if (round_no < rounds) { [self turn]; return; }
  void report(void);
  report();
  exit(0);
}
@end

static int cmp(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return (x > y) - (x < y); }
static double middle(double *v, int n) { if (!n) return 0; qsort(v, n, sizeof *v, cmp); return v[n / 2]; }

// Medians over a way's frames, but for the last two columns: the lowest and highest median of a turn, which
// is the noise a difference between ways must be larger than.
void report(void);
void report(void) {
  printf("display %.2f ms, %d turns of %d frames each, %d,000 quads, wgpu errors %lld\n", period * 1e3, rounds,
         FRAMES - WARM, load, (long long)vgpu_error_count());
  printf("%-10s %7s %7s %7s %7s %7s %7s | %7s %7s %6s | %6s %6s | %s\n", "ms", "vsync>", "tick>", "acquire", "encode",
         "gpu", "wait", "tick>", "vsync>", "", "turns", "", "shown 1, 2, 3, 4+ refreshes after the tick; not shown; ticks left out; refreshes with an old frame");
  printf("%-10s %7s %7s %7s %7s %7s %7s | %7s %7s %6s | %6s %6s |\n", "", "tick", "acquire", "", "", "", "screen", "screen",
         "screen", "p95", "low", "high");
  for (int c = 0; c < choices; c++) {
    static double part[8][MOST * FRAMES];
    double turns[MOST], low = 1e9, high = 0;
    int n = 0, g = 0, missing = 0, out = 0, old = 0, histogram[5] = {0};
    for (int r = 0; r < rounds; r++) {
      double one[FRAMES];
      int m = 0;
      out += left_out[chosen[c]][r];
      for (int i = WARM; i < FRAMES; i++) {
        Frame *f = &frames[chosen[c]][r][i];
        if (f->shown <= 0) { missing++; continue; }
        part[0][n] = f->tick - f->vsync;
        part[1][n] = f->acquire - f->tick;
        part[2][n] = f->acquired - f->acquire;
        part[3][n] = f->committed - f->acquired;
        part[6][n] = f->shown - f->tick;
        part[7][n] = f->shown - f->vsync;
        if (f->gpu_end > 0) { part[4][g] = f->gpu_end - f->committed; part[5][g++] = f->shown - f->gpu_end; }
        one[m++] = f->shown - f->tick;
        int k = (int)((f->shown - f->vsync) / period + 0.5);
        histogram[k < 1 ? 0 : k > 4 ? 4 : k]++;
        if (i > WARM && f[-1].shown > 0) old += (int)((f->shown - f[-1].shown) / period + 0.5) - 1;
        n++;
      }
      turns[r] = middle(one, m);
      if (m && turns[r] < low) low = turns[r];
      if (turns[r] > high) high = turns[r];
    }
    if (getenv("PACING_FRAMES")) {
      for (int r = 0; r < rounds; r++) {
        printf("%-10s ", ways[chosen[c]].name);
        for (int i = 0; i < FRAMES; i++) {
          Frame *f = &frames[chosen[c]][r][i];
          // Refreshes since the tick before, when more than one: ticks left out.
          int gap = i ? (int)((f->vsync - f[-1].vsync) / period + 0.5) : 1;
          for (int k = 1; k < gap && k < 5; k++) putchar('.');
          if (f->shown <= 0) putchar('x');
          else printf("%d", (int)((f->shown - f->vsync) / period + 0.5));
        }
        putchar('\n');
      }
    }
    double p[8];
    for (int k = 0; k < 8; k++) p[k] = middle(part[k], k == 4 || k == 5 ? g : n) * 1e3;
    printf("%-10s %7.2f %7.2f %7.2f %7.2f %7.2f %7.2f | %7.2f %7.2f %6.1f | %6.1f %6.1f | %d %d %d %d; %d; %d; %d\n",
           ways[chosen[c]].name, p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], n ? part[6][n * 95 / 100] * 1e3 : 0,
           low * 1e3, high * 1e3, histogram[1], histogram[2], histogram[3], histogram[4], missing, out, old);
  }
}

int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  if (argc > 1) rounds = MIN(MAX(atoi(argv[1]), 1), MOST);
  if (argc > 2) load = atoi(argv[2]);
  for (int i = 0; i < WAYS; i++) {
    int wanted = argc <= 3;
    for (int k = 3; k < argc; k++) wanted |= !strcmp(argv[k], ways[i].name);
    if (wanted) chosen[choices++] = i;
  }
  [NSApplication sharedApplication];
  [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
  Bench *b = [Bench new];
  b->window = [[NSPanel alloc] initWithContentRect:NSMakeRect(40, 40, 240, 160)
                                         styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskNonactivatingPanel
                                           backing:NSBackingStoreBuffered defer:NO];
  b->view = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 240, 160)];
  b->view.wantsLayer = YES;
  b->window.contentView = b->view;
  b->window.title = @"pacing";
  b->window.level = NSStatusWindowLevel; // seen whatever is open: a covered window's frames are not shown
  b->window.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary;
  [b->window orderFrontRegardless];
  b->device = MTLCreateSystemDefaultDevice();
  b->queue = [b->device newCommandQueue];
  NSError *e = nil;
  id<MTLLibrary> lib = [b->device newLibraryWithSource:shader options:nil error:&e];
  MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
  d.vertexFunction = [lib newFunctionWithName:@"vs"];
  d.fragmentFunction = [lib newFunctionWithName:@"fs"];
  d.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
  b->state = [b->device newRenderPipelineStateWithDescriptor:d error:&e];
  if (!b->state) { NSLog(@"%@", e); return 1; }
  const char *lib_path = getenv("VELVET_WGPU_LIB");
  if (vgpu_open(lib_path ? lib_path : "")) { printf("%s\n", vgpu_error()); return 1; }
  b->time = vgpu_buffer_new(16, VGPU_BUFFER_UNIFORM);
  vgpu_shader *s = vgpu_shader_new(wgsl, strlen(wgsl));
  vgpu_pipeline_desc pd = {.color_format = VGPU_FORMAT_BGRA8, .strip = 1, .samples = 1};
  b->pipe = s ? vgpu_pipeline_new(s, "vs", "fs", &pd) : NULL;
  if (!b->pipe) { printf("%s\n", vgpu_error()); return 1; }
  vgpu_binding vb = {0, VGPU_BIND_BUFFER, b->time, 0, 0};
  b->binds = vgpu_bindings_new(b->pipe, 0, &vb, 1);
  period = 1.0 / (NSScreen.mainScreen.maximumFramesPerSecond ?: 60);
  [b turn];
  // A covered window, a sleeping display: say so rather than wait for ever.
  double most = rounds * choices * 6.0 + 10;
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(most * 1e9)), dispatch_get_main_queue(), ^{
    printf("stopped: %s got no further than frame %d in %.0f s\n", way->name, frame_no, most);
    exit(2);
  });
  [NSApp run];
}
