(function () {
  'use strict';

  function $(sel, root) { return (root || document).querySelector(sel); }
  function $$(sel, root) { return Array.prototype.slice.call((root || document).querySelectorAll(sel)); }

  function eb(s) { return document.getElementById(s); }
  function qs(s) { return document.querySelector(s); }
  function sp(i) {
    var el = eb(i);
    if (el) el.type = (el.type === 'text' ? 'password' : 'text');
  }
  function c(l) {
    if (eb('s')) eb('s').value = l.innerText || l.textContent;
    if (eb('p')) eb('p').focus();
  }
  function hideStaticIpGroup() {
    var cb = eb('staticIpEnabled'), x = eb('staticIpGroup');
    if (cb && x) x.style.display = cb.checked ? 'block' : 'none';
  }
  function hideMqttGroup() {
    var cb = eb('mqttEnabled'), x = eb('mqttGroup');
    if (cb && x) x.style.display = cb.checked ? 'block' : 'none';
  }
  function disableBtn(btnid) {
    var b = eb(btnid);
    if (b) { b.disabled = true; b.innerHTML = '...'; }
    return false;
  }
  window.eb = eb;
  window.qs = qs;
  window.sp = sp;
  window.c = c;
  window.hideStaticIpGroup = hideStaticIpGroup;
  window.hideMqttGroup = hideMqttGroup;
  window.disableBtn = disableBtn;

  function fmtTemp(v, step) {
    if (v === null || v === undefined || isNaN(v)) return '--.-';
    var decimals = (step && step < 0.2) ? 1 : 1;
    return Number(v).toFixed(decimals);
  }

  function postForm(url, params) {
    var body = new URLSearchParams();
    Object.keys(params || {}).forEach(function (k) {
      if (params[k] !== undefined && params[k] !== null) {
        body.append(k, String(params[k]));
      }
    });
    return fetch(url, {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8' },
      body: body.toString()
    }).then(function (res) {
      return res.text().then(function (txt) {
        var data = null;
        try { data = JSON.parse(txt); } catch (e) {}
        if (!res.ok) throw new Error((data && data.error) || ('HTTP ' + res.status));
        return data !== null ? data : txt;
      });
    });
  }

  function getJson(url) {
    return fetch(url, { headers: { 'Accept': 'application/json' } }).then(function (res) {
      if (!res.ok) throw new Error('HTTP ' + res.status);
      return res.json();
    });
  }

  function getTheme() {
    try { return localStorage.getItem('wt_theme') || 'auto'; } catch (e) { return 'auto'; }
  }

  function applyTheme(theme) {
    var root = document.documentElement;
    if (theme === 'light' || theme === 'dark') {
      root.setAttribute('data-theme', theme);
    } else {
      root.removeAttribute('data-theme');
    }
    try { localStorage.setItem('wt_theme', theme); } catch (e) {}
    $$('[data-theme-toggle]').forEach(function (btn) {
      var effective = theme === 'auto'
        ? (window.matchMedia && window.matchMedia('(prefers-color-scheme: light)').matches ? 'light' : 'dark')
        : theme;
      btn.textContent = effective === 'light' ? 'Dark UI' : 'Light UI';
      btn.title = 'Switch color theme';
    });
  }

  function toggleTheme() {
    var cur = getTheme();
    var isLight = cur === 'light' ||
      (cur === 'auto' && window.matchMedia && window.matchMedia('(prefers-color-scheme: light)').matches);
    applyTheme(isLight ? 'dark' : 'light');
  }

  function enhanceLegacyPage() {
    var path = window.location.pathname || '/';
    var bodyDiv = eb('bodyDiv');
    if (!bodyDiv) return;

    // Dashboard owns its own top header
    if (!$('#wt-app')) {
      var bar = document.createElement('div');
      bar.className = 'top-bar';
      var nav = [
        ['Home', '/config'],
        ['Schedules', '/thermostat_schedules'],
        ['Thermostat', '/thermostat'],
        ['Clock', '/clock'],
        ['Network', '/wifi'],
        ['Info', '/info'],
        ['Weblog', '/logging_weblog'],
        ['Firmware', '/firmware']
      ];
      var navHtml = nav.map(function (item) {
        var active = path === item[1] || (item[1] === '/config' && path === '/');
        return '<a class="btn btn-sm' + (active ? ' btn-primary' : '') + '" href="' + item[1] + '">' + item[0] + '</a>';
      }).join('');
      bar.innerHTML = '<div class="action-bar">' + navHtml + '</div>' +
        '<button type="button" class="btn btn-sm" data-theme-toggle>Theme</button>';
      bodyDiv.insertBefore(bar, bodyDiv.firstChild);
    }

    // Thermostat settings: dim Floor Sensor when BAC-002-ALW is selected
    if (path.indexOf('/thermostat') === 0 && path.indexOf('/thermostat_') !== 0) {
      var modelSel = $('select[name="tm"]') || $('select[name*="model" i], select[name*="thermostat" i]') || $('select');
      var floorInput = $('input[type="checkbox"][name="fs"]') || $('input[type="checkbox"][name*="floor" i]');
      if (!floorInput) {
        $$('input[type="checkbox"]').forEach(function (cb) {
          var parentTxt = (cb.parentElement && cb.parentElement.textContent) || '';
          var prevTxt = (cb.previousSibling && cb.previousSibling.textContent) || '';
          if ((parentTxt + prevTxt).toLowerCase().indexOf('floor') !== -1) floorInput = cb;
        });
      }
      if (modelSel && floorInput) {
        var noteEl = document.createElement('small');
        noteEl.className = 'bht-only-note';
        noteEl.style.color = 'var(--muted)';
        var targetEl = floorInput.closest('tr') || floorInput.closest('div') || floorInput.parentElement;
        if (targetEl) targetEl.appendChild(noteEl);
        var syncFloorState = function () {
          var opt = modelSel.options[modelSel.selectedIndex];
          var txt = opt ? opt.text.toLowerCase() : '';
          var isBac = modelSel.value === '1' || txt.indexOf('bac-002') !== -1 || txt.indexOf('fan coil') !== -1;
          floorInput.disabled = isBac;
          if (targetEl) targetEl.classList.toggle('dimmed', isBac);
          noteEl.textContent = isBac ? ' (BHT-002 only)' : '';
        };
        modelSel.addEventListener('change', syncFloorState);
        syncFloorState();
      }
    }

    // Firmware page: capacity hint + ensure Back to Home button
    if (path.indexOf('/firmware') === 0) {
      var match = (bodyDiv.textContent || '').match(/Available sketch size:\s*(\d+)\s*Byte/i);
      var availBytes = match ? parseInt(match[1], 10) : 0;
      var fileInput = $('input[type="file"]');
      if (fileInput) {
        var note = document.createElement('div');
        note.className = 'hint-box';
        note.textContent = availBytes
          ? 'Max OTA image size: ' + (availBytes / 1024).toFixed(0) + ' KB (supports .bin or .bin.gz)'
          : 'Select a .bin or .bin.gz firmware image';
        fileInput.parentNode.insertBefore(note, fileInput.nextSibling);
        fileInput.addEventListener('change', function () {
          var f = fileInput.files && fileInput.files[0];
          if (!f) return;
          var kb = (f.size / 1024).toFixed(1);
          if (availBytes && f.size > availBytes) {
            note.innerHTML = '<strong style="color:var(--danger)">Warning:</strong> ' + f.name + ' (' + kb + ' KB) exceeds available flash (' + (availBytes / 1024).toFixed(0) + ' KB). Flash minimal first.';
          } else {
            note.innerHTML = 'Selected: <strong>' + f.name + '</strong> (' + kb + ' KB)' +
              (availBytes ? ' — fits in ' + (availBytes / 1024).toFixed(0) + ' KB free slot' : '');
          }
        });
      }
      var hasHome = !!$('form[action="/config"]') || $$('a').some(function (a) {
        if (a.closest('.top-bar')) return false;
        var href = a.getAttribute('href') || '';
        return href === '/' || href === '/config' || href === '/config/';
      });
      if (!hasHome) {
        var row = document.createElement('div');
        row.className = 'action-bar';
        row.style.marginTop = '12px';
        row.innerHTML = '<a class="btn" href="/config">Back to Home</a>';
        bodyDiv.appendChild(row);
      }
    }

    applyTheme(getTheme());
    $$('[data-theme-toggle]').forEach(function (btn) {
      btn.addEventListener('click', toggleTheme);
    });
  }

  window.WT = {
    $: $,
    $$: $$,
    eb: eb,
    fmtTemp: fmtTemp,
    postForm: postForm,
    getJson: getJson,
    applyTheme: applyTheme,
    toggleTheme: toggleTheme
  };

  applyTheme(getTheme());
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', enhanceLegacyPage);
  } else {
    enhanceLegacyPage();
  }
})();
