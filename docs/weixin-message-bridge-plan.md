# Weixin Group Message Bridge Technical Route

## Goal

Use one authorized Weixin account that is a member of two configured chat rooms to relay new
messages in both directions. The first milestone is text-only and does not include UI work.

The bridge must not relay its own outgoing copies, must survive restarts without duplicating old
messages, and must only operate on an explicit room allowlist.

## Verified environment

- Windows x64
- Weixin `4.1.10.53`
- Main business module: `D:\Weixin\4.1.10.53\Weixin.dll`
- Current DLL SHA-256: `AB35CFBD7AA9514EC0530747CFC59CAE9DEB0DD46D953548D3CF01919C62A577`
- The active main process loads `Weixin.dll`; helper processes do not.
- The visible top-level window class is `Qt51514QWindowIcon`.
- Windows UI Automation sees the root window but exposes zero descendant controls.
- Current message storage uses encrypted `message_*.db` files with active WAL sidecars.
- Ksana already supports read-only process inspection, DPAPI-protected key caching, database/WAL
  snapshot decryption, group-message normalization, and stable `server_id`/`local_id` fields.

A static string scan of the current DLL also finds useful research anchors including
`sendmsg_forward`, `SendMsgFailed`, `onMsgNew`, `g.AddMsg`, `message_local_id`, and
`message_svr_id`. These are anchors for xref analysis, not yet validated function entry points.

The receive probe also showed that the stored outgoing flag is not sufficient on its own for every
row. The public account's exact `wxid` must be configured and compared with the normalized sender
field as a second outgoing/loop check.

## Route comparison

| Route | Receive | Send | Version cost | Operational reliability | Decision |
|---|---:|---:|---:|---:|---|
| Database/WAL polling | Good, small delay | No | Low | High for persisted messages | Primary receive path |
| Windows UI Automation | No | Not available: control tree is empty | Medium | Low | Reject |
| Keyboard/mouse/clipboard automation | No | Text only | Medium | Low; focus and layout races | Debug fallback only |
| Reimplement network protocol | Possible | Possible | Very high | Low; session/auth coupling | Reject |
| In-process message/send adapter | Excellent | Excellent | High per Weixin version | High after validation | Primary send path; optional receive optimization |

## Selected architecture

```text
encrypted message DB + WAL
          |
          v
ksana-bridge (out of process)
  - watches only configured message shards with ReadDirectoryChangesW
  - debounces DB/WAL bursts and performs a delayed reconciliation scan
  - retains file-stamp polling as a missed-event fallback
  - snapshots and decrypts with the existing DPAPI key cache
  - normalizes messages with ksana::core::chat_message
  - filters rooms, outgoing messages, types, and duplicates
  - persists delivery state in its own SQLite database
          |
          | local named pipe, current-user ACL
          v
ksana-weixin-adapter.dll (thin, version-specific)
  - validates the exact Weixin.dll fingerprint
  - resolves and validates the internal text-send path
  - accepts only allowlisted room IDs and bounded UTF-8 text
  - marshals calls onto the required Weixin thread/context
  - returns accepted/failed status to ksana-bridge
```

The production receive path starts with event-driven database/WAL monitoring plus periodic polling
reconciliation. Since sending already requires one small in-process adapter, a receive hook can be
added later only if measurements show that this path is insufficient. This keeps the initial hook
surface to one operation.

The receive trigger is now event-first rather than timer-first. Each unique message database
directory has one asynchronous `ReadDirectoryChangesW` registration. Notifications for the exact
configured `.db`, `.db-wal`, and `.db-shm` names are mapped back to source indices; unrelated files
are ignored. Bursts are coalesced for 350 ms, followed by an immediate snapshot/decrypt/scan and a
forced reconciliation scan 500 ms later. The existing `poll_ms` file-stamp check remains active as
a fallback if a directory cannot be watched or Windows drops a notification.

This design was independently implemented after comparing WeFlow's event-driven receive model. It
does not load or redistribute WeFlow's binary-only `wcdb_api.dll`, and persistent Ksana delivery
state remains the source of truth for deduplication and restart recovery.

## Why the adapter is separate from Ksana core

Ksana core currently has a deliberate read-only boundary: no injection, no memory writes, and no
Weixin API hooks. The bridge adapter has different crash, compatibility, and account-risk
characteristics. It should therefore be built as an opt-in experimental target and never loaded by
the normal library, examples, tests, or UI.

The adapter must fail closed when the DLL hash/version or runtime validation does not match. It must
not contain anti-detection, security-product bypass, persistence, or hidden network behavior.

## Message identity and loop prevention

Use this identity order:

1. `server_id` when non-zero.
2. Otherwise `(source_database, source_table, local_id, create_time)`.

Only messages satisfying all conditions enter the relay queue:

- `conversation` is exactly room A or room B.
- `is_group == true`.
- `is_outgoing == false`.
- Message identity has not reached the terminal `delivered` state.
- Message type is enabled; milestone one enables `text` only.

