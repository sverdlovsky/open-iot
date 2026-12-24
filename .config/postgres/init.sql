CREATE TABLE Users (
    id SERIAL PRIMARY KEY,
    email TEXT NOT NULL,
    name TEXT NOT NULL,
    role TEXT NOT NULL,
    cat TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE UNIQUE INDEX users_email_lower_key ON Users (lower(email));

CREATE TABLE Devices (
    id INT PRIMARY KEY,
    ip INET NOT NULL,
    pub_key TEXT NOT NULL,
    name TEXT NOT NULL,
    kind TEXT NOT NULL,
    room TEXT,
    vendor TEXT,
    cat TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE Device_User_Links (
    device INT NOT NULL REFERENCES Devices(id) ON DELETE CASCADE,
    user INT NOT NULL REFERENCES Users(id) ON DELETE CASCADE,
    role TEXT NOT NULL,
    cat TIMESTAMPTZ NOT NULL DEFAULT now(),
    PRIMARY KEY (device, user)
);

CREATE TABLE Scenarios (
    id SERIAL PRIMARY KEY,
    name TEXT NOT NULL,
    kind TEXT NOT NULL,
    cat TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE Telemetry (
    cat TIMESTAMPTZ NOT NULL DEFAULT now(),
    device INT NOT NULL REFERENCES Devices(id) ON DELETE CASCADE,
    payload JSONB NOT NULL
);

CREATE INDEX telemetry_device_cat_idx ON Telemetry (device, cat DESC);

CREATE OR REPLACE FUNCTION device_hello(
    p_id INT,
    p_ip INET,
    p_pub_key TEXT,
    p_owner_email TEXT,
    p_name TEXT,
    p_kind TEXT,
    p_room TEXT
) RETURNS VOID
LANGUAGE plpgsql
AS $$
DECLARE
    v_inserted BOOLEAN;
    v_user_id INT;
    v_local_part TEXT;
    v_user_name TEXT;
BEGIN
    INSERT INTO Devices (id, ip, pub_key, name, kind, room)
    VALUES (p_id, p_ip, p_pub_key, p_name, p_kind, p_room)
    ON CONFLICT (id) DO UPDATE SET
        ip = EXCLUDED.ip,
        pub_key = EXCLUDED.pub_key,
        name = EXCLUDED.name,
        kind = EXCLUDED.kind,
        room = EXCLUDED.room;

    SELECT id INTO v_user_id FROM Users
    WHERE lower(email) = lower(p_owner_email);

    IF v_user_id IS NULL THEN
        v_local_part := split_part(p_owner_email, '@', 1);
        v_user_name := upper(left(v_local_part, 1)) || substr(v_local_part, 2);

        INSERT INTO Users (email, name, role)
        VALUES (p_owner_email, v_user_name, 'owner')
        ON CONFLICT ((lower(email))) DO NOTHING
        RETURNING id INTO v_user_id;

        -- Another transaction may have inserted the user concurrently.
        IF v_user_id IS NULL THEN
            SELECT id INTO v_user_id
            FROM Users
            WHERE lower(email) = lower(p_owner_email);
        END IF;
    END IF;

    INSERT INTO Device_User_Links (device, user, role)
    VALUES (p_id, v_user_id, 'owner')
    ON CONFLICT (device, user) DO NOTHING;
END;
$$;

CREATE OR REPLACE FUNCTION device_telemetry(
    p_device INT,
    p_payload JSONB
) RETURNS VOID
LANGUAGE plpgsql
AS $$
BEGIN
    IF p_payload IS NULL THEN
        IF NOT EXISTS (SELECT 1 FROM Devices WHERE id = p_device) THEN
            RAISE EXCEPTION 'Device % is not registered', p_device
                USING ERRCODE = '23503';
        END IF;
    ELSE
        INSERT INTO Telemetry (device, payload)
        VALUES (p_device, p_payload);
    END IF;
END;
$$;

CREATE OR REPLACE FUNCTION get_devices(
    p_email TEXT,
    p_presence JSONB,
    p_offline_timeout_ms BIGINT
) RETURNS JSONB
LANGUAGE sql
AS $$
    SELECT jsonb_build_object(
        'devices',
        COALESCE(
            jsonb_agg(
                jsonb_build_object(
                    'id', d.id,
                    'ip', host(d.ip),
                    'pub_key', d.pub_key,
                    'name', d.name,
                    'kind', d.kind,
                    'room', d.room,
                    'last_seen',
                    CASE
                        WHEN p_presence ? (d.id::text) THEN
                            to_char(
                                to_timestamp(
                                    (p_presence ->> (d.id::text))::DOUBLE PRECISION / 1000.0
                                ) AT TIME ZONE 'UTC',
                                'YYYY-MM-DD"T"HH24:MI:SS"Z"'
                            )
                        ELSE NULL
                    END,
                    'online',
                    CASE
                        WHEN p_presence ? (d.id::text) THEN
                            to_timestamp(
                                (p_presence ->> (d.id::text))::DOUBLE PRECISION / 1000.0
                            ) >= now() - (p_offline_timeout_ms * INTERVAL '1 millisecond')
                        ELSE FALSE
                    END
                )
            ),
            '[]'::JSONB
        )
    )
    FROM Devices d
    JOIN Device_User_Links l ON l.device = d.id
    JOIN Users u ON u.id = l.user
    WHERE lower(u.email) = lower(p_email);
$$;
