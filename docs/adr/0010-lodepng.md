# 10. Restore LodePNG for PNG encoding

## Context

ADR 0007 introduced libpng during the offline
reconstruction of the project.

The course selected LodePNG as its PNG encoding
library. Alternatives include retaining libpng or
fetching LodePNG during CMake configuration.

## Decision

Vendor LodePNG source files at revision
079d5f920f602d306fef17e3edeb5810d82c9e55.

Build LodePNG as a separate CMake target and use it
through the existing PngSaver implementation.

Retain libpng exclusively for independent decoding
and validation in automated tests.

Preserve the upstream copyright and licence notices.

## Status

Proposed.

## Consequences

The application can encode PNG images without
linking against libpng.

Vendoring provides reproducible dependency sources
without requiring a network connection during
compilation.

Library updates must be performed explicitly.
The repository contains additional third-party code.

This decision proposes superseding ADR 0007.
