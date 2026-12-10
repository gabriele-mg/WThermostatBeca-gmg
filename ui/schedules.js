(function () {
  'use strict';

  var WT = window.WT;
  if (!WT) return;
  var root = WT.$('#wt-sched-app');
  if (!root) return;

  var DAYS = [
    { id: 'w', tab: 'Workdays (1-5)', title: 'Workdays (Mon-Fri)' },
    { id: 'a', tab: 'Saturday (6)', title: 'Saturday' },
    { id: 'u', tab: 'Sunday (7)', title: 'Sunday' }
  ];
  var DEFAULTS = {
    w: [['06:00', 20.0], ['08:00', 16.0], ['11:30', 16.0], ['13:30', 16.0], ['17:00', 22.0], ['22:00', 16.0]],
    a: [['06:00', 20.0], ['08:00', 20.0], ['11:30', 20.0], ['13:30', 20.0], ['17:00', 20.0], ['22:00', 16.0]],
    u: [['06:00', 20.0], ['08:00', 20.0], ['11:30', 20.0], ['13:30', 20.0], ['17:00', 20.0], ['22:00', 16.0]]
  };

  var step = 0.5;
  var minTemp = 5;
  var maxTemp = 35;
  var activeDay = 'w';
  var initialSnap = null;
  var undoSnap = null;
  var inflightCtrl = null;
  var saving = false;

  function abortInflight() {
    if (inflightCtrl) {
      try { inflightCtrl.abort(); } catch (e) {}
      inflightCtrl = null;
    }
  }
  if (WT.onLeave) WT.onLeave(abortInflight);

  function parseMinutes(val) {
    var m = /^(\d{1,2}):(\d{2})(?::\d{2})?$/.exec((val || '').trim());
    if (!m) return NaN;
    var h = parseInt(m[1], 10);
    var mn = parseInt(m[2], 10);
    if (h < 0 || h > 23 || mn < 0 || mn > 59) return NaN;
    return h * 60 + mn;
  }

  function normTime(val) {
    var m = /^(\d{1,2}):(\d{2})(?::\d{2})?$/.exec((val || '').trim());
    if (!m) return (val || '').trim();
    var h = parseInt(m[1], 10);
    var mn = parseInt(m[2], 10);
    if (h < 0 || h > 23 || mn < 0 || mn > 59) return (val || '').trim();
    return (h < 10 ? '0' : '') + h + ':' + (mn < 10 ? '0' : '') + mn;
  }

  function parseTemp(raw) {
    var s = String(raw === undefined || raw === null ? '' : raw).trim().replace(/,/g, '.');
    if (!/^\d+(?:\.\d+)?$/.test(s)) return NaN;
    return parseFloat(s);
  }

  function snapTemp(val) {
    var clamped = Math.min(maxTemp, Math.max(minTemp, val));
    var snapped = Math.round(clamped / step) * step;
    return Number(snapped.toFixed(1));
  }

  function tempColor(t) {
    if (isNaN(t)) return '#475569';
    if (t <= 17) return '#0284c7';
    if (t <= 19.5) return '#0d9488';
    if (t <= 21.5) return '#d97706';
    return '#ea580c';
  }

  function dayLabel(d) {
    for (var i = 0; i < DAYS.length; i++) {
      if (DAYS[i].id === d) return DAYS[i].title;
    }
    return d;
  }

  function getField(key) {
    return root.querySelector('[data-key="' + key + '"]');
  }

  function captureSnapshot() {
    var snap = {};
    WT.$$('[data-key]', root).forEach(function (inp) {
      snap[inp.getAttribute('data-key')] = inp.value;
    });
    return snap;
  }

  function applySnapshot(snap) {
    if (!snap) return;
    Object.keys(snap).forEach(function (k) {
      var el = getField(k);
      if (!el) return;
      var v = snap[k];
      if (k.slice(-1) === 'h') {
        el.value = normTime(String(v));
      } else {
        var n = parseTemp(v);
        el.value = isNaN(n) ? String(v) : n.toFixed(1);
      }
    });
    validateAndRenderAll(false);
  }

  function setStatus(msg, kind) {
    var toast = WT.$('#sched-toast', root);
    if (!toast) return;
    toast.textContent = msg || '';
    toast.className = 'toast' + (kind ? ' ' + kind : '');
  }

  function validateDay(day) {
    var bar = root.querySelector('.timeline[data-day="' + day + '"]');
    var periods = [];
    var prevMin = -1;
    var firstErr = null;

    for (var p = 1; p <= 6; p++) {
      var row = root.querySelector('.schedule-period[data-day="' + day + '"][data-period="' + p + '"]');
      var hInp = getField(day + p + 'h');
      var tInp = getField(day + p + 't');
      var hVal = hInp ? hInp.value : '';
      var mins = parseMinutes(hVal);
      var temp = parseTemp(tInp ? tInp.value : '');
      var rowMsg = null;

      if (isNaN(mins)) {
        rowMsg = dayLabel(day) + ' P' + p + ': enter valid HH:MM time.';
      } else if (mins < prevMin) {
        var prevStr = periods[periods.length - 1].hStr;
        rowMsg = dayLabel(day) + ' P' + p + ' (' + normTime(hVal) + ') must be >= P' + (p - 1) + ' (' + prevStr + ').';
      } else if (isNaN(temp) || temp < minTemp || temp > maxTemp) {
        rowMsg = dayLabel(day) + ' P' + p + ': temperature must be ' + minTemp + '–' + maxTemp + '°C.';
      }

      if (row) row.classList.toggle('invalid', !!rowMsg);
      if (rowMsg && !firstErr) firstErr = rowMsg;
      if (!isNaN(mins)) prevMin = mins;
      periods.push({ p: p, mins: mins, temp: temp, hStr: normTime(hVal), bad: !!rowMsg });
    }

    if (bar) {
      if (firstErr) {
        bar.innerHTML = '<div class="timeline-seg" style="width:100%;background:var(--danger)">Invalid order or value</div>';
      } else {
        var segs = '';
        for (var i = 0; i < periods.length; i++) {
          var cur = periods[i];
          var nextMins = i < 5 ? periods[i + 1].mins : 1440;
          var span = Math.max(0, nextMins - cur.mins);
          if (i === 0 && cur.mins > 0) {
            var wrapPct = (cur.mins / 1440) * 100;
            segs += '<div class="timeline-seg" style="width:' + wrapPct.toFixed(2) + '%;background:' +
              tempColor(periods[5].temp) + '" title="00:00-' + cur.hStr + ': ' + periods[5].temp.toFixed(1) + '°C">' +
              (wrapPct >= 14 ? periods[5].temp.toFixed(1) + '°' : '') + '</div>';
          }
          var pct = (span / 1440) * 100;
          if (pct > 0) {
            var segLabel = pct >= 20 ? ('P' + cur.p + ' · ' + cur.temp.toFixed(1) + '°') : (pct >= 7 ? ('P' + cur.p) : '');
            segs += '<div class="timeline-seg" style="width:' + pct.toFixed(2) + '%;background:' +
              tempColor(cur.temp) + '" title="' + cur.hStr + ': ' + cur.temp.toFixed(1) + '°C">' + segLabel + '</div>';
          }
        }
        bar.innerHTML = segs;
      }
    }

    return firstErr;
  }

  function validateAndRenderAll(focusError) {
    var firstErrDay = null;
    var errors = [];
    DAYS.forEach(function (d) {
      var err = validateDay(d.id);
      if (err) {
        if (!firstErrDay) firstErrDay = d.id;
        errors.push(err);
      }
    });
    var banner = WT.$('#sched-error', root);
    if (banner) {
      if (errors.length === 0) {
        banner.hidden = true;
        banner.textContent = '';
      } else {
        banner.hidden = false;
        banner.textContent = errors[0];
        if (focusError && firstErrDay) {
          switchTab(firstErrDay);
          try { banner.scrollIntoView({ behavior: 'smooth', block: 'nearest' }); } catch (e) {}
        }
      }
    }
    return errors.length === 0;
  }

  function switchTab(day) {
    activeDay = day;
    WT.$$('.sched-tab', root).forEach(function (t) {
      t.classList.toggle('active', t.getAttribute('data-day') === day);
    });
    WT.$$('.sched-panel', root).forEach(function (p) {
      p.classList.toggle('active', p.getAttribute('data-day') === day);
    });
  }

  function copyDay(fromDay, toDay) {
    undoSnap = captureSnapshot();
    for (var p = 1; p <= 6; p++) {
      ['h', 't'].forEach(function (suf) {
        var src = getField(fromDay + p + suf);
        var dst = getField(toDay + p + suf);
        if (src && dst) dst.value = src.value;
      });
    }
    switchTab(toDay);
    validateAndRenderAll(false);
    setStatus('Copied ' + dayLabel(fromDay) + ' to ' + dayLabel(toDay) + ' (tap Save to apply)', '');
  }

  function loadDefaults() {
    undoSnap = captureSnapshot();
    var snap = {};
    DAYS.forEach(function (d) {
      for (var p = 1; p <= 6; p++) {
        snap[d.id + p + 'h'] = DEFAULTS[d.id][p - 1][0];
        snap[d.id + p + 't'] = Math.max(minTemp, DEFAULTS[d.id][p - 1][1]).toFixed(1);
      }
    });
    applySnapshot(snap);
    var warn = WT.$('#sched-mcu-warn', root);
    if (warn) warn.hidden = true;
    setStatus('Default schedule loaded (tap Save to send to MCU)', '');
  }

  function buildDom() {
    var html =
      '<div class="sched-tabs">' +
      DAYS.map(function (d) {
        return '<button type="button" class="sched-tab' + (d.id === activeDay ? ' active' : '') +
          '" data-day="' + d.id + '">' + d.tab + '</button>';
      }).join('') +
      '</div>' +
      '<div id="sched-mcu-warn" class="hint-box" hidden>' +
        '<span>Schedules not yet synced from MCU (all zeros or pending init).</span>' +
        '<div class="action-bar" style="margin-top:8px">' +
          '<button type="button" id="sched-reload-mcu" class="btn btn-sm">Reload from MCU</button>' +
          '<button type="button" id="sched-defaults" class="btn btn-sm btn-primary">Load Defaults</button>' +
        '</div>' +
      '</div>' +
      '<div id="sched-error" class="sched-banner" hidden></div>';

    DAYS.forEach(function (d) {
      html += '<fieldset class="sched-panel' + (d.id === activeDay ? ' active' : '') + '" data-day="' + d.id + '">' +
        '<legend>' + d.title + '</legend>' +
        '<div class="timeline" data-day="' + d.id + '"></div>';
      for (var p = 1; p <= 6; p++) {
        var kh = d.id + p + 'h';
        var kt = d.id + p + 't';
        html += '<div class="schedule-period" data-day="' + d.id + '" data-period="' + p + '">' +
          '<span class="period-badge">P' + p + '</span>' +
          '<div class="period-field"><label for="f-' + kh + '">Time</label>' +
            '<input id="f-' + kh + '" type="time" data-key="' + kh + '"></div>' +
          '<div class="period-field"><label for="f-' + kt + '">Temp (°C)</label>' +
            '<div class="temp-stepper">' +
              '<button type="button" class="btn-step" data-step-key="' + kt + '" data-dir="-1" aria-label="Decrease temp">-</button>' +
              '<input id="f-' + kt + '" type="text" inputmode="decimal" autocomplete="off" data-key="' + kt + '">' +
              '<button type="button" class="btn-step" data-step-key="' + kt + '" data-dir="1" aria-label="Increase temp">+</button>' +
            '</div>' +
          '</div>' +
        '</div>';
      }
      html += '</fieldset>';
    });

    html += '<div class="sched-footer">' +
      '<div class="action-bar">' +
        '<button type="button" class="btn btn-sm" data-copy-from="w" data-copy-to="a">Copy Workdays &rarr; Sat</button>' +
        '<button type="button" class="btn btn-sm" data-copy-from="w" data-copy-to="u">Copy Workdays &rarr; Sun</button>' +
        '<button type="button" class="btn btn-sm" data-copy-from="a" data-copy-to="u">Copy Sat &rarr; Sun</button>' +
        '<button type="button" id="sched-undo" class="btn btn-sm">Undo</button>' +
        '<button type="button" id="sched-discard" class="btn btn-sm">Discard</button>' +
      '</div>' +
      '<div class="action-bar">' +
        '<button type="button" id="sched-save" class="btn btn-primary">Save Schedules</button>' +
        '<span id="sched-toast" class="toast"></span>' +
      '</div>' +
    '</div>';

    root.innerHTML = html;

    WT.$$('.sched-tab', root).forEach(function (btn) {
      btn.addEventListener('click', function () {
        switchTab(btn.getAttribute('data-day'));
      });
    });

    WT.$$('[data-key]', root).forEach(function (inp) {
      inp.addEventListener('input', function () { validateAndRenderAll(false); });
      inp.addEventListener('change', function () {
        var k = inp.getAttribute('data-key');
        if (k.slice(-1) === 't') {
          var v = parseTemp(inp.value);
          if (!isNaN(v)) inp.value = snapTemp(v).toFixed(1);
        } else {
          inp.value = normTime(inp.value);
        }
        validateAndRenderAll(false);
      });
    });

    WT.$$('[data-step-key]', root).forEach(function (btn) {
      btn.addEventListener('click', function () {
        var k = btn.getAttribute('data-step-key');
        var dir = parseInt(btn.getAttribute('data-dir'), 10);
        var inp = getField(k);
        if (!inp) return;
        undoSnap = captureSnapshot();
        var cur = parseTemp(inp.value);
        if (isNaN(cur)) cur = 20.0;
        inp.value = snapTemp(cur + dir * step).toFixed(1);
        validateAndRenderAll(false);
      });
    });

    WT.$$('[data-copy-from]', root).forEach(function (btn) {
      btn.addEventListener('click', function () {
        copyDay(btn.getAttribute('data-copy-from'), btn.getAttribute('data-copy-to'));
      });
    });

    var undoBtn = WT.$('#sched-undo', root);
    if (undoBtn) {
      undoBtn.addEventListener('click', function () {
        if (undoSnap) {
          applySnapshot(undoSnap);
          setStatus('Undid last change', '');
        }
      });
    }

    var discardBtn = WT.$('#sched-discard', root);
    if (discardBtn) {
      discardBtn.addEventListener('click', function () {
        if (initialSnap) {
          undoSnap = captureSnapshot();
          applySnapshot(initialSnap);
          setStatus('Reverted to saved schedules', '');
        }
      });
    }

    var reloadBtn = WT.$('#sched-reload-mcu', root);
    if (reloadBtn) {
      reloadBtn.addEventListener('click', function () { loadSchedules(true); });
    }
    var defaultsBtn = WT.$('#sched-defaults', root);
    if (defaultsBtn) {
      defaultsBtn.addEventListener('click', loadDefaults);
    }

    var saveBtn = WT.$('#sched-save', root);
    if (saveBtn) {
      saveBtn.addEventListener('click', saveSchedules);
    }
  }

  function saveSchedules() {
    if (saving) return;
    if (!validateAndRenderAll(true)) {
      setStatus('Fix highlighted schedule errors before saving', 'err');
      return;
    }
    var params = {};
    DAYS.forEach(function (d) {
      for (var p = 1; p <= 6; p++) {
        var kh = d.id + p + 'h';
        var kt = d.id + p + 't';
        var hEl = getField(kh);
        var tEl = getField(kt);
        params[kh] = normTime(hEl ? hEl.value : '');
        var tVal = parseTemp(tEl ? tEl.value : '');
        params[kt] = snapTemp(tVal).toFixed(1);
        if (tEl) tEl.value = params[kt];
      }
    });

    saving = true;
    var saveBtn = WT.$('#sched-save', root);
    if (saveBtn) { saveBtn.disabled = true; saveBtn.textContent = 'Saving...'; }
    setStatus('Sending schedules to MCU...', '');

    WT.postForm('/api/schedules', params)
      .then(function (res) {
        initialSnap = captureSnapshot();
        undoSnap = null;
        var warn = WT.$('#sched-mcu-warn', root);
        if (warn) warn.hidden = true;
        setStatus((res && res.message) || 'Schedules saved and sent to MCU.', 'ok');
      })
      .catch(function (err) {
        setStatus('Save failed: ' + err.message, 'err');
        var banner = WT.$('#sched-error', root);
        if (banner) {
          banner.hidden = false;
          banner.textContent = err.message;
        }
      })
      .finally(function () {
        saving = false;
        if (saveBtn) { saveBtn.disabled = false; saveBtn.textContent = 'Save Schedules'; }
      });
  }

  function loadSchedules(queryMcu) {
    abortInflight();
    inflightCtrl = typeof AbortController === 'function' ? new AbortController() : null;
    var url = queryMcu ? '/api/schedules?reload=1' : '/api/schedules';
    setStatus(queryMcu ? 'Querying MCU...' : 'Loading schedules...', '');
    WT.getJson(url, inflightCtrl ? { signal: inflightCtrl.signal } : {})
      .then(function (data) {
        inflightCtrl = null;
        if (!data || !data.schedules) throw new Error('Invalid response');
        if (data.step) step = Number(data.step);
        if (data.minTemp !== undefined) minTemp = Number(data.minTemp);
        if (data.maxTemp !== undefined) maxTemp = Number(data.maxTemp);

        if (root.getAttribute('data-empty') === '1') {
          root.removeAttribute('data-empty');
          buildDom();
        }
        applySnapshot(data.schedules);
        initialSnap = captureSnapshot();
        undoSnap = null;

        var allZero = Object.keys(data.schedules).every(function (k) {
          return k.slice(-1) === 'h' ? data.schedules[k] === '00:00' : Number(data.schedules[k]) === 0;
        });
        var warn = WT.$('#sched-mcu-warn', root);
        if (warn) warn.hidden = !(!data.received || allZero);
        setStatus(data.received ? '' : 'Waiting for MCU schedule data', '');
      })
      .catch(function (err) {
        inflightCtrl = null;
        if (err && err.name === 'AbortError') return;
        root.innerHTML = '<div class="sched-banner">Failed to load schedules (' + (err.message || 'error') + ').</div>' +
          '<div class="action-bar"><button type="button" id="sched-retry" class="btn btn-primary">Retry</button></div>';
        var rb = WT.$('#sched-retry', root);
        if (rb) rb.addEventListener('click', function () {
          root.setAttribute('data-empty', '1');
          loadSchedules(false);
        });
      });
  }

  loadSchedules(false);
  window.addEventListener('pageshow', function (ev) {
    if (ev && ev.persisted && !saving) {
      loadSchedules(false);
    }
  });
})();
