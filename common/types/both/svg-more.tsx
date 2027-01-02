/** @jsxImportSource velvet/web */
// For both checkers: more of SVG. A pattern that fills, a marker at a line's end, a filter with its steps, and HTML inside a picture.
import { component } from "velvet/web";

export const Drawing = component(
  () => () => (
    <svg viewBox="0 0 100 60" width={200}>
      <defs>
        <pattern id="dots" width={10} height={10} patternUnits="userSpaceOnUse" patternTransform="rotate(45)">
          <circle cx={2} cy={2} r={1} />
        </pattern>
        <marker id="arrow" markerWidth={6} markerHeight={6} refX={5} refY={3} orient="auto" markerUnits="strokeWidth">
          <path d="M0,0 L6,3 L0,6 z" />
        </marker>
        <filter id="soft" x="-10%" y="-10%" width="120%" height="120%" filterUnits="objectBoundingBox">
          <feGaussianBlur in="SourceAlpha" stdDeviation={2} result="blur" />
          <feOffset in="blur" dx={1} dy={1} result="moved" />
          <feFlood flood-color="black" flood-opacity={0.3} result="dark" />
          <feComposite in="dark" in2="moved" operator="in" result="shadow" />
          <feColorMatrix type="saturate" values={0.5} />
          <feBlend in="SourceGraphic" in2="shadow" mode="multiply" />
          <feMorphology operator="dilate" radius={1} />
          <feTurbulence type="fractalNoise" baseFrequency={0.05} numOctaves={2} seed={3} stitchTiles="stitch" result="noise" />
          <feDisplacementMap in="SourceGraphic" in2="noise" scale={4} xChannelSelector="R" yChannelSelector="G" />
          <feComponentTransfer>
            <feFuncA type="linear" slope={0.5} />
            <feFuncR type="table" tableValues="0 1" />
          </feComponentTransfer>
          <feDropShadow dx={1} dy={1} stdDeviation={1} flood-color="navy" />
          <feTile />
          <feMerge>
            <feMergeNode in="shadow" />
            <feMergeNode in="SourceGraphic" />
          </feMerge>
        </filter>
      </defs>
      <rect width={100} height={60} fill="url(#dots)" filter="url(#soft)" />
      <line x1={10} y1={10} x2={90} y2={10} stroke="black" marker-end="url(#arrow)" marker-start="url(#arrow)" />
      <foreignObject x={10} y={20} width={80} height={30}>
        <p class="note">
          HTML in a <b>picture</b>
        </p>
      </foreignObject>
    </svg>
  ),
);
