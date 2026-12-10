# Draft contribution for RFC 02 — review before posting

The student should personally read, verify and edit the argument before posting it. This text is AI-assisted and is not a published contribution or an experimental measurement.

Target: [issue #23](https://github.com/glassworks/raytracer-rfc/issues/23).

Technical proposal for discussion (AI-assisted comparison of BragaAteMorrer/raytracer's source and the client examples; not a measured rendering result).

The earlier local renderer uses `(1-r)*local + r*tint*reflected` in reflective_material.cpp. That differs from the additive formula proposed in #14/#15. For the lit floor in Set 1, the stated inputs give `0.5*(0.1+1.5/sqrt(3.89)) + 0.3*background`, or RGB (144,157,174) after truncation. The weighted alternative gives approximately (111,124,141). With a blocker the direct contribution should be zero but ambient and reflection remain; a polished opaque object should still block the sun. At zero remaining bounces, keep local colour, not black or sky.

For pixel consistency I propose explicitly specifying `N = dot(N,D)>0 ? -N : N` for two-sided triangle shading, and agreeing on one secondary-ray origin and epsilon before merging. A conformance case should reverse OBJ winding and keep the same rendered colour; a second should put an opaque reflective blocker between a floor point and the sun. A third should compare reflection counts 0 and 1. This distinguishes geometric visibility, self-intersection bias and colour blending, rather than accepting a visually similar image. Which epsilon convention was agreed at the meeting?
