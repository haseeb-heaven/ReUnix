# ReUnix Networking (issue #53)

Status: first end-to-end TCP/IP implementation for the V7/x86 ReUnix kernel.
All code is C11 (IA-32), lives in ReUnix project files, and keeps the historical
directories read-only.

## Scope delivered

- **NIC driver**: NE2000 ISA (QEMU `ne2k_isa`, iobase `0x300`, IRQ 9) using a
  PIO-only remote-DMA model with polled receive. No PCI enumeration, no ISA DMA
  controller, and no interrupts are used. The driver is probed at boot from
  `os/kernel/reunix/net_kernel.c`; if no card is present the stack stays up with
  no active interface (`ifconfig` reports `DOWN`).
- **Protocol stack** (`os/kernel/reunix/net_core.c`, `net_tcp.c`, portable and
  host-testable):
  - Ethernet II framing and dispatch (IPv4 `0x0800`, ARP `0x0806`)
  - ARP request/reply, 8-entry cache, 4-entry pending-packet queue for
    unresolved next hops
  - IPv4 header validation and checksum; forwarding and fragmentation are
    **not** implemented (fragmented datagrams are dropped and counted)
  - ICMP echo request auto-reply and raw ICMP socket delivery
  - UDP checksum, port lookup, and a 4-datagram receive queue per socket
  - TCP RFC 793 state machine: SYN/SYN-ACK/ACK handshake, listen/accept,
    in-order receive with fixed 2 KiB window, MSS 536, go-back-N retransmission
    with exponential backoff (200 ms initial, 6 retries), FIN close with
    TIME_WAIT, RST handling. No congestion control, SACK, timestamps, window
    scaling, or out-of-order reassembly (out-of-order segments are dropped and
    re-ACKed).
  - Static routing table with longest-prefix match and default gateway
- **Socket integration**: `os/kernel/reunix/net_inet.c` provides AF_INET
  SOCK_STREAM/SOCK_DGRAM/SOCK_RAW sockets. The legacy loopback path
  (`inet:<port>`, 127.0.0.1/0.0.0.0) is unchanged; non-loopback addresses use
  the `net:<a.b.c.d>:<port>` encoding extended in `posix_shim.c`.
- **Configuration API**: `socketcall` operations 13-16 expose netconf, counters,
  ARP cache, and routes. Defaults match QEMU user networking:
  10.0.2.15 / 255.255.255.0 / gateway 10.0.2.2.
- **Userland tools** (`os/user/cmd_*.c`): `ifconfig`, `ping`, `netstat`, `arp`,
  `route`, `nettest` (TCP/UDP client and server test utility). Installed into
  the image `/usr/bin` by `tools/build-reunix-image.sh`.

## Packet buffer ownership

- `struct net_stack` is static (one instance in the kernel). It owns the
  transmit scratch frame (`txbuf`), ARP pending frames, TCP send/retransmit
  buffers, UDP datagram queues, and ICMP raw queues. There is no heap
  allocation and no dynamic lifetime.
- Receive frames: the NE2000 driver copies the frame from NIC ring memory into
  a static receive buffer and passes a borrowed pointer to `net_stack_input`.
  The stack parses in place and copies payloads into the owning socket/pub
  queues; the caller's buffer is never retained.
- Transmit: callers build IP payloads on their own stack; `net_send_ip` builds
  the IP+Ethernet frame in `txbuf` and passes it to the NIC driver, which copies
  it into NIC memory before returning.

## Driver details

- Registers: CR/ISR/RSAR/RBCR/PSTART/PSTOP/BNRY/RCR/TCR/DCR + data port.
- Byte-wide PIO transfers (`DCR=0x48`); receive ring pages `0x46..0x80`;
  transmit buffer page `0x40`; `CURR` initialized to `PSTART+1`.
- QEMU stores the PROM MAC duplicated in 16-bit words, so the driver reads even
  PROM bytes.
- Receive is polled from process context (`net_kernel_poll()` inside socket
  syscalls and `poll()`); a clock tick (`net_clock_tick()`, called from V7
  `clock()`) advances the millisecond counter used for retransmission timers.
- A boot-time fix was needed in `os/kernel/linker.ld` (mch.o sections placed
  first) so the V7/x86 real-mode PC16 relocations stay within range as the
  kernel text grows.

## Tests

Host unit test (`tests/networking/test_net_stack.c`, 59 checks, CTest
`reunix-net-protocol-test`) — **PASS**:

