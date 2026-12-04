# 11. Introduce polymorphic material strategies

## Context

The initial reconstruction used a concrete Lambert
material and directional lighting.

The course requires interchangeable shading strategies
and a point light containing a position and colour.

Alternatives include concrete materials, conditional
shader dispatch and polymorphic strategies.

## Decision

Introduce an abstract Material interface with FlatShader
and LambertShader implementations.

Store immutable materials using shared_ptr<const Material>.

Introduce a Light class and pass intersection information
and the light to the selected shading strategy.

## Status

Proposed.

## Consequences

New shading algorithms can be introduced independently
of geometry and scene traversal.

Shared ownership introduces reference-counting overhead
and requires validation of material pointers.

Point lighting requires calculating a light direction
for each intersection.

This decision proposes extending ADR 0008.
