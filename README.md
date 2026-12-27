# TinyARM for Scripting

[简体中文](README.zh-CN.md) · [Engine release](https://github.com/thomfang/tinyarm/releases/tag/tracked-af94129bddb6b7de061b1c6a04652c6a920c4620) · [Developer guide](docs/DEVELOPMENT.md) · [Report an engine issue](https://github.com/thomfang/tinyarm/issues)

TinyARM is an AArch64 emulator written in Zig. This repository independently maintains the WebAssembly engine used by [Microterm in Scripting](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting) to run ARM64 Linux on iPhone and iPad. It builds on [TinyARM by xlab](https://trylle.com/xlab/tinyarm).

**Want a Linux terminal?** [Download the Microterm script](https://github.com/ScriptingApp/scripts/releases/latest/download/microterm-in-scripting.scripting) and import it into Scripting. You do not need Zig or a local build.

**Working on the engine?** Use `master` for the stable engine and `develop` for integration. To reproduce a particular Microterm build, check out its exact tag as shown below.

[Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [Engine CI](https://github.com/thomfang/tinyarm/actions/workflows/wasm.yml)

## Which code runs on the device?

| Component | Source | Responsibility |
| --- | --- | --- |
| Emulator | [Pinned engine source](https://github.com/thomfang/tinyarm/tree/af94129bddb6b7de061b1c6a04652c6a920c4620) | CPU and device emulation, WebAssembly JIT, guest memory and snapshot encoding |
| Host | [Microterm in Scripting](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting) | Terminal UI, WebKit integration, disk backends, networking, snapshot policy and Agent commands |
| Guest | Debian or Alpine image pack | Linux kernel, root filesystem and user tools |

Microterm **4.2.1** pins `tinyarm.wasm` and `tinyarm-jit.js` from the **same release**. The [host lock](https://github.com/ScriptingApp/scripts/blob/5eaebe2db93e1c48b1046f100a47c5c85e86d82e/Microterm%20in%20Scripting/bootstrap.ts) specifies both SHA-256 digests. For a different host version, check its own lock rather than using `latest` or mixing files from two builds.

## What changed in the pinned engine?

- **Guest time after resume.** The engine records wall time when it freezes the VM. On restore, it advances the emulated clock by the positive elapsed interval so the guest can account for time spent suspended.
- **Sparse WebAssembly snapshots.** The engine tracks 4 KiB guest RAM pages that may have changed. The snapshot writer can skip pages known to remain zero. Each `TASNAP02` memory image is self-contained; restoring one does not require a chain of earlier snapshots.

[Compare the baseline and pinned source](https://github.com/thomfang/tinyarm/compare/22235f51d3550a929f9d4e92bef73e406b6fdb77...af94129bddb6b7de061b1c6a04652c6a920c4620) · [Snapshot implementation](https://github.com/thomfang/tinyarm/blob/af94129bddb6b7de061b1c6a04652c6a920c4620/src/tinyarm/snapshot.zig) · [Page tracking](https://github.com/thomfang/tinyarm/blob/af94129bddb6b7de061b1c6a04652c6a920c4620/src/tinyarm/snapshot_pages.zig)

A memory snapshot is **not a disk backup**. Restoration still depends on a compatible engine, guest configuration, disk state and workspace. The [zRAM lab](https://github.com/thomfang/tinyarm/tree/lab-zram-74-4366/lab-zram) tests a separate Linux kernel; it is not part of this engine release.

## Build the WebAssembly engine

Use [Zig 0.17.0](https://ziglang.org/download/) with the tagged source. These commands create a separate checkout and use the build options from the [engine workflow](https://github.com/thomfang/tinyarm/blob/af94129bddb6b7de061b1c6a04652c6a920c4620/.github/workflows/snapshot-pages.yml).

```sh
git clone --depth 1 --branch tracked-af94129bddb6b7de061b1c6a04652c6a920c4620 \
  https://github.com/thomfang/tinyarm.git tinyarm-tracked
cd tinyarm-tracked
zig build test -Dtest-optimize=safe
zig build web -Dwasm-jit=true -Dsnapshot-pages=true --prefix out/tracked
```

The engine pair is in `out/tracked/web/`. For a diagnostic build that checks skipped pages on small guests (up to 512 MiB), use a separate output directory:

```sh
zig build web -Dwasm-jit=true -Dsnapshot-verify=true --prefix out/verify
```

The verification build is for testing. Do not substitute it for either file in the published pair. See the [CI run for this revision](https://github.com/thomfang/tinyarm/actions/runs/51908574376).

## Explore and contribute

- [Run Linux, use shared folders and take snapshots](docs/GUIDE.md) · [Embed the C API](docs/GUIDE.md#embedding) · [Virtual hardware](docs/VIRT.md)
- [Build and test](docs/DEVELOPMENT.md) · [Performance notes](docs/PERFORMANCE.md) · [Instruction testing](docs/isa-diff/README.md)
- For engine bugs, [open an issue here](https://github.com/thomfang/tinyarm/issues/new) with the engine tag, host OS, guest image, RAM setting, cold boot or restore, and a minimal reproducer. Remove credentials and personal data. Do not attach a live memory snapshot or a disk image.
- For ScriptSession, installation or terminal UI problems, start with the [host project](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting). When proposing engine changes, identify the base revision and include the tests you ran.

## Origin and license

Original TinyARM by [@its_xlab](https://x.com/its_xlab) and contributors. This independently maintained distribution is not an official upstream release. The [original README](https://github.com/thomfang/tinyarm/blob/22235f51d3550a929f9d4e92bef73e406b6fdb77/README.md) preserves the upstream examples, acknowledgments and benchmark context. Those results are not measurements of the Scripting host.

TinyARM is licensed under the [Apache License 2.0](LICENSE). Guest kernels, distributions and bundled third-party components retain their own licenses.
