/** @jsxImportSource velvet/web */
// common: a page as an app has it, written with the framework as its README says: a layout with navigation and footer, a list that is loaded, a form, and two
// components that are alive in the browser. Nothing in it is written for the measurement.

import { layout, number, page, pages, route, text } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { component } from "velvet/web";
import { Link, RouterProvider } from "velvet/web/router";
import { price, PRODUCTS } from "./shop-data";
import type { Product } from "./shop-data";

const home = route("/", { query: { q: text(), page: number(1) } });
const product = route("/products/:id");
const about = route("/about");
const cart = route("/cart");
const help = route("/help");

const Cart = component(({ signal }) => {
  const open = signal(false);
  const count = signal(0);
  return () => (
    <div class="cart">
      <button type="button" aria-expanded={open.value ? "true" : "false"} onClick={() => { open.value = !open.value; }}>Cart ({count.value})</button>
      {open.value && <Link to={cart.to()}>To the cart</Link>}
    </div>
  );
});

const Shell = component<LayoutProps>(({ slots }) => () => (
  <div class="page">
    <header class="top">
      <Link to={home.to()} class="logo">The Workshop</Link>
      <nav class="menu">
        <ul>
          <li><Link to={home.to()}>All things</Link></li>
          <li><Link to={home.to({ q: "lamp" })}>Lamps</Link></li>
          <li><Link to={home.to({ q: "chair" })}>Chairs</Link></li>
          <li><Link to={about.to()}>About us</Link></li>
          <li><Link to={help.to()}>Help</Link></li>
        </ul>
      </nav>
      <Cart />
    </header>
    <main>{slots.default?.()}</main>
    <footer class="bottom">
      <section><h2>The Workshop</h2><p>Harbour Street 7, open from Tuesday to Saturday</p></section>
      <section>
        <h2>Service</h2>
        <ul>
          <li><Link to={help.to()}>Delivery and returns</Link></li>
          <li><Link to={help.to()}>Mending</Link></li>
          <li><Link to={about.to()}>Who we are</Link></li>
        </ul>
      </section>
      <p class="small">All prices include tax.</p>
    </footer>
  </div>
));

const Card = component<{ product: Product }>(({ props }) => () => {
  const { id, name, text, cents, stock } = props.product;
  return (
    <li class="card">
      <h3><Link to={product.to({ id: `${id}` })}>{name}</Link></h3>
      <p>{text}</p>
      <p class="price"><strong>{price(cents)} €</strong> <span class={stock > 0 ? "in" : "out"}>{stock > 0 ? `${stock} in stock` : "sold out"}</span></p>
    </li>
  );
});

const Search = component<{ q: string }>(({ props, signal }) => {
  const q = signal(props.q);
  const kind = signal("all");
  const inStock = signal(false);
  return () => (
    <form class="search" action="/" method="get">
      <label>Search <input name="q" placeholder="lamp, oak, …" model={q} /></label>
      <label>
        Kind <select name="kind" model={kind}>
          <option value="all">All</option>
          <option value="lamp">Lamps</option>
          <option value="chair">Chairs</option>
          <option value="rug">Rugs</option>
        </select>
      </label>
      <label><input type="checkbox" name="stock" model={inStock} /> only what is in stock</label>
      <button type="submit">Find</button>
    </form>
  );
});

const Home = component<PageProps<typeof home>>(({ props, useData }) => {
  const found = useData("products", async (): Promise<readonly Product[]> => PRODUCTS);
  return () => (
    <>
      <h1>All things</h1>
      <Search q={props.query.q} />
      <ul class="cards">{(found.value ?? []).map((p) => <Card key={p.id} product={p} />)}</ul>
    </>
  );
});
const Plain = component(() => () => <h1>Soon</h1>);

const all = pages([
  layout(Shell, [
    page(home, Home, { title: "All things – The Workshop" }),
    page(product, Plain), page(about, Plain), page(cart, Plain), page(help, Plain),
  ]),
]);

export const App = component(() => () => <RouterProvider pages={all} />);
