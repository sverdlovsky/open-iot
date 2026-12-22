<script lang="ts">
  import { page } from "$app/state";
  import { goto } from "$app/navigation";

  let domain = window.location.hostname;

  let id = $derived(page.url.searchParams.get("d"));

  function dDel() {
    let url = page.url;
    url.searchParams.delete("d");
    goto(url);
  }
</script>

{#if id}
  <button class="modal-backdrop" onclick={() => dDel()}>
    <section class="modal" role="dialog" aria-modal="true" tabindex="-1" onmousedown={(event) => event.stopPropagation()}>
      {#if selectedDevice}
        <div class="modal-device-head">
          <span class="device-icon large"><Icon name={selectedDevice.kind} size={30} /></span>
          <div><span class="modal-kicker">{selectedDevice.room}</span><h2>{selectedDevice.name}</h2><p>{selectedDevice.mode}</p></div>
        </div>
        <div class="device-control">
          <span>Питание</span>
          <button
            class="large-power"
            class:on={selectedDevice.state === 'on'}
            class:error={selectedDevice.state === 'unavailable'}
            onclick={(event) => void togglePower(event, selectedDevice!)}
          ><Icon name="power" size={27} /></button>
          <b>{selectedDevice.state === 'on' ? 'Включено' : selectedDevice.state === 'off' ? 'Выключено' : 'Нет связи'}</b>
        </div>
        <div class="control-row"><span>Режим работы</span><button>Автоматический <Icon name="chevron" size={15} /></button></div>
        <div class="control-row"><span>Комната</span><button>{selectedDevice.room} <Icon name="chevron" size={15} /></button></div>
      {:else if modal === 'login'}
        <div class="modal-icon"><Icon name="home" size={28} /></div>
        <span class="modal-kicker">С возвращением</span>
        <h2>Войти в nook</h2>
        <p>Управляйте домом и сценариями с любого устройства.</p>
        <form onsubmit={login}>
          <label>Электронная почта<div class="input-wrap"><Icon name="mail" size={18} /><input type="email" value="alexey@example.ru" required /></div></label>
          <label>Пароль<div class="input-wrap"><Icon name="lock" size={18} /><input type="password" value="password" required /></div></label>
          <button class="primary-action" type="submit">Войти в аккаунт <Icon name="arrow" size={18} /></button>
        </form>
      {:else if modal === 'account'}
        <div class="account-head"><span class="avatar large">АК</span><div><span class="modal-kicker">Аккаунт владельца</span><h2>Алексей Крылов</h2><p>alexey@example.ru</p></div></div>
        <div class="account-list">
          <button><span><Icon name="user" /><i><b>Личные данные</b><small>Имя, почта и телефон</small></i></span><Icon name="chevron" size={17} /></button>
          <button><span><Icon name="bell" /><i><b>Уведомления</b><small>События и безопасность</small></i></span><Icon name="chevron" size={17} /></button>
          <button><span><Icon name="shield" /><i><b>Безопасность</b><small>Пароль и доступы</small></i></span><Icon name="chevron" size={17} /></button>
        </div>
        <button class="logout-button" onclick={() => { loggedIn = false; modal = null }}><Icon name="logout" size={18} /> Выйти из аккаунта</button>
      {:else if modal === 'add'}
        <div class="modal-icon"><Icon name="plus" size={28} /></div>
        <span class="modal-kicker">Автоматическая регистрация</span>
        <h2>Добавить устройство</h2>
        <p>Передайте устройству адрес сервера, admin-email и регистрационный код.</p>
        <div class="registration-code">
          <span>Код регистрации</span>
          <strong>NOOK–82KD–17</strong>
          <small>Действует ещё 09:42</small>
        </div>
        <button class="primary-action" onclick={() => { modal = null; notify('Ожидаем подключение устройства') }}>Начать поиск <Icon name="arrow" size={18} /></button>
      {/if}
    </section>
  </div>
{/if}

<style>
</style>

