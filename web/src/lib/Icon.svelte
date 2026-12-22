<script lang="ts">
    export let name: string;
    export let size = 20;
    export let strokeWidth = 1.8;
    export let stroke = "currentColor";

    if (name === "sun") {
        stroke = "#e8aa35";
    } else if (name === "moon") {
        stroke = "var(--violet)";
    } else if (name === "shield") {
        stroke = "#31a894";
    }
</script>

<svg
    aria-hidden="true"
    viewBox="0 0 24 24"
    width={size}
    height={size}
    fill="none"
    {stroke}
    stroke-width={strokeWidth}
    stroke-linecap="round"
    stroke-linejoin="round"
>
    {#if name === "home"}
        <path d="m3 11 9-8 9 8" /><path d="M5 10v10h14V10M9 20v-6h6v6" />
    {:else if name === "bell"}
        <path d="M18 8a6 6 0 0 0-12 0c0 7-3 7-3 9h18c0-2-3-2-3-9ZM10 21h4" />
    {:else if name === "plus"}
        <path d="M12 5v14M5 12h14" />
    {:else if name === "power"}
        <path d="M12 2v9M6.6 5.8a8 8 0 1 0 10.8 0" />
    {:else if name === "light"}
        <path
            d="M9 18h6M10 22h4M8 14c-1.3-1.1-2-2.7-2-4.4A6 6 0 0 1 12 4a6 6 0 0 1 6 5.6c0 1.7-.7 3.3-2 4.4-.8.7-1 1.2-1 2H9c0-.8-.2-1.3-1-2Z"
        />
    {:else if name === "climate"}
        <path d="M14 14.8V5a2 2 0 0 0-4 0v9.8a4 4 0 1 0 4 0Z" /><path
            d="M12 11v6"
        />
    {:else if name === "speaker"}
        <path d="M5 10v4h4l5 4V6l-5 4H5Z" /><path
            d="M17 9a4 4 0 0 1 0 6M19 6a8 8 0 0 1 0 12"
        />
    {:else if name === "lock"}
        <rect x="4" y="10" width="16" height="11" rx="3" /><path
            d="M8 10V7a4 4 0 0 1 8 0v3M12 14v3"
        />
    {:else if name === "television"}
        <rect x="3" y="5" width="18" height="13" rx="3" /><path
            d="m8 22 4-4 4 4"
        />
    {:else if name === "vacuum"}
        <circle cx="12" cy="13" r="7" /><circle cx="12" cy="13" r="2" /><path
            d="M8 6V3h8v3M8 20h8"
        />
    {:else if name === "socket"}
        <path
            d="M8 12h8M9 8v4M15 8v4M7 4h10a3 3 0 0 1 3 3v10a3 3 0 0 1-3 3H7a3 3 0 0 1-3-3V7a3 3 0 0 1 3-3Z"
        />
    {:else if name === "sun"}
        <circle cx="12" cy="12" r="4" /><path
            d="M12 2v2M12 20v2M2 12h2M20 12h2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M19.1 4.9l-1.4 1.4M6.3 17.7l-1.4 1.4"
        />
    {:else if name === "moon"}
        <path d="M20 15.3A9 9 0 0 1 8.7 4a9 9 0 1 0 11.3 11.3Z" />
    {:else if name === "shield"}
        <path d="M12 22s8-3.5 8-10V5l-8-3-8 3v7c0 6.5 8 10 8 10Z" /><path
            d="m9 12 2 2 4-4"
        />
    {:else if name === "leaf"}
        <path d="M20 4S8 4 5 11c-2 5 3 8 7 6 6-3 8-13 8-13Z" /><path
            d="M4 21c2-5 7-8 12-11"
        />
    {:else if name === "server"}
        <rect x="3" y="3" width="18" height="7" rx="2" /><rect
            x="3"
            y="14"
            width="18"
            height="7"
            rx="2"
        /><path d="M7 6.5h.01M7 17.5h.01M11 6.5h6M11 17.5h6" />
    {:else if name === "wifi"}
        <path
            d="M5 12.5a10 10 0 0 1 14 0M8.5 16a5 5 0 0 1 7 0M12 20h.01M2 9a14 14 0 0 1 20 0"
        />
    {:else if name === "close"}
        <path d="m6 6 12 12M18 6 6 18" />
    {:else if name === "arrow"}
        <path d="M5 12h14M14 7l5 5-5 5" />
    {:else if name === "chevron"}
        <path d="m9 18 6-6-6-6" />
    {:else if name === "mail"}
        <rect x="3" y="5" width="18" height="14" rx="3" /><path
            d="m4 7 8 6 8-6"
        />
    {:else if name === "user"}
        <circle cx="12" cy="8" r="4" /><path d="M4 21a8 8 0 0 1 16 0" />
    {:else if name === "logout"}
        <path d="M10 5H5v14h5M14 8l4 4-4 4M18 12H9" />
    {:else if name === "check"}
        <path d="m5 12 4 4L19 6" />
    {:else if name === "refresh"}
        <path
            d="M20 6v5h-5M4 18v-5h5M18.5 9A7 7 0 0 0 6 6.5L4 9M5.5 15A7 7 0 0 0 18 17.5l2-2.5"
        />
    {/if}
</svg>
