# Toy IPv4 Router (Forwarding Simulator)

A small C program that shows how a router decides what to do with one packet. It uses no real network: the packet, interfaces, routes and ARP table are all made up in memory.

## Run it

You need `gcc` (or clang) and `make`. From this folder:

```sh
make          # build
make run      # build if needed, then run
make clean    # delete the object files and the binary
```

Expected output:

```
Starting IPv4 Router Simulator
NIC TX: lan0 accepted packet (34 bytes)

Forwarding successful!

========== ROUTER STATISTICS ==========
RX packets: 1
TX packets: 1
TX bytes: 34
...all drop counters are 0
```

The build currently prints two `-Wstrict-prototypes` warnings (on macOS clang). They are harmless; see exercise 1.

## Files

| File | What it does |
|---|---|
| `include/router.h` | All structs, enums and function declarations. **Read this first.** |
| `include/bytes.h` | Helpers to read and write big-endian numbers (not used yet) |
| `src/main.c` | Sets up the router, creates a packet, forwards it, prints statistics |
| `src/router.c` | Interfaces, routes, ARP table, demo packet, fake NIC, statistics |
| `src/forwarding.c` | `fwd_one()`: the forwarding pipeline. **The heart of the project.** |
| `src/ethernet.c` | Returns the Ethernet header, sets MAC addresses |
| `src/ipv4.c` | Header validation and checksum |
| `src/routing.c` | Longest prefix match (which route to use) |
| `src/arp.c` | Finds the MAC address for an IP |
| `src/packet.c` | Frees a packet |

## The simulated network

| Interface | MAC |
|---|---|
| `lan0` | `02:00:00:00:00:01` |
| `wan0` | `02:00:00:00:00:02` |

| Destination network | Gateway | Out of |
|---|---|---|
| `10.0.0.0/24` | none (directly connected) | `lan0` |
| `192.168.1.0/24` | `192.168.1.1` | `wan0` |

| IP | MAC | On |
|---|---|---|
| `10.0.0.2` | `02:aa:bb:cc:dd:02` | `lan0` |
| `192.168.1.1` | `02:aa:bb:cc:dd:01` | `wan0` |

The demo packet goes from `10.0.0.2` to `10.0.0.2` with TTL 64.

## What happens to a packet

`fwd_one()` runs these steps in order. If one fails, the packet is counted as dropped and freed.

| Step | Check or action | Drop counter if it fails |
|---|---|---|
| 1 | Is it an IPv4 Ethernet frame? | BAD HEADER |
| 2 | Is the IPv4 header valid (version 4, header length 5)? | BAD HEADER |
| 3 | Is the checksum correct? | BAD CSUM |
| 4 | Is TTL greater than 1? | TTL |
| 5 | Is there a route, and is its interface up? | NO ROUTE, LINK DOWN |
| 6 | Pick the next hop: the gateway if there is one, else the destination | |
| 7 | Is the next hop's MAC in the ARP table? | NO ARP |
| 8 | Decrease TTL, redo the checksum, rewrite both MACs | |
| 9 | Hand the packet to the NIC | returns `FWD_TX_REJECTED`, no counter |

## Ideas to learn

**Longest prefix match.** A `/24` route matches when the first 24 bits of the destination equal the first 24 bits of the network. If several routes match, the longest prefix (the most specific) wins. See `lpm_lookup()`.

**Next hop vs. destination.** The IP destination stays the same along the whole path. The destination MAC changes at every hop and belongs to the next device only.

**TTL.** Each router subtracts 1, so a packet caught in a loop eventually dies. Changing TTL changes the header, so the checksum must be computed again.

**Checksum.** Add the header as 16-bit words, fold any carry back into the low 16 bits, then invert. See `ipv4_compute_checksum()`.

**Packet ownership.** Whoever holds the pointer last must free it:

| Result | Who frees the packet |
|---|---|
| `FWD_TX_SUCCESS` | the NIC (`nic_tx_submit`) |
| `FWD_DROPPED` | `fwd_one` |
| `FWD_TX_REJECTED` | the caller (`main`) |

That is why `fwd_one` saves `pkt->length` *before* transmitting: after a successful send, `pkt` no longer exists.

**`goto` for error handling.** Each failure jumps to a label that counts the reason, and all of them share one cleanup path. This is common in C network code.

## Try it yourself

Edit `src/router.c`, then `make run`. Change one thing at a time and undo it afterwards. Guess the result before you run it.

| Change | Result |
|---|---|
| Destination `IPV4(192, 168, 1, 50)` | Sent out `wan0` through the gateway |
| Destination `IPV4(8, 8, 8, 8)` | NO ROUTE |
| Destination `IPV4(10, 0, 0, 9)` | NO ARP |
| `ip.ttl = 1` | TTL |
| `ip.version = 6` | BAD HEADER |
| Add `pkt->ip.checksum ^= 1;` after `ipv4_recalculate_checksum(...)` | BAD CSUM |
| `lan0` `.is_up = false` | LINK DOWN |

The destination, TTL and version are set in `packet_create_demo()`. Set them before the checksum line, as the existing code does.

## Simplifications

- The packet is stored as C structs that are already parsed, not as raw bytes off the wire.
- IPv4 options are not supported, and the type-of-service byte is assumed to be 0.
- The check that `total_length` fits in the received length is commented out in `ipv4_validate_header()`.
- One packet, one run. There is no ARP request: a missing entry simply drops the packet.

## Exercises

1. Fix the warnings: write `router_init(void)` and `packet_create_demo(void)` in `router.c`.
2. Add a default route `0.0.0.0/0` through `wan0`. What happens to `8.8.8.8` now?
3. Add a `10.0.0.128/25` route through `wan0` and check that it beats the `/24` for `10.0.0.200`.
4. Send several different packets in `main()` and watch the counters.
5. Restore the commented-out length check. The demo still passes; work out why, then write a packet that fails it.
6. Parse a real byte array into the structs using `be16_load()` and `be32_load()` from `bytes.h`.
