# 8. Separate shape geometry from rendering

## Context
The client may add new shapes.

## Decision
Use a Shape interface and nearest-hit Scene. Store a Material value with each hit.

## Status
Proposed — student review required.

## Consequences
Concrete dispatch would require renderer edits. The present Material value is less extensible than a shader interface.
