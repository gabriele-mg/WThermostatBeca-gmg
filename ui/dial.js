(function () {
  'use strict';

  var CX = 110;
  var CY = 110;
  var R = 88;
  var START_DEG = 135;
  var SWEEP_DEG = 270;

  function polar(angleDeg, radius) {
    var rad = (angleDeg * Math.PI) / 180;
    return {
      x: CX + radius * Math.cos(rad),
      y: CY + radius * Math.sin(rad)
    };
  }

  function arcPath(startDeg, endDeg, radius) {
    var s = polar(startDeg, radius);
    var e = polar(endDeg, radius);
    var largeArc = (endDeg - startDeg) > 180 ? 1 : 0;
    return 'M ' + s.x.toFixed(2) + ' ' + s.y.toFixed(2) +
      ' A ' + radius + ' ' + radius + ' 0 ' + largeArc + ' 1 ' +
      e.x.toFixed(2) + ' ' + e.y.toFixed(2);
  }

  function createDial(el, opts) {
    opts = opts || {};
    var min = opts.min !== undefined ? opts.min : 5;
    var max = opts.max !== undefined ? opts.max : 35;
    var step = opts.step || 0.5;
    var currentTarget = 20;
    var locked = false;
    var dragging = false;

    el.innerHTML =
      '<svg class="dial-ring" viewBox="0 0 220 220" aria-hidden="true">' +
        '<g class="dial-ticks"></g>' +
        '<path class="dial-track"></path>' +
        '<path class="dial-progress"></path>' +
        '<circle class="dial-thumb" r="9"></circle>' +
      '</svg>' +
      '<div class="dial-center">' +
        '<div class="dial-mode-label">---</div>' +
        '<div class="dial-target">--.-°</div>' +
        '<div class="dial-actual">Actual --.-°C</div>' +
        '<div class="dial-floor" hidden></div>' +
      '</div>';

    var ticksG = el.querySelector('.dial-ticks');
    var trackPath = el.querySelector('.dial-track');
    var progPath = el.querySelector('.dial-progress');
    var thumb = el.querySelector('.dial-thumb');
    var modeLabel = el.querySelector('.dial-mode-label');
    var targetLabel = el.querySelector('.dial-target');
    var actualLabel = el.querySelector('.dial-actual');
    var floorLabel = el.querySelector('.dial-floor');

    trackPath.setAttribute('d', arcPath(START_DEG, START_DEG + SWEEP_DEG, R));
    var totalLen = 2 * Math.PI * R * (SWEEP_DEG / 360);
    progPath.setAttribute('d', arcPath(START_DEG, START_DEG + SWEEP_DEG, R));
    progPath.style.strokeDasharray = totalLen.toFixed(2);
    progPath.style.strokeDashoffset = totalLen.toFixed(2);

    // Draw 25 subtle tick marks around the 270 deg arc
    var ticksHtml = '';
    for (var i = 0; i <= 24; i++) {
      var a = START_DEG + (i / 24) * SWEEP_DEG;
      var inner = polar(a, i % 6 === 0 ? R - 17 : R - 14);
      var outer = polar(a, R - 10);
      ticksHtml += '<line x1="' + inner.x.toFixed(1) + '" y1="' + inner.y.toFixed(1) +
        '" x2="' + outer.x.toFixed(1) + '" y2="' + outer.y.toFixed(1) +
        '"' + (i % 6 === 0 ? ' class="major"' : '') + '/>';
    }
    ticksG.innerHTML = ticksHtml;

    el.setAttribute('tabindex', '0');
    el.setAttribute('role', 'slider');

    function snap(val) {
      var clamped = Math.min(max, Math.max(min, val));
      var snapped = Math.round(clamped / step) * step;
      return Number(snapped.toFixed(1));
    }

    function renderTarget(val) {
      currentTarget = snap(val);
      var ratio = (max > min) ? (currentTarget - min) / (max - min) : 0;
      ratio = Math.min(1, Math.max(0, ratio));
      progPath.style.strokeDashoffset = (totalLen * (1 - ratio)).toFixed(2);
      var deg = START_DEG + ratio * SWEEP_DEG;
      var pos = polar(deg, R);
      thumb.setAttribute('cx', pos.x.toFixed(2));
      thumb.setAttribute('cy', pos.y.toFixed(2));
      targetLabel.textContent = window.WT.fmtTemp(currentTarget, step) + '°';
      el.setAttribute('aria-valuemin', String(min));
      el.setAttribute('aria-valuemax', String(max));
      el.setAttribute('aria-valuenow', String(currentTarget));
    }

    function pointerToValue(ev) {
      var rect = el.getBoundingClientRect();
      var cx = rect.left + rect.width / 2;
      var cy = rect.top + rect.height / 2;
      var dx = ev.clientX - cx;
      var dy = ev.clientY - cy;
      var deg = (Math.atan2(dy, dx) * 180) / Math.PI;
      if (deg < 0) deg += 360;
      var rel = deg - START_DEG;
      if (rel < 0) rel += 360;
      if (rel > SWEEP_DEG) {
        rel = rel < SWEEP_DEG + 45 ? SWEEP_DEG : 0;
      }
      var ratio = Math.min(1, Math.max(0, rel / SWEEP_DEG));
      return snap(min + ratio * (max - min));
    }

    el.addEventListener('pointerdown', function (ev) {
      if (locked) return;
      dragging = true;
      try { el.setPointerCapture(ev.pointerId); } catch (e) {}
      var v = pointerToValue(ev);
      if (v !== currentTarget) {
        renderTarget(v);
        if (opts.onInput) opts.onInput(currentTarget);
      }
    });

    el.addEventListener('pointermove', function (ev) {
      if (!dragging) return;
      var v = pointerToValue(ev);
      if (v !== currentTarget) {
        renderTarget(v);
        if (opts.onInput) opts.onInput(currentTarget);
      }
    });

    function finishDrag(ev) {
      if (!dragging) return;
      dragging = false;
      try { el.releasePointerCapture(ev.pointerId); } catch (e) {}
      if (opts.onChange) opts.onChange(currentTarget);
    }

    el.addEventListener('pointerup', finishDrag);
    el.addEventListener('pointercancel', finishDrag);

    el.addEventListener('keydown', function (ev) {
      if (locked) return;
      var delta = 0;
      if (ev.key === 'ArrowUp' || ev.key === 'ArrowRight') delta = step;
      else if (ev.key === 'ArrowDown' || ev.key === 'ArrowLeft') delta = -step;
      if (!delta) return;
      ev.preventDefault();
      var next = snap(currentTarget + delta);
      if (next !== currentTarget) {
        renderTarget(next);
        if (opts.onChange) opts.onChange(currentTarget);
      }
    });

    return {
      isDragging: function () { return dragging; },
      getTarget: function () { return currentTarget; },
      stepBy: function (dir) {
        if (locked) return currentTarget;
        var next = snap(currentTarget + dir * step);
        renderTarget(next);
        if (opts.onChange) opts.onChange(currentTarget);
        return next;
      },
      update: function (st) {
        if (st.minTemp !== undefined) min = Number(st.minTemp);
        if (st.maxTemp !== undefined) max = Number(st.maxTemp);
        if (st.step) step = Number(st.step);
        locked = !!st.locked;
        el.classList.toggle('is-off', !st.power);

        var dialState = 'idle';
        if (!st.power || st.action === 'off') dialState = 'off';
        else if (st.ecoMode || st.preset === 'away') dialState = 'eco';
        else if (st.action === 'heating' || st.mode === 'heat') dialState = 'heat';
        else if (st.action === 'cooling' || st.mode === 'cool' || st.action === 'fan') dialState = 'cool';
        el.setAttribute('data-state', dialState);

        var label = !st.power ? 'Power Off'
          : (st.action === 'heating' ? 'Heating'
          : (st.action === 'cooling' ? 'Cooling'
          : (st.action === 'fan' ? 'Fan Only'
          : (st.mode === 'auto' ? 'Auto Schedule'
          : (st.ecoMode ? 'Eco / Away' : 'Idle')))));
        modeLabel.textContent = label;

        if (!dragging && st.targetTemperature !== null && st.targetTemperature !== undefined) {
          renderTarget(Number(st.targetTemperature));
        }

        actualLabel.textContent = 'Actual ' + window.WT.fmtTemp(st.temperature, step) + '°C';
        if (st.hasFloor && st.floorTemperature !== null && st.floorTemperature !== undefined) {
          floorLabel.hidden = false;
          floorLabel.textContent = 'Floor ' + window.WT.fmtTemp(st.floorTemperature, step) + '°C';
        } else {
          floorLabel.hidden = true;
        }
      }
    };
  }

  window.WTDial = { create: createDial };
})();
