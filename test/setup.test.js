// Run with node --test test/setup.test.js from the project root.
const test = require('node:test');
const assert = require('node:assert/strict');
const {readFileSync} = require('node:fs');
const vm = require('node:vm');

function page(options) {
    const html = readFileSync('data/web/setup.html', 'utf8');
    const fields = Object.fromEntries(Array.from(html.matchAll(/\bid="([^"]+)"/g), ([, id]) =>
        [id, {value: '', on: {}, addEventListener(name, run) { this.on[name] = run; },
            replaceChildren(...items) { this.children = items; }, focus() {}}]));
    const state = {fields, reply: {ok: true}};
    vm.runInNewContext(readFileSync('data/web/setup.js', 'utf8'), {
        document: {getElementById: id => fields[id], createElement: () => ({})},
        URLSearchParams,
        fetch: async (url, request) => {
            if (url === '/options') return {json: async () => options};
            assert.equal(url, '/save');
            state.request = request;
            return state.reply;
        }
    });
    state.submit = () => fields.setup.on.submit({preventDefault() {}});
    return state;
}

const options = {wifi_ssid: 'home', weather_city: '川崎市', web_enabled: false,
    networks: ['home', '<b>"odd" & name', 'home']};
const settled = () => new Promise(resolve => setImmediate(resolve));

test('shows the saved values and each nearby network once', async () => {
    const ui = page(options);
    await settled();
    assert.equal(ui.fields.wifi_ssid.value, 'home');
    assert.equal(ui.fields.weather_city.value, '川崎市');
    assert.equal(ui.fields.networks.children.map(item => item.textContent).join('|'),
        'home|<b>"odd" & name');
    ui.fields.networks.children[1].onclick();
    assert.equal(ui.fields.wifi_ssid.value, '<b>"odd" & name');
});

test('sends every field unchanged, with the request header', async () => {
    const ui = page(options);
    await settled();
    ui.fields.wifi_password.value = ' a+b&c=d ';
    await ui.submit();
    assert.equal(ui.request.method, 'POST');
    assert.equal(ui.request.headers['X-MiraiPanel-Request'], 'settings');
    assert.equal(ui.request.body.get('wifi_password'), ' a+b&c=d ');
    assert.equal(ui.request.body.get('weather_city'), '川崎市');
    assert.match(ui.fields.result.textContent, /^保存しました/);
});

test('explains an unknown city and allows another try', async () => {
    const ui = page(options);
    await settled();
    ui.reply = {ok: false, text: async () => 'City not found: 川崎'};
    await ui.submit();
    assert.match(ui.fields.result.textContent, /市区町村が見つかりません/);
    assert.equal(ui.fields.save.disabled, false);
});
