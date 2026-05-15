let autoRefresh = false;

let autoRefreshInterval = null;

function refreshScreen()
{
    const img =
        document.getElementById(
            'display'
        );

    img.src =
        '/screenshot?t=' +
        Date.now();

    document.getElementById(
        'timestamp'
    ).textContent =
        new Date().toLocaleString();
}

function toggleAutoRefresh()
{
    autoRefresh =
        !autoRefresh;

    const status =
        document.getElementById(
            'autoStatus'
        );

    if (autoRefresh)
    {
        status.textContent =
            'ON';

        refreshScreen();

        autoRefreshInterval =
            setInterval(
                refreshScreen,
                2000
            );
    }
    else
    {
        status.textContent =
            'OFF';

        if (autoRefreshInterval)
        {
            clearInterval(
                autoRefreshInterval
            );

            autoRefreshInterval =
                null;
        }
    }
}

window.onload =
    refreshScreen;