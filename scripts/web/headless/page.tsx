/** @jsxImportSource velvet/web/page */
// scripts/web (tool): a page with each component of velvet/headless once, as the package's README writes it for a page; headless.mjs opens it in a
// browser and uses it with its keys, a mouse and a finger. `window.told` is what the components said, `window.clock` goes as the steps say.

import { Choice, Dialog, Disclosure, Menu, Tabs, Tooltip } from "velvet/headless";
import type { MenuItem, MenuLeft, TooltipClock, TooltipState } from "velvet/headless";
import { component, Signal } from "velvet/web/page";

declare global {
  interface Window {
    told: string[];
    clock: { now: number; tasks: { at: number; run: () => void }[]; pass(ms: number): void };
  }
}
window.told = [];
window.clock = {
  now: 1000,
  tasks: [],
  pass(ms) {
    this.now += ms;
    const due = this.tasks.filter((t) => t.at <= this.now);
    this.tasks = this.tasks.filter((t) => t.at > this.now);
    for (const t of due) t.run();
  },
};
const clock: TooltipClock = {
  now: () => window.clock.now,
  after: (ms, run) => {
    const task = { at: window.clock.now + ms, run }, { clock } = window;
    clock.tasks.push(task);
    return () => { clock.tasks = clock.tasks.filter((t) => t !== task); };
  },
};
const tell = (what: string): void => { window.told.push(what); };
const focus = (id: string): void => document.getElementById(id)?.focus();

const List = component(({ signal }) => {
  const chosen = signal<string | null>(null);
  return () => (
    <Choice ids={["emma", "persuasion", "sanditon"]} model={chosen} slots={{
      frame: (f) => (
        <ul id="list" role="listbox" tabIndex={0} aria-activedescendant={f.list.active === null ? undefined : `row-${f.list.active}`}
          onKeyDown={(e) => { if (f.list.press(e.key)) e.preventDefault(); }}>{f.rows}</ul>
      ),
      row: (r) => <li id={`row-${r.id}`} role="option" aria-selected={r.chosen ? "true" : "false"} onClick={() => r.choose()}>{r.id}</li>,
    }} />
  );
});

const Pages = component(({ signal }) => {
  const open = signal("said");
  return () => (
    <Tabs ids={["said", "about", "more"]} model={open} slots={{
      list: (f) => (
        <div role="tablist" onKeyDown={(e) => { if (f.list.press(e.key)) { e.preventDefault(); focus(`tab-${f.list.active}`); } }}>{f.tabs}</div>
      ),
      tab: (t) => (
        <button role="tab" id={`tab-${t.id}`} aria-selected={t.selected} tabIndex={t.tabStop} onClick={() => t.choose()}>{t.id}</button>
      ),
      panel: (p) => <div role="tabpanel" id={`panel-${p.id}`}>{`what is ${p.id}`}</div>,
    }} />
  );
});

const Asks = component(({ signal }) => {
  const asks = signal(false);
  return () => (
    <Dialog model={asks} onClose={(why) => tell(`dialog ${why}`)} slots={{
      trigger: (d) => <button id="ask" onClick={() => d.show()}>Empty the basket</button>,
      content: (d) => (
        <dialog modal open={d.open} id="dialog" onCancel={(e) => { if (!d.escape()) e.preventDefault(); }} onClose={() => d.close("escape")}
          onClick={() => { d.outside(); }}>
          <div onClick={(e) => e.stopPropagation()}>
            <h2 id="question">Empty the basket?</h2>
            <button id="keep" onClick={() => d.close()}>Keep it</button>
          </div>
        </dialog>
      ),
    }} />
  );
});

const More = component(({ signal }) => {
  const more = signal(false);
  return () => (
    <Disclosure model={more} slots={{
      button: (d) => <button id="more" aria-expanded={d.open} onClick={() => d.toggle()}>What readers said</button>,
      panel: (d) => <div id="more-panel" hidden={!d.open}>A lot</div>,
    }} />
  );
});

