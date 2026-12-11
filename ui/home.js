(function () {
  'use strict';

  var WT = window.WT;
  if (!WT) return;
  var app = WT.$('#wt-app');
  if (!app) return;

  var state = null;
  var pollTimer = null;
  var pendingSend = false;
  var refreshCtrl = null;
  var dial = null;

  var elName = WT.$('#wt-name');
  var elMeta = WT.$('#wt-meta');
  var elStatus = WT.$('#wt-status');
  var elMqtt = WT.$('#wt-mqtt');
  var elPower = WT.$('#wt-power');
  var elModes = WT.$('#wt-modes');
  var elPresets = WT.$('#wt-presets');
  var elFanCard = WT.$('#wt-fan-card');
  var elFans = WT.$('#wt-fans');
  var elLock = WT.$('#wt-lock');
  var elEco = WT.$('#wt-eco');
  var elSwitchAuto = WT.$('#wt-switch-auto');
  var elSchedule = WT.$('#wt-next-sched');
  var elHassWrap = WT.$('#wt-hass-actions');
  var elToast = WT.$('#wt-toast');

  function setToast(msg, kind) {
    if (!elToast) return;
    elToast.textContent = msg || '';
    elToast.className = 'toast' + (kind ? ' ' + kind : '');
  }

  function renderSegmented(container, items, activeVal, onSelect) {
    container.innerHTML = '';
    items.forEach(function (it) {
      var b = document.createElement('button');
      b.type = 'button';
      b.className = 'seg-btn' + (activeVal === it[0] ? ' active' : '');
      b.textContent = it[1];
      b.disabled = !!(state && state.locked && it[2] !== 'allowLocked');
      b.addEventListener('click', function () { onSelect(it[0]); });
      container.appendChild(b);
    });
  }

  function render() {
    if (!state) return;

    var devName = state.idx || 'WThermostat';
    elName.textContent = devName;
    document.title = devName + ' - Thermostat';
    elMeta.textContent = (state.model || '') + ' · v' + (state.version || '') +
      (state.ip ? ' · ' + state.ip : '') +
      (state.mdnsEnabled && state.mdnsHost ? ' · ' + state.mdnsHost : '');

    // Status pill
    var stClass = 'pill';
    var stText = 'Idle';
    if (!state.mcuInit) {
      stClass += ' warn';
      stText = 'MCU Init';
    } else if (!state.power) {
      stText = 'Standby';
    } else if (state.action === 'heating') {
      stClass += ' heat';
      stText = 'Heating';
    } else if (state.action === 'cooling') {
      stClass += ' cool';
      stText = 'Cooling';
    } else if (state.action === 'fan') {
      stClass += ' cool';
      stText = 'Fan';
    } else {
      stClass += ' ok';
      stText = state.mode === 'auto' ? 'Auto' : 'Ready';
    }
    elStatus.className = stClass;
    elStatus.innerHTML = '<span class="dot"></span>' + stText;

    if (elMqtt) {
      if (!state.mqttSupported) {
        elMqtt.hidden = true;
      } else {
        elMqtt.hidden = false;
        elMqtt.className = 'pill ' + (state.mqttConnected ? 'ok' : 'warn');
        elMqtt.innerHTML = '<span class="dot"></span>' + (state.mqttConnected ? 'MQTT Online' : 'MQTT Offline');
      }
    }

    dial.update(state);

    elPower.className = 'power-btn ' + (state.power ? 'is-on' : 'is-off');
    elPower.textContent = state.power ? 'Power On' : 'Power Off';

    var modes = state.modelId === 1
      ? [['off', 'Off'], ['heat', 'Heat'], ['cool', 'Cool'], ['fan_only', 'Fan']]
      : [['off', 'Off'], ['auto', 'Auto'], ['heat', 'Heat']];
    renderSegmented(elModes, modes, state.mode, function (val) {
      sendControl({ mode: val });
    });

    var presets = state.modelId === 1
      ? [['none', 'Manual'], ['away', 'Eco'], ['scheduler', 'Schedule']]
      : [['none', 'Normal'], ['away', 'Eco / Away']];
    renderSegmented(elPresets, presets, state.preset || 'none', function (val) {
      sendControl({ preset: val });
    });

    if (state.modelId === 1) {
      elFanCard.hidden = false;
      renderSegmented(elFans, [
        ['auto', 'Auto'],
        ['low', 'Low'],
        ['medium', 'Med'],
        ['high', 'High']
      ], state.fanMode || 'auto', function (val) {
        sendControl({ fanMode: val });
      });
    } else {
      elFanCard.hidden = true;
    }

    elLock.classList.toggle('active', !!state.locked);
    elLock.setAttribute('aria-pressed', state.locked ? 'true' : 'false');

    elEco.classList.toggle('active', !!state.ecoMode);
    elEco.setAttribute('aria-pressed', state.ecoMode ? 'true' : 'false');

    elSwitchAuto.classList.toggle('active', !!state.switchBackToAuto);
    elSwitchAuto.setAttribute('aria-pressed', state.switchBackToAuto ? 'true' : 'false');

    if (elSchedule) {
      elSchedule.textContent = state.nextSchedule ||
        (state.timeSynced ? 'Schedule active: ' + (state.schedulesMode || 'off') : 'Waiting for NTP time sync');
    }

    if (elHassWrap) {
      elHassWrap.hidden = !(state.mqttSupported && state.hassSupported);
    }
  }

  function abortRefresh() {
    if (refreshCtrl) {
      try { refreshCtrl.abort(); } catch (e) {}
      refreshCtrl = null;
    }
  }

  function stopPolling() {
    if (pollTimer) {
      window.clearInterval(pollTimer);
      pollTimer = null;
    }
    abortRefresh();
  }

  function startPolling() {
    if (!pollTimer) {
      pollTimer = window.setInterval(refresh, 5000);
    }
  }

  if (WT.onLeave) WT.onLeave(stopPolling);

  function sendControl(params) {
    abortRefresh();
    pendingSend = true;
    setToast('Updating...', '');
    WT.postForm('/api/control', params)
      .then(function (next) {
        if (next && typeof next === 'object') {
          state = next;
          render();
        }
        setToast('Saved', 'ok');
      })
      .catch(function (err) {
        setToast('Error: ' + err.message, 'err');
      })
      .finally(function () {
        pendingSend = false;
      });
  }

  function refresh() {
    if (document.hidden || pendingSend || (dial && dial.isDragging())) return;
    abortRefresh();
    refreshCtrl = typeof AbortController === 'function' ? new AbortController() : null;
    WT.getJson('/api/state', refreshCtrl ? { signal: refreshCtrl.signal } : {})
      .then(function (data) {
        refreshCtrl = null;
        if (!pendingSend && !(dial && dial.isDragging())) {
          state = data;
          render();
        }
      })
      .catch(function () {
        refreshCtrl = null;
      });
  }

  dial = window.WTDial.create(WT.$('#wt-dial'), {
    min: 5,
    max: 35,
    step: 0.5,
    onChange: function (val) {
      sendControl({ targetTemperature: val });
    }
  });

  WT.$('#wt-minus').addEventListener('click', function () { dial.stepBy(-1); });
  WT.$('#wt-plus').addEventListener('click', function () { dial.stepBy(1); });
  elPower.addEventListener('click', function () {
    if (!state) return;
    sendControl({ power: state.power ? '0' : '1' });
  });
  elLock.addEventListener('click', function () {
    if (!state) return;
    sendControl({ locked: state.locked ? '0' : '1' });
  });
  elEco.addEventListener('click', function () {
    if (!state) return;
    sendControl({ ecoMode: state.ecoMode ? '0' : '1' });
  });
  elSwitchAuto.addEventListener('click', function () {
    if (!state) return;
    sendControl({ switchBackToAuto: state.switchBackToAuto ? '0' : '1' });
  });

  var btnHassAdd = WT.$('#wt-hass-add');
  var btnHassDel = WT.$('#wt-hass-del');
  if (btnHassAdd) {
    btnHassAdd.addEventListener('click', function () {
      setToast('Publishing HA Discovery...', '');
      WT.postForm('/api/hassdiscovery', { remove: '0' })
        .then(function () { setToast('Home Assistant discovery published', 'ok'); })
        .catch(function (e) { setToast('HA Discovery failed: ' + e.message, 'err'); });
    });
  }
  if (btnHassDel) {
    btnHassDel.addEventListener('click', function () {
      if (!confirm('Remove Home Assistant MQTT discovery topics?')) return;
      WT.postForm('/api/hassdiscovery', { remove: '1' })
        .then(function () { setToast('Home Assistant discovery removed', 'ok'); })
        .catch(function (e) { setToast('Remove failed: ' + e.message, 'err'); });
    });
  }

  var initAttr = app.getAttribute('data-init');
  if (initAttr) {
    try {
      state = JSON.parse(initAttr);
      render();
    } catch (e) {}
  }

  refresh();
  startPolling();
  document.addEventListener('visibilitychange', function () {
    if (document.hidden) {
      stopPolling();
    } else {
      pendingSend = false;
      refresh();
      startPolling();
    }
  });
  window.addEventListener('pageshow', function () {
    pendingSend = false;
    refresh();
    startPolling();
  });
})();
