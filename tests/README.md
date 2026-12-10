# Tests

    make test              build and run everything
    make test TESTS=net    just tests/test_net.c

Each `tests/test_*.c` is its own program, linked against the **real** objects
in `build-$(CPU)/`, so a test exercises shipped code rather than a copy.

## Why this works at all

q2admin gets everything from the engine and the wrapped mod through plain
globals, so a test supplies its own:

| global | what it is | how to fake it |
|---|---|---|
| `gi` | the engine's function table | a struct of function pointers - assign the fields you need |
| `proxyinfo` | per-client state | point it at your own array |
| `maxclients` | `cvar_t *` | point it at your own `cvar_t` |
| `ltime` | server clock, seconds | set it |
| `ge.edicts` | the entity array | a fake array, so `getEnt()` works |

`tests/stub_engine.c` does all of that. Call `stub_engine_init()` first.
`ge_mod` stays NULL, so nothing can forward to a real game mod.

## Mocking a client

A client is a few fields in a `proxyinfo` slot. No engine, no network, no map:

```c
stub_add_client(1, "bob", "q2pro r1892", PROTOCOL_R1Q2);
checkProtocolDowngrade(1);
CHECK(stub_signals_for(1) & SIGNAL_PROTOCOL_DOWNGRADE);
```

`tests/test_protocol.c` is the worked example. Copy it.

## What is cheap and what is not

- **Cheap:** anything not touching `gi` - `g_net.c`, `g_regex.c`, `g_json.c`,
  most of `g_util.c`.
- **Cheap, needs the stub:** code reading or writing `proxyinfo` or taking an
  `edict_t *`, like `g_protocol.c`, `convertToLogLine()` and
  `banMatchReason()`.
- **More work:** the rest of `g_log.c` (the config parser and the file
  writing) needs real files; `g_signal.c` needs `logEvent()`,
  `getClientFromArg()` and a fuller `gi`, and its `raiseSignal()` and
  `signalScore()` would clash with the stubs here - swap them out if you link
  it.
- **Cloud Admin:** `test_cloud.c` drives the real send and receive code over
  a socket pair, with the test playing the backend. It links `g_cloud.o` and
  `g_crypto.o` through its own rule in the Makefile, so other tests don't
  have to. The connecting and handshake code still needs a real backend.
- **The aim detectors:** `test_aimbot.c` calls `checkForAimbot()` with
  hand-built `usercmd_t`s, which is all that detector reads. It links
  `g_client.o` through its own Makefile rule; the globals and the few
  functions the rest of that file calls out to are stubbed in
  `stub_engine.c`. `checkForSnapFire()` and `checkForTracking()` are harder,
  since they need `gi.trace()` to return plausible hits against fake
  geometry.
- **Not worth faking:** `ClientThink()` and anything calling `ge_mod->*`.
  Those need a live engine and a real mod; test them on a server. Calling
  the per-usercmd checks directly, as `test_aimbot.c` does, avoids this.

## Gotcha

Include `g_local.h` and use the real `proxyinfo_t`. Do not declare a smaller
version of the struct in a test - the field offsets then disagree with the
compiled code under test, which reads the wrong members and passes or fails
for the wrong reason. This happened while writing `test_protocol.c`.
