# 12. Rendering foundation for distributed rendering

## Status

Proposed — student review required. The shared RFC is still a draft; these are local, replaceable policies, not claims of interoperability.

## Context and decision

Keep the M2 material strategies and point light API. Add a directional light (the direction is the direction sunlight travels), scene-level ambient/background/shadow settings, and bounded specular recursion. Keep the existing default settings for compatibility. Secondary rays use a signed normal offset of 1e-6 world units. Opaque objects including mirrors block shadow rays; point-light blockers must be before the light. Ambient uses a linear blend with direct light; when the reflection budget is exhausted the current local colour is returned. These choices must be reconciled with RFC part 02.

Tiles use top-left global coordinates and the original full-image camera grid. Their local pixels are lossless linear Colour values; no transport encoding or task ownership is specified here. This keeps local full-frame and tiled rendering on the same path. RFC parts 01, 02 and 04 govern final compatibility.

Alternatives: separate integrator strategies, a camera per tile (incorrect without adjusted projection), or embedding protocol state in the renderer. The latter couples independent concerns.

## Consequences

The renderer remains serial and the nearest-hit traversal is linear. Network transport, scene import, mesh acceleration and conformance fixtures are separate tasks. Review the shared RFC before locking numeric rules or protocol schemas.
