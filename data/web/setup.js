// The page opens inside the phone's sign-in window, where alert() may not
// work, so messages go into the page itself.
const field = id => document.getElementById(id);

async function loadOptions() {
    const options = await (await fetch('/options')).json();
    field('wifi_ssid').value = options.wifi_ssid;
    field('weather_city').value = options.weather_city;
    if (options.web_enabled)
        field('web_note').textContent = '設定済みです。変更しない場合は空欄のままにしてください。';
    // Plain buttons: the sign-in window does not open suggestion lists.
    const nearby = [...new Set(options.networks)].slice(0, 8);
    field('networks').replaceChildren(...nearby.map(name => {
        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = name;
        button.onclick = () => {
            field('wifi_ssid').value = name;
            field('wifi_password').focus();
        };
        return button;
    }));
}

async function save(event) {
    event.preventDefault();
    const names = ['wifi_ssid', 'wifi_password', 'weather_city', 'web_password'];
    const body = new URLSearchParams(names.map(name => [name, field(name).value]));
    field('save').disabled = true;
    field('result').textContent = '保存しています…';
    try {
        const reply = await fetch('/save', {
            method: 'POST',
            headers: {'X-MiraiPanel-Request': 'settings'},
            body
        });
        if (!reply.ok) {
            const reason = await reply.text();
            throw new Error(reason.startsWith('City not found')
                ? '市区町村が見つかりません。「川崎市」のように正式名称で入力してください。'
                : reason);
        }
        field('result').textContent =
            '保存しました。端末が再起動し、自宅のWi-Fiに接続します。この画面は閉じてかまいません。';
    } catch (error) {
        field('result').textContent = '保存できませんでした。' + error.message;
        field('save').disabled = false;
    }
}

field('setup').addEventListener('submit', save);
field('show').addEventListener('change', event => {
    field('wifi_password').type = event.target.checked ? 'text' : 'password';
});
loadOptions().catch(() => {
    field('result').textContent = '現在の設定を読み込めませんでした。そのまま入力できます。';
});
