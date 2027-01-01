/** @jsxImportSource velvet/web */
// For both checkers: a ref on a tag has the tag's own element, as far as a file for a page and a server may name it, and a dialog may be modal.
import { ref } from "velvet/core";
import { component } from "velvet/web";
import type { UiDialog, UiElement, UiForm, UiInput, UiSelect, UiTextarea } from "velvet/web";

export const Asks = component(({ onMounted }) => {
  const box = ref<UiDialog>();
  const form = ref<UiForm>();
  const name = ref<UiInput>();
  const note = ref<UiTextarea>();
  const kind = ref<UiSelect>();
  const line = ref<UiElement>();
  onMounted(() => {
    box.current?.showModal();
    if (form.current?.checkValidity() === false) {
      name.current?.select();
      note.current?.setCustomValidity(kind.current?.value ?? "");
    }
    line.current?.scrollIntoView();
  });
  return () => (
    <dialog ref={box} modal onClose={() => form.current?.reset()}>
      <form ref={form}>
        <input ref={name} />
        <textarea ref={note} />
        <select ref={kind} />
      </form>
      <p ref={line}>{box.current?.returnValue}</p>
      <svg>
        <circle ref={line} />
      </svg>
    </dialog>
  );
});
