(function () {
  'use strict';

  var WT = window.WT;
  var root = WT.$('.schedules');
  if (!root) return;

  var DAYS = ['w', 'a', 'u'];
  var tabs = WT.$$('.sched-tab', root);
  var panels = WT.$$('.sched-panel', root);
  var banner = WT.$('#sched-error', root);
  var saveBtn = WT.$('input[type="submit"], button[type="submit"]', root.closest('form') || document);

  var initialSnap = {};
  var undoSnap = null;

  function captureSnapshot() {
    var snap = {};
    WT.$$('input[name]', root).forEach(function (inp) {
      snap[inp.name] = inp.value;
    });
    return snap;
  }

  function applySnapshot(snap) {
    if (!snap) return;
    Object.keys(snap).forEach(function (name) {
      var inp = root.querySelector('input[name="' + name + '"]');
      if (inp) inp.value = snap[name];
    });
    validateAndRenderAll();
  }

  function parseMinutes(val) {
    var m = /^(\d{1,2}):(\d{2})$/.exec((val || '').trim());
    if (!m) return NaN;
    var h = parseInt(m[1], 10);
    var mn = parseInt(m[2], 10);
    if (h < 0 || h > 23 || mn < 0 || mn > 59) return NaN;
    return h * 60 + mn;
  }

  function tempColor(t) {
    if (isNaN(t)) return '#475569';
    if (t <= 17) return '#0284c7';
    if (t <= 19.5) return '#0d9488';
    if (t <= 21.5) return '#d97706';
    return '#ea580c';
  }

  function renderTimeline(day) {
    var bar = root.querySelector('.timeline[data-day="' + day + '"]');
    if (!bar) return;

    var periods = [];
    var prevMin = -1;
    var bad = false;

    for (var p = 1; p <= 6; p++) {
      var row = root.querySelector('.schedule-period[data-day="' + day + '"][data-period="' + p + '"]');
      var hInp = root.querySelector('input[name="' + day + p + 'h"]');
      var tInp = root.querySelector('input[name="' + day + p + 't"]');
      var mins = parseMinutes(hInp ? hInp.value : '');
      var temp = parseFloat(tInp ? tInp.value : '');
      var rowBad = isNaN(mins) || isNaN(temp) || mins < prevMin;
      if (row) row.classList.toggle('invalid', rowBad);
      if (rowBad) bad = true;
      prevMin = isNaN(mins) ? prevMin : mins;
      periods.push({ p: p, mins: mins, temp: temp, hStr: hInp ? hInp.value : '' });
    }

    if (bad) {
      bar.innerHTML = '<div class="timeline-seg" style="width:100%;background:var(--danger)">Invalid order or value</div>';
      return false;
    }

    var segs = '';
    for (var i = 0; i < periods.length; i++) {
      var cur = periods[i];
      var nextMins = i < 5 ? periods[i + 1].mins : 1440;
      var span = Math.max(0, nextMins - cur.mins);
      if (i === 0 && cur.mins > 0) {
        var wrapPct = (cur.mins / 1440) * 100;
        segs += '<div class="timeline-seg" style="width:' + wrapPct.toFixed(2) + '%;background:' +
          tempColor(periods[5].temp) + '" title="00:00-' + cur.hStr + ': ' + periods[5].temp + '°C">' +
          (wrapPct > 9 ? periods[5].temp.toFixed(1) + '°' : '') + '</div>';
      }
      var pct = (span / 1440) * 100;
      if (pct > 0) {
        segs += '<div class="timeline-seg" style="width:' + pct.toFixed(2) + '%;background:' +
          tempColor(cur.temp) + '" title="' + cur.hStr + ': ' + cur.temp + '°C">P' + cur.p +
          (pct > 11 ? ' · ' + cur.temp.toFixed(1) + '°' : '') + '</div>';
      }
    }
    bar.innerHTML = segs;
    return true;
  }

  function validateAndRenderAll() {
    var allValid = true;
    var errDays = [];
    DAYS.forEach(function (d) {
      if (!renderTimeline(d)) {
        allValid = false;
        errDays.push(d === 'w' ? 'Workdays' : (d === 'a' ? 'Saturday' : 'Sunday'));
      }
    });
    if (banner) {
      if (allValid) {
        banner.hidden = true;
      } else {
        banner.hidden = false;
        banner.textContent = 'Periods P1–P6 must be in ascending HH:MM order (' + errDays.join(', ') + ').';
      }
    }
    if (saveBtn) saveBtn.disabled = !allValid;
    return allValid;
  }

  function switchTab(day) {
    tabs.forEach(function (t) {
      t.classList.toggle('active', t.getAttribute('data-day') === day);
    });
    panels.forEach(function (p) {
      p.classList.toggle('active', p.getAttribute('data-day') === day);
    });
  }

  function copyDay(fromDay, toDay) {
    undoSnap = captureSnapshot();
    for (var p = 1; p <= 6; p++) {
      ['h', 't'].forEach(function (suffix) {
        var src = root.querySelector('input[name="' + fromDay + p + suffix + '"]');
        var dst = root.querySelector('input[name="' + toDay + p + suffix + '"]');
        if (src && dst) dst.value = src.value;
      });
    }
    switchTab(toDay);
    validateAndRenderAll();
  }

  tabs.forEach(function (t) {
    t.addEventListener('click', function () {
      switchTab(t.getAttribute('data-day'));
    });
  });

  WT.$$('input[name]', root).forEach(function (inp) {
    inp.addEventListener('input', validateAndRenderAll);
    inp.addEventListener('change', validateAndRenderAll);
  });

  WT.$$('[data-copy-from]', root).forEach(function (btn) {
    btn.addEventListener('click', function () {
      copyDay(btn.getAttribute('data-copy-from'), btn.getAttribute('data-copy-to'));
    });
  });

  var undoBtn = WT.$('#sched-undo', root);
  if (undoBtn) {
    undoBtn.addEventListener('click', function () {
      if (undoSnap) applySnapshot(undoSnap);
    });
  }

  var discardBtn = WT.$('#sched-discard', root);
  if (discardBtn) {
    discardBtn.addEventListener('click', function () {
      undoSnap = captureSnapshot();
      applySnapshot(initialSnap);
    });
  }

  initialSnap = captureSnapshot();
  validateAndRenderAll();
})();
