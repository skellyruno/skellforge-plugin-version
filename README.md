# SkellForge Plugin Version — development

The independent DAW-hosted plugin authoring environment. This is distinct from effect VST3s exported by SkellForge Studio.

- Authoring, graph compiler and visual contract authority: [skellforge](https://github.com/skellyruno/skellforge), active draft #38.
- Native effect execution and host contract authority: [skellnative](https://github.com/skellyruno/skellnative), active draft #11.
- Integrated DAW: [skell-studio](https://github.com/skellyruno/skell-studio).
- Native SKL format: use the existing qualified SKL backend, not an alternate format invented here.

The independent plugin repository owns the host-facing shell, editor lifecycle, prepared graph handoff, export coordination and host-specific tests. It must not fork or duplicate production DSP. Follow [ecosystem development instructions](https://github.com/skellyruno/SkellWorld/blob/main/AGENTS.md). Respect repository-specific rules.

## Status

Development only. The new builder itself has not yet been built as a VST3 or tested in a DAW. No production release. Graph preparation and compilation belong off the real-time callback. Preserve host parameter IDs, state, latency and existing approved DSP; negotiate structural changes safely. Start with tested single-publisher prepared-graph publication and retirement, then add the pinned native runtime, real SDK target, and actual host editor/processing qualification. All export targets require independent validation.

User design references are privately archived in Library; do not distribute or embed them. Use real running controls and actual screenshots.
