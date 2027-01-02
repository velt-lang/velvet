# A game

From an empty folder to a small game: a ground, somebody who walks on it, coins to pick up, a sound, settings that are kept, and a test that plays. Each step is a
game by itself that runs. Every piece of code here is a file of `scripts/outside/game/<step>`; `scripts/outside-test.sh --game` installs each step by version from a
registry in a folder of its own, compiles it, looks on a Linux with `xvfb-run` for a window in which something is drawn, and runs the last step's tests. It fails when this page and those
files differ. It doesn't play the steps before the last one, and nobody listens to the sound.

![A doll on a green ground between two coins that turn in the air](images/game-coins.jpg)

You need Velt (https://github.com/velt-lang/velt says how it is installed) and an empty folder; on Linux also a Vulkan driver, which most desktops have
(`mesa-vulkan-drivers` is Ubuntu's package, and draws without a card too). What [An app in a window](window.md) says of its steps holds here too: a block's heading
names the file, each step goes on in the folder of the one before, and until Velvet's packages are in Velt's registry only the trial above finds them.

## 1. A place

The folder's `package.velt` names what the game uses. `velvet/3d` draws the world, `velvet/3d/game` has the game's time, and `velvet/platform` the window.
`allowNative` says which packages may bring a library along.

**`scripts/outside/game/1/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "coins",
  version: "1.0.0",
  entry: "src/main.velt",
  allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform"],
  dependencies: {
    "velvet/3d": "^0.1.0",
    "velvet/3d/game": "^0.1.0",
    "velvet/gpu": "^0.1.0",
    "velvet/platform": "^0.1.0",
  },
};
```

A world is a list of things: each has a form, a material and a place, or is a light. Lengths are in metres, `y` goes up, and the camera looks along `-z`.
Numbers are written with a point: Velt tells whole numbers from others.

**`scripts/outside/game/1/src/place.velt`**
```ts
import { Camera, Geometry, Light, Material, rgb, Sky, vec3, World } from "velvet/3d";

/** What one sees: a ground with a rock on it, the sun and the sky. */
export class Place {
  readonly world: World = new World();
  readonly camera: Camera = new Camera({ position: vec3(0.0, 1.8, 7.0) });

  constructor() {
    const { world } = this;
    world.sky = new Sky({
      zenith: rgb(0x5b8fd0),
      horizon: rgb(0xdfe8ee),
      ground: rgb(0x8a8f80),
      intensity: 0.9,
    });
    const light = Light.sun({ shadows: true, shadowDistance: 40.0 });
    world.add({ light, position: vec3(4.0, 9.0, 5.0), lookAt: vec3(0.0, 0.0, 0.0) });
    const grass = new Material({ color: rgb(0x6f9a5b), roughness: 0.9 });
    world.add({
      geometry: Geometry.box(30.0, 1.0, 30.0),
      material: grass,
      position: vec3(0.0, -0.5, 0.0),
    });
    const stone = new Material({ color: rgb(0x9a958c), roughness: 0.8 });
    world.add({
      geometry: Geometry.box(2.0, 1.6, 1.4),
      material: stone,
      position: vec3(-2.5, 0.8, -3.0),
    });
  }
}
```

What draws it into the window stays as it is until step 4. A window has its size in points and a screen so many pixels for each:

**`scripts/outside/game/1/src/screen.velt`**
```ts
import type { Camera, World } from "velvet/3d";
import { Renderer } from "velvet/3d";
import { Surface } from "velvet/gpu";
import type { Window } from "velvet/platform";

/** Draws a world into the window. */
export class Screen {
  readonly #window: Window;
  readonly #surface: Surface;
  readonly #renderer: Renderer = new Renderer();

  constructor(window: Window) {
    this.#window = window;
    this.#surface = new Surface(window.surfaceHandle);
  }

  /** False: the window can't be seen just now, so there is nothing to draw into. */
  draw(world: World, camera: Camera): bool {
    const { width, height, scale } = this.#window;
    const pixels = (points: f64): i32 => Math.max(Math.round(points * scale), 1.0) as i32;
    this.#surface.configure(pixels(width), pixels(height));
    const target = this.#surface.acquire();
    if (target === null) {
      return false;
    }
    this.#renderer.render(world, camera, target);
    this.#surface.present();
    return true;
  }

  dispose(): void {
    this.#renderer.dispose();
    this.#surface.dispose();
  }
}
```

`Game` runs it. It asks for a picture as often as the screen shows one, until somebody closes the window:

**`scripts/outside/game/1/src/main.velt`**
```ts
import { Game } from "velvet/3d/game";
import { App } from "velvet/platform";
import { Place } from "./place";
import { Screen } from "./screen";

async function main() {
  await App.run(async (app) => {
    const window = app.openWindow({ title: "Coins", width: 960.0, height: 600.0 });
    const screen = new Screen(window);
    const place = new Place();
    const game = new Game({ picture: () => screen.draw(place.world, place.camera) });
    try {
      await game.run(window);
    } finally {
      screen.dispose();
      window.close();
    }
  });
}
```

`velt install`, then `velt run`: a green ground, a grey rock and its shadow.

## 2. Somebody who walks

Three packages more: bodies that fall and stand on something, and people made of them. In `package.velt`, and then `velt install` again, as each time when it has changed:

**`scripts/outside/game/2/package.velt`**
```ts
  dependencies: {
    "velvet/3d": "^0.1.0",
    "velvet/3d/figure": "^0.1.0",
    "velvet/3d/game": "^0.1.0",
    "velvet/3d/physics": "^0.1.0",
    "velvet/3d/ragdoll": "^0.1.0",
    "velvet/gpu": "^0.1.0",
    "velvet/platform": "^0.1.0",
  },
```

What is seen holds nobody up. So each box is now two things, one in the world and a body of the same size in the physics. `place.velt` is this from now on:

**`scripts/outside/game/2/src/place.velt`**
```ts
import { Camera, Geometry, Light, Material, rgb, Sky, Vec3, vec3, World } from "velvet/3d";
import * as physics from "velvet/3d/physics";

/** What one sees, and the same as bodies, which hold somebody up or stand in their way. */
export class Place {
  readonly world: World = new World();
  readonly bodies: physics.World = new physics.World();
  readonly camera: Camera = new Camera({ position: vec3(0.0, 1.8, 7.0) });

  constructor() {
    const { world } = this;
    world.sky = new Sky({
      zenith: rgb(0x5b8fd0),
      horizon: rgb(0xdfe8ee),
      ground: rgb(0x8a8f80),
      intensity: 0.9,
    });
    const light = Light.sun({ shadows: true, shadowDistance: 40.0 });
    world.add({ light, position: vec3(4.0, 9.0, 5.0), lookAt: vec3(0.0, 0.0, 0.0) });
    const grass = new Material({ color: rgb(0x6f9a5b), roughness: 0.9 });
    this.#block(vec3(30.0, 1.0, 30.0), vec3(0.0, -0.5, 0.0), grass);
    const stone = new Material({ color: rgb(0x9a958c), roughness: 0.8 });
    this.#block(vec3(2.0, 1.6, 1.4), vec3(-2.5, 0.8, -3.0), stone);
  }

  /** A box that is seen and that nobody walks through. */
  #block(size: Vec3, position: Vec3, material: Material): void {
    this.world.add({ geometry: Geometry.box(size.x, size.y, size.z), material, position });
    this.bodies.add({ type: "fixed", shape: physics.Shape.box(size.x, size.y, size.z), position });
  }
}
```

The player is a `Part`: something that has its turn in each step and in each picture. **A step is a sixtieth of a second in the game, whatever the screen does**: what moves is moved there, so it
is as fast on every screen. (A machine that can't keep up makes up for five steps with a picture at most, and then the game goes slower.) Pictures come as they come, and lie somewhere between two steps; the camera is put there. Keys and a gamepad's
stick are given to one name, `walk`, and the mouse and the other stick to `look`. The rest of the game asks for those, and never for a key:

**`scripts/outside/game/2/src/walker.velt`**
```ts
import { Quat, vec3 } from "velvet/3d";
import { Figure } from "velvet/3d/figure";
import { arrows, Follow, Input, mouseMove, Part, stick, wasd } from "velvet/3d/game";
import type { Place } from "./place";

/** In metres a second. */
const SPEED: f64 = 1.8;

/** The player: the keys say where the figure walks, and the camera goes behind it. */
export class Walker extends Part {
  readonly #input: Input;
  readonly #place: Place;
  readonly #figure: Figure;
  readonly #behind: Follow = new Follow({ distance: 5.0, height: 0.5 });

  constructor(input: Input, place: Place, figure: Figure) {
    super();
    [this.#input, this.#place, this.#figure] = [input, place, figure];
    input.map("walk", [wasd(), arrows(), stick("left")]);
    input.map("look", [mouseMove(0.003), stick("right", { perSecond: 2.5 })], "picture");
  }

  /** Before each step of the physics, 60 times a second. */
  override before(_dt: f64): void {
    const { x, y } = this.#input.vector("walk");
    const ahead = Quat.fromEuler(0.0, this.#behind.yaw, 0.0);
    this.#figure.walk(ahead.rotate(vec3(x, 0.0, y)) * SPEED);
  }

  /** Before each picture, `t` of the way from the step before to the last one. */
  override draw(t: f64, seconds: f64): void {
    this.#input.step(seconds, "picture");
    const { x, y } = this.#input.vector("look");
    this.#behind.look(x, y);
    const { position } = this.#place.bodies.between(this.#figure.body, t);
    const seen = this.#behind.draw(position, seconds, { speed: this.#figure.velocity });
    this.#place.camera.position = seen.position;
    this.#place.camera.rotation = seen.rotation;
  }
}
```

What the game is made of is put together in a file of its own, so that a test can play it without a window:

**`scripts/outside/game/2/src/play.velt`**
```ts
import { FigureKind, Figures } from "velvet/3d/figure";
import { Game, Input } from "velvet/3d/game";
import { dummy } from "velvet/3d/ragdoll";
import { Place } from "./place";
import { Walker } from "./walker";

/** Makes the game. `picture` shows the place, and says whether it could. */
export function play(picture: (place: Place) => bool): Game {
  const place = new Place();
  const input = new Input();
  const game = new Game({
    input,
    physics: (dt) => place.bodies.step(dt),
    picture: () => picture(place),
  });
  const people = game.use(new Figures(place.world, place.bodies));
  const figure = people.add(new FigureKind(dummy()));
  game.use(new Walker(input, place, figure));
  return game;
}
```

`dummy()` is a doll that comes along. A model of your own is a glTF file, `new FigureKind(await loadGltf("anna.glb"))`: a person who stands upright, with a skeleton whose bones have
the usual names.

**`scripts/outside/game/2/src/main.velt`**
```ts
import { App, Key } from "velvet/platform";
import { play } from "./play";
import { Screen } from "./screen";

async function main() {
  await App.run(async (app) => {
    const window = app.openWindow({ title: "Coins", width: 960.0, height: 600.0 });
    app.useGamepads();
    const screen = new Screen(window);
    const game = play((place) => screen.draw(place.world, place.camera));
    try {
      // What the game itself has no use for comes here: a click gives it the mouse, and Escape gives that back.
      await game.run(window, (e) => {
        if (e.kind === "mouseButton" && e.pressed) {
          window.lockPointer(true);
        } else if (e.kind === "key" && e.pressed && e.key === Key.Escape) {
          window.lockPointer(false);
        }
      });
    } finally {
      screen.dispose();
      window.close();
    }
  });
}
```

W, A, S and D or the arrows walk. Click into the window, and the mouse turns the view until Escape.

## 3. Coins, and a sound

One package more, which has a library too, and `velt install` again:

**`scripts/outside/game/3/package.velt`**
```ts
  allowNative: ["velvet/files", "velvet/gpu", "velvet/media", "velvet/platform", "velvet/sound"],
  dependencies: {
    "velvet/3d": "^0.1.0",
    "velvet/3d/figure": "^0.1.0",
    "velvet/3d/game": "^0.1.0",
    "velvet/3d/physics": "^0.1.0",
    "velvet/3d/ragdoll": "^0.1.0",
    "velvet/gpu": "^0.1.0",
    "velvet/platform": "^0.1.0",
    "velvet/sound": "^0.1.0",
  },
```

Another `Part`. It looks after each step who is near, takes those coins out of its list and puts them into a row at the edge:

**`scripts/outside/game/3/src/coins.velt`**
```ts
import { Geometry, Material, Object3D, Quat, rgb, Vec3, vec3, World } from "velvet/3d";
import { Figure } from "velvet/3d/figure";
import { Part } from "velvet/3d/game";

/** Where they lie at first. */
const PLACES: readonly Vec3[] = [
  vec3(0.0, 0.5, -3.0),
  vec3(3.0, 0.5, -5.0),
  vec3(-2.5, 0.5, -6.0),
  vec3(-5.0, 0.5, 0.0),
  vec3(4.0, 0.5, 2.0),
];
/** So near, in metres, one is picked up. */
const NEAR: f64 = 0.8;

/** Coins that turn in the air. Whoever comes near has one more, and it goes to the row at the edge. */
export class Coins extends Part {
  readonly #world: World;
  readonly #figure: Figure;
  readonly #heard: (taken: i64) => void;
  #lying: Object3D[] = [];
  #time: f64 = 0.0;
  /** How many were picked up. */
  taken: i64 = 0;

  /** `heard`: a coin was picked up, and how many that makes. */
  constructor(world: World, figure: Figure, heard: (taken: i64) => void) {
    super();
    [this.#world, this.#figure, this.#heard] = [world, figure, heard];
    const geometry = Geometry.cylinder(0.25, 0.05);
    const material = new Material({ color: rgb(0xf2b632), metalness: 0.2, roughness: 0.35 });
    this.#lying = PLACES.map((position) => world.add({ geometry, material, position }));
  }

  /** After each step of the physics: everybody is where they are now. */
  override after(_dt: f64): void {
    const { x, z } = this.#figure.position;
    const left: Object3D[] = [];
    for (const coin of this.#lying) {
      const at = this.#world.position(coin);
      if (Math.hypot(at.x - x, at.z - z) > NEAR) {
        left.push(coin);
        continue;
      }
      this.#world.setPlace(coin, vec3(-1.4 + (this.taken as f64) * 0.7, 0.25, 4.0), turned(0.0));
      this.taken += 1;
      this.#heard(this.taken);
    }
    this.#lying = left;
  }

  override draw(_t: f64, seconds: f64): void {
    this.#time += seconds;
    for (const coin of this.#lying) {
      this.#world.setPlace(coin, this.#world.position(coin), turned(this.#time * 2.0));
    }
  }
}

/** Standing on its edge, and turned round by so much. */
function turned(angle: f64): Quat {
  return Quat.fromEuler(0.0, angle, 0.0) * Quat.fromEuler(Math.PI / 2.0, 0.0, 0.0);
}
```

It goes into the game, and is told whom to tell:

**`scripts/outside/game/3/src/play.velt`**
```ts
import { FigureKind, Figures } from "velvet/3d/figure";
import { Game, Input } from "velvet/3d/game";
import { dummy } from "velvet/3d/ragdoll";
import { Coins } from "./coins";
import { Place } from "./place";
import { Walker } from "./walker";

/** Makes the game. `picture` shows the place, and says whether it could; `coin` is called for each one that is picked up, with how many there are then. */
export function play(picture: (place: Place) => bool, coin: (taken: i64) => void): Game {
  const place = new Place();
  const input = new Input();
  const game = new Game({
    input,
    physics: (dt) => place.bodies.step(dt),
    picture: () => picture(place),
  });
  const people = game.use(new Figures(place.world, place.bodies));
  const figure = people.add(new FigureKind(dummy()));
  game.use(new Walker(input, place, figure));
  game.use(new Coins(place.world, figure, coin));
  return game;
}
```

The sound needs no file: `tone` makes one. `Sound.load` reads a file, and a `Mixer` plays as many at once as there are. How many coins there are stands in the window's title. `main.velt` is this now:

**`scripts/outside/game/3/src/main.velt`**
```ts
import { App, Key } from "velvet/platform";
import { Mixer, tone } from "velvet/sound";
import { play } from "./play";
import { Screen } from "./screen";

async function main() {
  await App.run(async (app) => {
    const window = app.openWindow({ title: "Coins", width: 960.0, height: 600.0 });
    app.useGamepads();
    const screen = new Screen(window);
    const mixer = new Mixer();
    mixer.start();
    const ring = tone(
      { pitch: 988.0, seconds: 0.08 },
      { pitch: 1319.0, seconds: 0.3, after: 0.08 },
    );
    const game = play(
      (place) => screen.draw(place.world, place.camera),
      (taken) => {
        mixer.play(ring);
        window.setTitle(`Coins: ${taken}`);
      },
    );
    try {
      // What the game itself has no use for comes here: a click gives it the mouse, and Escape gives that back.
      await game.run(window, (e) => {
        if (e.kind === "mouseButton" && e.pressed) {
          window.lockPointer(true);
        } else if (e.kind === "key" && e.pressed && e.key === Key.Escape) {
          window.lockPointer(false);
        }
      });
    } finally {
      mixer.close();
      screen.dispose();
      window.close();
    }
  });
}
```

## 4. Settings that are kept

How much the graphics card is asked for is the player's: `Graphics` has four levels, and whatever draws with it goes along at the next picture. The keys 1 to 4 choose one here, and M turns
the sound off and on. Both are kept in a file:

**`scripts/outside/game/4/src/settings.velt`**
```ts
import { Graphics } from "velvet/3d";
import { Key, replaceFile, settingsFolder } from "velvet/platform";
import type { Event } from "velvet/platform";
import { mkdirSync, readFileSync } from "velt/fs";

/** The keys 1 to 4. */
const LEVELS: readonly string[] = ["low", "medium", "high", "highest"];

/** What the player chose, and keeps from one start to the next. */
export class Settings {
  readonly graphics: Graphics = new Graphics({ level: "medium" });
  sound: bool = true;
  /** Where they lie, a folder of the game's own; null: nowhere, and each start begins anew. */
  readonly #folder: string | null;
  #changed: bool = false;

  constructor(folder: string | null = ownFolder()) {
    this.#folder = folder;
    if (folder === null) {
      return;
    }
    try {
      const text = readFileSync(`${folder}/settings.json`);
      this.graphics.restore(Graphics.read(text));
      this.sound = JSON.parseValue(text).get("sound")?.asBool() ?? true;
    } catch (_) {
      // (No file yet, or none that can be read: then it is as at the first start.)
    }
  }

  /** 1 to 4 choose a level, and M turns the sound off and on. True: it was for this. */
  event(e: Event): bool {
    // (A key that is held comes again and again: only the first time counts.)
    if (e.kind !== "key" || !e.pressed || e.repeat) {
      return false;
    }
    if (e.key === Key.M) {
      this.sound = !this.sound;
    } else if (e.key >= Key.Digit1 && e.key <= Key.Digit4) {
      this.graphics.level = LEVELS[e.key - Key.Digit1];
    } else {
      return false;
    }
    this.#changed = true;
    return true;
  }

  /** Writes them, if anything was chosen. It waits for the disk: call it when nobody plays any more. */
  keep(): void {
    const folder = this.#folder;
    if (folder === null || !this.#changed) {
      return;
    }
    try {
      mkdirSync(folder, { recursive: true });
      const all = { ...this.graphics.kept, sound: this.sound };
      replaceFile(`${folder}/settings.json`, JSON.stringify(all));
      this.#changed = false;
    } catch (e) {
      console.warn(`coins: the settings aren't kept: ${(e as Error).message}`);
    }
  }
}

