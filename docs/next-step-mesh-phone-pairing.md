# Next steps for Mesh: the phone app, direct messages, own channels

Status: **step 0 (2026-12-31), step 1 (2027-01-01) and step 2 (2027-01-02) are built, the rest is a plan.** Step 2 was tried with a test client and, on 2027-01-02, with the real iPhone app. Step 3 has begun. What exists is in [mesh-roadmap.md](mesh-roadmap.md); the numbers of the
steps below replace its stages 3 to 5.

The goal: the official Meshtastic app on an iPhone connects to the watch, shows its messages and nodes, and sends through it.

## Order

| # | Step | Result | Proof |
|---|---|---|---|
| 0 | A short main page, with "Channels" | Messages move from the main page to the page of their channel | With 40 messages every choice of the main page is within reach as with none |
| 1 | One node for everybody, and tidy code | The app, the background and later the phone use the same `MeshSession`, which is cut into parts | What waits to be sent is still sent after the app closes; all tests of today pass |
| 2 | The phone protocol, over TCP, in the simulator | The iPhone app connects to the simulator on the Mac | It shows the nodes and messages of the simulator, and a text typed on the phone goes out |
| 3 | Bluetooth on the watch | The iPhone app pairs with the watch by a PIN | A text goes phone → watch → second node, and back |
| 4 | Phone link in daily use | It comes back by itself after sleep, and a person sees and ends it | A day with it switched on |
| 5 | Write directly to another node | A person picks a node on the watch and writes to it alone, private with public keys, both ways. Needs no phone | The second node shows the message as a private one and answers; a third node cannot read it |
| 6 | Own channels | A private channel, taken over from the phone app | Two nodes talk on it, a third without the key sees nothing |
| 7 | Passing on | The watch repeats packets of others, if a person wants that | Three nodes, the outer two out of reach of each other |
| 8 | Position | Sent only to who was allowed it | The phone app shows the watch on its map, for that node only |
| 9 | Desktop tool | Messages in the browser | Desktop and watch show the same conversation |

Step 0 is about the screen only and needs none of the others, so it comes first. Steps 1 to 4 are the pairing and belong together. 5 and 6 are independent of each other, but both are of more use with a phone.
7 to 9 can wait.

Why TCP comes first: the iPhone app also connects to a typed address (`host:port`). So the whole protocol can be tried against the
simulator, with a debugger and without flashing, and Bluetooth is then only another way to carry the same messages.

## What the phone app expects

Read on 2026-12-30 from the Client API documentation, the firmware (`master`) and the iPhone app (`main`), for values and behaviour
only. Both are GPLv3: no code or `.proto` file is copied. "Inferred" means that nobody has tried it yet.

**Messages.** The phone writes `ToRadio`, the node answers with `FromRadio`, both protobuf and at most 512 bytes.

- `ToRadio`: packet 1, want_config_id 3 V, disconnect 4 V, heartbeat 7.
- `FromRadio`: id 1 V, packet 2, my_info 3, node_info 4, config 5, config_complete_id 7 V, moduleConfig 9, channel 10, queueStatus 11,
  metadata 13.
- `MyNodeInfo`: number 1 V, device id 12 L, count of nodes 15 V. `NodeInfo`: number 1 V, user 2, SNR 4 (float), last heard 5 F, hops away
  9 V, favourite 10 V, ignored 11 V. `DeviceMetadata`: firmware version 1 L, has Bluetooth 5 V, role 7 V, hardware 9 V, has public keys 11 V.
- `MeshPacket`: from 1 F, to 2 F, channel 3 V, decoded 4, id 6 F, time 7 F, SNR 8 (float), hop limit 9 V, wants acknowledgement 10 V, RSSI
  12 V, hop start 15 V, public key 16 L, encrypted with a key 17 V.
- `QueueStatus`: result 1 V, free 2 V, size 3 V, packet id 4 V. `Channel`: index 1 V, settings 2 (key 2 L, name 3 L), role 3 V (1 is primary).

**Order of a connection.**

