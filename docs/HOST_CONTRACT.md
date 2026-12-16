# Independent builder host — prepared graph ownership

Foundation source, not an exported VST3. Single control publisher/reclaimer; single serialized callback; prepare off audio thread. Lock-free pointer handoff only at block boundary. Retirement capacity one; full slot postpones swap. No callback destruction. Requires stopped/quiescent host for destruction, contract or latency renegotiation. The 64-bit contract token is an internal comparison placeholder, not a cryptographic state identity; future host must bind it to full validated graph fingerprint and verified latency. No claim of glitch-free audible swap (requires state/tail handling or crossfade), same-handle multi-callback safety or host automation integration.

Local C++17 tests: GCC and Clang ASan/UBSan each passed 20,000 revision handoffs across separate control and callback threads; 20,003 graph constructions and corresponding destructions; zero observed audio-thread destructions. CMake/CTest 1/1 passed. Synthetic graph fixture checks publication/ownership, not actual plugin DSP or allocation/deadline guarantees. Exact source blobs verified before commit. Linux/Windows CI added.

Next: integrate existing Native prepared runtime through its reviewed public ABI, pin exact sources and dependencies, build actual VST3 processor/controller/editor target, validate host parameter/state/latency constraints, expose the shared Forge authoring UI, test sustained Windows DAW sessions. Source project, VST3 and native SKL are separate export targets. Do not invent or relabel format support.

Authoring companion: Forge #38 65c530858fc7a8c7159bb94a3393c4f7df899dd6 (working creation wizard and actual logical circuit inspector). No private references or audio in this repository.
