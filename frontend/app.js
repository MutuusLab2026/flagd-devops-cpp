const API_BASE = window.location.hostname === 'localhost' && window.location.port === '3000'
  ? 'http://localhost:8080'  // nginx proxies /api, but direct access fallback
  : '';

const logViewer = document.getElementById('log-viewer');
const flagIndicator = document.getElementById('flag-indicator');
const toggleBtn = document.getElementById('toggle-btn');
const counts = { ERROR: 0, WARN: 0, INFO: 0, DEBUG: 0 };

function updateCounts() {
  document.getElementById('count-error').textContent = counts.ERROR;
  document.getElementById('count-warn').textContent = counts.WARN;
  document.getElementById('count-info').textContent = counts.INFO;
  document.getElementById('count-debug').textContent = counts.DEBUG;
}

function appendLog(entry) {
  const div = document.createElement('div');
  div.className = `log-entry ${entry.level}`;

  const paddedLevel = entry.level.padEnd(5);
  div.innerHTML =
    `<span class="log-ts">${entry.timestamp}</span> ` +
    `<span class="log-level">[${paddedLevel}]</span> ` +
    `<span class="log-msg">${entry.message}</span>`;

  logViewer.appendChild(div);

  // Auto-scroll to bottom.
  logViewer.scrollTop = logViewer.scrollHeight;

  // Update counts.
  if (counts[entry.level] !== undefined) {
    counts[entry.level]++;
    updateCounts();
  }
}

// Poll flag status every 2 seconds.
function pollFlagStatus() {
  fetch('/api/flag/debug-mode')
    .then(res => res.json())
    .then(data => {
      const isOn = data.value === true;
      flagIndicator.textContent = isOn ? 'ON' : 'OFF';
      flagIndicator.className = `flag-indicator ${isOn ? 'on' : 'off'}`;
    })
    .catch(() => {});
}

setInterval(pollFlagStatus, 2000);
pollFlagStatus();

// Toggle button.
toggleBtn.addEventListener('click', () => {
  toggleBtn.disabled = true;
  fetch('/api/flag/toggle', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: '{}' })
    .then(res => res.json())
    .then(data => {
      if (data.success) {
        // Clear log viewer on toggle for cleaner demo.
        logViewer.innerHTML = '';
        counts.ERROR = 0;
        counts.WARN = 0;
        counts.INFO = 0;
        counts.DEBUG = 0;
        updateCounts();
        pollFlagStatus();
      }
    })
    .catch(() => {})
    .finally(() => {
      toggleBtn.disabled = false;
    });
});

// SSE log stream.
function connectSSE() {
  const source = new EventSource('/api/logs');

  source.onmessage = (event) => {
    try {
      const entry = JSON.parse(event.data);
      appendLog(entry);
    } catch (e) {
      // Ignore parse errors.
    }
  };

  source.onerror = () => {
    source.close();
    // Reconnect after 3 seconds.
    setTimeout(connectSSE, 3000);
  };
}

connectSSE();
