/** @jsxImportSource velvet/web */
// For both checkers: each tag has the attributes that the standard gives it, with their words, numbers and truths. What is wrong stands in ../wrong too, one file a kind, for Velt.
import { component } from "velvet/web";

export const Right = component(({ signal }) => {
  const name = signal("");
  const open = signal(false);
  return () => (
    <main dir="auto" hidden={open.value ? "until-found" : false} tabindex={-1} inputmode="numeric" data-kind="page" aria-busy="false">
      <a href="/" target="_blank" rel="noopener noreferrer" referrerpolicy="no-referrer" download>home</a>
      <img src="/a.png" alt="" width={16} height={16} loading="lazy" decoding="async" fetchpriority="low" crossorigin />
      <form method="post" enctype="multipart/form-data" autocomplete="off" novalidate>
        <label for="name">Name</label>
        <input id="name" type="email" model={name} required minlength={2} maxlength={40} size={20} autocomplete="email" enterkeyhint="next" />
        <input type="range" min={0} max={10} step="any" value={5} />
        <input type="date" min="2027-01-01" />
        <input {...{ name: "title", model: name, "aria-invalid": open.value, value: "" }} />
        {/* @ts-expect-error: a form's field in one spread: a date is nothing that an input holds */}
        <input {...{ name: "due", model: signal(new Date(0)) }} />
        <textarea model={name} rows={3} cols={40} wrap="hard" spellcheck="false" />
        <select model={name} size={4}><optgroup label="a"><option value="1" selected>one</option></optgroup></select>
        <button type="submit" formmethod="get" formnovalidate popovertarget="tip" popovertargetaction="show">Send</button>
        <progress value={0.5} max={1} /><meter value={2} min={0} max={4} low={1} high={3} optimum={2} />
      </form>
      <ol start={3} reversed type="a"><li value={3}>three</li></ol>
      <table><colgroup span={2} /><tbody><tr><th scope="col" colspan={2}>a</th><td rowspan={2} headers="a">b</td></tr></tbody></table>
      <details open={open.value} name="one"><summary>more</summary></details>
      <dialog open closedby="any" />
      <div id="tip" popover contenteditable="plaintext-only" draggable="true" translate="no">tip</div>
      <video src="/a.webm" preload="metadata" controls muted playsinline width={320} height={240}><track kind="captions" srclang="en" src="/a.vtt" default /></video>
      <iframe src="/inner" sandbox="allow-scripts" loading="lazy" allowfullscreen width={300} height={150} />
      <head><meta charset="utf-8" /><meta http-equiv="refresh" content="5" /><link rel="preload" as="font" href="/a.woff2" crossorigin="anonymous" /><script src="/a.js" type="module" async /></head>
      <svg viewBox="0 0 1 1" tabindex={0} class="icon"><circle cx={1} cy="50%" r={1} /></svg>

      {/* @ts-expect-error: no such kind of input */}
      <input type="txt" />
      {/* @ts-expect-error: a number of columns is a number */}
      <td colspan="2" />
      {/* @ts-expect-error: a truth is no text */}
      <input disabled="disabled" />
      {/* @ts-expect-error: only a link leads somewhere */}
      <div href="/" />
      {/* @ts-expect-error: "true" or "false": the bare name means nothing for it */}
      <div draggable />
      {/* @ts-expect-error: the name is HTML's, and the error names it: Did you mean 'tabindex'? */}
      <div tabIndex={0} />
      {/* @ts-expect-error: a width in a tag is a number of pixels */}
      <img width="100%" />
      {/* @ts-expect-error: a text field has no truth to hold */}
      <textarea model={open} />
      {/* @ts-expect-error: a picture's element isn't hidden by an attribute */}
      <circle hidden />
      {/* @ts-expect-error: no such way to send a form */}
      <button formmethod="put" />
      {/* @ts-expect-error: a click has no key */}
      <button onClick={(e) => e.key} />
      {/* @ts-expect-error: a div has no value: the input in it has one */}
      <div onInput={(e) => e.currentTarget.value} />
      {/* @ts-expect-error: no such event */}
      <div onPress={() => {}} />
      {/* @ts-expect-error: no such role */}
      <div role="buton" />
      {/* @ts-expect-error: "off", "polite" or "assertive" */}
      <div aria-live="loud" />
      {/* @ts-expect-error: a level is a number */}
      <h2 aria-level="2" />
      {/* @ts-expect-error: a truth, or "mixed" */}
      <button aria-pressed="yes" />
      {/* @ts-expect-error: a tag that no package added (own-tag.tsx adds my-map) */}
      <my-mop />
      {/* @ts-expect-error: the added tag's own attribute is a number */}
      <my-map zoom="3" place="Lund" />
      {/* @ts-expect-error: the added tag needs its place */}
      <my-map zoom={3} />
      {/* @ts-expect-error: a script takes no text: what a program worked out would be escaped there and not read back */}
      <script type="application/ld+json">{JSON.stringify({ name: name.value })}</script>
      {/* @ts-expect-error: nor does a style, also one that stands in the source */}
      <style>p b</style>
      <style media="print" /><script src="/b.js" defer />
      {/* @ts-expect-error: a page in an attribute is left out */}
      <iframe srcdoc="<p>" />
    </main>
  );
});
