# More in a window

Five things that [the window's first hour](window.md) has no place for, each as a component by itself: put it into a file of `src` and show it. `scripts/outside-test.sh` compiles each and uses it
as a user does. All that a style and a handler can do is in [a list](styles.md), and the kit's components in [another](kit.md).

## Something that moves

Say where a thing is, and `transition` says how it gets there. No clock and no counting: when `far` changes in the middle of the way it turns round from where it is. `{}` is a spring that suits most.
`enter` and `leave` say what it looks like before it is there, and after.

```tsx
import { component, rgb } from "velvet/native";
import { Button } from "velvet/kit";

export const Moves = component(({ signal }) => {
  const far = signal(false);
  return () => (
    <view style={{ padding: 24.0, gap: 12.0, align: "start" }}>
      <Button onPress={() => { far.value = !far.value; }}>Go</Button>
      <view
        label="The dot"
        style={{
          width: 24.0,
          height: 24.0,
          radius: 12.0,
          background: rgb(0x3355aa),
          translate: { x: far.value ? 200.0 : 0.0 },
          transition: {},
        }}
      />
      {far.value && <text style={{ enter: { opacity: 0.0 }, leave: { opacity: 0.0 }, transition: { duration: 0.2 } }}>There</text>}
    </view>
  );
});
```

`transition: [{ properties: ["background"], duration: 0.1 }, { properties: ["translate"], response: 0.4, damping: 0.7 }]` gives each its own.

## A long list

`List` makes only the rows that are seen, so ten thousand are as quick as ten. It needs a height: its own, or `grow` in something that has one.

```tsx
import { component, List } from "velvet/native";

type Person = { id: string; name: string };

const people: Person[] = [];
for (let i: i64 = 1; i <= 10000; i++) {
  people.push({ id: `${i}`, name: `Number ${i}` });
}

export const People = component(() => () => (
  <List
    label="People"
    items={people}
    keyExtractor={(person) => person.id}
    renderItem={(person) => <text style={{ paddingX: 12.0, paddingY: 6.0 }}>{person.name}</text>}
    style={{ grow: 1.0 }}
  />
));
```

A box that isn't long scrolls by its style, `scroll: "y"`.

## Dragging

A drag begins when the button is down and the pointer has gone a few points. `e.deltaX` and `e.deltaY` count from where it went down, so keep where the thing was:

```tsx
import { component, rgb } from "velvet/native";

export const Card = component(({ signal }) => {
  const at = signal({ x: 0.0, y: 0.0 });
  let from = { x: 0.0, y: 0.0 };
  return () => (
    <view
      label="A card"
      style={{ width: 120.0, height: 80.0, radius: 8.0, background: rgb(0xf2b632), translate: { x: at.x, y: at.y }, cursor: "grab" }}
      onDragStart={() => { from = { x: at.x, y: at.y }; }}
      onDrag={(e) => { [at.x, at.y] = [from.x + e.deltaX, from.y + e.deltaY]; }}
    />
  );
});
```

Files that somebody drags in from another program come to `onDrop`, with their places in `e.paths`.

## A moment later

`useLater` is the window's own clock, which a test sets as it likes. What waits is called off by `cancel`, also when its component goes:

```tsx
import { component, useLater } from "velvet/native";
import { Button } from "velvet/kit";

export const Save = component(({ signal, onUnmounted }) => {
  const later = useLater();
  const saved = signal(false);
  let waits: i64 | null = null;
  const save = (): void => {
    saved.value = true;
    if (waits !== null) later.cancel(waits);
    waits = later.after(2.0, () => { saved.value = false; });
  };
  onUnmounted(() => { if (waits !== null) later.cancel(waits); });
  return () => (
    <view style={{ direction: "row", gap: 12.0, align: "center" }}>
      <Button onPress={save}>Save</Button>
      {saved.value && <text>Saved</text>}
    </view>
  );
});
```

## Opening a file

`useWindow().choose()` is the system's own dialog. It gives where the file is, and reading it is up to you:

```tsx
import { readFile } from "velt/fs";
import { component, useWindow } from "velvet/native";
import { Button } from "velvet/kit";

export const Open = component(({ signal }) => {
  const window = useWindow();
  const says = signal("Nothing is open.");
  const open = async (): Promise<void> => {
    const chosen = await window.choose({ title: "Open a text" });
    if (chosen.is === "paths") {
      says.value = await readFile(chosen.paths[0]);
    } else if (chosen.is === "cannot") {
      says.value = "This system has no dialog for that.";
    }
  };
  return () => (
    <view style={{ padding: 24.0, gap: 12.0, align: "start" }}>
      <Button onPress={() => open()}>Open …</Button>
      <text>{says.value}</text>
    </view>
  );
});
```

`{ folder: true }` asks for a folder and `{ many: true }` for several files. "cannot" happens: on some Linux desktops there is no such dialog.

## Not there yet

- **A dialog to save a file,** under a name that the user gives. A field for the name, and a folder by `choose({ folder: true })`, does until then.
- **A second window** of one app. What lies over the first is a `Layer`, as the kit's [`Dialog`](kit.md#dialog) and [`Drawer`](kit.md#drawer).
- **A menu bar of the app's own, and an icon in the tray.** The kit's [`Menu`](kit.md#menu) opens from a button or the right mouse button.
