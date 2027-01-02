async function loadConfig()
{
    const res =
        await fetch('/config');

    const cfg =
        await res.json();

    // ====================================
    // WiFi
    // ====================================

    document.getElementById(
        'wifi_ssid'
    ).value =
        cfg.wifi_ssid || '';

    document.getElementById(
        'wifi_password'
    ).value =
        ''; // Never retrieve a saved password from the device.

    // ====================================
    // Weather
    // ====================================

    document.getElementById(
        'weather_city'
    ).value =
        cfg.weather_city || '';

    // ====================================
    // Display
    // ====================================

    document.getElementById(
        'refresh_interval'
    ).value =
        cfg.refresh_interval || 10;

    document.getElementById(
        'full_refresh_every_n'
    ).value =
        cfg.full_refresh_every_n || 6;

    document.getElementById(
        'timezone_offset'
    ).value =
        cfg.timezone_offset ?? 9;
}

// ========================================
// Save
// ========================================

async function saveSettings()
{
    const form =
        new URLSearchParams();

    // ====================================
    // WiFi
    // ====================================

    form.append(
        'wifi_ssid',
        document.getElementById(
            'wifi_ssid'
        ).value
    );

    form.append(
        'wifi_password',
        document.getElementById(
            'wifi_password'
        ).value
    );

    // ====================================
    // Weather
    // ====================================

    form.append(
        'weather_city',
        document.getElementById(
            'weather_city'
        ).value
    );

    // ====================================
    // Display
    // ====================================

    form.append(
        'refresh_interval',
        document.getElementById(
            'refresh_interval'
        ).value
    );

    form.append(
        'full_refresh_every_n',
        document.getElementById(
            'full_refresh_every_n'
        ).value
    );

    form.append(
        'timezone_offset',
        document.getElementById(
            'timezone_offset'
        ).value
    );

    // ====================================
    // Send
    // ====================================

    const res =
        await fetch(
            '/update',
            {
                method: 'POST',
                headers: {'X-MiraiPanel-Request': 'settings'},
                body: form
            }
        );

    if (res.ok)
    {
        document.getElementById('wifi_password').value = '';
        alert("Saved!");
    }
    else
    {
        alert("Save failed!\n" + await res.text());
    }
}

window.onload =
    loadConfig;
