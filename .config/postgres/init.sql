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
