// common: rows.tsx written by hand for the page: what the framework's times are compared with. Nothing in it is general.

const made = document.createElement("template");
made.innerHTML = '<li class="row"><a></a><span class="mark"></span><button></button></li>';

function row(item, mark, li = made.content.firstChild.cloneNode(true), fresh = true) {
  const [a, span, button] = li.children;
  let count = item.likes;
  if (fresh) {
    a.setAttribute("href", `/items/${item.id}`);
    a.textContent = item.title;
    span.textContent = mark;
    button.textContent = count;
  }
  button.addEventListener("click", () => { button.firstChild.data = ++count; });
  return { item, li, text: a.firstChild, mark: span.firstChild };
}

globalThis.hand = (root, items) => {
  const take = root.firstChild !== null;
  if (!take) root.innerHTML = "<section><p></p><ul></ul></section>";
  const [p, ul] = root.firstChild.children;
  let mark = "-";
  let rows = items.map((it, i) => row(it, mark, take ? ul.children[i] : undefined, !take));
  const count = () => { p.textContent = `${rows.length} rows`; };
  if (!take) {
    ul.append(...rows.map((r) => r.li));
    count();
  }
  return {
    mark: (s) => { mark = s; for (const r of rows) r.mark.data = s; },
    tenth: () => { for (let i = 0; i < rows.length; i += 10) rows[i].text.data = (rows[i].item = { ...rows[i].item, title: `${rows[i].item.title} !` }).title; },
    swap() {
      const last = rows.length - 2, one = rows[1], other = rows[last], after = other.li.nextSibling;
      ul.insertBefore(other.li, one.li);
      ul.insertBefore(one.li, after);
      [rows[1], rows[last]] = [other, one];
    },
    add(more) {
      const now = more.map((it) => row(it, mark));
      ul.append(...now.map((r) => r.li));
      rows = rows.concat(now);
      count();
    },
    clear() { rows = []; ul.textContent = ""; count(); },
  };
};
