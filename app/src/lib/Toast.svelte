<script lang="ts">
    import Icon from "$lib/Icon.svelte";
    import { toast } from "$lib/stores";
</script>

<div class="toast" class:visible={$toast}>
    <span><Icon name="check" size={15} /></span>{toast}
</div>

<style>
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
</style>