- checksums (RFC 1071 vector, odd length, IPv4 header)
- routing table (on-link, default, longest prefix, unreachable)
- Ethernet/ARP resolution and cache learning
- ICMP echo reply via raw socket (payload/id/seq/checksum)
- UDP exchange in both directions, bad-checksum drop, manual frame accept
- TCP handshake, 1500-byte client transfer and 700-byte server reply, one
  dropped data segment retransmitted and delivered, two-sided FIN close and
  TIME_WAIT expiry
- malformed frame/IPv4 rejection

QEMU integration (`tests/networking/run-qemu-net-nic-test.sh`) — **PASS**:

- QEMU 11.2.0, `-netdev user,id=n0`, `-device ne2k_isa,netdev=n0,iobase=0x300,irq=9`
- `/usr/bin/inettest` loopback regression (`REUNIX_AF_INET_OK`)
- `ifconfig` get/set (`REUNIX_IFCONFIG_SET_OK`)
- TCP client to host endpoint at 10.0.2.2:23456: host received `PING` and guest
  received `PONG` (`REUNIX_NETTEST_TCP_CLIENT_OK`, `HOST_TCP_SERVER_OK`)
- UDP client to host endpoint at 10.0.2.2:23457: same (`REUNIX_NETTEST_UDP_CLIENT_OK`,
  `HOST_UDP_SERVER_OK`)
- `arp`, `route`, `netstat` commands

QEMU inbound TCP (`tests/networking/run-qemu-net-inbound-test.sh`) — **PASS**:

- guest `nettest tcpserver 10.0.2.15 23458` with QEMU
  `hostfwd=tcp:127.0.0.1:23458-:23458`; host client connected, exchanged
  `PING`/`PONG`, and both server and client returned OK.

QEMU ICMP echo to the user-mode gateway (10.0.2.2) — **BLOCKED (environment)**:

- The guest transmits a valid ICMP echo request (verified with QEMU
  `filter-dump`: correct MAC/ARP, IP checksum `62c5`, ICMP checksum `969f`), and
  `ping` times out after 4 s. QEMU/libslirp in this environment does not answer
  echo requests to the gateway; no reply appears on the netdev capture.
  ICMP handling itself is verified by the host unit test (echo reply with valid
  checksum) and by the QEMU auto-reply path not being exercised.

Regression checks: `ctest` 38/38 PASS (includes the new protocol test),
`tests/kernel/run-qemu-inet-test.sh` PASS (AF_INET loopback unchanged).

## Limitations and gaps

- No IPv4 fragmentation/reassembly (drop counted).
- No DHCP, DNS resolver, `/etc/hosts` integration, or `gethostbyname`
  (not implemented in this pass).
- No IPv6, broadcast/multicast application support, or packet forwarding.
- Single interface; static address defaults to QEMU user-net values.
- TCP: no congestion control, SACK, timestamps, window scaling, out-of-order
  reassembly, or urgent data. MSS options from peers are ignored (always 536).
- Polled receive only (no NIC IRQ) and a 32-packet guard per poll.
- NE2000 ISA is the only supported NIC; no RTL8139/e1000/PCI support.
- No socket options beyond `SO_PEERCRED` (which stays AF_UNIX-only), no
  `getsockname`, no non-blocking sockets.

## W5 additions: configuration manager and SNTP client (2026-12-26, REUN-50)

- `/usr/bin/netcfg apply|show` (`os/user/cmd_netcfg.c`): reads `/etc/net.conf`
  (`address`, `netmask`, `gateway`, `nameserver`, `hostname`), applies the
  address through the existing netconf socketcall (op 13), and writes
  `/etc/resolv.conf`, `/etc/hostname` and `/etc/net.state`. Verified in
  `tests/kernel/run-qemu-w5-net-time-test.sh` over the `ne2k_isa` device:
  `NETCFG_APPLIED up=1 address=10.0.2.15 netmask=255.255.255.0
  gateway=10.0.2.2 nameserver=10.0.2.3`.
- `/usr/bin/ntpdate [-p port] [-q] <server>` (`os/user/cmd_ntpdate.c`): RFC 4330
  SNTP client over UDP that sets the kernel UTC clock through `stime()`.
  Verified against `tests/networking/host_ntp_server.c` with a fixed epoch:
  `NTPDATE_OK server=10.0.2.2 unix=1700000000`.
- Still unsupported: DHCP, a DNS resolver, `/etc/hosts` integration, IPv6,
  multiple interfaces and non-NE2000 NICs. `/etc/resolv.conf` is written for
  future resolver work but no lookup path consumes it yet.
