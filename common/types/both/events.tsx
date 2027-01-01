/** @jsxImportSource velvet/web */
// For both checkers: a handler's event is the one that its name says, and its `currentTarget` is the tag's own element.
import { component } from "velvet/web";
import type {
  Handler,
  On,
  UiElement,
  UiEvent,
  UiInput,
  UiKeyEvent,
  UiMouseEvent,
} from "velvet/web";

/** A handler that is written apart names its event and its element. */
const escape: On<UiKeyEvent<UiInput>> = (e) => {
  if (e.key === "Escape" && !e.isComposing) {
    e.currentTarget.value = "";
  }
};

/** One for every element has the element as a parameter, and is called in the tag. (`Handler` is one for an element without more of its own.) */
function focus<T extends UiElement>(e: UiEvent<T>): void {
  e.currentTarget.focus();
}

function over<T>(e: UiEvent<T>): void {
  e.stopPropagation();
}

const plain: Handler = (e) => e.currentTarget.blur();
const at = (
  e: UiMouseEvent<UiInput>,
): string => `${e.clientX},${e.clientY} ${e.button} ${e.shiftKey}`;

export const Heard = component(({ signal }) => {
  const said = signal("");
  return () => (
    <form
      onSubmit={(e) => {
        e.preventDefault();
        said.value = `${e.submitter?.tagName} ${e.currentTarget.checkValidity()}`;
      }}
      onReset={(e) => e.currentTarget.reset()}
      onInput={(e) => {
        said.value = `${e.inputType} ${e.data ?? ""} ${e.currentTarget.tagName}`;
      }}
      onFocusIn={(e) => focus(e)}
    >
      <input
        onInput={(e) => {
          said.value = e.currentTarget.value;
        }}
        onChange={(e) => {
          said.value = String(e.currentTarget.checked);
        }}
        onKeyDown={escape}
        onClick={(e) => {
          said.value = at(e);
        }}
        onPointerDown={(e) => {
          said.value = `${e.pointerType} ${e.pointerId} ${e.pressure} ${e.clientX}`;
        }}
        onInvalid={(e) => e.currentTarget.select()}
        onBlur={(e) => over(e)}
      />
      <textarea
        onSelect={(e) => e.currentTarget.setCustomValidity("")}
        onCompositionEnd={(e) => {
          said.value = e.data;
        }}
      />
      <select
        onChange={(e) => {
          said.value = e.currentTarget.value;
        }}
      />
      <div
        onWheel={(e) => {
          said.value = `${e.deltaY} ${e.deltaMode} ${e.ctrlKey}`;
        }}
        onTransitionEnd={(e) => {
          said.value = `${e.propertyName} ${e.elapsedTime}`;
        }}
        onAnimationEnd={(e) => {
          said.value = e.animationName;
        }}
        onToggle={(e) => {
          said.value = e.newState;
        }}
        onClick={async (e) => {
          said.value = e.type;
        }}
        popover
      />
      <dialog
        onClose={(e) => {
          said.value = e.currentTarget.returnValue;
        }}
        onCancel={(e) => e.preventDefault()}
      />
      <video
        onTimeUpdate={(e) => {
          said.value = `${e.currentTarget.currentTime} of ${e.currentTarget.duration}`;
        }}
        onEnded={(e) => e.currentTarget.pause()}
      />
      <img
        onLoad={(e) => {
          said.value = e.currentTarget.tagName;
        }}
        onError={plain}
      />
      <svg
        onClick={(e) => {
          said.value = `${e.detail}`;
        }}
      >
        <circle onPointerEnter={(e) => e.currentTarget.focus()} />
      </svg>
      <button
        onClick={() => {
          said.value = "";
        }}
      >
        {said.value}
      </button>
    </form>
  );
});
