# What the server keeps

People, who is signed in, hearts and bookings are kept **in memory**: all of it is gone when the server starts again, and a new one begins with the
same made-up stays, so that a calendar has taken days to show. `store.velt` says what can be asked and done; `memory.velt` does it, under one lock. A
store in a database is another file with the same methods, and a line in `store.velt`.

- **Two who want the same nights.** That they are free is looked at in one step with writing the booking down. One of them has it, and the other is
  back at the calendar as it is now, with what they typed still there. Without the page's script only what they typed is gone.
- **Whose it is.** A browser that nobody signed in with has a name of chance in a signed cookie, so a stranger keeps hearts and books too. At signing in
  or joining both go over to that person; after signing out nothing of it is left in the browser.
- **Passwords** are kept as PBKDF2 with a salt each. Whoever misses waits, twice as long with each miss: that is `defineSignInBrake` of
  `velvet/rpc/server`, in `visitor.velt`. Joining is counted by it as well. Joining says when somebody has an address already, as this site sends no
  letters in which it could say so.
- **From where.** The brake counts by the address that a call comes from. With a server of your own before this one, the one that has the certificate,
  say so: `CABINS_PROXIES=1`, or everybody seems to come from that one place and shares one count. Nothing said is none. One too many is worse: then
  anybody writes the address they come from themselves, and is new to the brake with every call.
- `CABINS_KEY` is what the cookies are signed with. Without it there is a key for each run, and everybody is a stranger after it.
