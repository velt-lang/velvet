# velvet/use

What components of every target share beside the core. Today that is a form: its fields, its rules, and sending it once.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a page's script only from a checkout of Velvet's repository so far, tested in Chromium.

```sh
velt add velvet/use
velt add velvet/web
```

In `package.velt`: `jsx: { importSource: "velvet/web" }`.

```tsx
// src/new-book.velt
import { useForm } from "velvet/use";
import { component } from "velvet/web";

export const NewBook = component<{}>((cx) => {
  const form = useForm(cx, {
    first: { title: "" },
    rules: (book, issues) => {
      if (book.title === "") {
        issues.wrong("title", "A book has a title.");
      }
    },
    send: async (book) => `kept ${book.title}`,
  });
  return () => (
    <form {...form.form}>
      <input {...form.field("title")} />
      <button>Keep</button>
    </form>
  );
});
```

A form over a server's function is `useForm` of `velvet/rpc`.
