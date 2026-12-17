const state = { poweredOn: false, busy: false };

const elements = {
  onButton: document.querySelector('#onButton'),
  offButton: document.querySelector('#offButton'),
  systemState: document.querySelector('#systemState'),
  stateLight: document.querySelector('#stateLight'),
  lastAction: document.querySelector('#lastAction'),
  projectorStatus: document.querySelector('#projectorStatus'),
  screenStatus: document.querySelector('#screenStatus'),
  audioStatus: document.querySelector('#audioStatus'),
  networkState: document.querySelector('#networkState'),
  timestamp: document.querySelector('#timestamp'),
  connectionBadge: document.querySelector('#connectionBadge'),
};

function updateView() {
  const label = state.poweredOn ? 'ON' : 'OFF';
  elements.systemState.textContent = label;
  elements.systemState.style.color = state.poweredOn ? 'var(--green)' : 'var(--red)';
  elements.stateLight.className = `state-light ${state.poweredOn ? 'on' : 'off'}`;
  elements.stateLight.setAttribute('aria-label', `System ${label.toLowerCase()}`);
  elements.projectorStatus.textContent = state.poweredOn ? 'On' : 'Off';
  elements.screenStatus.textContent = state.poweredOn ? 'On' : 'Off';
  elements.audioStatus.textContent = state.poweredOn ? 'Ready' : 'Muted';
  elements.onButton.disabled = state.busy || state.poweredOn;
  elements.offButton.disabled = state.busy || !state.poweredOn;
}

function setBusy(busy) {
  state.busy = busy;
  elements.onButton.textContent = busy ? 'WORKING.' : 'TURN AV ON';
  elements.offButton.textContent = busy ? 'WORKING.' : 'TURN AV OFF';
  updateView();
}

function refreshStatus() {
  fetch('/api/status')
    .then((response) => response.json())
    .then((result) => {
      state.poweredOn = result.poweredOn;
      state.busy = result.busy;
      elements.lastAction.textContent = result.lastAction;
      elements.networkState.textContent = result.simulation ? 'Simulation mode' : `Ethernet ${result.ethernetIp}`;
      elements.connectionBadge.textContent = result.simulation ? 'SIMULATION' : 'LIVE NETWORK';
      elements.connectionBadge.className = result.simulation ? 'badge badge-warn' : 'badge badge-live';
      updateView();
    })
    .catch(() => { elements.networkState.textContent = 'Controller unavailable'; });
}

function runCommand(poweredOn) {
  if (state.busy || state.poweredOn === poweredOn) return;
  setBusy(true);
  elements.lastAction.textContent = poweredOn ? 'Sending power-on sequence.' : 'Sending power-off sequence.';

  fetch(`/api/power/${poweredOn ? 'on' : 'off'}`, { method: 'POST' })
    .then(async (response) => {
      const result = await response.json();
      if (!response.ok) throw new Error(result.message || 'Command rejected');
      state.poweredOn = result.poweredOn;
      elements.lastAction.textContent = result.message;
    })
    .catch((error) => { elements.lastAction.textContent = error.message || 'Controller unavailable'; })
    .finally(() => {
      setBusy(false);
      elements.timestamp.textContent = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
      refreshStatus();
    });
}

elements.onButton.addEventListener('click', () => runCommand(true));
elements.offButton.addEventListener('click', () => runCommand(false));
updateView();
refreshStatus();
window.setInterval(refreshStatus, 3000);
