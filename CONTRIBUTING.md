# Contributing to TinyARM for Scripting

This repository maintains the AArch64 engine. Please use the [host project](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting) for installation, terminal UI or ScriptSession changes. For sensitive reports, follow [SECURITY.md](SECURITY.md).

## Propose a change

1. Start a focused branch from `develop`. Target `develop` with your pull request. `master` is the stable line; promote a tested revision without rewriting history. Use `lab/<topic>` for new experiments. Existing lab and build branches are historical references, not release channels.
2. Describe the problem, the base commit and the smallest way to reproduce it. Identify upstream patches and preserve their attribution. Leave generated engines, VM state and private data out of source control.
3. Follow the [development guide](docs/DEVELOPMENT.md). From your working tree with Zig 0.17.0, run the checks below. Include the exact commands and any skipped checks in your PR.

```sh
zig build test -Dtest-optimize=safe
zig build web -Dwasm-jit=true -Dsnapshot-pages=true --prefix out/tracked
zig build web -Dwasm-jit=true -Dsnapshot-verify=true --prefix out/verify
```

For snapshot changes, test cold boot and restore with disposable guest data. Check elapsed time, memory contents and disk identity. Use the diagnostic build on guests up to 512 MiB only. A successful compilation does not establish that a VM can resume. For host-facing changes, record the host version, WebKit version and tested guest images. Document compatibility changes in [CHANGELOG.md](CHANGELOG.md).

## Maintainers: releases

Engine releases use `scripting-vMAJOR.MINOR.PATCH` independently of upstream Zig package metadata and Microterm versions. Increment major for incompatible host interfaces or snapshot requirements, minor for compatible features, and patch for compatible fixes. Existing `tracked-*` tags remain valid. Never move a published tag or replace an asset.

1. Review the diff and check the [engine workflow](.github/workflows/wasm.yml) on `develop`. Promote to `master` and wait for both engine and native CI. Verify the tracked build with the intended host and document snapshot compatibility before tagging.
2. After release approval, push one new stable version tag at the tested `master` HEAD. Only this tag push can publish from the engine workflow. Branches, pull requests and manual runs cannot publish. Do not move `master` during the tag build.
3. Check the published `tinyarm.wasm`, `tinyarm-jit.js` and `SHA256SUMS` together using `sha256sum -c SHA256SUMS`. Only the tracked pair is distributed. The diagnostic build is not a release artifact.
4. Update both digests and the tag together in a separate reviewed host change. Re-test cold boot and resume. Roll back through a compatible host lock, not by changing assets under a live tag. Never discard a user's disk to recover a snapshot.
