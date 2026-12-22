import { writable } from "svelte/store";

export type Account = {
    id: string;
    name: string;
    role: string;
};

export type DeviceState = "on" | "off" | "unavailable"

export type Device = {
    id: string;
    kind: string;
    name: string;
    room: string;
    state: DeviceState;
    mode: string;
};

export type Scenario = {
    id: string;
    kind: string;
    name: string;
    state: boolean;
    mode: string;
};

export let account = writable<Account | null>(null);
export let rooms = writable<string[]>([]);
export let devices = writable<Device[]>([]);
export let scenarios = writable<Scenario[]>([]);

export let toast = writable<string>("");
export function notify(message: string): void {
    toast.set(message);
    window.setTimeout(() => {
        if ($toast === message) toast.set("");
    }, 2400);
}

