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

  var leaveHooks = [];
  function onLeave(fn) {
    if (typeof fn === 'function') leaveHooks.push(fn);
  }
  function runLeaveHooks() {
    for (var i = 0; i < leaveHooks.length; i++) {
      try { leaveHooks[i](); } catch (e) {}
    }
  }

  function fmtTemp(v, step) {
    if (v === null || v === undefined || isNaN(v)) return '--.-';
    var decimals = (step && step < 0.2) ? 1 : 1;
    return Number(v).toFixed(decimals);
  }

  function postForm(url, params, opts) {
    var body = new URLSearchParams();
    Object.keys(params || {}).forEach(function (k) {
      if (params[k] !== undefined && params[k] !== null) {
        body.append(k, String(params[k]));
      }
    });
    var fetchOpts = {
      method: 'POST',
      cache: 'no-store',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded;charset=UTF-8' },
      body: body.toString()
    };
    if (opts && opts.signal) fetchOpts.signal = opts.signal;
    return fetch(url, fetchOpts).then(function (res) {
      return res.text().then(function (txt) {
        var data = null;
        try { data = JSON.parse(txt); } catch (e) {}
        if (!res.ok) throw new Error((data && data.error) || ('HTTP ' + res.status));
        return data !== null ? data : txt;
      });
    });
  }

  function getJson(url, opts) {
    var fetchOpts = {
      cache: 'no-store',
      headers: { 'Accept': 'application/json' }
    };
    if (opts && opts.signal) fetchOpts.signal = opts.signal;
    return fetch(url, fetchOpts).then(function (res) {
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

  function sanitizeMdnsName(raw) {
    var s = String(raw || '').toLowerCase().replace(/\s+/g, '');
    while (s.slice(-6) === '.local') s = s.slice(0, -6);
    var out = '';
    for (var i = 0; i < s.length; i++) {
      var ch = s.charAt(i);
      if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) {
        out += ch;
      } else if (ch === '-' || ch === '_' || ch === '.') {
        if (out.length > 0 && out.charAt(out.length - 1) !== '-') out += '-';
      }
    }
    while (out.length > 0 && out.charAt(out.length - 1) === '-') out = out.slice(0, -1);
    if (out.length > 32) {
      out = out.slice(0, 32);
      while (out.length > 0 && out.charAt(out.length - 1) === '-') out = out.slice(0, -1);
    }
    return out;
  }

  function enhanceLegacyPage() {
    var path = window.location.pathname || '/';
    var normPath = path === '/' ? '/config' : (path.indexOf('/save_') === 0 ? '/' + path.slice(6) : path);
    var bodyDiv = eb('bodyDiv');
    if (!bodyDiv) return;

    // Dashboard owns its own top header
    if (!$('#wt-app') && !$('.top-bar', bodyDiv)) {
      var bar = document.createElement('div');
      bar.className = 'top-bar';
      var nav = [
        ['Home', '/config'],
        ['Schedules', '/thermostat_schedules'],
        ['Thermostat', '/thermostat'],
        ['Clock', '/clock'],
        ['Network', '/wifi'],
        ['Logging', '/logging'],
        ['Weblog', '/logging_weblog'],
        ['Info', '/info'],
        ['Firmware', '/firmware']
      ];
      var navHtml = nav.map(function (item) {
        var active = normPath === item[1];
        return '<a class="btn btn-sm' + (active ? ' btn-primary' : '') + '" href="' + item[1] + '">' + item[0] + '</a>';
      }).join('');
      bar.innerHTML = '<div class="action-bar">' + navHtml + '</div>' +
        '<button type="button" class="btn btn-sm" data-theme-toggle>Theme</button>';
      bodyDiv.insertBefore(bar, bodyDiv.firstChild);

      var activeBtn = $('.action-bar .btn-primary', bar);
      if (activeBtn && activeBtn.scrollIntoView) {
        try { activeBtn.scrollIntoView({ inline: 'center', block: 'nearest' }); } catch (e) {}
      }
    }

    // Replace legacy GET <form action="/config"> Back to Home buttons with clean <a href="/config"> links (avoids /config?)
    $$('form[action="/config"]', bodyDiv).forEach(function (f) {
      if ((f.getAttribute('method') || 'get').toLowerCase() !== 'get') return;
      if (f.querySelector('input:not([type="hidden"]):not([type="submit"]), select, textarea')) return;
      var btn = f.querySelector('button, input[type="submit"]');
      var label = btn ? (btn.textContent || btn.value || 'Back to Home') : 'Back to Home';
      var a = document.createElement('a');
      a.className = 'btn';
      a.href = '/config';
      a.textContent = label;
      f.parentNode.replaceChild(a, f);
    });

    // Normalize relative save_ form actions to root-relative /save_...
    $$('form[action^="save_"]', bodyDiv).forEach(function (f) {
      f.setAttribute('action', '/' + f.getAttribute('action'));
    });

    // Network config (/wifi): inject mDNS enable toggle + custom .local hostname editor
    if (normPath === '/wifi' && !eb('mdnsWrap')) {
      var netForm = $('form[action="/save_network"]', bodyDiv) || $('form', bodyDiv);
      if (netForm) {
        var mdnsWrap = document.createElement('div');
        mdnsWrap.id = 'mdnsWrap';
        mdnsWrap.hidden = true;
        mdnsWrap.innerHTML =
          '<input type="hidden" name="mdnsPresent" value="1">' +
          '<div><input type="checkbox" name="mdnsEnabled" value="true" id="mdnsEnabled"> ' +
            '<label for="mdnsEnabled"><strong>Enable mDNS (.local)</strong></label></div>' +
          '<div id="mdnsGroup">' +
            '<div class="mdns-preview"><span>LAN Address: <code id="mdnsPreview">-</code></span>' +
              '<span id="mdnsModePill" class="pill">Default</span></div>' +
            '<div><label for="mdnsCustom">Custom mDNS hostname (optional):</label>' +
              '<div class="mdns-input-row">' +
                '<input type="text" name="mdnsCustom" id="mdnsCustom" maxlength="32" autocomplete="off" autocapitalize="none" spellcheck="false">' +
                '<span class="mdns-suffix">.local</span>' +
              '</div>' +
              '<small class="mdns-help">Lowercase, no spaces. Leave empty or clear to restore device name.</small>' +
            '</div>' +
            '<div class="action-bar">' +
              '<button type="button" id="mdnsReset" class="btn btn-sm">Restore default</button>' +
            '</div>' +
          '</div>';
        var anchor = eb('mqttGroup') || netForm.querySelector('button[type="submit"], input[type="submit"]');
        if (anchor === eb('mqttGroup') && anchor.nextSibling) {
          anchor.parentNode.insertBefore(mdnsWrap, anchor.nextSibling);
        } else if (anchor) {
          var anchorBox = anchor.closest('div') || anchor;
          anchorBox.parentNode.insertBefore(mdnsWrap, anchorBox);
        } else {
          netForm.appendChild(mdnsWrap);
        }

        var serverDefault = '';
        var enChk = eb('mdnsEnabled');
        var grp = eb('mdnsGroup');
        var customInp = eb('mdnsCustom');
        var previewEl = eb('mdnsPreview');
        var pillEl = eb('mdnsModePill');
        var resetBtn = eb('mdnsReset');
        var hostInp = $('input[name="i"]', netForm);

        var currentDefault = function () {
          var h = hostInp ? sanitizeMdnsName(hostInp.value) : '';
          return h || serverDefault || 'wthermostat';
        };
        var syncMdnsUi = function () {
          var en = !!(enChk && enChk.checked);
          if (grp) grp.style.display = en ? 'block' : 'none';
          var defName = currentDefault();
          var customName = customInp ? sanitizeMdnsName(customInp.value) : '';
          var isCust = customName.length > 0;
          if (customInp) customInp.placeholder = defName;
          if (previewEl) previewEl.textContent = 'http://' + (isCust ? customName : defName) + '.local';
          if (pillEl) {
            pillEl.textContent = isCust ? 'Custom' : 'Default';
            pillEl.className = 'pill ' + (isCust ? 'ok' : '');
          }
          if (resetBtn) resetBtn.disabled = !isCust;
        };

        if (enChk) enChk.addEventListener('change', syncMdnsUi);
        if (customInp) {
          customInp.addEventListener('input', syncMdnsUi);
          customInp.addEventListener('change', function () {
            customInp.value = sanitizeMdnsName(customInp.value);
            syncMdnsUi();
          });
        }
        if (hostInp) hostInp.addEventListener('input', syncMdnsUi);
        if (resetBtn && customInp) {
          resetBtn.addEventListener('click', function () {
            customInp.value = '';
            syncMdnsUi();
          });
        }
        netForm.addEventListener('submit', function () {
          if (customInp) customInp.value = sanitizeMdnsName(customInp.value);
        });

        getJson('/api/mdns').then(function (data) {
          if (!data || typeof data.enabled !== 'boolean') return;
          serverDefault = data.defaultName || '';
          if (enChk) enChk.checked = !!data.enabled;
          if (customInp) customInp.value = data.customName || '';
          mdnsWrap.hidden = false;
          syncMdnsUi();
        }).catch(function () {});
      }
    }

    // Thermostat settings: dim Floor Sensor when BAC-002-ALW is selected
    if (normPath === '/thermostat') {
      var modelSel = $('select[name="tm"]') || $('select[name*="model" i], select[name*="thermostat" i]') || $('select');
      var floorInput = $('input[type="checkbox"][name="fs"]') || $('input[type="checkbox"][name*="floor" i]');
      if (!floorInput) {
        $$('input[type="checkbox"]').forEach(function (cb) {
          var parentTxt = (cb.parentElement && cb.parentElement.textContent) || '';
          var prevTxt = (cb.previousSibling && cb.previousSibling.textContent) || '';
          if ((parentTxt + prevTxt).toLowerCase().indexOf('floor') !== -1) floorInput = cb;
        });
      }
      if (modelSel && floorInput && !$('.bht-only-note', bodyDiv)) {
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

    // Firmware page: fix .bin.gz selection, capacity hint + ensure Back to Home button
    if (normPath === '/firmware') {
      var match = (bodyDiv.textContent || '').match(/Available sketch size:\s*(\d+)\s*Byte/i);
      var availBytes = match ? parseInt(match[1], 10) : 0;
      var fileInput = $('input[type="file"]');
      if (fileInput) fileInput.removeAttribute('accept');
      if (fileInput && !$('.hint-box', bodyDiv)) {
        var note = document.createElement('div');
        note.className = 'hint-box';
        note.textContent = availBytes
          ? 'Max OTA image size: ' + (availBytes / 1024).toFixed(0) + ' KB (supports .bin or .bin.gz)'
          : 'Select a .bin or .bin.gz firmware image';
        fileInput.parentNode.insertBefore(note, fileInput.nextSibling);
        fileInput.addEventListener('change', function () {
          var f = fileInput.files && fileInput.files[0];
          if (!f) return;
          var safeName = f.name.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
          var lower = f.name.toLowerCase();
          var validExt = lower.endsWith('.bin') || lower.endsWith('.bin.gz') || lower.endsWith('.gz');
          var kb = (f.size / 1024).toFixed(1);
          if (!validExt) {
            note.innerHTML = '<strong style="color:var(--danger)">Warning:</strong> ' + safeName + ' does not look like a .bin or .bin.gz firmware image.';
          } else if (availBytes && f.size > availBytes) {
            note.innerHTML = '<strong style="color:var(--danger)">Warning:</strong> ' + safeName + ' (' + kb + ' KB) exceeds available flash (' + (availBytes / 1024).toFixed(0) + ' KB). Flash minimal first.';
          } else {
            note.innerHTML = 'Selected: <strong>' + safeName + '</strong> (' + kb + ' KB)' +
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
      if (!btn.getAttribute('data-theme-bound')) {
        btn.setAttribute('data-theme-bound', '1');
        btn.addEventListener('click', toggleTheme);
      }
    });
  }

  window.WT = {
    $: $,
    $$: $$,
    eb: eb,
    fmtTemp: fmtTemp,
    postForm: postForm,
    getJson: getJson,
    onLeave: onLeave,
    applyTheme: applyTheme,
    toggleTheme: toggleTheme
  };

  window.addEventListener('pagehide', runLeaveHooks);
  window.addEventListener('pageshow', function () {
    applyTheme(getTheme());
  });
  document.addEventListener('click', function (ev) {
    if (ev.defaultPrevented || ev.metaKey || ev.ctrlKey || ev.shiftKey || ev.altKey) return;
    var a = ev.target && ev.target.closest ? ev.target.closest('a[href]') : null;
    if (!a || a.target === '_blank' || a.hasAttribute('download')) return;
    var href = a.getAttribute('href') || '';
    if (href && href.charAt(0) !== '#') {
      runLeaveHooks();
    }
  });

  applyTheme(getTheme());
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', enhanceLegacyPage);
  } else {
    enhanceLegacyPage();
  }
})();
