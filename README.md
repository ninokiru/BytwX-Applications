# BytwX-Applications

Native applications for the BytwX Desktop Environment.

## Responsibility

- Applications: Settings, Files, Terminal, System Monitor, Software Center,
  Update Manager, Screenshot, Archive Manager, network/Bluetooth management.
- Each application composes Design-System components and talks to Platform-Core.

## Does NOT contain

- Shell components (see BytwX-Desktop), service implementations
  (see BytwX-Platform-Core), design tokens (see BytwX-Design-System), packaging.

## Dependencies (downward only)

- `BytwX-Design-System` — pinned tagged releases.
- `BytwX-Platform-Core` — via D-Bus interfaces (versioned `org.bytwx.*.v1`).

## Technology

Qt 6 / QML UI, C++ for Qt integration, Rust-backed clients where justified.
One executable per application; no resident background daemons here.
Build: CMake + Ninja. CI: GitHub Actions (`ci.yml`) — see root `ARCHITECTURE.md` §5.