Copies sent by the public account are stored as outgoing messages and are ignored. Persistent
delivery state is still required because WAL changes and process restarts can cause the same source
row to be observed more than once.

## Prototype stages

### Stage 0: receive probe

`watch_live_messages` is an example target that watches one encrypted message database, validates a
DPAPI key cache entry, snapshots the database and WAL, decrypts it, and emits newly observed group
messages as JSON lines.

Example:

```powershell
.\build_ui\examples\Debug\watch_live_messages.exe `
  "$env:USERPROFILE\Documents\xwechat_files\<account>\db_storage\message\message_1.db" `
  "$env:USERPROFILE\Documents\ksana-output\ksana_key_cache.txt" `
  ".\build_ui\bridge-probe" `
  --self-username "<public-account-wxid>" `
  --include-content
```

Acceptance criteria:

- Detect 100 sequential text messages without loss.
- No duplicates after restarting the probe.
- p95 detection latency below two seconds on the active shard.
- Snapshot/decrypt failure retries without touching the source files.

### Stage 1: send-path research

For the exact `Weixin.dll` fingerprint:

1. Map the static anchors and their xrefs.
2. Observe one user-authorized manual text send in a test account/group.
3. Identify the request object, destination room field, content field, completion callback, and
   required thread/context.
4. Validate the candidate call without installing a permanent hook.
5. Record a version profile containing the fingerprint, patterns/RVAs, structure assumptions, and
   runtime invariants.

Do not start with image/file messages. Text send must be stable under repeated low-rate tests before
adding another message type.

Current static anchors for the verified `4.1.10.53` DLL are:

| Anchor | RVA | Interpretation |
|---|---:|---|
| `SendMsgFailed` | `0x83e444a` | failure/status string |
| `SendTextMessage` | `0x885a5cc` | send-stage string, not a validated function |
| `StartSendMessageSyncStage` | `0x85e1a56` | synchronization-stage string |
| `GetAddSendMessageToDb` | `0x85e1a70` | database-stage string |
| `CoPrepareShowMessage` | `0x85e1a86` | presentation-stage string |
| `SendMsgRequestNew` | `0x8899cc1` | request type/name string |
| `SendMsgResponseNew` | `0x8899de1` | response type/name string |
| `onMsgNew` | `0x8d94995` | receive callback/name string |

The strings have no validated direct code xrefs and must not be called as functions. The known
`sendmsg_forward` construction near RVA `0x20e6250` belongs to forwarding telemetry/controller
logic and is not the general text-send entry point.

`probe_weixin_message_send` is the dedicated dynamic research target. Its default breakpoints are
the two already verified message-database page-write call sites (`0x5034f1e` and `0x5034fcc`). A
manual test send is used to capture the responsible thread, unwind the Weixin-relative call stack,
and inspect register/stack objects for a harmless unique room/text marker. It does not patch process
memory and does not invoke any candidate function.

Build and run it from an elevated terminal if Windows denies debugger attachment:

```powershell
cmake -S . -B build_ui -DKSANA_BUILD_WEIXIN_BRIDGE=ON
cmake --build build_ui --config Debug --target probe_weixin_message_send
.\build_ui\examples\Debug\probe_weixin_message_send.exe --verify-only

.\build_ui\examples\Debug\probe_weixin_message_send.exe `
  --expect-room "<test-room-id>@chatroom" `
  --expect-text "KSANA-PROBE-20260714-01" `
  --arm-delay 5 `
  --timeout 45 `
  --max-hits 16
```

During the countdown, prepare the dedicated test chat. Send the exact marker once only after the
probe prints `armed`. A custom narrowing pass accepts up to four executable RVAs:

```powershell
.\build_ui\examples\Debug\probe_weixin_message_send.exe `
  --break 0x<RVA>:candidate-a `
  --break 0x<RVA>:candidate-b `
  --expect-room "<test-room-id>@chatroom" `
  --expect-text "KSANA-PROBE-20260714-02"
```

For each candidate, require all of the following before adding it to a version profile:

1. It appears only on the manual send path or has a clearly understood broader role.
2. The same thread/context and call ordering repeat across at least ten low-rate sends.
3. Room and text ownership/lifetime are understood, including empty and non-ASCII text.
4. Success and failure completion paths are observable without guessing a return convention.
5. No address is called by the adapter while any invariant remains unresolved.

### Stage 2: bridge daemon

Add an out-of-process executable with:

- two-room allowlist configuration;
- durable queue and delivery state;
- rate limiting and exponential retry;
- pause/kill switch;
- structured audit logs without raw content by default;
- adapter health/version reporting.

### Stage 3: optional receive hook

Only add an `onMsgNew`/message-dispatch hook if Stage 0 measurements show a real need. The database
watcher remains the fallback and reconciliation path even after a receive hook exists.

## Current decision

The mature route is hybrid: **database/WAL polling for receipt and a minimal, fingerprinted
in-process adapter for sending**, coordinated by an out-of-process bridge daemon. UI automation and
protocol reimplementation are not suitable foundations for this Weixin version.
