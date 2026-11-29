# traceroute
`traceroute` discovers the route to a destination by sending UDP or ICMP probes with increasing TTLs and using ICMP replies to identify each hop.

## Build

```bash
make
```

## Run

Raw sockets require root privileges:

```bash
sudo ./traceroute <host>
```
Or even better: you grant the executable only the raw-socket capability instead:

```bash
sudo setcap cap_net_raw+ep ./traceroute
./traceroute <host>
```

Examples:

```bash
sudo ./traceroute google.com
sudo ./traceroute -m 20 -q 1 1.1.1.1
sudo ./traceroute -I -w 2 8.8.8.8
```

## How it works

1. Resolves the target host to an IPv4 address.
2. Opens a raw ICMP socket (and a UDP socket when UDP mode is used).
3. Sends probes from `first-hop` TTL up to `max-hop`.
4. For each TTL, sends `tries` probes and waits up to `wait` seconds for each reply.
5. In ICMP mode, receives replies on the raw ICMP socket and matches Time Exceeded errors and Echo Replies using the probe's identifier and sequence number.
6. In UDP mode, receives ICMP errors on the raw ICMP socket and matches them to the original destination and UDP port; Port Unreachable from the destination marks the trace complete.
7. Stops when destination is reached or max hops is exceeded.

Default probe method is **UDP**. You can switch to **ICMP Echo** with `-I` or `-M icmp`.

## Usage

```bash
traceroute [options] HOST
```

## Flags

Implemented options:

- `-?`, `--help`  
	Show full help text and exit.

- `--usage`  
	Show short usage text and exit.

- `-I`, `--icmp`  
	Use ICMP Echo probes instead of UDP.

- `-M`, `--type <udp|icmp>`  
	Select probe method explicitly.

- `-f`, `--first-hop <num>`  
	Initial TTL (hop to start from).  
	Range: `0..255`, default: `1`.

- `-m`, `--max-hop <num>`  
	Maximum TTL (max hops).  
	Range: `1..255`, default: `64`.

- `-q`, `--tries <num>`  
	Number of probes per hop.  
	Range: `1..10`, default: `3`.

- `-w`, `--wait <seconds>`  
	Wait timeout per probe.  
	Range: `0..60`, default: `3`.

- `-p`, `--port <port>`  
	Starting destination port in UDP mode (increments per hop setup).  
	Range: `1..65535`, default: `33434`.

- `-t`, `--tos <num>`  
	Set IPv4 TOS byte on outgoing probe socket.  
	Range: `0..255` (applied when > 0).
