CREATE TABLE Nodes (
    id TEXT PRIMARY KEY,
    ip INET NOT NULL,
    cat TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE Devices (
    id INT PRIMARY KEY,
    node TEXT NOT NULL REFERENCES Nodes(id) ON DELETE RESTRICT,
    ip INET NOT NULL,
    name TEXT NOT NULL,
    kind TEXT NOT NULL,
    room TEXT,
    cat TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE TABLE Telemetry (
    cat BIGINT PRIMARY KEY,
    device INT NOT NULL REFERENCES Devices(id) ON DELETE CASCADE,
    payload JSONB NOT NULL
);

CREATE INDEX telemetry_device_cat_idx ON Telemetry (device, cat DESC);

CREATE TABLE Scenarios (
    id SERIAL PRIMARY KEY,
    name TEXT NOT NULL,
    kind TEXT NOT NULL,
    cat TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE OR REPLACE FUNCTION device_hello(
    p_node TEXT,
    p_id INT,
    p_ip INET,
    p_name TEXT,
    p_kind TEXT,
    p_room TEXT
) RETURNS VOID
LANGUAGE plpgsql
AS $$
BEGIN
    INSERT INTO Devices (id, node, ip, name, kind, room)
    VALUES (p_id, p_node, p_ip, p_name, p_kind, p_room)
    ON CONFLICT (id) DO UPDATE SET
        ip = EXCLUDED.ip,
        name = EXCLUDED.name,
        kind = EXCLUDED.kind,
        room = EXCLUDED.room;
END;
$$;

CREATE OR REPLACE FUNCTION device_telemetry(
    p_device INT,
    p_packets JSONB
) RETURNS VOID
LANGUAGE plpgsql
AS $$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM Devices WHERE id = p_device) THEN
        RAISE EXCEPTION 'Device % is not registered', p_device
            USING ERRCODE = '23503';
    END IF;

    INSERT INTO Telemetry (cat, device, payload)
    SELECT
        (packet ->> 'cat')::BIGINT,
        p_device,
        packet -> 'payload'
    FROM jsonb_array_elements(COALESCE(p_packets, '[]'::jsonb)) AS packet
    WHERE packet ? 'cat' AND packet ? 'payload'
    ON CONFLICT (cat) DO NOTHING;
END;
$$;

CREATE OR REPLACE FUNCTION get_devices()
RETURNS JSONB
LANGUAGE sql
AS $$
    SELECT jsonb_build_object(
        'devices',
        COALESCE(
            (
                SELECT jsonb_agg(
                    jsonb_build_object(
                        'id', d.id,
                        'ip', host(d.ip),
                        'name', d.name,
                        'kind', d.kind,
                        'room', d.room,
                        'last_seen',
                        (
                            SELECT max(t.cat)
                            FROM Telemetry t
                            WHERE t.device = d.id
                        )
                    )
                    ORDER BY d.id
                )
                FROM Devices d
            ),
            '[]'::JSONB
        ),
        'indoor_temperature',
        (
            SELECT (t.payload ->> 't')::DOUBLE PRECISION
            FROM Telemetry t
            JOIN Devices d ON d.id = t.device
            WHERE d.kind = 'thermometer_indoor'
              AND t.payload ? 't'
            ORDER BY t.cat DESC
            LIMIT 1
        ),
        'outdoor_temperature',
        (
            SELECT (t.payload ->> 't')::DOUBLE PRECISION
            FROM Telemetry t
            JOIN Devices d ON d.id = t.device
            WHERE d.kind = 'thermometer_outdoor'
              AND t.payload ? 't'
            ORDER BY t.cat DESC
            LIMIT 1
        )
    );
$$;