function ownFolder(): string | null {
  const folder = settingsFolder();
  return folder === null ? null : `${folder}/coins`;
}
```

`settingsFolder` is the place where the system wants such files. `replaceFile` puts the whole new file there or leaves the old one, also when the power goes; it
waits for the disk for that, so it is called once, when the game is over.

The screen draws with those graphics. In `screen.velt` the first line and the beginning of the class change:

**`scripts/outside/game/4/src/screen.velt`**
```ts
import type { Camera, Graphics, World } from "velvet/3d";
```

```ts
export class Screen {
  readonly #window: Window;
  readonly #surface: Surface;
  readonly #renderer: Renderer;

  constructor(window: Window, graphics: Graphics) {
    this.#window = window;
    this.#renderer = new Renderer({ graphics });
    this.#surface = new Surface(window.surfaceHandle);
```

And `main.velt` hands the keys on that the game has no use for, and keeps what was chosen at the end:

**`scripts/outside/game/4/src/main.velt`**
```ts
import { App, Key } from "velvet/platform";
import { Mixer, tone } from "velvet/sound";
import { play } from "./play";
import { Screen } from "./screen";
import { Settings } from "./settings";

async function main() {
  await App.run(async (app) => {
    const window = app.openWindow({ title: "Coins", width: 960.0, height: 600.0 });
    app.useGamepads();
    const settings = new Settings();
    const screen = new Screen(window, settings.graphics);
    const mixer = new Mixer();
    mixer.start();
    const ring = tone(
      { pitch: 988.0, seconds: 0.08 },
      { pitch: 1319.0, seconds: 0.3, after: 0.08 },
    );
    const game = play(
      (place) => screen.draw(place.world, place.camera),
      (taken) => {
        if (settings.sound) {
          mixer.play(ring);
        }
        window.setTitle(`Coins: ${taken}`);
      },
    );
    try {
      // What the game itself has no use for comes here: a click gives it the mouse, and Escape gives that back.
      await game.run(window, (e) => {
        if (e.kind === "mouseButton" && e.pressed) {
          window.lockPointer(true);
        } else if (e.kind === "key" && e.pressed && e.key === Key.Escape) {
          window.lockPointer(false);
        } else {
          settings.event(e);
        }
      });
    } finally {
      mixer.close();
      screen.dispose();
      window.close();
      settings.keep();
    }
  });
}
```

## 5. A test that plays

A game without its window is a few calls: a key goes in as an event, and each `frame` is a picture at the time it is told. So three seconds are played in a moment, and the same way each time:

**`scripts/outside/game/5/tests/play.test.velt`**
```ts
import { Key } from "velvet/platform";
import type { Event } from "velvet/platform";
import { mkdirSync, rmSync, writeFileSync } from "velt/fs";
import { tmpdir } from "velt/os";
import { expect, it } from "velt/test";
import { play } from "../src/play";
import { Settings } from "../src/settings";

/** A key that goes down or up. */
function key(which: i32, pressed: bool, repeat: bool = false): Event {
  return { kind: "key", key: which, pressed, repeat, mods: 0, scancode: 0 };
}

it("picks up the coin that lies ahead, and no other", () => {
  let rang: i64 = 0;
  const game = play(
    (_) => true,
    (taken) => {
      rang = taken;
    },
  );
  const _ = game.event(key(Key.W, true));
  let now = 0.0;
  // (No window and no clock: each round is a picture a sixtieth of a second later.)
  const until = (end: f64): void => {
    for (; now < end; now += 1.0 / 60.0) {
      game.frame(now);
    }
  };
  until(0.5);
  expect(rang).toBe(0 as i64);
  until(3.0);
  expect(rang).toBe(1 as i64);
  game.dispose();
});

it("keeps what was chosen for the next start", () => {
  const folder = `${tmpdir()}/coins-${process.pid}-${Math.floor(Math.random() * 1e12)}`;
  // (It throws when that is there already: what is deleted below is this test's own.)
  mkdirSync(folder);
  try {
    const first = new Settings(folder);
    expect(first.graphics.level).toBe("medium");
    expect(first.event(key(Key.Digit1, true))).toBe(true);
    // (M is held: the sound goes off once.)
    first.event(key(Key.M, true));
    first.event(key(Key.M, true, true));
    first.keep();
    const next = new Settings(folder);
    expect(next.graphics.level).toBe("low");
    expect(next.sound).toBe(false);
    // Where nothing can be read or written the game goes on, and what was chosen holds until its end.
    writeFileSync(`${folder}/file`, "no folder");
    const nowhere = new Settings(`${folder}/file/coins`);
    nowhere.event(key(Key.Digit4, true));
    nowhere.keep();
    expect(nowhere.graphics.level).toBe("highest");
  } finally {
    rmSync(folder, { recursive: true });
  }
});
```

`velt test` runs it. Break something, a coin's place or the doll's pace, and see it fail.

## Where it goes on

- **A level in a file,** seen in the running game when it is saved: [`velvet/3d/levels`](../packages/levels/README.md).
- **Somebody else who walks:** [`velvet/3d/crowd`](../packages/crowd/README.md) finds them their way, and [`velvet/3d/figure`](../packages/figure/README.md) lets them stumble and fall.
- **Rain, sparks, water, trees:** [`velvet/3d/particles`](../packages/particles/README.md), [`velvet/3d/water`](../packages/water/README.md), [`velvet/3d/plants`](../packages/plants/README.md).
- **Fingers:** `touchStick` and `touchButton` go beside the keys, and [`velvet/3d/game/thumbs`](../packages/thumbs/README.md) draws them.
- **To hand it on:** [as an app in a window](window.md#6-to-hand-on).
- **A whole one to read:** [Lamplight](../apps/game).

**Not there yet:** text over a game's picture takes some code of your own (`apps/dolls/src/note.velt` is one), so here the number stands in the window's title.
