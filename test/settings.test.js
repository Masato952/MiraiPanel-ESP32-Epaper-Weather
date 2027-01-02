// Run with node --test test/settings.test.js from the project root.
const test = require('node:test');
const assert = require('node:assert/strict');
const {readFileSync} = require('node:fs');
const vm = require('node:vm');

function page() {
    const html = readFileSync('data/web/settings.html', 'utf8');
    const fields = Object.fromEntries(
        Array.from(html.matchAll(/\bid="([^"]+)"/g), match => [match[1], {value: ''}])
    );
    const config = {
        wifi_ssid: 'test "network" & more',
        wifi_password: 'ignored legacy response',
        weather_city: '神戸市',
        refresh_interval: 10,
        full_refresh_every_n: 6,
        timezone_offset: 0
    };
    const state = {fields, config, ok: true};
    const context = {
        window: {},
        document: {getElementById: id => fields[id]},
        URLSearchParams,
        alert: message => { state.message = message; },
        fetch: async (url, options) => {
            if (url === '/config') return {ok: true, json: async () => config};
            assert.equal(url, '/update');
            state.request = options;
            return {ok: state.ok, text: async () => 'City not found: test'};
        }
    };
    vm.runInNewContext(readFileSync('data/web/settings.js', 'utf8'), context);
    return Object.assign(state, {load: context.window.onload, save: context.saveSettings});
}

test('load and save preserve UTC, Japanese city and SSID without echoing a password', async () => {
    const ui = page();
    await ui.load();
    assert.equal(ui.fields.wifi_password.value, '');
    await ui.save();
    assert.equal(ui.request.method, 'POST');
    assert.equal(ui.request.headers['X-MiraiPanel-Request'], 'settings');
    const form = ui.request.body;
    assert.equal(form.get('timezone_offset'), '0');
    assert.equal(form.get('wifi_ssid'), ui.config.wifi_ssid);
    assert.equal(form.get('weather_city'), ui.config.weather_city);
    assert.equal(form.get('wifi_password') || '', '');
    assert.ok(!form.has('web_password') && !form.has('ota_password'));
});

test('a new Wi-Fi password can be retried after failure and is cleared after success', async () => {
    const ui = page();
    await ui.load();
    const input = ui.fields.wifi_password;
    const edited = 'test + & =';
    input.value = edited;
    ui.ok = false;
    await ui.save();
    assert.match(ui.message, /fail/i);
    assert.match(ui.message, /City not found/);
    assert.equal(input.value, edited);
    ui.ok = true;
    await ui.save();
    assert.equal(ui.request.body.get('wifi_password'), edited);
    assert.match(ui.message, /saved/i);
    assert.equal(input.value, '');
});
