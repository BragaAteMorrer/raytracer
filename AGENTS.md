# Project instructions
- Build: `make build`; render: `make run`; test: `make test`; clean: `make clean`.
- Read `docs/adr/` before changing architecture, build or testing.
- Never override an accepted ADR: propose a new one and ask for review. Never mark an ADR Accepted yourself.
- Private members use `_` prefix. Accessors have no `get` prefix. Prefer separate headers/implementations, concept folders and small tests.
- Keep changes small, document trade-offs and follow TDD when possible.
