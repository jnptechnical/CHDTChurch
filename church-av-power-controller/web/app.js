const state = {
  poweredOn: false,
  busy: false,
};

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
  elements.onButton.textContent = busy ? 'WORKING…' : 'TURN AV ON';
  elements.offButton.textContent = busy ? 'WORKING…' : 'TURN AV OFF';
  updateView();
}

function runCommand(poweredOn) {
  if (state.busy || state.poweredOn === poweredOn) return;
  setBusy(true);
  elements.lastAction.textContent = poweredOn ? 'Sending power-on sequence…' : 'Sending power-off sequence…';

  // Simulation delay. This will become a fetch('/api/power/on|off') call on ESP32.
  window.setTimeout(() => {
    state.poweredOn = poweredOn;
    setBusy(false);
    elements.lastAction.textContent = poweredOn
      ? 'Projector and four screens requested ON'
      : 'Projector and four screens requested OFF';
    elements.timestamp.textContent = new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit' });
  }, 900);
}

elements.onButton.addEventListener('click', () => runCommand(true));
elements.offButton.addEventListener('click', () => runCommand(false));
elements.networkState.textContent = 'Simulation mode';
updateView();
