# Mesh app roadmap (Meshtastic-compatible mode)

Status: **stages 0 to 2 work on the air with a second node (2026-12-30; in `dev` since 2026-12-31): texts and names both ways,
repeats, confirmation.** Since then a person can also keep the watch listening while the app is closed. That works in the tests
and in the simulator; what is still open is in "To check on the watch". Decisions below were agreed on 2026-11-28.

A new "Mesh" app on the T-Watch Ultra that interoperates with Meshtastic nodes over
LoRa. It is separate from LoRa Hub (raw point-to-point packets) and LoRaWAN (sensor
uplinks through a gateway); neither of those can talk to Meshtastic.

## Decisions

| Question | Decision |
|---|---|
| Source of protocol constants | The official docs first. Where they are silent, the Meshtastic firmware and protobuf repositories (GPLv3) are read **for values and formats only**. No code or `.proto` files are copied; everything here is written fresh so the repo stays MIT. |
| When the mesh runs | At first only while the Mesh app is open. Since 2026-12-30 also while it is closed, when a person switches "Keep listening" on. |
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

Stages 3 to 5 are planned step by step in [next-step-mesh-phone-pairing.md](next-step-mesh-phone-pairing.md).

## What is there

| Where | What |
|---|---|
| `services/lora_radio/` | The radio for whoever exchanges packets of bytes. It is polled, does not wait for the air, and gives the radio back as LoRa Hub and LoRaWAN expect it. LoRa Hub does not use it yet |
| `services/mesh/` | The node. The protocol is plain C++; AES is written here too (`aes.cpp`), so the watch, the simulator and the tests give the same. `Transmitter` listens before it talks and stays below the duty cycle, `MeshSession` is what is heard and sent, `History` is kept. `SharedNode` has the one session, for the app and while that is closed, `NewTextNotice` tells a person who does not look |
| `apps/mesh/` | On the first page what the radio does, the ways to the channels, the nodes and the names, and the two switches. The list of channels says what was said last and how much is new; the page of a channel has the line to write on top and its messages below. Each message and node has a page of its own. The app shows the node of `SharedNode`, which it has as long as it is open |
| `wiring/mesh_wiring.cpp` | Connects `SharedNode` to the radio, the notifications and the sleep of the watch |
| `<flash>/config/mesh.json`, `mesh-history.txt` | The names, whether the watch is silent and whether it keeps listening; the last 40 messages, each with its channel and whether it is new, and 64 nodes. One that is damaged gets `.bad` behind its name; one that cannot be opened stays, and nothing is written then. Both are mirrored to the card like all of `config/`, readable for whoever has the card |

`node apps/mesh/tests/mesh_screen_test.mjs <simulator> <port>` lets another node, written in JavaScript with node's own AES,
talk to the app in the simulator, and `mesh_background_test.mjs` beside it to the watch without the app. `POST /api/_dev/lora` hands any packet to it.

## To check on the watch

Needs the second node, with the public channel, LongFast and EU_868.

1. A message of the phone app appears on the watch, and its node in the list under its name.
2. A message of the watch appears in the phone app, under the name of the watch. The watch says "Heard" when a node passed it on.
3. A new name of the watch arrives.
4. LoRa Hub works as before after Mesh was open, and Mesh after LoRa Hub.
5. The free internal RAM with the app open.
6. With "Keep listening" on: a message lights the display and shows itself while the app is closed (it did on 2026-12-30), also after the
   watch has slept for more than 10 minutes, and with a card in the slot and without one: the card has no power then, and shares its
   wires with the radio. Packets that are no message leave the display dark.
7. How long the battery lasts with and without "Keep listening". By the data sheet the radio takes about 5 mA while it listens; what the watch
   takes in all is not measured yet.

## Protocol reference

Read from the Meshtastic firmware 2.7.27 (`master`) and 2.8.4 (`develop`), its protobuf definitions and the documentation, for
values and formats only. A newer firmware may differ.

**On the air.** LongFast: 250 kHz, SF11, coding rate 4/5, preamble 16 symbols, sync word `0x2B`, explicit header, CRC, no
inverted IQ. EU_868: 869.4 to 869.65 MHz, 10 % of a rolling hour, at most 27 dBm (the SX1262 gives 22).

