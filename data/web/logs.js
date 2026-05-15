let timer = null;

function fetchLogs()
{
    fetch('/logs?raw=1')

    .then(r => r.text())

    .then(t =>
    {
        const log =
            document.getElementById(
                'log'
            );

        log.textContent = t;

        log.scrollTop =
            log.scrollHeight;
    })

    .catch(err =>
    {
        document.getElementById(
            'log'
        ).textContent =
            'Failed to load logs';
    });
}

function toggleAuto()
{
    const btn =
        document.querySelector(
            '.toolbar button:nth-child(2)'
        );

    if (timer)
    {
        clearInterval(timer);

        timer = null;

        document.getElementById(
            'autoLbl'
        ).textContent = 'OFF';

        btn.classList.remove(
            'active'
        );
    }
    else
    {
        fetchLogs();

        timer =
            setInterval(
                fetchLogs,
                2000
            );

        document.getElementById(
            'autoLbl'
        ).textContent = 'ON';

        btn.classList.add(
            'active'
        );
    }
}

window.onload = fetchLogs;