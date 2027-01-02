# velvet/gpu

The graphics card: buffers, textures, pipelines, passes and windows' surfaces, and functions of Velt's own that run on it. Underneath is wgpu-native, which comes along.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)). (Metal, Direct3D 12, Vulkan, WebGPU.)

```sh
velt add velvet/gpu
```

In `package.velt`: `allowNative: ["velvet/gpu"]`, as Velt asks before it uses a package's C.

```ts
import { gpu, GpuArray, gpuCode, GpuFunction } from "velvet/gpu";

@gpu
function move(x: f32[], speed: readonly f32[], dt: f32): void {
  for (let i: u32 = 0; i < x.length; i++) {
    x[i] += speed[i] * dt;
  }
}

async function main() {
  const step = new GpuFunction(gpuCode(move));
  const xs: f32[] = [0.0, 10.0];
  const speeds: f32[] = [1.0, 2.0];
  const [x, speed] = [new GpuArray<f32>(xs), new GpuArray<f32>(speeds)];
  step.run([x, speed, 0.5]);
  await x.read(xs);
  console.log(xs.join());
}
```

```text
0.5,11
```

Without a graphics card the same function runs on the processor.