1. The phone sends a heartbeat, then `want_config_id` 69420: "settings only". It waits 30 seconds.
2. The node answers in this order: my_info, its own node_info, metadata, each channel, the ten kinds of `config`, the kinds of
   `moduleConfig`, then `config_complete_id` with the same number. The firmware also sends a UI configuration and a list of files;
   whether the app misses them is not known.
3. The phone sends another heartbeat and `want_config_id` 69421: "nodes only". It waits 10 seconds for a beginning and 120 for
   the end. The node sends its own node_info, the other ones, and `config_complete_id`.
4. The phone checks the firmware version of the metadata. Below **2.5.14** it covers itself with a request to update; a version
   without a dot ends the connection.
5. The phone sets the clock (admin message, `set_time_only`, 43) and calls itself connected. Without an answer it goes on.
   When the time zone in the device settings is empty it writes that too.

Any other number in `want_config_id` means everything at once. A heartbeat is answered with a `queueStatus`.

**A sent text.** The app gives the packet its number and wants an acknowledgement. The delivery it shows comes from a packet of port
5 (`Routing`) with that number as request id, not from `queueStatus`. The firmware also makes one when it hears its broadcast passed on.
That is our "Heard".

**Bluetooth.** The app only lists devices that advertise the service.

| | UUID | |
|---|---|---|
| Service | `6ba1b218-15a8-461f-9fa8-5dcae273eafd` | |
| ToRadio | `f75c76d2-129e-4dad-a1dd-7866124401e7` | write |
| FromRadio | `2c55e69e-4993-11ed-b878-0242ac120002` | read, one message each time, empty when there is no more. No notify: it breaks clients |
| FromNum | `ed9da18c-a800-4f66-a670-aa7547e34453` | read and notify, a number of 4 bytes that rises with each new message |

The app connects when it could subscribe to FromNum. If that needs encryption, iOS asks for the PIN by itself: the watch shows six
digits, a person types them into the phone. The first time it waits 90 seconds, later 5. The firmware asks for an MTU of 517.

**TCP.** Port 4403. Each message has `0x94 0xC3` and its length in two bytes, highest first, before it. The app finds nodes by Bonjour
(`_meshtastic._tcp`, with `shortname` and `id`) or by a typed address. From firmware version 2.7.4 on it expects an answer to each
heartbeat within 5 seconds, or it connects again. **There is no password.**

**Direct messages.** X25519 with the own private and the other's public key, SHA-256 of the result as the key of AES-256-CCM. The nonce:
packet id (4), a random number (4), from (4), zeros. After the text come a tag of 8 bytes (inferred) and that random number: 12 bytes
more, so 227 are left. Channel hash 0. Never encrypted so: node info, routing, position, traceroute. Current firmware refuses a private text that
is hidden only with the key of the channel. Before it sends one, the phone app gives the node the other's key with an admin
message (`addContact`).

## Step 0: a short main page, with "Channels"

**Built on 2026-12-31.** Wanted by the user on the same day: the messages were a card on the main page, above Nodes, My name, Keep listening and Silent.
The list holds up to 40, so with every message there was more to scroll before a person reached the choices.

| Page | What is on it |
|---|---|
| Main | The state of the radio, then rows that stay as they are however much is said: **Channels** (how many new messages), **Nodes** (how many), **My name**, and the switches **Keep listening** and **Silent** |
| Channels | One row for each channel: its name, the beginning of its last message and who wrote it, and how many are new. Today that is one row, "Public channel" |
| A channel | The line to write on top, below it the messages of this channel, the newest first. So neither writing nor reading what is new needs scrolling |
| A message | As today |

- **Back** goes one page up: message, channel, channels, main. A list is then where it was left.
- **New** is what came since the page of its channel was last open. This has to be kept with the history, or everything would be new after a restart. Messages
  of nodes that are ignored do not count.
- A message that comes while its channel is open appears at once and is not new. While another page is open, the numbers change, and nothing jumps
  under a finger.
- Private conversations of step 5 stay on the page of their node, not among the channels. The main page counts them at "Nodes".
- Built for more than one channel from the start: the list and the page take a channel, not "the public one". A message keeps in the history which channel
  it came on; one without that, from an older version, belongs to the public channel. With step 6 each channel gets places of its own, so
  that a busy one does not push out the others.
