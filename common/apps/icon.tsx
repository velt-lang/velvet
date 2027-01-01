// Common app: pictures in SVG, as a package of icons makes them: a component around the `<svg>`, and others whose own element stands in it.

import { component } from "velvet";
import type { Define } from "velvet";

type Props = { id: string; size?: number; label?: string } & Define.Slot<"default">;

const Icon = component<Props>(({ props, slots }) => () => (
  <svg id={props.id} viewBox="0 0 24 24" width={props.size ?? 24} height={props.size ?? 24} fill="none" stroke="currentColor" stroke-width={2} aria-hidden={props.label === undefined ? "true" : undefined}>
    {props.label !== undefined && <title>{props.label}</title>}
    {slots.default?.()}
  </svg>
));

/** Its element is one of SVG only by the place it is in. */
const Dot = component<{ at: number; big: boolean }>(({ props }) => () => <circle cx={props.at} cy={12} r={props.big ? 4 : 1.5} />);

export const App = component(({ signal }) => {
  const big = signal(false);
  const name = signal(`<b> & "`);
  const link = signal("#shape");
  const more: Record<string, string | number> = { "stroke-linecap": "round", "pathLength": 10 };
  return () => (
    <main>
      <Icon id="one" label={name.value}>
        <path id="path" d="M4 12h16" {...more} />
        {[6, 12, 18].map((x) => <Dot key={x} at={x} big={big.value} />)}
        {big.value && <polygon id="new" points="1,1 2,2 3,1" />}
      </Icon>
      <Icon id="two" size={48}>
        <defs>
          <linearGradient id="fade" gradientUnits="userSpaceOnUse" x1={0} x2={24}>
            <stop offset="0" stop-color="red" />
          </linearGradient>
          <clipPath id="clip"><rect width={24} height={12} rx={2} /></clipPath>
        </defs>
        <g id="group" class={big.value ? "big" : "small"} fill="url(#fade)" clip-path="url(#clip)" style={{ strokeWidth: 3 }}>
          <use id="use" href={link.value} />
          <a id="link" href={link.value}><text x={1} y={2}>go <tspan font-weight="bold">{name.value}</tspan></text></a>
        </g>
      </Icon>
      <button id="grow" onClick={() => { big.value = !big.value; }}>Grow</button>
      <button id="turn" onClick={() => { link.value = " java\nscript:window.bad=1"; name.value = "</title><script>window.bad=1</script>"; }}>Turn</button>
    </main>
  );
});
