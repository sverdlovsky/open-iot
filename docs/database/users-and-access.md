# Users and access

## `Users`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `id` | `SERIAL` | primary key | Internal user id. |
| `email` | `TEXT` | not null; unique via `lower(email)` index | Login identity and ownership key. |
| `name` | `TEXT` | not null | Display name. |
| `role` | `TEXT` | not null | Global role placeholder; newly created owners get `owner`. |
| `cat` | `TIMESTAMPTZ` | not null, default `now()` | Creation time. |

### Creation rules

- Users are not registered directly. There is no standalone signup endpoint and no user without devices.
- When a device registers with a new `owner_email`, the server creates a user for that email.
- The same auto-creation will happen when an owner shares a device with a new email in a future stage.
- `name` is derived from the email local part before `@`. The first character is capitalized: `john23@example.com` becomes `John23`. This is a legacy carry-over from an older Google-based auth system and is the current deterministic rule.
- The global `role` is set to `owner` for users created by device registration. Other roles are a future concern.
- There is no email confirmation, password, admin approval, or server administrator concept. The device's possession of the shared device token is treated as sufficient for creating/binding the owner.
- Email comparison is case-insensitive through the unique index. Normalize consistently when looking up users.

## `Device_User_Links`

| Column | Type | Constraints | Meaning |
| --- | --- | --- | --- |
| `device` | `INT` | not null, FK `Devices(id) ON DELETE CASCADE` | Linked device. |
| `user` | `INT` | not null, FK `Users(id) ON DELETE CASCADE` | Linked user. |
| `role` | `TEXT` | not null | Relationship role; initially `owner`. |
| `cat` | `TIMESTAMPTZ` | not null, default `now()` | Link creation time. |

Primary key: `(device, user)`.

### Rules

- A new device is linked to the user named by the device's `owner_email`.
- New links use role `owner`. The owner will later be able to grant access to other users with roles chosen by the owner; the role set is not designed yet.
- A user sees a device only if a link exists between them. There is one link per device-user pair.
- Links are access/ownership records, not authentication credentials. Authentication is external and reaches the API as `X-User-Email`.
- Deleting a device or user deletes its links.
- Device deletion, sharing, unlinking, and ownership transfer are outside Stage 1.

## Query pattern

To list devices visible to the current user, join `Devices` through `Device_User_Links` to `Users` matching the email header case-insensitively.

## Open model notes

- `Users.role` and `Device_User_Links.role` currently duplicate the concept of a role. The link role is the intended place for per-device permissions; the global field is kept as a placeholder.
- Roles are free-form text until sharing is designed.
