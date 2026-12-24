# Device-to-Node protocol

Devices communicate with their primary Node over port `45454`. Transport is plain HTTP/1.1 over TCP (`USE_UDP=false`) with JSON bodies and `Content-Type: application/json`. Encryption is not implemented in MVP; all traffic on `45454` will be encrypted with the group key in the next feature.

The message shapes and transport paths below are agreed for MVP. Future fields such as encryption key, Node list, and pending parameters are ignored by current firmware.

## Hello

`hello` is the first request a device sends to its primary Node after power-on. It combines device registration and parameter synchronization.

```http
POST http://{primary_node}:45454/hello HTTP/1.1
Content-Type: application/json

{
  "id": 12,
  "ip": "192.168.1.50",
  "name": "Outdoor thermometer",
  "kind": "thermometer_outdoor",
  "room": "garden",
  "state": {}
}
```

### Request fields

| Field | Type | Meaning |
| --- | --- | --- |
| `id` | integer | Factory-assigned device id, stable across re-flashing. |
| `ip` | string | IPv4 address reported by the device for direct client access. |
| `name` | string | Device display name. |
| `kind` | string | Kind such as `thermometer_indoor` or `thermometer_outdoor`. |
| `room` | string or null | Room grouping label. |
| state | object | Device state parameters needed to update the database mirror. |

The device sends `hello` to the Node stored in NVS. On first boot, if NVS has no primary Node value, firmware copies the compiled `PRIMARY_NODE` fallback into NVS; after that, the NVS value wins.

### Node behavior

1. Upsert the device by `id`; on a new id create the device under this Node.
2. Store reported `ip`, `name`, `kind`, `room`, and update the `Devices.state` mirror.
3. Update the Node's device list; future synchronized Nodes will receive this list.
4. Return Node parameters.

### Response fields

A successful `hello` returns HTTP `200` with a JSON body:

```json
{
  "time": 1766481600,
  "telemetry_id_offset": 100
}
```

| Field | Type | Meaning |
| --- | --- | --- |
| `time` | Unix timestamp seconds | Synchronizes the device clock on every hello. Also accepted as a decimal string. |
| encryption key | bytes/string | Future: current group key when encryption is implemented; omitted in MVP. |
| `telemetry_id_offset` | integer or decimal string | Offset the device uses to generate measurement ids without collisions after reboot or re-flashing. |
| node list | array | Future: known Nodes so the device can switch if its primary Node is unavailable. |
| pending parameters | object | Future: state/control parameters to apply. |

Unknown fields must be ignored in MVP. A device retries `hello` until it receives `200` with valid `time` and `telemetry_id_offset`. The Node must choose an offset greater than every previously used measurement id for that device so that resetting the device-local counter after a reboot or re-flashing does not collide with old ids.

## Telemetry

On each measurement timer tick the device creates a telemetry packet, appends it to its in-memory queue, and sends the whole queue to the Node.

```http
POST http://{primary_node}:45454/telemetry HTTP/1.1
Content-Type: application/json

{
  "device_id": 12,
  "packets": [
    {
      "id": "100",
      "payload": {"temperature": 22.4},
      "cat": 1766481600
    }
  ]
}
```

### Request fields

| Field | Type | Meaning |
| --- | --- | --- |
| `device_id` | integer | Factory-assigned device id from `DEVICE_ID`. |
| `packets` | array | Whole in-memory queue in oldest-to-newest order. |

### Packet shape

```json
{
  "id": "12",
  "payload": {"temperature": 22.4},
  "cat": 1766481600
}
```

| Field | Type | Meaning |
| --- | --- | --- |
| `id` | string | Device-generated measurement id using the Node-provided offset. |
| `payload` | object or array | One dictionary or nested lists containing dictionaries. |
| `cat` | integer | Device timestamp in Unix seconds, synchronized by hello. |

Measurement ids are decimal strings formed as `telemetry_id_offset + local_counter`. The local counter starts at `0` after each successful `hello` and increments once per measurement. Only HTTP `200` from the Node clears the queue; any other status or transport failure leaves it intact.

### Queue behavior

- `TELEMETRY_INTERVAL_SECONDS` controls measurement and send attempts; default `60`.
- `TELEMETRY_QUEUE_MAX_ITEMS` bounds the RAM list; default `60`. On overflow, the oldest item is removed once per measurement before appending the new packet.
- The whole queue is sent on each attempt.
- HTTP `200` from the Node clears the queue.
- Any failure leaves the queue intact; the device retries the entire queue after the next measurement.
- The device keeps sampling on schedule even while the Node is unreachable.
- The queue is not persisted in NVS; a reboot loses queued packets. State and the primary Node value remain in NVS.
- There is no received timestamp. Duplicates are prevented by the device and packet id. One packet can flatten into several rows; see [telemetry.md](../database/telemetry.md).

### Payload flattening

The Node inspects `payload`:

- if it is a dictionary, store it as one record as is, even if empty;
- if it is a list, recursively walk nested lists until the first dictionary is found, store that dictionary without descending into it, and continue with the rest of the list;
- primitives and other non-dictionary leaves produce no records.

Example: `[{}, {}, {}]` produces three records. `[[{"a": {}, "b": []}, {}], [{}, {}]]` produces four records: `{"a": {}, "b": []}`, `{}`, `{}`, `{}`.

### Response and future control

MVP returns HTTP `200` on successful storage; the response body is ignored and may be empty. Future work may return control parameters in the telemetry response so NATed devices can be managed without accepting inbound connections on `54545`. That remote path remains planned and must be covered by group-key encryption.

## Node-to-Node traffic

Port `45454` also carries future Node-to-Node synchronization and broadcast discovery. A device may broadcast on `45454` to find nearby clients/Nodes; a Node or synchronized client decides whether to answer. Exact message contracts are not defined yet.
