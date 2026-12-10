# M3 RFC integration status

This branch is an AI-assisted working implementation, not a claim of final RFC conformance.

## Source decisions

- RFC main at 851fe76e52debc59d886a447254e3f7c27b11a43: merged scene format and TCP framing; 02's sky and byte truncation.
- RFC 02 PR #14 (94ecc6e) and #15 (f51cb62): additive reflection and directional/ambient lighting; secondary rays start at the hit point and skip t <= 1e-4; PR #26 proposes one ray through each global pixel centre.
- RFC 04 PR #10 (6ce402b): scene object plus base64 model files, pull model, task/result/idle/done.
- RFC 05 PR #21 (71232d90): silence and reassignment timing; full heartbeat and late-result state machine pending.
- RFC 06 PR #18 (b44cf6a2): proposed report schema.
- RFC 07 PR #22 (a85d2ec): exact flat scene and non-exact comparison metrics; limits remain unmeasured.

## Implemented

Client scene validation and in-memory model assets, client-specific material strategy, byte truncation, global tiles, TCP framing, persistent worker, scheduler and controller, disconnect/timeout requeue, worker identity, report and PNG. Existing local renderer and tests are preserved.

## Still to validate

- PR #1's scene import, OBJ, BVH, directional lighting, reflection, tile rendering and CLI are superseded by this branch; preserve regression coverage, not the obsolete implementation.
- Final RFC 02 primary rays, normal policy and secondary-ray offset; compare the actual Set 1 and client evaluation scene.
- Final RFC 04 scene representation (object vs raw bytes), retry semantics and task error handling.
- Final RFC 05 heartbeat messages; timed-out connections are currently closed, so late results from them cannot be accepted. Duplicate results on a live connection are ignored.
- RFC 06 final schema and failure semantics (best-effort report survives PNG failure, stdout fallback on report failure; final status semantics remain subject to the RFC); RFC 07 shared comparison thresholds and conformance suite.
- Actual gateway crash/freeze/cut and early worker were verified by CI 48511556491. Independent C++ peers from other groups remain to test.
- Offline container build and ordinary-user execution were verified by CI 48511556491. No m3 tag until final validation.
- Personal written RFC contributions still require the student's own review and publication.

## Verified baseline before threshold correction

CI 48511556491 passed all six CTest suites and gateway cases. Set 1: 50 pixels differ out of 2,073,600, one beyond channel tolerance 1; worst cell 0.098%. This is a measurement at commit 358e240, not a verdict on later changes or official RFC acceptance.

## Commands

After make build:

    make controller SCENE=/path/to/set.json PORT=24600
    make worker CONTROLLER=127.0.0.1:24600 GROUP=raytracer LOGIN=alice

    ./build/rfc_render /path/to/set.json result.png
    ./build/rfc_compare /path/to/set.png result.png

The local comparator reports metrics; only the class's finalized RFC 07 tool can give an official non-exact verdict.
