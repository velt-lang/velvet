// common/rps: the same page with React's renderToString on node:http, production mode. usage: node react.mjs <port> <processes> (1: no cluster). Components, state and a
// context as an app has them; for the links a small component of its own, which is less than a router does.

import cluster from "node:cluster";
import http from "node:http";
import { createContext, useContext, useState } from "react";
import { renderToString } from "react-dom/server";
import { price, PRODUCTS } from "../bench/shop-data";
import { SHELL } from "../bench/shop-shell";

const Path = createContext("/");

function Link({ to, children, className }) {
  const path = useContext(Path);
  return <a href={to} className={className} aria-current={to.split("?")[0] === path ? "page" : undefined}>{children}</a>;
}
function Cart() {
  const [open, setOpen] = useState(false);
  const [count] = useState(0);
  return (
    <div className="cart">
      <button type="button" aria-expanded={open ? "true" : "false"} onClick={() => setOpen(!open)}>Cart ({count})</button>
      {open && <Link to="/cart">To the cart</Link>}
    </div>
  );
}
function Shell({ children }) {
  return (
    <div className="page">
      <header className="top">
        <Link to="/" className="logo">The Workshop</Link>
        <nav className="menu">
          <ul>
            <li><Link to="/">All things</Link></li>
            <li><Link to="/?q=lamp">Lamps</Link></li>
            <li><Link to="/?q=chair">Chairs</Link></li>
            <li><Link to="/about">About us</Link></li>
            <li><Link to="/help">Help</Link></li>
          </ul>
        </nav>
        <Cart />
      </header>
      <main>{children}</main>
      <footer className="bottom">
        <section><h2>The Workshop</h2><p>Harbour Street 7, open from Tuesday to Saturday</p></section>
        <section>
          <h2>Service</h2>
          <ul>
            <li><Link to="/help">Delivery and returns</Link></li>
            <li><Link to="/help">Mending</Link></li>
            <li><Link to="/about">Who we are</Link></li>
          </ul>
        </section>
        <p className="small">All prices include tax.</p>
      </footer>
    </div>
  );
}
function Card({ product: { id, name, text, cents, stock } }) {
  return (
    <li className="card">
      <h3><Link to={`/products/${id}`}>{name}</Link></h3>
      <p>{text}</p>
      <p className="price"><strong>{price(cents)} €</strong> <span className={stock > 0 ? "in" : "out"}>{stock > 0 ? `${stock} in stock` : "sold out"}</span></p>
    </li>
  );
}
function Search(props) {
  const [q, setQ] = useState(props.q);
  const [kind, setKind] = useState("all");
  const [inStock, setInStock] = useState(false);
  return (
    <form className="search" action="/" method="get">
      <label>Search <input name="q" placeholder="lamp, oak, …" value={q} onChange={(e) => setQ(e.target.value)} /></label>
      <label>
        Kind <select name="kind" value={kind} onChange={(e) => setKind(e.target.value)}>
          <option value="all">All</option>
          <option value="lamp">Lamps</option>
          <option value="chair">Chairs</option>
          <option value="rug">Rugs</option>
        </select>
      </label>
      <label><input type="checkbox" name="stock" checked={inStock} onChange={(e) => setInStock(e.target.checked)} /> only what is in stock</label>
      <button type="submit">Find</button>
    </form>
  );
}
function App({ path, q, products }) {
  return (
    <Path.Provider value={path}>
      <Shell>
        <h1>All things</h1>
        <Search q={q} />
        <ul className="cards">{products.map((p) => <Card key={p.id} product={p} />)}</ul>
      </Shell>
    </Path.Provider>
  );
}

const [port, processes] = process.argv.slice(2).map(Number);
const [head, tail] = SHELL.replace("</title>", "All things – The Workshop</title>").split("<!--app-->"), [before, after] = tail.split("</body>");
if (processes > 1 && cluster.isPrimary) {
  for (let i = 0; i < processes; i++) cluster.fork();
} else {
  http.createServer((request, response) => {
    if (request.url === "/plain") return response.end("Hello, World!");
    const url = new URL(request.url, "http://localhost"), data = JSON.stringify(PRODUCTS).replaceAll("<", "\\u003c");
    const html = `${head}${renderToString(<App path={url.pathname} q={url.searchParams.get("q") ?? ""} products={PRODUCTS} />)}${before}<script>__ui={data:{__proto__:null}}</script><script>__ui.data["products"]=${data};</script></body>${after}`;
    response.writeHead(200, { "content-type": "text/html; charset=utf-8", "content-length": Buffer.byteLength(html) });
    response.end(html);
  }).listen(port, "127.0.0.1");
}
