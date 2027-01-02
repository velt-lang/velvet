# velvet/3d/ragdoll

People and animals that go limp: bodies and joints made from a model's bones. They fall, are hit, and are held by muscles.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/3d/physics
velt add velvet/3d/ragdoll
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { Animator, World } from "velvet/3d";
import * as physics from "velvet/3d/physics";
import { dummy, Ragdoll, RagdollPlan } from "velvet/3d/ragdoll";

function main() {
  // A wooden doll that comes along; any model with a person's bones does.
  const model = dummy();
  const plan = RagdollPlan.humanoid(model);
  const [scene, bodies] = [new World(), new physics.World()];
  const animator = new Animator(scene, model.addTo(scene));
  const doll = animator.add(new Ragdoll(bodies, plan));
  doll.limp();
  console.log(plan.parts.length, plan.parts[0].name);
}
```

```text
16 hips
```