**Frequency.** The region is cut into slots as wide as the bandwidth. Slot = djb2 of the channel name (5381, times 33 plus each
byte, 32 bits) modulo the number of slots; the frequency is the middle of it. An empty name counts as the name of the preset,
"LongFast". That gives 869.525 MHz in EU_868, 433.875 in EU_433 and 906.875 in the US.

**Header.** 16 bytes, numbers with the lowest byte first: to (4), from (4), packet id (4), flags (1), channel hash (1), next hop
(1), relayed by (1). Flags: bits 0-2 hop limit, 3 wants an acknowledgement, 4 came over MQTT, 5-7 hop start. Who sends first sets
hop start and hop limit to 3, next hop to 0 and "relayed by" to the last byte of its own number (0 becomes 0xFF). To everybody
is `0xFFFFFFFF`, and then nobody acknowledges.

**Channel hash.** XOR of all bytes of the name and of the key: `0x08` for the public channel. Direct messages with public keys
carry 0.

**Encryption.** AES in counter mode over the `Data` message only. The first block: packet id (4, lowest byte first), 4 zeros,
from (4, lowest byte first), counter (4, highest byte first, from 0). The default key is `d4f1bb3a20290759f0bcffabcf4e6901`; a
key of one byte n is that one with n - 1 added to its last byte.

**Data** (protobuf; V varint, L bytes, F fixed 32): port 1 V, payload 2 L, wants a response 3 V, dest 4 F, source 5 F, request id
6 F, reply id 7 F, emoji 8 F, permissions 9 V (bit 0: may go to MQTT; bit 1: wants a response, again). Permissions are sent even
when 0. Ports: text 1, position 3, node info 4, routing 5, admin 6, telemetry 67, traceroute 70. A text has up to 200 bytes in
the phone app.

**User** (the payload of node info): id "!a1b2c3d4" 1 L, long name 2 L, short name 3 L, MAC 4 L, hardware 5 V, licensed 6 V, role
7 V, public key 8 L, cannot get direct messages 9 V. T-Watch Ultra is 114, T-Watch S3 51, T-LoRa-Pager 103. Role 1 is
CLIENT_MUTE: passes nothing on. Long names are cut to 24 bytes by current firmware, short ones have 4. Said when a node starts
and every 3 hours. One that wants a response gets one, but not when it was said in the last 10 minutes
(2.7.27) or 30 minutes (2.8.4), and the same node is answered once in 12 hours. This watch waits 10 minutes.

**Confirmation.** A packet to one node with the bit "wants an acknowledgement" is sent up to three times, about 8 seconds apart,
until a message of port 5 comes back: its payload is `Routing` with field 3 (V, the error) 0, written out (`18 00`), and the
request id is the number of the packet. The first copy that arrives is confirmed, and
one that its sender repeats within reach, that one with 0 hops; not what others pass on. The confirmation goes 2 hops further than the packet came, but not more than
the usual 3 unless the packet needed more.

**Position** (not used yet): latitude 1 F, longitude 2 F, altitude 3 V, time 4 F.

**Numbers.** A node number is the end of the MAC address; 0 to 9 are reserved. A packet id has a counter in its lowest 10 bits
and chance above, and is never 0.

**Before sending.** A random number of slots of 4.5 symbols + 7.6 ms (44 ms), out of 2^3 at first and up to 2^8 when the channel
was busy, then a look whether it is free.

### What is new

A message of another node is new until the page of its channel is in sight with it on a lit display. What comes in the dark, or
while a page, the keyboard, a notice or an alarm lies over that page, stays new until then. It is kept with the history, which is
written within a minute and when the app closes. Messages of ignored nodes do not count, and are not new either when they are
listened to again after the page was open. Closing the notice on the display does not count as reading.
In a file of an older version nothing is new, and everything is of the public channel. The other way round does not work: firmware
from before the channels shows two numbers in front of each text, such as "0 1 Hello", and they stay after the next update.

### What a person decides

- **Keep listening** (a switch on the first page, kept, off at first): the watch stays a node while the app is closed, with everything
  that means: it hears, answers and says its name as it does with the app open. A new message is shown on the display, which goes dark again by
  itself, and is in the list of the desktop. While one is shown the next ones wait, and come as "3 new messages". Nodes
  that are ignored give no notice, and neither does a message that comes while a person looks at the app.
