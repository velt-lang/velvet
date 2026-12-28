# GPU contract, browser piece 3b

This piece keeps the GPU contract common to every system while the browser catches up
to its asynchronous device and surface rules. `vgpu_reopen` says:

> A new device when the last one is lost, else nothing. 0: it is there
> (`vgpu_generation` went up), or it is still coming, as in a browser: then
> `vgpu_lost` stays 1, and it is asked for again at the next frame. 1: there is
> none, `vgpu_error` says why.

The browser starts the replacement from `GPUDevice.lost`; a Velt call to
`reopenGpu()` remains immediate. Until the next replacement is ready, drawing
continues to throw `DeviceLostError`, while `gpu_lost` stays true and the
generation stays unchanged. `packages/core/src/window.velt:216` retries frame by
frame; `apps/neon/src/raise.velt:58` and `apps/neon/src/show.velt:131` retry the
city's work. Those callers are unchanged.

`idle_new` pushes a validation error scope before submitting. Its promise changes
`idle_done` to -1 and records the browser error; `gpuDone` reports `cannot wait`
with that reason because the generation did not change. Open passes and lost
devices still make `idle_new` return null.

The browser requests the contract's least limits (8 storage buffers and 16 sampled
textures) when least mode is selected. Surface configuration accepts a zero width
or height without creating a texture; acquire and present then skip the frame.
Nonzero dimensions are used as supplied by the platform, including device-pixel
ratio conversion done by that platform.