/** An item takes the focus as soon as it is there with the keys on it, and when they come to it later. */
const Line = component<{ item: MenuItem; id: string; opens?: boolean; ticked?: boolean }>(({ props, onMounted, watch }) => {
  const take = (active: boolean): void => { if (active) focus(props.id); };
  onMounted(() => take(props.item.active));
  watch(() => props.item.active, (active) => take(active));
  return () => (
    <div id={props.id} role={props.ticked === undefined ? "menuitem" : "menuitemcheckbox"} aria-checked={props.ticked} aria-expanded={props.opens}
      tabIndex={props.item.active ? 0 : -1} onClick={() => props.item.choose()} onPointerEnter={() => { props.item.point(); take(!props.item.off); }}>{props.id}</div>
  );
});

const grid = new Signal(false);
const Things = component<{ name: string; ids: string[]; of?: MenuItem }>(({ props, signal }) => {
  const open = signal(false);
  const closed = (why: MenuLeft): void => {
    tell(`${props.name} ${why}`);
    if (why === "escape" || why === "back" || (why === "chosen" && props.of === undefined)) focus(props.name);
  };
  const act = (id: string): void => {
    tell(id);
    if (id === "grid") grid.value = !grid.value;
  };
  return () => (
    <Menu of={props.of} ids={props.ids} model={open} stays={(id) => id === "grid"} onChoose={(id) => act(id)} onClose={(why) => closed(why)} slots={{
      button: (m) => props.of !== undefined ? <Line item={props.of} id={props.name} opens={m.open} /> : (
        <button id={props.name} aria-haspopup="menu" aria-expanded={m.open} onClick={() => m.toggle()}
          onKeyDown={(e) => { if (m.pressButton(e.key)) e.preventDefault(); }}>Things to do</button>
      ),
      list: (f) => (
        <ul role="menu" id={`${props.name}-menu`} tabIndex={-1}
          onKeyDown={(e) => { if (f.menu.press(e.key, e.timeStamp / 1000)) { e.preventDefault(); e.stopPropagation(); } }}>{f.items}</ul>
      ),
      item: (i) => (
        <li role="none">
          {i.id === "share" ? <Things of={i} name="share" ids={["mail", "post"]} /> : <Line item={i} id={i.id} ticked={i.id === "grid" ? grid.value : undefined} />}
        </li>
      ),
    }} />
  );
});

/** The words hear Escape on the document while they are there: the pointer may rest on a thing that hasn't the focus. */
const Words = component<{ tip: TooltipState; id: string }>(({ props, onMounted, onUnmounted }) => {
  const hear = (e: KeyboardEvent): void => { props.tip.press(e.key); };
  onMounted(() => document.addEventListener("keydown", hear));
  onUnmounted(() => document.removeEventListener("keydown", hear));
  return () => <div id={props.id} role="tooltip" onPointerEnter={() => props.tip.stay()} onPointerLeave={() => props.tip.leave()}>words</div>;
});
/** `own`: by the package's own timers, and no clock of the steps. */
const Tip = component<{ name: string; own?: boolean }>(({ props }) => () => (
  <div style={{ width: "120px", height: "50px" }}>
    <Tooltip clock={props.own ? undefined : clock} openDelay={props.own ? 20 : undefined} slots={{
      trigger: (t) => (
        <button id={props.name} aria-describedby={t.open ? `${props.name}-tip` : undefined}
          onPointerEnter={(e) => t.enter(e.pointerType)} onPointerLeave={() => t.leave()} onPointerDown={() => t.pressed()}
          onFocus={(e) => t.focus((e.currentTarget as HTMLElement).matches(":focus-visible"))} onBlur={() => t.blur()}>{props.name}</button>
      ),
      content: (t) => t.open && <Words tip={t} id={`${props.name}-tip`} />,
    }} />
  </div>
));

export const Page = component(() => () => (
  <main>
    <List /><Pages /><Asks /><More /><Things name="things" ids={["copy", "grid", "share"]} />
    <Tip name="save" /><Tip name="print" /><Tip name="own" own />
  </main>
));
