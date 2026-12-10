# 15. Offline build and integration validation

Status: Proposed.

The client's Dockerfile supplies all build dependencies. Make defaults to Release and disables Catch2 FetchContent unless explicitly requested via FETCH_CATCH2=ON. Controller and worker targets only start already-built binaries. The CI should build and test in the dev container as an ordinary user with no external network; loopback remains available for TCP tests.

Pin the client reference and gateway to a specific RFC commit during CI setup, not during the client's offline run. Run independent protocol peer tests plus the actual gateway's crash, freeze and cut tests. Record numeric comparison metrics for Set 1 without treating them as the final acceptance verdict, since the non-exact thresholds are still under discussion.

AI-assisted proposal. The final RFC and the class's actual conformance suite remain the authority.
