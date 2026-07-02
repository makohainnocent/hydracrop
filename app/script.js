// ThingSpeak API details
const channelID = '3350278';
const readAPIKey = '5S597JOS30B2GWKE';
const writeAPIKey = 'NVR5J6L7NMLH5W97';

// On page load, get current valve status, mode and thresholds
window.addEventListener('load', async () => {
    try {
        const response = await fetch(`https://api.thingspeak.com/channels/${channelID}/feeds/last.json?api_key=${readAPIKey}&_=${Date.now()}`, {cache: "no-store"});
        const data = await response.json();
        const valveStatus = parseInt(data.field3) || 0;
        document.getElementById('valveToggle').checked = valveStatus === 1;
        document.getElementById('valveStatus').textContent = valveStatus === 1 ? 'Valve ON' : 'Valve OFF';

        const dry = parseInt(data.field4) || 20;
        const wet = parseInt(data.field5) || 80;
        document.getElementById('dryThreshold').value = dry;
        document.getElementById('wetThreshold').value = wet;
        document.getElementById('thresholdStatus').textContent = `Dry: ${dry}%, Wet: ${wet}%`;

        const statusRes = await fetch(`https://api.thingspeak.com/channels/${channelID}/status/last.json?api_key=${readAPIKey}&_=${Date.now()}`, {cache: "no-store"});
        const statusData = await statusRes.json();
        const mode = statusData.status === 'Auto' ? 'auto' : 'manual';
        document.getElementById('modeAuto').checked = mode === 'auto';
        document.getElementById('modeManual').checked = mode === 'manual';
        document.getElementById('valveToggle').disabled = mode === 'auto';
    } catch (error) {
        console.error('Error fetching data:', error);
        document.getElementById('valveStatus').textContent = 'Error loading status';
        document.getElementById('thresholdStatus').textContent = 'Error loading thresholds';
    }
});

// Toggle event listener
document.getElementById('valveToggle').addEventListener('change', async (event) => {
  const status = event.target.checked ? 1 : 0;
  try {
    const formData = new URLSearchParams();
    formData.append('api_key', writeAPIKey);
    formData.append('field3', status);
    const response = await fetch('https://api.thingspeak.com/update', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: formData,
      cache: 'no-store'
    });
    const text = await response.text();
    if (response.ok && text.trim() !== "0") {
      document.getElementById('valveStatus').textContent = status === 1 ? 'Valve ON' : 'Valve OFF';
    } else {
      alert('Failed to update valve status\nHTTP: ' + response.status + '\nResponse: ' + text.trim());
    }
  } catch (error) {
    console.error('Error updating valve status:', error);
    alert('Error updating valve status: ' + error.message);
  }
});

// Mode change event listeners
document.getElementById('modeAuto').addEventListener('change', async () => {
  if (document.getElementById('modeAuto').checked) {
    try {
      const formData = new URLSearchParams();
      formData.append('api_key', writeAPIKey);
      formData.append('status', 'Auto');
      const response = await fetch('https://api.thingspeak.com/update', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: formData,
        cache: 'no-store'
      });
      const text = await response.text();
      console.log('Mode Auto response:', response.status, text);
      if (response.ok) {
        const entryId = parseInt(text.trim());
        if (!isNaN(entryId) && entryId > 0) {
          document.getElementById('valveToggle').disabled = true;
        } else {
          alert('Failed to switch to auto mode\nHTTP: ' + response.status + '\nResponse: ' + text.trim());
          document.getElementById('modeManual').checked = true;
        }
      } else {
        alert('Failed to switch to auto mode\nHTTP: ' + response.status + '\nResponse: ' + text.trim());
        document.getElementById('modeManual').checked = true;
      }
    } catch (error) {
      console.error('Error switching mode:', error);
      alert('Error switching to auto mode: ' + error.message);
      document.getElementById('modeManual').checked = true;
    }
  }
});

document.getElementById('modeManual').addEventListener('change', async () => {
  if (document.getElementById('modeManual').checked) {
    try {
      const formData = new URLSearchParams();
      formData.append('api_key', writeAPIKey);
      formData.append('status', 'Manual');
      const response = await fetch('https://api.thingspeak.com/update', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: formData,
        cache: 'no-store'
      });
      const text = await response.text();
      console.log('Mode Manual response:', response.status, text);
      if (response.ok) {
        const entryId = parseInt(text.trim());
        if (!isNaN(entryId) && entryId > 0) {
          document.getElementById('valveToggle').disabled = false;
        } else {
          alert('Failed to switch to manual mode\nHTTP: ' + response.status + '\nResponse: ' + text.trim());
          document.getElementById('modeAuto').checked = true;
        }
      } else {
        alert('Failed to switch to manual mode\nHTTP: ' + response.status + '\nResponse: ' + text.trim());
        document.getElementById('modeAuto').checked = true;
      }
    } catch (error) {
      console.error('Error switching mode:', error);
      alert('Error switching to manual mode: ' + error.message);
      document.getElementById('modeAuto').checked = true;
    }
  }
});

// Update thresholds event listener
document.getElementById('updateThresholds').addEventListener('click', async () => {
    const dry = parseInt(document.getElementById('dryThreshold').value);
    const wet = parseInt(document.getElementById('wetThreshold').value);
    if (dry < 0 || dry > 100 || wet < 0 || wet > 100 || dry >= wet) {
        alert('Invalid thresholds. Dry must be < Wet, both 0-100.');
        return;
    }
    try {
        const formData = new URLSearchParams();
        formData.append('api_key', writeAPIKey);
        formData.append('field4', dry);
        formData.append('field5', wet);
        const response = await fetch('https://api.thingspeak.com/update', {
          method: 'POST',
          headers: {'Content-Type': 'application/x-www-form-urlencoded'},
          body: formData,
          cache: 'no-store'
        });
        const text = await response.text();
        if (response.ok && text.trim() !== "0") {
            document.getElementById('thresholdStatus').textContent = `Dry: ${dry}%, Wet: ${wet}%`;
            alert('Thresholds updated');
        } else {
            alert('Failed to update thresholds\nHTTP: ' + response.status + '\nResponse: ' + text.trim());
        }
    } catch (error) {
        console.error('Error updating thresholds:', error);
        alert('Error updating thresholds: ' + error.message);
    }
});