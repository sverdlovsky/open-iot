<script lang="ts">
    import type { Device } from "$lib/stores";
    import { account } from "$lib/stores";
    import { devices } from "$lib/stores";
    import { rooms } from "$lib/stores";
    import { page } from "$app/state";
    import { goto } from "$app/navigation";
    import Icon from "$lib/Icon.svelte";

    let domain: string = window.location.hostname;
    let title: string = window.location.hostname.split(".")[0];
    title = title.charAt(0).toUpperCase() + title.slice(1);

    let room = $derived(page.url.searchParams.get("room") ?? "All");

    let now = new Date();
    let formattedDate = $derived(
        new Intl.DateTimeFormat("ru-RU", {
            weekday: "long",
            day: "numeric",
            month: "long",
        }).format(now),
    );
    let formattedTime = $derived(
        now.toLocaleTimeString("ru-RU", {
            hour: "2-digit",
            minute: "2-digit",
        }),
    );

    function setRoom(value: string): void {
        const url: URL = page.url;

        url.searchParams.set("room", value);

        goto(url, { replaceState: false });
    }

    function delRoom() {
        let url = page.url;
        url.searchParams.delete("room");
        goto(url);
    }

    function setProfile(value: string): void {
        const url: URL = page.url;

        url.searchParams.set("profile", value);

        goto(url, { replaceState: false });
    }
</script>

<header>
    <nav class="rooms">
        {#each $rooms as r}
            {#if r === "All"}
                <button class:selected={room === r} onclick={() => delRoom()}>
                    {r}
                    <span>{$devices.length}</span>
                </button>
            {:else}
                <button class:selected={room === r} onclick={() => setRoom(r)}>
                    {r}
                </button>
            {/if}
        {/each}
    </nav>

    <div class="clock">
        <strong>{formattedTime}</strong>
        <span>{formattedDate}</span>
    </div>

    <div class="settings">
        <button class="icon-button" aria-label="Notifications">
            <Icon name="bell" size={19} />
            <span class="notification-dot"></span>
        </button>
        {#if $account}
            <button
                class="profile-button"
                onclick={() => setProfile($account.id)}
            >
                <img
                    src={`https://media.${domain}/avatar/${$account.id}/high`}
                    class="avatar"
                    alt=""
                />
                <span class="profile-copy">
                    <b>{$account.name}</b>
                    <small>{$account.role}</small>
                </span>
                <Icon name="chevron" size={15} />
            </button>
        {:else}
            <a
                href={`https://auth.${domain}/?next=https://${domain}`}
                class="login-button"
            >
                Sign in <Icon name="arrow" size={17} />
            </a>
        {/if}
    </div>
</header>

<style>
    header {
        z-index: 5;
        position: fixed;
        min-height: 56px;
        width: min(100%, 1540px);
        display: grid;
        grid-template-columns: 5fr 1fr 5fr;
        align-items: center;
        gap: 32px;
        padding: 0px 64px;
        margin: 16px 0px;
    }

    button {
        outline: none;
        border: none;
        cursor: pointer;
    }

    .rooms {
        min-width: 0;
        display: flex;
        flex-direction: row;
        flex-wrap: wrap;
        gap: 20px;
    }

    .rooms button {
        flex: 0 0 auto;
        padding: 11px 18px;
        border: 0;
        border-radius: 14px;
        background: var(--bg);
        color: #818895;
        box-shadow: var(--raised-soft);
        font-size: 11px;
        font-weight: 600;
        transition:
            color 0.3s ease,
            box-shadow 0.3s ease;
    }

    .rooms button.selected {
        color: var(--violet);
        box-shadow: none;
    }

    .rooms button span {
        display: inline-grid;
        width: 18px;
        height: 18px;
        margin-left: 8px;
        place-items: center;
        border-radius: 50%;
        background: var(--violet);
        color: white;
        font-size: 8px;
    }

    .settings {
        display: flex;
        justify-self: end;
        align-items: center;
        gap: 16px;
    }

    .icon-button {
        position: relative;
        width: 44px;
        height: 44px;
        display: grid;
        border: 0;
        border-radius: 15px;
        place-items: center;
        background: var(--bg);
        color: #89909e;
        box-shadow: var(--raised-soft);
    }

    .notification-dot {
        position: absolute;
        top: 10px;
        right: 10px;
        width: 7px;
        height: 7px;
        border: 2px solid var(--bg);
        border-radius: 50%;
        background: #ff746a;
    }

    .login-button,
    .primary-action {
        border: 0;
        background: var(--violet);
        color: white;
        box-shadow:
            6px 7px 15px rgba(94, 75, 219, 0.25),
            -4px -4px 12px rgba(255, 255, 255, 0.82);
        font-weight: 700;
    }

    .login-button {
        height: 46px;
        padding: 0 20px;
        border-radius: 15px;
        display: flex;
        align-items: center;
        gap: 10px;
        font-size: 12px;
    }

    .login-button:hover,
    .primary-action:hover {
        background: var(--violet-dark);
    }

    .profile-button {
        display: flex;
        align-items: center;
        gap: 10px;
        border: 0;
        background: transparent;
        color: #9298a5;
    }

    .avatar {
        width: 45px;
        height: 45px;
        display: grid;
        place-items: center;
        border-radius: 14px;
        box-shadow: var(--raised-soft);
        font-size: 12px;
        font-weight: 800;
    }

    .profile-copy {
        min-width: 65px;
        display: flex;
        flex-direction: column;
        text-align: left;
    }

    .profile-copy b {
        color: var(--ink);
        font-size: 12px;
    }

    .profile-copy small {
        margin-top: 2px;
        font-size: 9px;
    }

    .status-strip {
        min-height: 132px;
        display: grid;
        grid-template-columns: 1fr auto 1fr;
        align-items: center;
        gap: 28px;
    }

    .clock span,
    .weather-card small {
        color: var(--muted);
        font-size: 9px;
    }

    .clock {
        display: flex;
        flex-direction: column;
        align-items: center;
    }

    .clock strong {
        font-size: 30px;
        letter-spacing: -1.5px;
        line-height: 1.1;
    }

    .clock span {
        margin-top: 4px;
        text-transform: capitalize;
    }

    @media (max-width: 1080px) {
        header {
            gap: 20px;
        }
    }

    @media (max-width: 820px) {
        header {
            align-items: center;
        }

        .rooms {
            order: 0;
        }

        .profile-copy,
        .profile-button > svg {
            display: none;
        }

        .status-strip {
            grid-template-columns: auto 1fr;
        }

        .clock {
            align-items: flex-end;
        }
    }

    @media (max-width: 620px) {
        header {
            padding: 14px 0;
            align-items: flex-start;
            flex-direction: column-reverse;
        }

        .settings {
            width: 100%;
            justify-content: flex-end;
        }

        .rooms {
            width: 100%;
        }

        .status-strip {
            padding: 22px 0;
        }

        .brand small {
            display: none;
        }

        .clock strong {
            font-size: 25px;
        }
    }
</style>
