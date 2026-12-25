<script lang="ts">
    import Icon from "$lib/Icon.svelte";
    import { rooms } from "$lib/stores";
    import type { Account } from "$lib/stores";
    import { account } from "$lib/stores";
    import type { Device } from "$lib/stores";
    import { devices } from "$lib/stores";
    import type { Scenario } from "$lib/stores";
    import { scenarios } from "$lib/stores";
    import { notify } from "$lib/stores";
    import { fetchDevices } from "$lib/api";
    import { page } from "$app/state";
    import { goto } from "$app/navigation";

    let room = $derived(page.url.searchParams.get("room") ?? "All");
    let device = $derived(page.url.searchParams.get("device"));

    const bars = [34, 52, 42, 70, 58, 82, 48];
    account.set({
        id: "1",
        name: "Sverdlovsky",
        role: "Owner",
    });
    devices.set([
        {
            id: "1",
            name: "Lights",
            room: "Living room",
            kind: "light",
            state: "on",
            mode: "Warm light · 68%",
        },
        {
            id: "2",
            name: "Split",
            room: "Living room",
            kind: "climate",
            state: "on",
            mode: "22 °C · Auto",
        },
        {
            id: "3",
            name: "Speaker",
            room: "Kitchen",
            kind: "speaker",
            state: "off",
            mode: "Pause",
        },
        {
            id: "4",
            name: "Smart lock",
            room: "Entryway",
            kind: "lock",
            state: "on",
            mode: "Closed · Battery 82%",
        },
        {
            id: "5",
            name: "TV",
            room: "Bedroom",
            kind: "television",
            state: "off",
            mode: "Off",
        },
        {
            id: "6",
            name: "Broomba",
            room: "Living room",
            kind: "vacuum",
            state: "unavailable",
            mode: "No connection",
        },
    ]);
    const unique = Array.from(new Set($devices.map((d) => d.room)));
    rooms.set(["All", ...unique]);
    scenarios.set([
        {
            id: "1",
            name: "Good morning Night City",
            kind: "sun",
            state: false,
            mode: "Lights · Split · Music",
        },
        {
            id: "2",
            name: "Away",
            kind: "shield",
            state: false,
            mode: "Turn everything off",
        },
        {
            id: "3",
            name: "Oyasumi",
            kind: "moon",
            state: false,
            mode: "Silent mode · 20 °C",
        },
    ]);

    let energySaving = $state(true);
    let apiConnected = $state(false);
    let refreshing = $state(false);
    let indoorTemperature = $state<number | null>(null);
    let outdoorTemperature = $state<number | null>(null);

    let activeCount = $derived(
        $devices.filter((device) => device.state === "on").length,
    );
    let unavailableCount = $derived(
        $devices.filter((device) => device.state === "unavailable").length,
    );

    function activateScene(name: string): void {
        notify(`Scenario ${name} is active`);
    }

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

    function setAdd(): void {
        const url: URL = page.url;

        url.searchParams.set("add", "true");

        goto(url, { replaceState: false });
    }

    function setDevice(event: Event, value: string): void {
        event.preventDefault();

        const url: URL = page.url;

        url.searchParams.set("device", value);

        goto(url, { replaceState: false });
    }

    function formatTemperature(value: number | null): string {
        if (value === null || Number.isNaN(value)) {
            return "--";
        }
        const sign = value > 0 ? "+" : "";
        return `${sign}${value.toFixed(1)}\u00b0`;
    }

    async function loadNodeData(): Promise<void> {
        refreshing = true;
        try {
            const data = await fetchDevices();
            indoorTemperature = data.indoor_temperature;
            outdoorTemperature = data.outdoor_temperature;
            apiConnected = true;
        } catch (err) {
            console.error("Failed to load Node data", err);
            apiConnected = false;
        } finally {
            refreshing = false;
        }
    }

    $effect(() => {
        void loadNodeData();
        const timer = window.setInterval(() => {
            void loadNodeData();
        }, 60_000);
        return () => window.clearInterval(timer);
    });
</script>

