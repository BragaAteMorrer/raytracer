# RFC review notes (drafts, not submitted)

AI-assisted notes for the student's own review and publication. They concern open proposals, not the final standard. The GitHub integration was denied write access (403) on the shared RFC repository.

## PR #10: Scene serialization / readiness

Part 01 rejects duplicate keys and unknown fields. If the scene is reserialized as a parsed object, validate the original file at the controller before serialization, including duplicate keys. Consider whether sending the original UTF-8 bytes would simplify reproducible hashes and exact parsing; it costs base64 overhead. Define the relationship between repeated ready and outstanding assignments: if the first task response is delayed, the repeated ready must not create another assignment.

## PR #21: Silence timer

A complete, valid message must refresh the timer; a length prefix without its body must not. A practical test is ready at t=0, prefix at t=11, and no remaining payload: declare the worker lost around t=15, requeue the same tile ID. Clarify whether the controller closes the timed-out socket, or retains it to accept the first valid late result. Clarify whether a heartbeat during rendering is required, and what is done if the replacement worker is unavailable.

## PR #18: Report

A controller has no synchronized worker clock. Use one controller monotonic timeline and the original scene/OBJ bytes for hashes. Please specify how a controller reports an I/O failure when every tile is kept but writing PNG fails, and align the whitespace restrictions on group/login with RFC 03. Clarify whether sent_ms refers to the first byte or completion of sending a full task frame.

## PR #22: Acceptance

Keep the flat exact test to distinguish truncation from rounding. A separate hand-computed lit floor and shadow pixel (144,157,174 and 47,60,77) can distinguish additive reflection from a weighted blend. Use independent renderers to measure the thresholds rather than choosing an arbitrary P/Q that makes one implementation pass.

See the implemented regression tests on PR #3 of the group repository for the cases to review and reproduce personally.