- **Silent** (a switch on the first page, kept): the watch sends only what is written on it and what "Who is here?" asks. It neither says its name nor confirms
  or answers anything, and what it wanted to say by itself is dropped unless it is on air. A text still carries the number of
  the watch, so whoever hears it knows that there is a node. When the settings cannot be read, the watch is silent until a
  person switches that off.
- **Ignore** (a switch on the page of a node, kept with the history, 20 at most, always listed on the page of the nodes): what that node sends is not shown, not kept and
  not answered. What it wrote before is hidden until it is listened to again. Numbers are not protected on the public
  channel, so this keeps away a nuisance, not an attacker.
- **Who is here?** (a button on the page of the nodes, once a minute at most): sends the name of the watch to everybody and wants a
  response, also from a silent watch. A node answers the same asker once in 12 hours, and not when it said its name in the
  last 10 (2.7.27) or 30 minutes (2.8.4), so a node that stays quiet may still be there.
- Position and telemetry are never sent, whoever asks. If a position is ever sent, a person has to allow it for each node.

### Where the watch differs on purpose

- **Its number is not the one Meshtastic would give it** but a hash of the address. Nodes that once stored a public key for a
  number drop node info for it without that key, so a watch that ran Meshtastic before would stay unknown.
- **It has no public key, so current firmware sends it no direct message.** It says so in its node info. One from old firmware,
  hidden only with the key of the channel, is shown with "To you".
- **It passes nothing on**, and says that too (CLIENT_MUTE).

## Known limits of the first round

- Direct messages of recent firmware use public-key encryption and cannot be read. Messages of the channel are not affected.
- One list of 40 messages for all channels: when there is more than one, a busy one pushes out the others.
- The page of a channel lists the latest 20. When more were new, all of them count as read once it was open.
- Only the public channel, and only EU_868 with LongFast. **Whoever is nearby can read it: its key is published.**
- The watch does not pass on packets of other nodes (stage 3).
- LoRa Hub, LoRaWAN and the desktop's LoRa tool cannot use the radio while Mesh is open. Of "Keep listening" they take it at once, and
  nothing is heard until they give it back; the mesh goes on 2 seconds later. The desktop does so only when it has been gone
  for a minute.
- What still waits when the app closes is sent within 10 seconds or not at all, unless "Keep listening" is on. It is not sent when another app or
  the desktop takes the radio first.
- The watch asleep: only the T-Watch Ultra can keep its radio on. The T-Watch S3 and the T-LoRa-Pager hear nothing then. A short touch while the
  sleeping watch wakes for a packet and answers it, a second or two, may go unnoticed. In power off and deep sleep the radio is off.
- A radio that breaks is tried again every 10 minutes, also asleep. When the watch has no memory for the node, or cannot read who is
  ignored or whether it shall listen, it tries again after 10 minutes too, but only while it is awake: until then it
  hears nothing.
- With the watch asleep, its name is said late: with the next packet, or up to 10 minutes after it was due.
- The 10 % of an hour count only what this app sent since the watch started: not what LoRa Hub, LoRaWAN or the desktop sent in
  the same hour, nor anything from before a restart.
- Anybody can use the public key, so a stranger can pretend to be any node, or many. The watch asks for one missing name every 2
  minutes at most while the app stays open, the same node every 30 minutes. It confirms packets only while it has used less than
  a quarter of its hour, and says names only below half of it, so the rest is left for what a person types. Nodes without a name
  go first when its list is full; a stranger who invents names as well can still fill it.
- The card has a copy of the settings. If the watch was made silent while the card was out, and the copy in the watch is lost later, the
  older one of the card counts.
- On a T-LoRa-Pager nothing is heard while the display is dark, because the board sleeps then.
- Letters that the font of the watch does not have, such as emoji, are shown as boxes.

## Risks

- **Internal RAM.** About 29 KB is free with Wi-Fi up. The lists of the node (16 KB) are declared as large, so they go to PSRAM. Running only while the app is open keeps Mesh from competing with Wi-Fi setup and Bluetooth.
- **Stage 4.** The phone app expects the full device API (configuration, channels, node database, message queue), and Bluetooth plus mesh plus Wi-Fi together may not fit; Wi-Fi may have to be off while paired.
- **Protocol drift.** Meshtastic changes between firmware versions; the constants in this file should carry the firmware version they were checked against.
