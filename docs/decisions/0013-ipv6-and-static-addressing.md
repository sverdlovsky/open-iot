# ADR 0013: IPv4/IPv6 device addressing and DHCP/RA toggle

- Status: Accepted
- Date: 2026-12-28

## Context

The outdoor thermometer needs IPv6 support and must be usable with IPv6 only when no IPv4 address is configured. IPv6 router advertisements can also configure addresses before static IPv6 is applied, so the firmware needs explicit control over automatic addressing. Additional IPv4 static addressing needs a netmask and an optional gateway to be usable.

## Decision

- Primary Node addresses are configured separately as `PRIMARY_NODE` (IPv4) and `PRIMARY_NODE_IPV6` (IPv6), both with NVS fallback storage. Either or both may be empty, but at least one must be set.
- Device addresses are configured as `DEVICE_IPV4` (empty by default) and `DEVICE_IPV6` (empty by default), with `DEVICE_IPV4_NETMASK` (default `255.255.255.0`) and optional `DEVICE_IPV4_GATEWAY`.
- `USE_DHCP` is a single boolean setting (default `true`) that controls listening for both DHCPv4 and IPv6 router advertisements (SLAAC).
- A filled `DEVICE_IPV4` disables DHCPv4 and applies the static IPv4 address. A filled `DEVICE_IPV6` disables RA/SLAAC and applies the static IPv6 address.
- When `DEVICE_IPV4` is empty and `USE_DHCP` is disabled, IPv4 is not configured. When `DEVICE_IPV6` is empty and `USE_DHCP` is disabled, IPv6 global addressing is not configured.
- If both primary Node addresses are set, HTTP requests try IPv4 first and fall back to IPv6. The `hello` request reports IPv4 when available, otherwise IPv6.

## Consequences

- Devices can run IPv4-only, IPv6-only, or dual-stack without a compiled IPv4 address requirement.
- Static IPv6 prevents premature or additional RA/SLAAC addresses.
- The IPv6-only device can contact an IPv6 Node and report its IPv6 address in `hello`.
- Node-side handling of IPv6 addresses and direct device health URL formatting must accept IPv6 addresses.
