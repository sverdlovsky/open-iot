<script lang="ts">
    import Icon from "$lib/Icon.svelte";
    import type { Device } from "$lib/stores";
    import { devices } from "$lib/stores";
    import { notify } from "$lib/stores";
    import { page } from "$app/state";
    import { goto } from "$app/navigation";
    import { get } from "svelte/store";
    import { fly } from "svelte/transition";

    let domain = window.location.hostname;

    let device = $derived(page.url.searchParams.get("device"));
    let selectedDevice = $derived($devices.find((d) => d.id === device));

    async function togglePower(device: Device): Promise<void> {
        if (device.state === "unavailable") {
            notify("This device is currently unavailable");
            return;
        }

        const nextState = device.state === "on" ? "off" : "on";
        $devices = $devices.map((item) =>
            item.id === device.id ? { ...item, state: nextState } : item,
        );
    }

    function delDevice() {
        let url = page.url;
        url.searchParams.delete("device");
        goto(url);
    }
</script>

{#if selectedDevice}
    <dev
        class="modal-backdrop"
        role="presentation"
        onmousedown={() => delDevice()}
        in:fly={{ y: 16, duration: 300 }}
        out:fly={{ y: 16, duration: 300 }}
    >
        <div
            class="modal"
            role="dialog"
            aria-modal="true"
            tabindex="-1"
            onmousedown={(event) => event.stopPropagation()}
        >
            <div class="modal-device-head">
                <span class="device-icon large">
                    <Icon name={selectedDevice.kind} size={30} />
                </span>
                <div>
                    <span class="modal-kicker">{selectedDevice.room}</span>
                    <h2>{selectedDevice.name}</h2>
                    <p>{selectedDevice.mode}</p>
                </div>
            </div>
            <div class="device-control">
                <span>Power</span>
                <button
                    class="large-power"
                    class:on={selectedDevice.state === "on"}
                    class:error={selectedDevice.state === "unavailable"}
                    onclick={() => togglePower(selectedDevice!)}
                >
                    <Icon name="power" size={27} />
                </button>
                <b>
                    {selectedDevice.state === "on"
                        ? "Turned on"
                        : selectedDevice.state === "off"
                          ? "Turned off"
                          : "No connection"}
                </b>
            </div>
            <div class="control-row">
                <span>Mode</span>
                <button>Automatic <Icon name="chevron" size={15} /></button>
            </div>
            <div class="control-row">
                <span>Комната</span>
                <button>
                    {selectedDevice.room}
                    <Icon name="chevron" size={15} />
                </button>
            </div>
        </div>
    </dev>
{/if}

<style>
    input {
        font: inherit;
    }

    .modal-backdrop {
        z-index: 10;
        position: fixed;
        inset: 0;
        padding: 20px;
        display: grid;
        place-items: center;
        background: rgba(55, 60, 72, 0.28);
        backdrop-filter: blur(8px);
        padding: 0;
    }

    .modal {
        position: relative;
        width: min(100%, 440px);
        padding: 34px;
        border-radius: 32px;
        background: var(--bg);
        box-shadow:
            20px 20px 45px rgba(70, 76, 89, 0.28),
            -12px -12px 30px rgba(255, 255, 255, 0.65);
    }

    .modal-icon {
        width: 58px;
        height: 58px;
        margin-bottom: 24px;
        display: grid;
        place-items: center;
        border-radius: 19px;
        background: var(--violet);
        color: white;
        box-shadow: 6px 7px 15px rgba(94, 75, 219, 0.25);
    }

    .modal-kicker {
        color: #9a9faa;
        font-size: 10px;
        font-weight: 700;
        letter-spacing: 1.3px;
        text-transform: uppercase;
    }

    .modal h2 {
        margin: 5px 0 7px;
        font-size: 25px;
        letter-spacing: -1px;
    }

    .modal p {
        margin: 0;
        color: #858c98;
        font-size: 10px;
        line-height: 1.6;
    }

    .modal > p {
        margin-bottom: 25px;
    }

    .modal form {
        display: flex;
        flex-direction: column;
        gap: 16px;
    }

    .modal form label {
        color: #555c68;
        font-size: 9px;
        font-weight: 700;
    }

    .input-wrap {
        height: 48px;
        margin-top: 7px;
        padding: 0 14px;
        display: flex;
        align-items: center;
        gap: 10px;
        border-radius: 14px;
        color: #969da9;
        box-shadow: var(--inset);
    }

    .input-wrap input {
        width: 100%;
        border: 0;
        outline: 0;
        background: transparent;
        color: #343946;
        font-size: 11px;
    }

    .primary-action {
        width: 100%;
        height: 49px;
        margin-top: 4px;
        display: flex;
        align-items: center;
        justify-content: center;
        gap: 9px;
        border-radius: 15px;
        font-size: 10px;
    }

    .account-head,
    .modal-device-head {
        margin: 4px 0 28px;
        padding-right: 35px;
        display: flex;
        align-items: center;
        gap: 16px;
    }

    .avatar.large,
    .device-icon.large {
        flex: 0 0 auto;
        width: 66px;
        height: 66px;
        border-radius: 21px;
        font-size: 17px;
    }

    .account-head h2,
    .modal-device-head h2 {
        margin: 4px 0 1px;
        font-size: 20px;
    }

    .account-list {
        display: flex;
        flex-direction: column;
        gap: 11px;
    }

    .account-list button,
    .control-row {
        border: 0;
        border-radius: 16px;
        background: var(--bg);
        box-shadow: var(--raised-soft);
    }

    .account-list button {
        padding: 13px 15px;
        display: flex;
        align-items: center;
        justify-content: space-between;
        color: #949aa6;
        text-align: left;
    }

    .account-list button > span {
        display: flex;
        align-items: center;
        gap: 12px;
    }

    .account-list i {
        display: flex;
        flex-direction: column;
        font-style: normal;
    }

    .account-list b {
        color: #484e5a;
        font-size: 10px;
    }

    .account-list small {
        margin-top: 2px;
        font-size: 8px;
    }

    .logout-button {
        margin: 24px auto 0;
        display: flex;
        align-items: center;
        gap: 8px;
        border: 0;
        background: transparent;
        color: #dd6d69;
        font-size: 10px;
        font-weight: 700;
    }

    .registration-code {
        margin-bottom: 20px;
        padding: 22px;
        display: flex;
        flex-direction: column;
        align-items: center;
        border-radius: 20px;
        box-shadow: var(--inset);
    }

    .registration-code span,
    .registration-code small {
        color: #9299a5;
        font-size: 8px;
    }

    .registration-code strong {
        margin: 9px 0 5px;
        color: var(--violet);
        font-size: 21px;
        letter-spacing: 1.5px;
    }

    .device-control {
        margin: 20px 0;
        padding: 20px;
        display: flex;
        flex-direction: column;
        align-items: center;
        border-radius: 20px;
        box-shadow: var(--inset);
    }

    .device-control > span {
        color: #979da8;
        font-size: 9px;
    }

    .device-control > b {
        margin-top: 9px;
        font-size: 10px;
    }

    .large-power {
        width: 60px;
        height: 60px;
        margin-top: 14px;
        display: grid;
        place-items: center;
        border: 0;
        border-radius: 50%;
        background: var(--bg);
        color: #9ca2ac;
        box-shadow: var(--raised-soft);
        transition:
            color 0.2s ease,
            text-shadow 0.2s ease;
    }

    .large-power.on {
        color: var(--green);
        text-shadow: 0 0 10px rgba(50, 182, 159, 0.7);
    }

    .large-power.error {
        color: var(--red);
        text-shadow: 0 0 10px rgba(228, 97, 97, 0.7);
    }

    .control-row {
        min-height: 50px;
        margin-top: 12px;
        padding: 0 15px;
        display: flex;
        align-items: center;
        justify-content: space-between;
        color: #747b87;
        font-size: 9px;
    }

    .control-row button {
        display: flex;
        align-items: center;
        gap: 7px;
        border: 0;
        background: transparent;
        color: #4f5663;
        font-size: 9px;
        font-weight: 700;
    }

    .toast {
        position: fixed;
        left: 50%;
        bottom: 28px;
        z-index: 150;
        padding: 11px 16px 11px 11px;
        display: flex;
        align-items: center;
        gap: 10px;
        border-radius: 14px;
        background: #303542;
        color: white;
        box-shadow: 8px 8px 20px rgba(65, 70, 82, 0.3);
        font-size: 10px;
        opacity: 0;
        pointer-events: none;
        transform: translate(-50%, 90px);
        transition: 0.3s ease;
    }

    .toast.visible {
        opacity: 1;
        transform: translate(-50%, 0);
    }

    .toast > span {
        width: 25px;
        height: 25px;
        display: grid;
        place-items: center;
        border-radius: 8px;
        background: var(--green);
    }

    @media (max-width: 620px) {
        .modal {
            padding: 28px 22px;
        }
    }
</style>
