# 14. Controller, worker, scheduler and run report

Status: Proposed.

Use one controller and persistent TCP workers; workers pull a single rectangle at a time. Maintain an independent, locked scheduler; each assignment creates an attempt and failures return unfinished rectangles to the front of the queue. A session closes on disconnect or 15 seconds without a valid complete message; the controller accepts the next connection with a new ID. Tile dimensions are at most 64 by 64. Use the existing geometry and BVH, not remote pixel caches.

Use a blocking-per-session worker thread over nonblocking sockets, with the rendering work in a separate future so a worker can reject a concurrent task as busy. Controller writes raw RGB PNG and a draft report under runs/ with SHA-256 of original scene/model bytes. No IP addresses are used for worker identity.

The drafts of RFC 04 (PR #10), 05 (PR #21) and 06 (PR #18) inform these decisions, not a finalized protocol. The timeout implementation closes a lost connection and reassigns its task; it does not yet retain a timed-out socket to accept a late result. No heartbeat request/response format is invented before the class decides. Numeric conformance and real cross-group tests are still required.

AI-assisted implementation, to be reviewed by the group.