- The channels and the channel are pages in files of their own, `channels_page` and `channel_page`, beside `names_page`.
- Left for step 6: `MeshSession::channels()` has one entry, and what is heard is only tried with that one.
- Tests: the order of pages and the way back, the count of new ones also over a restart, 40 messages and the choices still in the same place, a message that
  comes on each of the pages. The simulator tests of Mesh tap at other places afterwards.

## Step 1: one node for everybody, and tidy code

**Built on 2027-01-01.** As it is now:

- `SharedNode` (`services/mesh/shared_node.*`) makes the only `MeshSession` and gives it its memory. An app gets it by declaring
  `mesh::node_app_resources`; `shared_node().session()` is there as long as the app is open. The node goes on when the app opens or closes, so the radio
  does not stop in between.
- The radio changes hands with it: while the app is open it belongs to the app, and nobody can take it. Otherwise the node
  gives way at once.
- When the app closes without "Keep listening", what waits is sent for up to 10 seconds. With and without it the watch stays awake for that.
- `NewTextsToAll` tells everybody who listens. `NewTextNotice` is only told while the app is closed; the app tells it in the dark.
- `MeshSession::send_text_as()` takes a number from outside, and refuses one that this watch has used.
- **For step 2:** a phone is one more who wants the node. It needs its own way into `SharedNode`, like `open_for_app()`, but without taking the radio from others.

| Weak spot | Where it went |
|---|---|
| 1 | `OwnName` (when the name is said) and `Unasked` (whether the watch may say something by itself, and taking it back) |
| 2 | `SharedNode`; `BackgroundMesh` is gone |
| 3 | `src/radio/RadioSleep.*`, tests in `tests/radio_sleep_host_test.cpp`. `LilyGoWatchUltra.cpp` has only the calls to the chip |
| 4 | `LostHistory`, a kept value of its own |
| 5 | `mesh_save()` saves for the open app too |

Still to try on the real watch: a touch, the button and a message while it sleeps with "Keep listening" on, because the sleep was cut; and a text
that is sent after the app was closed at once. What follows is the plan as it was.

Before this step the open app had a `MeshSession` of its own and `BackgroundMesh` another; what both knew went through the files. A phone link would
have been a third, and would have lost its node each time the app opens or closes.

- `services/mesh/` gets one owner of the session. The app and the phone say that they want the node, and look at it; it closes when nobody
  wants it, neither person, phone nor "Keep listening". It still gives way at once to LoRa Hub, LoRaWAN and the desktop.
- `NewTexts` becomes a list of listeners: the notice and the phone both want to know.
- What waits when the app closes is sent before the radio goes off, for a few seconds at most.
- A phone writes packets with a number of its own. `send_text()` needs a way to take it, and must refuse one that was used.

No change on the screen. The memory for lists of the node stays in PSRAM.

Weak spots of the code, found on 2026-12-30. None is a known fault, but each makes the next steps harder:

| # | Where | What is wrong | What to do |
|---|---|---|---|
| 1 | `services/mesh/mesh_session.cpp`, 396 lines of 400 allowed | One class does texts, the name of the watch, confirmations and who is ignored | Cut it before anything is added: the name (when it is due, put off, asked for) and what the watch says unasked become classes of their own, with their own tests. `MeshSession` only connects them |
| 2 | The app and `BackgroundMesh` | Two sessions that know of each other only through files | The one owner above |
| 3 | `sleepWithRadio()` in `src/LilyGoWatchUltra.cpp` | No automatic test: when it wakes, what it asks again and when it gives up is only proven on the watch | Take the decisions out into a plain class with a fake sleep, and test that. The board keeps only the calls to the chip |
| 4 | `RadioUse::has_lost_history` | "The history was lost and nobody was told" stands with how long the radio has sent | A kept value of its own |
| 5 | `save_before_leaving()` in `wiring/leaving_wiring.cpp` | It saves only the node in the background. When the watch goes off or restarts with Mesh open, what was heard and read in the last minute is lost | The one owner above saves for whoever uses it |

