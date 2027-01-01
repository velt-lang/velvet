// router (internal): `inBase`, an address of a whole site as one of the app, which may lie under a folder of it: "/shop".

/** `path`, with what stands behind it, without `base` ("" or "/shop"). Null: it lies elsewhere. */
export function inBase(base: string, path: string): string | null {
  const rest = path.slice(base.length);
  // (Nothing is in every text: what is the base itself passes too.)
  if (!path.startsWith(base) || !"/?#".includes(rest.charAt(0))) {
    return null;
  }
  return rest.startsWith("/") ? rest : `/${rest}`;
}

/** As an app says it: "/shop/" and "shop/" are "/shop", "/" and "" nothing. */
export function baseOf(said: string | undefined): string {
  const parts = (said ?? "").split("/").filter((p) => p !== "");
  return parts.length === 0 ? "" : `/${parts.join("/")}`;
}

/** An address from outside as the app's own: without `origin` and `base`. Null: it is somebody else's. */
export function ownIn(origin: string, base: string, address: string): string | null {
  if (address.startsWith("/")) {
    return inBase(base, address) ?? address;
  }
  // (What only begins as ours does, "https://app.example.org" for "https://app.example", has no "/" there.)
  return address.startsWith(origin) ? inBase(base, address.slice(origin.length)) : null;
}
