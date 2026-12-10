# 13. TCP protocol framing

Status: Proposed.

Implement RFC 03's length-prefixed UTF-8 JSON with a persistent frame decoder. Use nonblocking POSIX TCP sockets with bounded poll waits, no worker address identity and no transport dependency other than Linux. Keep partial frames across timeouts, validate length before decoding, and reject malformed typed messages. Base64 carries raw bytes according to RFC 04's pending proposal. Limit each message to 64 MiB.

Alternatives: HTTP and newline-delimited JSON do not implement the common RFC. Boost.Asio would add an unnecessary dependency for this first implementation.

Controller/worker message state, recovery, and deadlines belong to the application layer, not the socket layer. AI-assisted; tests and review required.