<main>
    <div class="dashboard">
        <section class="devices-section">
            <div class="section-heading">
                <div>
                    <h1>Devices</h1>
                    <span>
                        {activeCount} enabled · {unavailableCount} unavailable
                    </span>
                </div>
                <button class="add-button" onclick={() => setAdd()}>
                    <Icon name="plus" size={18} /> Add
                </button>
            </div>

            <div class="device-grid">
                {#each $devices as d (d.id)}
                    {#if room === "All" || d.room === room}
                        <button
                            class="device-card"
                            class:selected={device === d.id}
                            class:unavailable={d.state === "unavailable"}
                            onclick={() => togglePower(d)}
                            oncontextmenu={(event) => setDevice(event, d.id)}
                        >
                            <span class="device-top">
                                <span class="device-icon">
                                    <Icon name={d.kind} size={25} />
                                </span>
                                <span
                                    class="power-button"
                                    class:on={d.state === "on"}
                                    class:error={d.state === "unavailable"}
                                    role="button"
                                    tabindex="0"
                                    aria-label={`${
                                        d.state === "on"
                                            ? "Turn off"
                                            : "Turn on"
                                    } ${d.name}`}
                                    onkeydown={(event) => {
                                        if (
                                            event.key === "Enter" ||
                                            event.key === " "
                                        )
                                            togglePower(d);
                                    }}
                                    onclick={() => togglePower(d)}
                                >
                                    <Icon
                                        name="power"
                                        size={21}
                                        strokeWidth={2}
                                    />
                                </span>
                            </span>
                            <span class="device-copy">
                                <small>{d.room}</small>
                                <b>{d.name}</b>
                                <span
                                    class:state-error={d.state ===
                                        "unavailable"}
                                >
                                    {d.mode}
                                </span>
                            </span>
                        </button>
                    {/if}
                {/each}
            </div>
        </section>

        <aside class="scenes-section">
            <div class="weather-card">
                <span class="weather-icon"><Icon name="sun" size={24} /></span>
                <span><strong>{formatTemperature(indoorTemperature)}</strong><small>Inside</small></span>
                <i></i>
                <span><strong>{formatTemperature(outdoorTemperature)}</strong><small>Outside</small></span>
            </div>

            <div class="section-heading scene-heading">
                <div><h2>Scenarios</h2></div>
                <button class="small-round" aria-label="Add scenario">
                    <Icon name="plus" size={17} /></button
                >
            </div>

            <div class="scenes">
                {#each $scenarios as s (s.id)}
                    <button
                        class="scene-card"
                        onclick={() => activateScene(s.id)}
                    >
                        <span class="scene-icon"><Icon name={s.kind} /></span>
                        <span>
                            <b>{s.name}</b>
                            <small>{s.mode}</small>
                        </span>
                        <Icon name="chevron" size={17} />
                    </button>
                {/each}
            </div>
        </aside>
    </div>

    <section class="reports">
        <div class="reports-heading">
            <div>
                <h2>Home status</h2>
                <span>Today's report</span>
            </div>
            <button onclick={() => void loadNodeData()} disabled={refreshing}>
                <Icon name="refresh" size={16} />
                {refreshing ? "Refreshing..." : "Refresh"}
            </button>
        </div>

        <div class="reports-grid">
            <article class="energy-card">
                <div class="energy-title">
                    <span class="report-icon green"
                        ><Icon name="leaf" size={19} /></span
                    >
                    <div>
                        <b>Power saving</b><small>Smart consumption</small>
                    </div>
                    <button
                        class="switch"
                        class:on={energySaving}
                        onclick={() => (energySaving = !energySaving)}
                        aria-label="Power saving"
                        aria-pressed={energySaving}><span></span></button
                    >
                </div>
                <div class="energy-value">
                    <strong>8,4</strong>
                    <span>kW/h<br />today</span>
                    <em>−12%</em>
                </div>
                <div class="chart-bars" aria-label="Last week consumption">
                    {#each bars as height, index}
                        <i class:peak={index === 5} style={`height: ${height}%`}
                        ></i>
                    {/each}
                </div>
                <div class="chart-labels">
                    {#each ["Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"] as day}
                        <span>{day}</span>
                    {/each}
                </div>
            </article>

            <article class="server-card">
                <div class="energy-title">
                    <span class="report-icon violet"
                        ><Icon name="server" size={19} /></span
                    >
                    <div>
                        <b>Home server</b>
                        <small>local net</small>
                    </div>
                    <span class:online={apiConnected} class="server-status">
                        {apiConnected ? "API available" : "Demo-mode"}
                    </span>
                </div>
                <div class="server-metrics">
                    <div>
                        <span>Devices</span>
                        <strong>{$devices.length}</strong>
                        <small>{unavailableCount} without connection</small>
                    </div>
                    <div>
                        <span>Network</span>
                        <strong>24/7</strong>
                        <small>Stable</small>
                    </div>
                    <div>
                        <span>System</span>
                        <strong>18%</strong>
                        <small>CPU load</small>
                    </div>
                </div>
                <div class="server-foot">
                    <span>
                        <Icon name="wifi" size={15} /> Device registration is active
                    </span>
                    <small>localdomain.local</small>
                </div>
            </article>
        </div>
    </section>
</main>

<style>
    main {
        width: min(100%, 1540px);
        min-height: 100vh;
        margin: 80px 0px;
        padding: 0 clamp(24px, 4vw, 64px) 64px;
    }

    button {
        font: inherit;
    }

    button {
        color: inherit;
        cursor: pointer;
    }

    .small-round {
        display: grid;
        border: 0;
        place-items: center;
        background: var(--bg);
        color: #89909e;
        box-shadow: var(--raised-soft);
    }

    .weather-card {
        justify-self: end;
        align-self: end;
        width: 270px;
        height: 76px;
        padding: 13px 16px;
        display: flex;
        align-items: center;
        gap: 12px;
        border-radius: 22px;
        box-shadow: var(--raised);
        margin-bottom: 48px;
        margin-left: 32px;
    }

    .weather-card > span:not(.weather-icon) {
        display: flex;
        flex-direction: column;
    }

    .weather-card strong {
        font-size: 18px;
        line-height: 1.25;
    }

    .weather-card i {
        width: 1px;
        height: 34px;
        margin: 0 3px;
        background: #d1d6dd;
    }

    .weather-card small {
        color: var(--muted);
        font-size: 9px;
    }

    .weather-icon {
        width: 48px;
        height: 48px;
        display: grid;
        place-items: center;
        border-radius: 16px;
        color: #eab03f;
        box-shadow: var(--inset);
    }

    .status-strip {
        min-height: 132px;
        display: grid;
        grid-template-columns: 1fr auto 1fr;
        align-items: center;
        gap: 28px;
    }

    .dashboard {
        display: grid;
        grid-template-columns: minmax(620px, 1fr) 300px;
        gap: 38px;
        align-items: start;
        margin-top: 12px;
    }

    .section-heading,
    .reports-heading {
        min-height: 40px;
        margin-bottom: 18px;
        display: flex;
        align-items: center;
        justify-content: space-between;
    }

    .section-heading > div,
    .reports-heading > div {
        display: flex;
        align-items: baseline;
        gap: 12px;
    }

    .section-heading h1,
    .section-heading h2,
    .reports-heading h2 {
        margin: 0;
        font-size: 18px;
        letter-spacing: -0.5px;
    }

    .section-heading span,
    .reports-heading span {
        color: #999faa;
        font-size: 10px;
    }

    .add-button,
    .reports-heading button {
        min-height: 38px;
        padding: 0 14px;
        display: flex;
        align-items: center;
        gap: 7px;
        border: 0;
        border-radius: 13px;
        background: var(--bg);
        color: #626a77;
        box-shadow: var(--raised-soft);
        font-size: 10px;
        font-weight: 700;
    }

    .reports-heading button:disabled {
        cursor: wait;
        opacity: 0.65;
    }

    .device-grid {
        display: grid;
        grid-template-columns: repeat(3, minmax(0, 1fr));
        gap: 20px;
    }

    .device-card {
        min-height: 185px;
        padding: 20px;
        display: flex;
        flex-direction: column;
        justify-content: space-between;
        border: 0;
        border-radius: 27px;
        background: var(--bg);
        box-shadow: var(--raised);
        text-align: left;
        transition:
            transform 0.2s ease,
            box-shadow 0.2s ease;
    }

    .device-card:hover {
        box-shadow: var(--raised-soft);
    }

    .device-card.selected {
        box-shadow: none;
    }

    .device-top {
        display: flex;
        align-items: center;
        justify-content: space-between;
    }

    .device-icon {
        width: 50px;
        height: 50px;
        display: grid;
        place-items: center;
        border-radius: 16px;
        color: #9299a5;
        box-shadow: var(--inset);
    }

    .power-button {
        width: 42px;
        height: 42px;
        display: grid;
        place-items: center;
        border-radius: 50%;
        color: #9ca2ac;
        box-shadow: var(--inset);
        transition:
            color 0.2s ease,
            text-shadow 0.2s ease;
    }

    .power-button.on {
        color: #32b69f;
        text-shadow:
            0 0 8px rgba(50, 182, 159, 0.7),
            0 0 18px rgba(50, 182, 159, 0.38);
    }

    .power-button.error {
        color: var(--red);
        text-shadow:
            0 0 8px rgba(228, 97, 97, 0.72),
            0 0 18px rgba(228, 97, 97, 0.4);
    }

    .power-button:focus-visible {
        outline: 2px solid var(--violet);
        outline-offset: 3px;
    }

    .device-copy {
        display: flex;
        flex-direction: column;
    }

    .device-copy small {
        margin-bottom: 5px;
        color: #a0a5af;
        font-size: 9px;
    }

    .device-copy b {
        font-size: 13px;
        letter-spacing: -0.2px;
    }

    .device-copy > span {
        margin-top: 6px;
        color: #8e95a1;
        font-size: 9px;
    }

    .device-copy .state-error {
        color: var(--red);
    }

    .scene-heading > div {
        display: block;
    }

    .small-round {
        width: 36px;
        height: 36px;
        border-radius: 12px;
    }

    .scenes {
        display: flex;
        flex-direction: column;
        gap: 15px;
    }

    .scene-card {
        width: 100%;
        min-height: 70px;
        padding: 13px 14px;
        display: flex;
        align-items: center;
        gap: 13px;
        border: 0;
        border-radius: 21px;
        background: var(--bg);
        color: #9299a6;
        box-shadow: var(--raised-soft);
        text-align: left;
        transition: transform 0.2s ease;
    }

    .scene-card:hover {
        transform: translateX(3px);
    }

    .scene-card > span:nth-child(2) {
        flex: 1;
        display: flex;
        flex-direction: column;
    }

    .scene-card b {
        margin-bottom: 3px;
        color: #3b414e;
        font-size: 11px;
    }

    .scene-card small {
        font-size: 8px;
    }

    .scene-icon,
    .report-icon {
        display: grid;
        place-items: center;
        box-shadow: var(--inset);
    }

    .scene-icon {
        width: 43px;
        height: 43px;
        border-radius: 14px;
    }

    .reports {
        margin-top: 52px;
    }

    .reports-grid {
        display: grid;
        grid-template-columns: minmax(300px, 0.8fr) minmax(440px, 1.2fr);
        gap: 24px;
    }

    .energy-card,
    .server-card {
        min-height: 246px;
        padding: 22px;
        border-radius: 25px;
        box-shadow: var(--raised);
    }

    .energy-title {
        display: flex;
        align-items: center;
        gap: 11px;
    }

    .report-icon {
        width: 38px;
        height: 38px;
        border-radius: 12px;
    }

    .report-icon.green {
        color: #2fa88e;
    }

    .report-icon.violet {
        color: var(--violet);
    }

    .energy-title > div {
        flex: 1;
        display: flex;
        flex-direction: column;
    }

    .energy-title b {
        font-size: 10px;
    }

    .energy-title small {
        margin-top: 2px;
        color: #9ba1ac;
        font-size: 8px;
    }

    .switch {
        width: 40px;
        height: 23px;
        padding: 3px;
        border: 0;
        border-radius: 30px;
        background: #d8dde4;
        box-shadow: var(--inset);
        transition: color 0.3s ease;
    }

    .switch span {
        display: block;
        width: 17px;
        height: 17px;
        border-radius: 50%;
        background: #f3f5f7;
        box-shadow: 2px 2px 4px rgba(143, 151, 165, 0.55);
        transition: transform 0.22s ease;
    }

    .switch.on {
        background: var(--violet);
    }

    .switch.on span {
        transform: translateX(17px);
    }

    .energy-value {
        margin: 23px 0 13px;
        display: flex;
        align-items: center;
    }

    .energy-value strong {
        font-size: 31px;
        letter-spacing: -1.5px;
    }

    .energy-value span {
        margin-left: 7px;
        color: #9299a5;
        font-size: 8px;
        line-height: 1.35;
    }

    .energy-value em {
        margin-left: auto;
        padding: 5px 7px;
        border-radius: 8px;
        background: rgba(47, 168, 142, 0.1);
        color: #279d83;
        font-size: 9px;
        font-style: normal;
    }

    .chart-bars {
        height: 56px;
        display: flex;
        align-items: end;
        gap: 8px;
    }

    .chart-bars i {
        flex: 1;
        min-height: 8px;
        border-radius: 5px;
        background: #cfd4dc;
        box-shadow:
            inset 1px 1px 2px rgba(157, 165, 177, 0.4),
            inset -1px -1px 2px white;
    }

    .chart-bars i.peak {
        background: var(--violet);
    }

    .chart-labels {
        margin-top: 7px;
        display: flex;
        justify-content: space-around;
        color: #a1a6af;
        font-size: 7px;
    }

    .server-status {
        padding: 6px 9px;
        border-radius: 9px;
        background: rgba(228, 97, 97, 0.1);
        color: var(--red);
        font-size: 8px;
        font-weight: 700;
    }

    .server-status.online {
        background: rgba(47, 168, 142, 0.1);
        color: #279d83;
    }

    .server-metrics {
        margin-top: 26px;
        display: grid;
        grid-template-columns: repeat(3, 1fr);
    }

    .server-metrics > div {
        padding: 0 20px;
        display: flex;
        flex-direction: column;
        border-right: 1px solid #d2d7de;
    }

    .server-metrics > div:first-child {
        padding-left: 0;
    }

    .server-metrics > div:last-child {
        border: 0;
    }

    .server-metrics span,
    .server-metrics small {
        color: #9299a5;
        font-size: 8px;
    }

    .server-metrics strong {
        margin: 6px 0 2px;
        font-size: 25px;
        letter-spacing: -1px;
    }

    .server-foot {
        margin-top: 25px;
        padding-top: 15px;
        display: flex;
        align-items: center;
        justify-content: space-between;
        border-top: 1px solid #d2d7de;
        color: #838a96;
    }

    .server-foot span {
        display: flex;
        align-items: center;
        gap: 7px;
        font-size: 8px;
    }

    .server-foot small {
        color: #a1a6b0;
        font-size: 8px;
    }

    @keyframes fade {
        from {
            opacity: 0;
        }
    }

    @keyframes rise {
        from {
            opacity: 0;
            transform: translateY(16px) scale(0.98);
        }
    }

    @media (max-width: 1080px) {
        main {
            padding-inline: 28px;
        }

        .dashboard {
            grid-template-columns: minmax(500px, 1fr) 270px;
            gap: 26px;
        }

        .device-grid {
            grid-template-columns: repeat(2, minmax(0, 1fr));
        }

        .device-card {
            min-height: 174px;
        }

        .reports-grid {
            grid-template-columns: 1fr 1.15fr;
        }
    }

    @media (max-width: 820px) {
        main {
            padding: 0 20px 48px;
        }

        .weather-card {
            grid-column: 1 / -1;
            width: 100%;
            min-width: 0;
        }

        .dashboard {
            grid-template-columns: 1fr;
        }

        .scenes-section {
            margin-top: 12px;
        }

        .scenes {
            display: grid;
            grid-template-columns: repeat(3, 1fr);
        }

        .scene-card {
            min-height: 116px;
            flex-direction: column;
            align-items: flex-start;
        }

        .scene-card > svg {
            display: none;
        }

        .reports-grid {
            grid-template-columns: 1fr;
        }
    }

    @media (max-width: 620px) {
        .device-grid {
            grid-template-columns: repeat(2, minmax(0, 1fr));
            gap: 14px;
        }

        .device-card {
            min-height: 170px;
            padding: 16px;
            border-radius: 23px;
        }

        .device-icon {
            width: 45px;
            height: 45px;
        }

        .power-button {
            width: 38px;
            height: 38px;
        }

        .scenes {
            grid-template-columns: 1fr;
        }

        .scene-card {
            min-height: 70px;
            flex-direction: row;
            align-items: center;
        }

        .server-metrics > div {
            padding: 0 10px;
        }
    }

    @media (max-width: 390px) {
        .device-grid {
            grid-template-columns: 1fr;
        }

        .weather-card {
            gap: 8px;
        }
    }

    @media (prefers-reduced-motion: reduce) {
        *,
        *::before,
        *::after {
            animation-duration: 0.01ms !important;
            transition-duration: 0.01ms !important;
        }
    }
</style>
