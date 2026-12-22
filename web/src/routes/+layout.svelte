<script lang="ts">
    import "../app.css";
    import Toast from "$lib/Toast.svelte";
    import DeviceModal from "$lib/modals/Switch.svelte";
    import Header from "$lib/Header.svelte";

    let title: string = window.location.hostname.split(".")[0];
    title = title.charAt(0).toUpperCase() + title.slice(1);
</script>

<svelte:head>
    <link rel="icon" href="/svg/favicon.png" />
    <title>{title}</title>
</svelte:head>

<slot />

<Header />

<DeviceModal />

<Toast />
