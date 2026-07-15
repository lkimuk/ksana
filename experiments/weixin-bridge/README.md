# Experimental Weixin Bridge

This opt-in module keeps injection and send-path research outside the normal Ksana library and UI.
It currently provides:

- event-driven encrypted message DB/WAL monitoring through `ReadDirectoryChangesW`;
- configurable notification debounce and delayed reconciliation scans, with file-stamp polling as a
  fallback;
- strict two-room text routing and self-message filtering;
- a DPAPI-protected durable SQLite delivery queue;
- a length-prefixed local named-pipe protocol;
- a thin adapter DLL that verifies the exact `Weixin.dll` fingerprint and fails closed because the
  internal text-send call has not yet been validated.

Build:

```powershell
cmake -S . -B build_bridge -DKSANA_BUILD_WEIXIN_BRIDGE=ON -DKSANA_BUILD_UI=OFF
cmake --build build_bridge --config Release
```

Run the daemon in safe dry-run mode first:

```powershell
Copy-Item experiments\weixin-bridge\bridge.conf.example build_bridge\bridge.conf
.\build_bridge\experiments\weixin-bridge\Release\ksana-bridge.exe build_bridge\bridge.conf
```

`dry_run=true` records and completes routing jobs without sending anything to Weixin. Change it only
after the exact-version send adapter has been validated with a dedicated test account and groups.

Receive timing defaults are:

```ini
poll_ms=300
receive_debounce_ms=350
receive_rescan_ms=500
```

`poll_ms` is now the fallback reconciliation interval. Directory notifications trigger the normal
path; a 350 ms debounce coalesces WAL bursts and a forced scan 500 ms later catches late page
writes. Persistent message identities make both scans idempotent.

Send-path research is performed with the separate observation-only debugger probe. It validates the exact
DLL SHA-256, uses hardware execution breakpoints, and never calls an internal Weixin address:

```powershell
cmake --build build_ui --config Debug --target probe_weixin_message_send
.\build_ui\examples\Debug\probe_weixin_message_send.exe --verify-only
.\build_ui\examples\Debug\probe_weixin_message_send.exe `
  --expect-room "<test-room-id>@chatroom" `
  --expect-text "KSANA-PROBE-UNIQUE-TEXT" `
  --timeout 45 `
  --max-hits 16
```

Prepare the test chat during the countdown, wait for `armed`, then manually send exactly the marker
text once. Use only a dedicated account and test rooms. The adapter remains fail-closed until the
captured call chain and function contract are repeatable.
