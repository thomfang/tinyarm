# TinyARM for Scripting

[English](README.md) · [引擎下载](https://github.com/thomfang/tinyarm/releases/tag/tracked-af94129bddb6b7de061b1c6a04652c6a920c4620) · [开发指南](docs/DEVELOPMENT.md) · [反馈引擎问题](https://github.com/thomfang/tinyarm/issues)

TinyARM 是用 Zig 编写的 AArch64 模拟器。本仓库基于 [xlab 的 TinyARM](https://trylle.com/xlab/tinyarm)，独立维护 [Microterm in Scripting](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting) 使用的 WebAssembly 引擎，让 iPhone 和 iPad 可以在本机运行 ARM64 Linux。

**想使用 Linux 终端？** [下载 Microterm 脚本](https://github.com/ScriptingApp/scripts/releases/latest/download/microterm-in-scripting.scripting)，导入 Scripting 即可。无需安装 Zig 或自行编译。

**想开发引擎？** `master` 是稳定主线，`develop` 用于集成新改动。要复现某一版 Microterm 的引擎，请按下文检出它锁定的标签。

[变更记录](CHANGELOG.md) · [贡献指南](CONTRIBUTING.md) · [安全报告](SECURITY.md) · [引擎 CI](https://github.com/thomfang/tinyarm/actions/workflows/wasm.yml)

## 设备上运行的代码来自哪里？

| 组件 | 来源 | 职责 |
| --- | --- | --- |
| 模拟器 | [固定版本源码](https://github.com/thomfang/tinyarm/tree/af94129bddb6b7de061b1c6a04652c6a920c4620) | CPU 与设备模拟、WebAssembly JIT、客机内存和快照编码 |
| 宿主脚本 | [Microterm in Scripting](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting) | 终端界面、WebKit 适配、磁盘后端、网络、快照策略及 Agent 命令 |
| 客机 | Debian 或 Alpine 镜像包 | Linux 内核、根文件系统和用户工具 |

Microterm **4.2.1** 使用同一版引擎中的 `tinyarm.wasm` 和 `tinyarm-jit.js`。[宿主版本配置](https://github.com/ScriptingApp/scripts/blob/5eaebe2db93e1c48b1046f100a47c5c85e86d82e/Microterm%20in%20Scripting/bootstrap.ts) 同时固定了两个文件的 SHA-256。使用其他版本的宿主时，请以对应版本的配置为准，不要直接取 `latest` 或混用不同构建的文件。

## 这个引擎版本改了什么？

- **恢复快照时校正客机时间。** 冻结虚拟机时记录现实时间。恢复时，如果现实时间向前推进，引擎就把这段间隔补到模拟时钟中，让客机感知暂停期间经过的时间。
- **减少 WebAssembly 快照扫描量。** 引擎按 4 KiB 记录可能发生改动的内存页，保存时可跳过确定仍全为零的页。每份 `TASNAP02` 内存镜像都能独立使用，恢复时不依赖一串历史快照。

[基线与固定版本的差异](https://github.com/thomfang/tinyarm/compare/22235f51d3550a929f9d4e92bef73e406b6fdb77...af94129bddb6b7de061b1c6a04652c6a920c4620) · [快照源码](https://github.com/thomfang/tinyarm/blob/af94129bddb6b7de061b1c6a04652c6a920c4620/src/tinyarm/snapshot.zig) · [内存页追踪](https://github.com/thomfang/tinyarm/blob/af94129bddb6b7de061b1c6a04652c6a920c4620/src/tinyarm/snapshot_pages.zig)

**内存快照不能替代磁盘备份。** 恢复仍需要兼容的引擎、客机配置、磁盘状态及工作区。[zRAM 实验](https://github.com/thomfang/tinyarm/tree/lab-zram-74-4366/lab-zram) 使用单独构建的 Linux 内核，不属于本次引擎发行版。

## 构建 WebAssembly 引擎

使用 [Zig 0.17.0](https://ziglang.org/download/)。以下命令会将固定版本检出到新目录，构建参数与[引擎工作流](https://github.com/thomfang/tinyarm/blob/af94129bddb6b7de061b1c6a04652c6a920c4620/.github/workflows/snapshot-pages.yml)一致。

```sh
git clone --depth 1 --branch tracked-af94129bddb6b7de061b1c6a04652c6a920c4620 \
  https://github.com/thomfang/tinyarm.git tinyarm-tracked
cd tinyarm-tracked
zig build test -Dtest-optimize=safe
zig build web -Dwasm-jit=true -Dsnapshot-pages=true --prefix out/tracked
```

两个引擎文件位于 `out/tracked/web/`。要检查保存时跳过的内存页是否正确，可为不超过 512 MiB 的小型客机单独构建验证版：

```sh
zig build web -Dwasm-jit=true -Dsnapshot-verify=true --prefix out/verify
```

验证版只用于测试，不要用它替换发行版中的任何一个文件。参见[该版本的 CI 记录](https://github.com/thomfang/tinyarm/actions/runs/51908574376)。

## 文档与参与开发

- [运行 Linux、共享目录与快照](docs/GUIDE.md) · [嵌入 C API](docs/GUIDE.md#embedding) · [虚拟硬件](docs/VIRT.md)
- [构建与测试](docs/DEVELOPMENT.md) · [性能说明](docs/PERFORMANCE.md) · [指令测试](docs/isa-diff/README.md)
- [反馈引擎问题](https://github.com/thomfang/tinyarm/issues/new)时，请附上引擎标签、宿主系统、客机镜像、内存配置、冷启动或快照恢复方式，以及最小复现步骤。请先移除凭据和个人信息，不要上传运行中的内存快照或磁盘镜像。
- ScriptSession、安装和终端界面问题请先查看[宿主项目](https://github.com/ScriptingApp/scripts/tree/main/Microterm%20in%20Scripting)。提交引擎改动时，请注明所基于的版本及已完成的测试。

## 来源与许可

TinyARM 由 [@its_xlab](https://x.com/its_xlab) 和贡献者开发。本仓库独立维护，不代表上游官方发行版。[原版 README](https://github.com/thomfang/tinyarm/blob/22235f51d3550a929f9d4e92bef73e406b6fdb77/README.md) 保留了上游示例、致谢和基准测试背景。那些成绩并非 Scripting 宿主的实测数据。

TinyARM 采用 [Apache License 2.0](LICENSE)。客机内核、发行版和随附的第三方组件分别遵循各自的许可证。
