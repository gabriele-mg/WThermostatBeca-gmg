(function () {
  'use strict';

  var WT = window.WT;
  if (!WT) return;
  var ta = WT.$('#t1');
  if (!ta) return;

  var badge = WT.$('#ws-status');
  var btnPause = WT.$('#ws-pause');
  var btnClear = WT.$('#ws-clear');
  var btnCopy = WT.$('#ws-copy');
  var chkScroll = WT.$('#ws-autoscroll');

  var paused = false;
  var ws = null;
  var reconnectTimer = null;
  var closedByLeave = false;
  var maxChars = 64000;

  function setStatus(kind, text) {
    if (!badge) return;
    badge.className = 'pill ' + kind;
    badge.innerHTML = '<span class="dot"></span>' + text;
  }

  function appendLine(msg) {
    if (paused) return;
    var next = ta.value + (ta.value ? '\n' : '') + msg;
    if (next.length > maxChars) {
      next = next.slice(next.length - maxChars);
      var firstNl = next.indexOf('\n');
      if (firstNl > 0) next = next.slice(firstNl + 1);
    }
    ta.value = next;
    if (!chkScroll || chkScroll.checked) {
      ta.scrollTop = ta.scrollHeight;
    }
  }

  function closeWs() {
    closedByLeave = true;
    if (reconnectTimer) {
      window.clearTimeout(reconnectTimer);
      reconnectTimer = null;
    }
    if (ws) {
      try { ws.close(); } catch (e) {}
      ws = null;
    }
  }

  if (WT.onLeave) WT.onLeave(closeWs);

  function connect() {
    if (reconnectTimer) {
      window.clearTimeout(reconnectTimer);
      reconnectTimer = null;
    }
    if (ws && (ws.readyState === 0 || ws.readyState === 1)) return;
    closedByLeave = false;
    var proto = window.location.protocol === 'https:' ? 'wss://' : 'ws://';
    var url = proto + window.location.host + '/wslog';
    setStatus('warn', 'Connecting...');
    try {
      ws = new WebSocket(url);
    } catch (e) {
      setStatus('err', 'WebSocket Error');
      return;
    }
    ws.onopen = function () {
      setStatus(paused ? 'warn' : 'ok', paused ? 'Paused' : 'Connected');
    };
    ws.onclose = function () {
      ws = null;
      if (closedByLeave) return;
      setStatus('err', 'Disconnected');
      reconnectTimer = window.setTimeout(connect, 2500);
    };
    ws.onerror = function () {
      setStatus('err', 'Error');
    };
    ws.onmessage = function (ev) {
      appendLine(ev.data);
    };
  }

  if (btnPause) {
    btnPause.addEventListener('click', function () {
      paused = !paused;
      btnPause.textContent = paused ? 'Resume' : 'Pause';
      if (ws && ws.readyState === 1) {
        setStatus(paused ? 'warn' : 'ok', paused ? 'Paused' : 'Connected');
      }
    });
  }

  if (btnClear) {
    btnClear.addEventListener('click', function () { ta.value = ''; });
  }

  if (btnCopy) {
    btnCopy.addEventListener('click', function () {
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(ta.value).then(function () {
          btnCopy.textContent = 'Copied!';
          window.setTimeout(function () { btnCopy.textContent = 'Copy'; }, 1500);
        });
      } else {
        ta.select();
        document.execCommand('copy');
      }
    });
  }

  window.addEventListener('pageshow', function (ev) {
    closedByLeave = false;
    if ((ev && ev.persisted) || !ws || ws.readyState > 1) {
      connect();
    }
  });

  connect();
})();
