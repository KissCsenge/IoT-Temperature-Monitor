
'use strict';

// MQTT settings
const MQTT_URL = 'wss://test.mosquitto.org:8081/mqtt';
const STATUS_TOPIC = 'iot-csenge-2026/status';
const CONTROL_TOPIC = 'iot-csenge-2026/control';

const $ = id => document.getElementById(id);

let client;
let lastData = null;

// Display feedback message
function feedback(message) {
  $('feedback').textContent = message;
}

// Connect to MQTT server
function connect() {
  if (client) client.end(true);

  feedback('Connecting to MQTT server...');
  $('connectionText').textContent = 'Connecting...';

  client = mqtt.connect(MQTT_URL, {
    clientId: 'web-' + Math.random().toString(16).slice(2),
    reconnectPeriod: 4000
  });

  client.on('connect', () => {
    $('connectionText').textContent = 'MQTT Connected';
    $('connectionBadge').className = 'status-pill online';

    document.querySelectorAll('[data-command]').forEach(btn => {
      btn.disabled = false;
    });

    feedback('Connected successfully!');

    client.subscribe(STATUS_TOPIC, err => {
      if (err) {
        feedback('Subscription failed!');
      } else {
        send('get');
      }
    });
  });

  // Receive data from ESP32
  client.on('message', (topic, message) => {
    if (topic !== STATUS_TOPIC) return;

    try {
      const data = JSON.parse(message.toString());
      showData(data);
    } catch (err) {
      feedback('Invalid data received.');
    }
  });

  client.on('close', () => {
    $('connectionText').textContent = 'Disconnected';
    $('connectionBadge').className = 'status-pill offline';

    document.querySelectorAll('[data-command]').forEach(btn => {
      btn.disabled = true;
    });
  });

  client.on('error', () => {
    feedback('MQTT connection error!');
  });
}

// Send command to ESP32
function send(command) {
  if (!client || !client.connected) {
    feedback('Not connected to MQTT server!');
    return;
  }

  client.publish(CONTROL_TOPIC, command);
  feedback('Command sent: ' + command);
}

// Display sensor data
function showData(data) {
  if (typeof data.temperature !== 'number' ||
      typeof data.humidity !== 'number') return;

  lastData = data;

  $('temperature').textContent = data.temperature.toFixed(1);
  $('humidity').textContent = data.humidity.toFixed(1);

  $('currentThreshold').textContent =
    data.threshold.toFixed(1) + ' °C';

  $('savedThreshold').textContent =
    data.saved_threshold == null
      ? 'Not saved'
      : data.saved_threshold.toFixed(1) + ' °C';

  $('sdStatus').textContent =
    data.sd_ready ? 'Available' : 'Unavailable';

  $('ledStatus').textContent =
    data.led ? 'ON' : 'OFF';

  $('ledDot').classList.toggle('on', data.led);

  $('ledInfo').textContent =
    data.led ? 'High temperature!' : 'Temperature normal.';

  $('temperatureInfo').textContent =
    'Threshold: ' + data.threshold.toFixed(1) + ' °C';

  $('lastSeen').textContent =
    new Date().toLocaleTimeString('en-GB');
}

// Set new temperature threshold
$('thresholdForm').addEventListener('submit', e => {
  e.preventDefault();

  const value = $('thresholdInput').value.trim();
  const number = Number(value);

  if (value === '' || !Number.isFinite(number) ||
      number < -40 || number > 80) {
    feedback('Enter a value between -40 and 80 °C!');
    return;
  }

  send('set:' + number);
});

// Control buttons
$('getBtn').onclick = () => send('get');

$('getSavedBtn').onclick = () => send('get_saved');

$('saveBtn').onclick = () => {
  if (lastData && lastData.sd_ready) {
    send('save');
  } else {
    feedback('SD card is not available!');
  }
};

$('loadBtn').onclick = () => send('load');

$('reconnectBtn').onclick = connect;

// Disconnect when closing page
window.addEventListener('beforeunload', () => {
  if (client) client.end(true);
});

// Start connection
document.querySelectorAll('[data-command]').forEach(btn => {
  btn.disabled = true;
});

connect();