Order: 4 and 1 first, without any change in what the watch does, then 2, which solves 5 too. 3 is independent, but belongs before step 4, which changes the sleep again.

## Step 2: the phone protocol, over TCP, in the simulator

**Built on 2027-01-02**, and tried on the same day with the real iPhone app over TCP (its version was not noted). It connected at once, read settings
and nodes in about 2 seconds, set the clock, and texts went both ways; that another node passed its text on was confirmed to it. It went on with our version text, the
role CLIENT_MUTE, a node without a public key and without the missing modules, and wrote no time zone. Not tried with it: changing the names, ignoring a node,
and connecting again.

How to try it: start the simulator with `TWATCH_SIM_MESH_PHONE=4403` and `TWATCH_SIM_MESH_PHONE_ANY=1`, and type the address of the Mac with `:4403` into
the app. Without the second variable only the Mac itself can connect. There is no password: with it, everybody in the network reads and writes as
this node. To be found without typing: `dns-sd -R Watch _meshtastic._tcp . 4403 shortname=Watch id=1` on the Mac (not tried).

As it is now, in `services/mesh_phone/`:

| File | What |
|---|---|
| `from_phone`, `to_phone`, `phone_voice` | Read `ToRadio`, write `FromRadio`, and put a number on each message |
| `phone_session` | One connection. It connects the parts below and asks each for the next message |
| `everything` | The answer to `want_config_id` |
| `news` | New messages and nodes. It holds a place in the lists of the node, so there is no `phone_queue` and nothing is copied |
| `answers`, `awaited_texts` | Errors and confirmations; what the phone knows about the fate of each text in this connection |
| `phone_settings`, `admin_wishes` | What the watch says about its settings, and which changes it accepts |
| `stream_frames`, `sim/phone_link_sim` | TCP, only in the simulator |

- The phone uses the one node of step 1 (`SharedNode::want_for_phone()`) and never takes the radio from others. Without a node the connection ends.
- The newest connection takes the place of the old one. It is told all messages that are left and what became of the own ones, because nobody knows what
  arrived before.
- A phone may set the clock, change the names, ignore a node or listen to it again, read the settings and write to the public channel. Everything else is
  refused with an error: other settings, reset, restart, delete, direct messages (until step 5), reactions, position.
- A reply of the phone goes out as a plain text, without the link to the message it answers.
- Tests: one file for each part in `tests/`, and `apps/mesh/tests/mesh_phone_test.mjs` with the client `phone_app.mjs`.

Read in the source of the iPhone app **2.7.31** (2026-12-24), not tried:

- It needs our own node info before the settings, because it takes the name from there.
- An empty time zone makes it write one, so the watch says `GMT0`.
- The modules for external notifications (3) and canned messages (7) make it ask for more, so they are left out.
- It knows a text by its number, so a history that is sent again does no harm. But **a message deleted in the app may come back** with the next
  connection, and when a person changes who is ignored, because all are told then. To decide in step 4.
- It counts each "it was heard" as one more node that passed the text on. With each new connection that is told again, so **the number in the app grows too
  high**. Step 4, where the link comes back after each sleep, has to remember what the phone has: that would solve the point above too.
- `device_id` lets it recognise the same watch with a new number, which step 5 needs.
- It shows a changed setting before it is confirmed. After a refusal the watch therefore sends the true one.

What follows is the plan as it was. New `services/mesh_phone/`, plain C++, tested on the Mac like the protocol of the mesh:

| File | What |
|---|---|
| `phone_messages` | Reads `ToRadio`, writes `FromRadio`. Uses `services/mesh/protobuf` |
| `phone_session` | One connection: which answer comes next. It holds a place in the lists, not copies of the nodes |
| `phone_queue` | What is new since the last read, with a fixed size; the oldest falls out, and the count of what is lost is logged |
| `phone_settings` | What the watch says about its settings, and which changes it accepts |
| `stream_frames` | `0x94 0xC3` and length, for TCP |
| `sim/` | The TCP server of the simulator |

- **Everything from the phone is input of a stranger**: wrong lengths, unknown fields and a flood must end in an error, not in a crash.
- What the watch sends for the phone counts in the duty cycle like everything else, and obeys the same limits.
- A phone may set the clock and change the names. It may not change region, preset or channel (until step 6), reset, reboot or delete.
  What is refused is answered with an error, so that the app does not show a change that did not happen.
