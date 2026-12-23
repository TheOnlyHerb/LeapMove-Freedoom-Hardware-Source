# Wacky Sponge / LeapMove display reverse-engineering notes

Scope: recovered original `Exp3.bin` from `Original-Wacky-Sponge.lf3`, plus the user's existing LeapMove firmware disassembly and the Freedoom source snapshot. This report separates observed behavior from unresolved details.

## 1. Original app image / load assumptions

- Original Wacky `Exp3.bin` is an ARM application image (997,060 bytes).
- Its code references image data at `0x009f36c4` and app state around `0x009f64a0` / `0x00a1b054`, consistent with the project's existing app load origin `0x00900000`.
- The app's imported firmware APIs are resolved lazily by wrappers. Each wrapper passes the API name string to the same resolver call site, displayed by the disassembler as `BL 0xff700300` when the image is disassembled at offset zero.
- With the app loaded at `0x00900000`, the corresponding runtime resolver address is `0x00800300` (32-bit address wrap). This is the resolver used by the original app; the older Freedoom experiment's `0x0001DE90` guess is not supported.

## 2. PPU API signatures observed in original wrapper stubs

These are the argument counts preserved by the original wrapper before it tail-calls the resolved firmware function:

| API | Arguments | Observed use |
|---|---:|---|
| `PPU_initRequest` | 4 | Requests a display mode |
| `PPU_initRequest2` | 5 | Alternate request path |
| `PPU_isInitRequest` | 0 | Polled until request completes |
| `PPU_init` | 0 | Initializes PPU after buffers are registered |
| `PPU_cleanup` | 0 | Shutdown |
| `PPU_getTftSize` | 1 | One pointer argument |
| `PPU_setTftSize` | 1 | One argument |
| `PPU_setFrameBuffer` | 2 | **pointer first, slot index second** |
| `PPU_getFrameBuffer` | 1 | Slot index; returns pointer |
| `PPU_enablePPU` | 1 | Enable/disable argument |
| `PPU_switchFrameBuffer` | 0 | No arguments |
| `PPU_waitVBLK` | 0 | No arguments |

The original `PPU_setFrameBuffer` call sites pass `r0 = buffer pointer`, `r1 = slot` (0, 1, 2). The old Freedoom experiment declared the parameters in the opposite order.

## 3. Original display-mode request helper

The original app's helper at `Exp3` offset `0x88d24` selects one of three modes, calls `PPU_initRequest`, writes the selected dimensions into its state object, then polls `PPU_isInitRequest()` until it returns zero.

Observed modes:

| Mode selector | `PPU_initRequest` arguments for the zero-initialized request flags | Width × height |
|---:|---|---:|
| 0 | `(0, 1, 0, 0)` | 320 × 240 |
| 1 | `(1, 1, 0, 0)` | 640 × 480 |
| 2 | `(0, 1, 3, 0)` | 480 × 272 |

The fourth argument is derived from a request-object flag at offset `+0x20`; the zero above is the observed value for the freshly zeroed request object. The Wacky startup path initializes the request object and selects mode 2 (480×272). Mode 0 (320×240) is also explicitly supported by the same original helper and matches the Freedoom renderer's current logical resolution.

## 4. Original framebuffer allocation and registration

The original setup helper at `Exp3` offset `0x89600` does the following:

1. Calls `PPU_getFrameBuffer(0)`.
2. If slot 0 is already non-null, it skips allocating/registering new memory and calls `PPU_init()`.
3. Otherwise allocates `0x546100` bytes.
4. Initializes `0x546000` bytes as halfwords with the value `0x8000`.
5. Registers three framebuffer pointers:
   - slot 0: `base + 0x000000`
   - slot 1: `base + 0x1c2000`
   - slot 2: `base + 0x384000`
6. Calls `PPU_init()` only after all three slots are registered.

`0x546000` is exactly three `0x1c2000` regions; the allocation includes an extra `0x100` bytes. The original cleanup path calls `PPU_cleanup()` and frees the allocation.

## 5. Confirmed differences from the older Freedoom PPU experiment

The public repository snapshot's `LM_PPU_EXPERIMENT_V1` has these mismatches:

- Resolver guessed as `0x0001DE90`; original wrappers use the resolver call that resolves to runtime `0x00800300` for the `0x00900000` app load.
- `PPU_setFrameBuffer` declared `(slot, pointer)`; original call order is `(pointer, slot)`.
- Calls `PPU_init()` before registering the framebuffer; original registers all three slots first, then initializes.
- Registers only one 320×240 software buffer; original allocates `0x546100` and registers three slots at the offsets above.
- Omits `PPU_initRequest` / `PPU_isInitRequest` and the mode-specific resolution request.
- Calls `PPU_switchFrameBuffer` with an argument even though the original wrapper is zero-argument.

The user's last known local baseline was software-only: `DG_DrawFrame()` converts `DG_ScreenBuffer` into a private 320×240 RGB565 RAM buffer but does not present it to hardware. The previous `0x00800000` direct framebuffer experiment was an unverified assumption, not a confirmed display address.

## 6. Important non-findings / do not assume yet

- The `0x8000` clear pattern alone does **not** prove the pixel format is RGB565. It could be a format-specific clear/opaque-black value. Do not lock the new renderer to RGB565 until the PPU format or buffer layout is established.
- The three registered regions are each `0x1c2000` bytes. Their internal pixel layout/stride is not yet proven from the current evidence.
- `PPU_switchFrameBuffer` and `PPU_enablePPU` exist in the exported API wrappers, but the original framebuffer initialization routine does not call them. The `PPU_switchFrameBuffer` wrapper has no direct call site in the disassembled Wacky image. Do not assume the original app uses it as its per-frame present call.
- `CsiDrv_lockDisplayBuffer()` / `CsiDrv_unlockDisplayBuffer(ptr)` are used in the camera capture/record path. That is not sufficient evidence that they are the general Doom display-present API.
- `PPU_waitVBLK()` is wrapped and called by a small helper, but no main rendering loop has yet been tied to it.

## 7. Next implementation work

1. Replace the unsupported `0x1DE90` lookup with the original resolver and implement the observed PPU request/init/register order.
2. Use mode 0 (320×240) as the first Freedoom target, since the original app explicitly supports it; keep mode 2 (480×272) as a later output-scaling option.
3. Resolve the PPU buffer format/stride and identify how the original app presents or updates the registered buffers before writing the final pixel-copy routine.
4. Then trace the original CSI/input and audio APIs and connect those to the LeapMove input/audio backends.

No device upload or firmware modification was performed during this analysis.
