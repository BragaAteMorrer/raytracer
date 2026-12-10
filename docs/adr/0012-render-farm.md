# 12. Render on a farm: one controller, many workers, a line protocol over TCP

## Context

For M3 the client runs each group's controller in turn on its farm. Every
worker in the room serves every render: it is started once and left running.
The client's gateway sits between workers and the controller and breaks some
workers on purpose during each render. Whatever the controller saves is kept.

Until now the ray tracer rendered one image in one process (ADR 0008 and the
render strategies in `src/render/`).

The client's wire protocol was not available when this was written. Every
group's worker must work with every group's controller, so the protocol below
is a placeholder that must be replaced by the client's if it differs.

## Decision

Two new programs, built from the same core library:

- `raytracer_controller` listens on a TCP port (the gateway forwards workers
  to it), cuts the image into square tiles, gives each connected worker one
  tile at a time, checks every result and writes `image.png` and `image.jpg`.
- `raytracer_worker HOST PORT` connects to the gateway, renders the tiles it is
  given and sends the pixels back. When the connection ends or breaks it
  reconnects after a pause, forever.

The protocol, in `src/distributed/protocol.*` and nowhere else:

| Direction | Message |
|---|---|
| worker → controller | `HELLO rt1 <name>\n` |
| controller → worker | `JOB <id> <scene> <imageWidth> <imageHeight> <x> <y> <width> <height>\n` |
| worker → controller | `RESULT <id> <width> <height> <fnv1a-32 hex>\n` then `width*height*3` bytes of 8-bit RGB, row by row |
| worker → controller | `FAIL <id> <reason>\n` |

A scene is named, not sent: the worker must know how to build it (`demo`).

The code follows SOLID so that everything but the sockets is tested without
a network:

- **Single responsibility.** One class per concern: `messages.h` (data),
  `protocol.*` (lines on the wire), `MessageReader` (framing), `pixel_codec.*`,
  `checksum.*`, `tile_result.*`, `TileScheduler` (who renders what),
  `TileCanvas` (putting tiles together), `ControllerSession` (reacting to
  workers), `Controller` (the loop: deadline, snapshots, stop), `Worker`.
- **Open/closed.** A new scene is a new `JobRenderer`; a new transport is a new
  `PeerServer`/`PeerLink` or `Connector`/`Connection`; none of the logic changes.
- **Liskov substitution.** Fakes and TCP classes honour the same documented
  contracts (for example `receive` returns 0 only when the peer closed).
- **Interface segregation.** The session sees only `PeerLink` (send,
  disconnect); the loop sees only `PeerServer` (pump, closeAll); the worker sees
  only `Connection`. `TcpPeerServer` implements both server-side interfaces.
- **Dependency inversion.** `ControllerSession`, `Controller` and `Worker` depend
  on those interfaces and on an injected clock; only `src/net/` and the two
  `main` functions know about POSIX sockets.

Failures are handled in `TileScheduler`, which has no I/O and reads no clock:

- a worker that disconnects gives its tile back;
- a tile not returned within the job timeout is given to another worker and
  the slow worker is dropped;
- a result with a wrong id, size or checksum is rejected and its worker is
  dropped;
- when no tile is left to start, idle workers get a copy of a tile still in
  flight, so one slow worker cannot hold up the end of the render; the first
  valid copy wins;
- after an overall deadline the controller saves what it has.

The controller is single-threaded around `poll()`. Workers render each tile
on all hardware threads.

## Status

Proposed.

## Consequences

- If the client's protocol differs, only `protocol.*` and the scene naming have
  to change; the scheduler, tile rendering and programs stay.
- Pixels travel as 8-bit RGB, quantised exactly as the PNG saver does, so the
  saved PNG is identical to a local render. High dynamic range is lost on the
  wire, which the savers would clamp anyway.
- Naming scenes keeps messages small but means a worker built by another group
  cannot render our `demo` scene unless the client's protocol sends scenes.
- Only `src/net/` uses POSIX sockets; it builds in the dev container (Linux).
  The rest, and its tests, also build on Windows.
- More small classes and interfaces than a single controller file would need.
- `make build` stays a Debug build (ADR 0004); a Release worker would render
  much faster and is worth a follow-up ADR.

This decision extends ADR 0008 and does not replace any accepted ADR.
