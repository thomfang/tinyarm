# TinyARM for Scripting changelog

This log covers this distribution, not upstream TinyARM or the Microterm app. See the [release policy](CONTRIBUTING.md).

## Unreleased

- Adopt the deployed snapshot engine as the stable mainline. No new engine binary or guest kernel is implied by this branch change.
- Build the tracked and verification WebAssembly variants in CI, run native tests and reserve release publication for explicit `scripting-vMAJOR.MINOR.PATCH` tags.
- Add bilingual documentation, issue forms and contribution guidelines.

## [Tracked engine · af94129](https://github.com/thomfang/tinyarm/releases/tag/tracked-af94129bddb6b7de061b1c6a04652c6a920c4620)

- Record the wall clock at freeze and account for elapsed time on resume.
- Track potentially changed guest RAM pages for sparse, self-contained `TASNAP02` WebAssembly snapshots. Add an omitted-page verifier for small test guests.
- Microterm in Scripting 4.2.1 pins this [engine pair](https://github.com/ScriptingApp/scripts/blob/5eaebe2db93e1c48b1046f100a47c5c85e86d82e/Microterm%20in%20Scripting/bootstrap.ts). The guest kernel and storage backends are separate components.
