# velvet/canvas3d

3D as elements in TSX: `<canvas3d>` in a page of `velvet/native`, and meshes, lights, models and cameras in it. The engine is `velvet/3d`.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/native
velt add velvet/canvas3d
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and
`allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform", "velvet/text"]`, as Velt asks before it uses a package's C. A file with a
`<canvas3d>` begins with the line that the example begins with.

```tsx
/** @jsxImportSource velvet/canvas3d */
import { Geometry, vec3 } from "velvet/3d";
import { OrbitControls } from "velvet/canvas3d";
import { component, run } from "velvet/native";

const ball = Geometry.sphere(0.5);

const Ball = component(() => () => (
  <canvas3d style={{ width: 480.0, height: 320.0 }}>
    <OrbitControls />
    <directionalLight position={vec3(3.0, 6.0, 4.0)} castShadow />
    <mesh geometry={ball} />
  </canvas3d>
));

async function main() {
  await run({ title: "ball", width: 480.0, height: 320.0 }, () => <Ball />);
}
```