- "Ignored" of the phone is our Ignore. Silent stays a matter of the watch.
- The test client is written in JavaScript, beside `other_node.mjs`. After that the real app.

To find out here, before any Bluetooth: which kinds of settings may be empty or left out; whether it takes our version text (decision 2);
what the app makes of the role CLIENT_MUTE, and of a node without a public key.

## Step 3: Bluetooth on the watch

Left by step 2, to solve here:

- Done on 2027-01-02: with a phone connected and "Keep listening" off, a text that waits keeps the watch awake, for 10 seconds at most
  (`SharedNode::must_stay_awake()`).
- Each new name from the phone writes `mesh.json` at once. Who is ignored is already saved at most once a minute.

`services/mesh_phone/esp/`: the service with its three characteristics, over the shared stack of `services/bluetooth/`.

- **Memory first.** Measured on 2026-12-24: 57 KB internal RAM free with Bluetooth running, 71 KB with Wi-Fi joined, 55 KB with the desktop. The
  stack needs a block of about 20 KB. Begin with Wi-Fi paused, as every Bluetooth app does today (`bluetooth_resource`), and
  measure. Both together only if the figures allow it.
- **PIN**: random for each pairing, shown on the display, never fixed. All three characteristics need an encrypted, authenticated link.
  Bonds are kept, and a person can delete them.
- **One Bluetooth server at a time.** The keyboard and mouse apps make one too. While they are open the phone link is off.
- NimBLE calls back on its own task. It only puts bytes in a queue and takes them out; `MeshSession` stays on the UI thread.
- To check early, with ten lines of code: a read of 512 bytes takes several requests when the MTU is smaller. The next message may
  only come after the last of them.
- The watch asks for the MTU of 517 and sends FromNum only after something is really there to read.

On the screen: a page "Phone" in Mesh with one switch, the state (off, waiting, connected), the PIN while pairing, and "Forget phones".

## Step 4: phone link in daily use

- **Sleep ends the link**: the watch turns Bluetooth off when it sleeps, only LoRa stays on. The app keeps what it has and connects again
  when the watch is awake. The queue then has to hold what came in between. What a link that stays up would cost is a measurement of
  its own, after the one of "Keep listening".
- The history has 40 messages and 64 nodes. After a long time apart the phone misses what fell out. Decide after the first weeks whether
  a longer list on the card is worth it.
- A message lights the watch also when the phone has shown it already (decision 4).
- A loader while the phone reads the nodes, and a sign in the app for a connected phone.

## Step 5: write directly to another node

What a person sees on the watch:

- The page of a node gets "Write to this node", with the same line to write as the public channel. It needs neither a phone nor step 2.
- Each node has a conversation of its own, on its page. A private message is not mixed into the public channel: it has a sign of its own, and so has
  the notice on the dark display.
- "Reply" on a message that came to this watch alone answers its sender alone.
- The state of a sent message: waiting, sent, **delivered** when that node has confirmed it, or "not delivered" after three tries. On the public
  channel nobody confirms, so there it stays with "Heard".
- A node whose public key is not known yet cannot be written to privately. The page says so and offers to ask for it; the watch never falls
  back to the key of the public channel, which everybody can read. Nodes that say they get no direct messages have no line to write.
- A silent watch sends what a person writes, here too. A node that is ignored has to be listened to again first.

What it needs:

- X25519 and AES-CCM: look first at what mbedTLS on the watch has, and use the same code in the simulator if it can be had there;
  tests with published values. The key is made with the hardware random generator while the radio is on.
- **The private key must not go to the card.** All of `config/` is mirrored there, readable for whoever has it. This needs a file that
  is left out of the mirror, of the backup and of the log.
