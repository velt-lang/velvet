# velvet/3d/characters

Which movement an animated character shows, as states with rules between them, in code or in a file. It goes on in a game's steps of one length.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/3d
velt add velvet/3d/characters
```

In `package.velt`: `allowNative: ["velvet/files", "velvet/gpu", "velvet/media"]`, as Velt asks before it uses a package's C.

```ts
import { Animator, Clip, Model, World } from "velvet/3d";
import { StateMachine } from "velvet/3d/characters";

function main() {
  // (A model's own are `model.clips`, read from a glTF file.)
  const clips = new Map<string, Clip>();
  clips.set("Idle", new Clip("Idle", [], 1.0));
  clips.set("Walk", new Clip("Walk", [], 1.0));
  const walker = StateMachine.make({
    id: "person",
    start: "rest",
    inputs: [{ id: "speed", initial: 0.0 }],
    states: [{ id: "rest", clip: "Idle" }, { id: "walk", clip: "Walk" }],
    rules: [
      { id: "go", from: "rest", to: "walk", when: [["speed", ">", 0.5]], fade: 0.2 },
      { id: "stop", from: "walk", to: "rest", when: [["speed", "<", 0.2]], fade: 0.1 },
    ],
  }, clips);
  const world = new World();
  const person = walker.bind(new Animator(world, new Model([]).addTo(world)));
  person.number("speed").set(1.4);
  person.step(1.0 / 60.0, 1.0 / 60.0);
  console.log(person.state);
}
```

```text
walk
```
