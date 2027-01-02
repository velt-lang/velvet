// Common app: objects, arrays, a Map and a Set that are changed in place. Only who reads what changed renders.

import { component } from "velvet";
import { say } from "./said";

type Task = { id: number; title: string; done: boolean; tags: string[] };

const Row = component<{ task: Task }>(({ props }) => () => {
  const { task } = props;
  say(`row ${task.id}`);
  return (
    <li id={`task-${task.id}`} class={task.done ? "done" : "open"}>
      {task.title}
      {task.tags.map((t) => <i key={t}>#{t}</i>)}
      <button id={`tick-${task.id}`} onClick={() => { task.done = !task.done; }}>Tick</button>
      <button id={`tag-${task.id}`} onClick={() => { task.tags.push(`t${task.tags.length + 1}`); }}>Tag</button>
    </li>
  );
});

const Title = component<{ user: { name: string; age: number } }>(({ props }) => () => {
  say("title");
  return <h1 id="title">{props.user.name}</h1>;
});

const Counts = component<{ counts: Map<string, number>; chosen: Set<string> }>(({ props }) => () => {
  say("counts");
  return (
    <p id="counts">
      {[...props.counts].map(([k, n]) => `${k}=${n}`).join(" ")} ({props.counts.size}) {props.chosen.has("b") ? "b chosen" : "b not chosen"}
    </p>
  );
});

export const App = component(({ signal }) => {
  const s = signal({
    user: { name: "Ada", age: 36 },
    tasks: [{ id: 1, title: "Write", done: false, tags: ["now"] }, { id: 2, title: "Test", done: true, tags: [] }] as Task[],
    counts: new Map<string, number>([["a", 1]]),
    chosen: new Set<string>(["a"]),
  });
  return () => {
    say("app");
    return (
      <main>
        <Title user={s.user} />
        <ul id="tasks">
          {s.tasks.map((t) => <Row key={t.id} task={t} />)}
        </ul>
        <Counts counts={s.counts} chosen={s.chosen} />
        <button id="rename" onClick={() => { s.user.name = "Grace"; }}>Rename</button>
        <button id="older" onClick={() => { s.user.age += 1; }}>Older</button>
        <button id="user" onClick={() => { s.user = { name: "Edsger", age: 40 }; }}>User</button>
        <button id="add" onClick={() => { s.tasks.push({ id: 3, title: "Ship", done: false, tags: [] }); }}>Add</button>
        <button id="turn" onClick={() => { s.tasks.reverse(); }}>Turn</button>
        <button id="drop" onClick={() => { s.tasks.splice(0, 1); }}>Drop</button>
        <button id="map" onClick={() => { s.counts.set("b", 2); }}>Map</button>
        <button id="same" onClick={() => { s.counts.set("b", 2); s.chosen.add("a"); }}>Same</button>
        <button id="set" onClick={() => { s.chosen.add("b"); s.counts.delete("a"); }}>Set</button>
        <button id="clear" onClick={() => { s.counts.clear(); }}>Clear</button>
      </main>
    );
  };
});
