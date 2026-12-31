// Draws a board of squares by WebGPU, in the page or in a worker: `start(canvas)`, then `turn()` for its other colour and `size(width, height)`.
const CODE = `
struct Now { colour: vec4f }
@group(0) @binding(0) var<uniform> now: Now;
@vertex fn corner(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return vec4f(f32(i & 1u) * 4.0 - 1.0, f32(i >> 1u) * 4.0 - 1.0, 0.0, 1.0); }
@fragment fn dot(@builtin(position) at: vec4f) -> @location(0) vec4f {
  let square = (u32(at.x) / 40u + u32(at.y) / 40u) % 2u;
  return vec4f(now.colour.rgb * select(0.8, 1.0, square == 0u), 1.0);
}`;
const COLOURS = [[0.1, 0.45, 0.95, 1], [0.95, 0.45, 0.1, 1]];

/** The same by WebGL, for a browser that can't show WebGPU at all (`?webgl` in the address): then only the way through the worker is tried. */
function startGl(canvas) {
  const gl = canvas.getContext("webgl", { preserveDrawingBuffer: true });
  gl.enable(gl.SCISSOR_TEST);
  let on = 0;
  const draw = async () => {
    for (let y = 0; y < canvas.height; y += 40) for (let x = 0; x < canvas.width; x += 40) {
      const by = (x + y) % 80 === 0 ? 1 : 0.8;
      gl.scissor(x, y, 40, 40);
      gl.clearColor(...COLOURS[on].map((c, i) => (i < 3 ? c * by : c)));
      gl.clear(gl.COLOR_BUFFER_BIT);
    }
  };
  draw();
  return { turn: () => ((on = 1 - on), draw()), size: (width, height) => (([canvas.width, canvas.height] = [width, height]), draw()) };
}

export async function start(canvas, webgl = false) {
  if (webgl) return startGl(canvas);
  if (!navigator.gpu) throw new Error("there is no WebGPU here");
  const adapter = await navigator.gpu.requestAdapter();
  if (!adapter) throw new Error("WebGPU has no card here");
  const device = await adapter.requestDevice();
  const wrong = [];
  device.addEventListener("uncapturederror", (e) => wrong.push(e.error.message));
  const context = canvas.getContext("webgpu");
  if (!context) throw new Error("this canvas has no WebGPU");
  const format = navigator.gpu.getPreferredCanvasFormat();
  context.configure({ device, format, alphaMode: "opaque" });
  const module = device.createShaderModule({ code: CODE });
  const pipeline = await device.createRenderPipelineAsync({ layout: "auto", vertex: { module, entryPoint: "corner" }, fragment: { module, entryPoint: "dot", targets: [{ format }] } });
  const colour = device.createBuffer({ size: 16, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
  const group = device.createBindGroup({ layout: pipeline.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: colour } }] });
  let on = 0;
  const draw = async () => {
    device.queue.writeBuffer(colour, 0, new Float32Array(COLOURS[on]));
    const all = device.createCommandEncoder();
    const pass = all.beginRenderPass({ colorAttachments: [{ view: context.getCurrentTexture().createView(), loadOp: "clear", storeOp: "store" }] });
    pass.setPipeline(pipeline);
    pass.setBindGroup(0, group);
    pass.draw(3);
    pass.end();
    device.queue.submit([all.finish()]);
    await device.queue.onSubmittedWorkDone();
    if (wrong.length > 0) throw new Error(wrong[0]);
  };
  await draw();
  return {
    turn: () => ((on = 1 - on), draw()),
    size: (width, height) => (([canvas.width, canvas.height] = [width, height]), draw()),
  };
}