- With a public key the watch may no longer say that it gets no direct messages.
- **The number of the watch changes once, together with its first key**: to the CRC-32 of the public key, as firmware 2.8 (`develop`) does it. A key
  that gives a reserved number (0 to 9, or everybody) is made again. Other nodes do not demand it today: they only check it in node info that is signed,
  which the watch does not do. But 2.8 drops a signed one whose number does not fit, so signing would need it later.
  Others then see a new node, and the old one stays in their lists until it falls out. The name stays. To check first: which CRC-32 it is, with a
  key and number of the second node.
- A lost key means a new number and a new node for everybody. So the key outlives a reset of the settings, and a copy is
  only made when a person asks for it.
- A key that changes for a known node is shown, not taken silently.
- Node info from others carries their public key: it is kept with the node, in the history.
- Sending again until it is confirmed: up to three times, about 8 seconds apart, within the duty cycle. Today the watch only confirms what
  others send.
- The history has 40 messages for everything. A busy public channel must not push out private ones: they get places of their own.

## Step 6: own channels

- Up to 8 channels in the list of step 0, the first one is the primary. Received packets are tried with every channel whose hash fits.
- Name and key come from the phone, so nobody types a key on a watch. A QR code of the watch's own channel can come later.
- Keys are secrets, as in step 5.
- The slot of the frequency follows from the name of the primary channel. Other regions and presets belong here as well; each
  needs its own duty cycle and power, checked against the rules of the region.

## Steps 7 to 9

- **Passing on**, off at first: only with hops left, only once, one hop less. A random wait that is longer the better the packet was heard,
  and not at all when another node was faster. Not while silent, and within a share of the duty cycle. It costs battery, so
  it needs the figures of "Keep listening" first.
- **Position**: allowed for each node by a person, never for everybody, with a coarser one as a choice. The answer to a request
  is "no" until then. Not to anybody on the public channel, because everybody can read that.
- **Desktop tool**: reads the same session through the web API. It does not need the LoRa tool of the desktop, which takes the radio.

## Smaller things, at any time

- Letters that the font does not have, such as emoji.
- LoRa Hub and LoRaWAN on `services/lora_radio/`, so that they count in the duty cycle too.
- The duty cycle kept over a restart.
- The T-Watch S3 and the T-LoRa-Pager: they hear nothing while they sleep.

## Decisions

Agreed on 2026-12-30.

| # | Question | Decision |
|---|---|---|
| 1 | Is the phone link on all the time? | A switch, off at first. On, it is there whenever the watch is awake |
| 2 | Which version does the watch give? The app wants 2.5.14 or newer | The version of Meshtastic whose protocol we checked, with an ending of our own, such as `2.7.27.nucleo`. The app cuts the ending off |
| 3 | TCP on the real watch too? It has no password: whoever is in the Wi-Fi reads and writes | No. Only in the simulator, on the Mac's own address unless started otherwise |
| 4 | Phone connected and a message comes: does the watch light up? | Yes, as without a phone, which is often in a pocket |
| 5 | Does Wi-Fi pause while a phone is connected? | Yes at first. To be looked at again when step 3 has the figures |
| 6 | Direct messages or own channels first? | Direct messages: the watch cannot be reached privately today |

## Risks

- **The app changes faster than we do.** It has no promise for devices that are not its own. The version it was tried with belongs in this
  file, and the watch has to work without a phone as it does now.
- **Internal RAM**, with Bluetooth, the radio and the display at once. Step 3 begins with the measurement and ends there if it does not
  fit.
- **Two people write**: a phone and the watch at the same time. One session and one queue, so the order is always clear.
- **The name Meshtastic is a trademark.** The watch says "compatible", and does not carry the logo.
- **Battery**: not measured yet, neither for "Keep listening" nor for a phone link.

## Sources

[Client API](https://meshtastic.org/docs/development/device/client-api/) ·
[HTTP API](https://meshtastic.org/docs/development/device/http-api/) ·
[Encryption](https://meshtastic.org/docs/overview/encryption/) ·
[firmware](https://github.com/meshtastic/firmware) (`PhoneAPI`, `NimbleBluetooth`, `CryptoEngine`, `Router`, `NextHopRouter`, `RadioInterface`) ·
[iPhone app](https://github.com/meshtastic/Meshtastic-Apple) (`AccessoryManager`, `BLETransport`, `BLEConnection`, `TCPTransport`)
