# Drawn from a worker?

A page for a person to open, on a Mac, an iPad and an iPhone, before step 3 of `docs/epics/E33-web.md` is built. It says whether the browser
shows a picture that a worker draws by WebGPU, how long a press takes that way, and what several cores give the liquid's step.

    node trials/worker-page/serve.mjs 8080

`liquid.wasm` is `liquid.velt` built with Velt 94c11af9 (`velt build --release --target wasm32-unknown-unknown --threads`) on the branch
`web/cores-trial`, and the two `velt_*.mjs` are that compiler's. This folder goes nowhere else, and not to `main`.
