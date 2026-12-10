# M3 RFC integration status

This branch is an AI-assisted working implementation, not a claim of final RFC conformance.

## Source decisions

- RFC main at 851fe76e52debc59d886a447254e3f7c27b11a43: merged scene format and TCP framing; 02's sky and byte truncation.
- RFC 02 PR #14 (94ecc6e) and #15 (46401f4): additive reflection and directional/ambient lighting; exact secondary-ray epsilon still open.
- RFC 04 PR #10 (66c8ee1): scene object plus base64 model files, pull model, task/result/idle/done.
- RFC 05 PR #21 (71232d90): silence and reassignment timing; full heartbeat and late-result state machine pending.
- RFC 06 PR #18 (b44cf6a2): proposed report schema.
- RFC 07 PR #22 (a85d2ec): exact flat scene and non-exact comparison metrics; limits remain unmeasured.

## Implemented

Client scene validation and in-memory model assets, client-specific material strategy, byte truncation, global tiles, TCP framing, persistent worker, scheduler and controller, disconnect/timeout requeue, worker identity, report and PNG. Existing local renderer and tests are preserved.

## Still to validate

- Reconcile PR #1 by checking its two unique commits against this implementation; keep the latest main's BVH and existing tests.
- Final RFC 02 primary rays, normal policy and secondary-ray offset; compare the actual Set 1 and client evaluation scene.
- Final RFC 04 scene representation (object vs raw bytes), retry semantics and task error handling.
- Final RFC 05 heartbeat messages; timed-out connections are currently closed, so late results from them cannot be accepted. Duplicate results on a live connection are ignored.
- RFC 06 final schema and failure semantics (including I/O failure); RFC 07 shared comparison thresholds and conformance suite.
- Run the client's actual gateway crash/freeze/cut using the added integration script, and real controllers/workers of other groups.
- Validate the offline container build and ordinary-user execution; Make disables Catch2 downloads by default. No m3 tag until final validation.
- Personal written RFC contributions still require the student's own review and publication.

## Commands

After make build:

    make controller SCENE=/path/to/set.json PORT=24600
    make worker CONTROLLER=127.0.0.1:24600 GROUP=raytracer LOGIN=alice

    ./build/rfc_render /path/to/set.json result.png
    ./build/rfc_compare /path/to/set.png result.png

The local comparator reports metrics; only the class's finalized RFC 07 tool can give an official non-exact verdict.
