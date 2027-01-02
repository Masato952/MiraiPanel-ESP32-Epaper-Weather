// Shared by the screen and log pages: load once, then on request or on a timer.
const screenImage = document.getElementById('screen');
const logText = document.getElementById('log');
const statusText = document.getElementById('status');
const follow = document.getElementById('follow');

async function load()
{
    try {
        const url = screenImage ? '/screenshot' : '/logs?raw=1';
        const reply = await fetch(url, {cache: 'no-store'});
        if (!reply.ok) throw new Error(reply.status);

        if (screenImage) {
            const previous = screenImage.src;
            screenImage.src = URL.createObjectURL(await reply.blob());
            if (previous) URL.revokeObjectURL(previous);
        } else {
            logText.textContent = await reply.text();
            logText.scrollTop = logText.scrollHeight;
        }
        statusText.value = 'Loaded ' + new Date().toLocaleTimeString();
    } catch (problem) {
        statusText.value = 'Not reachable (' + problem.message + ')';
    }
}

// Wait for each reply before scheduling the next request.
async function tick()
{
    if (follow.checked && !document.hidden) await load();
    setTimeout(tick, 5000);
}

document.getElementById('reload').onclick = load;
load().then(tick);
