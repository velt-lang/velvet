// router (internal): `inBase`, an address of a whole site as one of the app, which may lie under a folder of it: "/shop".

/**
 * An address as a program writes it. A browser codes letters beyond A to Z and blanks, "/b%C3%B6cker"; a stroke, "?", "#" and "%" that are coded stay
 * so, and what is no such code stays as it is. So the address that a program hears is the one it wrote, and a base is found coded or not.
 */
export function written(address: string): string {
  try {
    // (A "%25" is one letter of an id, "100%": read here, it would begin a code of its own for who reads the id.)
    return decodeURI(address.replaceAll("%25", "%2525"));
  } catch {
    return address;
  }
}

/** `path`, with what stands behind it, without `base` ("" or "/shop"), as `written`. Null: it lies elsewhere. */
export function inBase(base: string, coded: string): string | null {
  const path = written(coded);
  base = written(base);
  const rest = path.slice(base.length);
  // (Nothing is in every text: what is the base itself passes too.)
  if (!path.startsWith(base) || !"/?#".includes(rest.charAt(0))) {
    return null;
  }
  return rest.startsWith("/") ? rest : `/${rest}`;
}

/** As an app says it: "/shop/" and "shop/" are "/shop", "/" and "" nothing. */
export function baseOf(said: string | undefined): string {
  return (said ?? "")
    .split("/")
    .map((p) => (p === "" ? p : `/${p}`))
    .join("");
}

/** An address from outside as the app's own: without `origin` and `base`. Null: it is somebody else's. */
export function ownIn(origin: string, base: string, address: string): string | null {
  if (address.startsWith("/")) {
    return inBase(base, address) ?? address;
  }
  // (What only begins as ours does, "https://app.example.org" for "https://app.example", has no "/" there.)
  return address.startsWith(origin) ? inBase(base, address.slice(origin.length)) : null;
}
