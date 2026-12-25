export type ApiDevice = {
    id: number;
    ip: string;
    name: string;
    kind: string;
    room: string | null;
    last_seen: number | null;
};

export type DevicesResponse = {
    devices: ApiDevice[];
    indoor_temperature: number | null;
    outdoor_temperature: number | null;
};

const API_BASE = "http://127.0.0.1:4545";

export async function fetchDevices(): Promise<DevicesResponse> {
    const response = await fetch(`${API_BASE}/api/devices`);
    if (!response.ok) {
        throw new Error(`Node API request failed with status ${response.status}`);
    }
    return (await response.json()) as DevicesResponse;
}
