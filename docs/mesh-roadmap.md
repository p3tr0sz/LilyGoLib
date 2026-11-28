# Mesh app roadmap (Meshtastic-compatible mode)

Status: **planned, nothing implemented.** Decisions below were agreed on 2026-11-28.

A new "Mesh" app on the T-Watch Ultra that interoperates with Meshtastic nodes over
LoRa. It is separate from LoRa Hub (raw point-to-point packets) and LoRaWAN (sensor
uplinks through a gateway); neither of those can talk to Meshtastic.

## Decisions

| Question | Decision |
|---|---|
| Source of protocol constants | The official docs first. Where they are silent, the Meshtastic firmware and protobuf repositories (GPLv3) are read **for values and formats only**. No code or `.proto` files are copied; everything here is written fresh so the repo stays MIT. |
| When the mesh runs | Only while the Mesh app is open. No background reception in the first round. |
| Default region | EU_868, LongFast preset, default public channel. Other regions and presets come later. |
| Web desktop | Watch only in the first round. A desktop Mesh tool is a later stage. |
| First round | Stages 0, 1 and 2. |
| Test setup | A second Meshtastic node plus the phone app is available for two-way checks. |

## Stages

| # | Stage | Result | Proof |
|---|---|---|---|
| 0 | Protocol reference and core | Verified constants written down; packet parser, AES-CTR, protobuf reader/writer as plain C++ | A packet captured from the real node decrypts and parses in a desktop test |
| 1 | Listen | Mesh app shows text messages and node names heard on the channel | A message sent from the phone app appears on the watch |
| 2 | Talk | Watch has a node identity, sends text, announces itself | A message from the watch appears in the phone app under the watch's name |
| 3 | Mesh citizen | Acknowledgements, direct messages, relaying, custom channels and keys, GPS position | Three-node test: the watch relays between two others |
| 4 | Phone pairing | The official Meshtastic app connects to the watch over Bluetooth | The app pairs and sends through the watch |
| 5 | Web desktop tool | Read and type mesh messages from the browser | Desktop and watch show the same conversation |

Stages 3 to 5 are not scheduled.

## Stage 0: protocol reference and core

**Confirmed from the official docs**

- Sync word `0x2B`; preamble 16 symbols below 1 GHz.
- LongFast: 250 kHz, SF11, coding rate 4/5.
- EU_868: 869.4 to 869.65 MHz, LongFast centre 869.525 MHz, 10% duty cycle over a rolling hour, max 27 dBm.
- Packet: 16-byte raw header, then up to 239 bytes of payload; 255 bytes total.
  - Header: destination (4, little-endian), sender (4), packet id (4), flags (1), channel hash (1), next-hop (1), relay node (1).
  - Flags: bits 0-2 hop limit, bit 3 want-ack, bit 4 via-MQTT, bits 5-7 hop start.
  - Channel hash: XOR of the channel name bytes with the XOR of the key bytes.
- Channel encryption: AES-CTR, 16- or 32-byte key. Nonce: packet id as 64 bits, sender node number, block counter.
- A one-byte key of `1` means the published default key; `2` to `255` add (value minus one) to its last byte.
- Broadcast address `0xFFFFFFFF`; default hop limit 3; node info announced every 3 hours.
- Listen-before-talk (channel activity detection, then a random back-off).

**Still to confirm (not in the docs)**

- The 16 bytes of the default channel key.
- Byte order of packet id and sender inside the nonce.
- The channel-name hash and the formula that turns it into a frequency slot.
- Protobuf field numbers and types for `Data`, `User`, `Position`, and the port numbers.
- How the node number is derived from the MAC address, and the `!xxxxxxxx` id format.
- CRC and explicit-header settings on air.
- Back-off slot time and contention-window sizes.
- Packet id generation rules.

**Work**

- Fill the list above and record it in this file.
- `mesh_proto.*`: header pack/unpack, channel hash, frequency slot, AES-CTR, a minimal protobuf varint reader and writer for the handful of messages needed. No LVGL or hardware includes, so it builds for the watch, the simulator and a desktop test.
- AES-CTR through mbedtls on the watch, with a host branch for the simulator (there is no AES-CTR helper in the firmware today).
- Desktop test with packets captured from the real node as fixed vectors.

## Stage 1: listen

**Radio layer**

- Add preamble length to the radio settings (fixed at 8 today; Meshtastic needs 16). On the LR1121 the setting must be re-applied after every reconfigure.
- Add a binary-safe receive path. The current one was written for LoRa Hub's text chat: it terminates the buffer as a string and drops anything within 200 ms of a send. Whether it reports the length correctly for binary payloads is unverified.

**App**

- `ui_mesh.cpp`, registered next to LoRa Hub in the RF category, with a single idempotent release helper called from both the back handler and the exit callback (the pattern used by the Sub-G and nRF24 tools).
- Screens: message list, node list (name, signal, last heard), built from the existing signal-row building block.
- Radio polled on a timer, as LoRa Hub does.

**Radio ownership**

- Add the Mesh app's name to the web desktop LoRa tool's list of apps that take the radio.
- Fix the existing name mismatch in that list while there: it checks for "LoRa" and "Walkie", but the watch reports "LoRa Hub" and "Walkie Talkie", so the desktop does not let go of the radio for those two. Not yet reproduced on the watch.

**Limits**

- The simulator has no LoRa radio at this level, so the app's screens can be exercised there but reception cannot. Stage 0's desktop test and the watch are the only checks.

## Stage 2: talk

- Node identity derived from the watch's MAC; long and short names editable on the watch and kept in `<flash>/config/mesh.json`.
- Send text using the full-screen keyboard.
- Node info broadcast on open and every 3 hours.
- Listen-before-talk and a rolling duty-cycle budget for EU_868, so the watch cannot exceed 10% airtime.
- Message history and node list kept across restarts.

## Known limits of the first round

- Direct messages from recent Meshtastic firmware use public-key encryption and will not be readable. Channel messages are unaffected.
- The watch does not relay other nodes' packets (stage 3).
- LoRa Hub, Walkie, LoRaWAN and the desktop LoRa tool cannot use the radio while Mesh is open.
- No reception while the app is closed.

## Risks

- **Internal RAM.** About 29 KB is free with Wi-Fi up. Running only while the app is open keeps Mesh from competing with Wi-Fi setup and Bluetooth.
- **Stage 4.** The phone app expects the full device API (configuration, channels, node database, message queue), and Bluetooth plus mesh plus Wi-Fi together may not fit; Wi-Fi may have to be off while paired.
- **Protocol drift.** Meshtastic changes between firmware versions; the constants in this file should carry the firmware version they were checked against.
