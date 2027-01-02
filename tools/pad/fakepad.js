// fakepad.js - a gamepad that is not there, for whoever tests a game in a browser (an agent, a script). Paste it in the page of the GAME ITSELF:
// if the game is in an iframe (Dobuki TV), in that iframe, not in the page round it. Any game that uses the Gamepad API believes it.
//   await pad.press('A')          one press (also: B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT HOME), or press('A', 800) to hold it
//   await pad.stick(0, -1, 1500)  the left stick, x and y from -1 to 1, for so many milliseconds (up is -1)
//   await pad.look(1, 0, 400)     the right stick
// To test Solstice with it, give the page of the game: ?SOL_SLOT=test&SOL_TELL=1&SOL_MUTE=1
//   SOL_SLOT=test   what is kept is kept apart: the game of whoever owns that machine is not touched      SOL_CHAPTER=4  start there (never without SOL_SLOT on somebody's machine: it would write over their place)
//   SOL_TELL=1      window.solstice, twice a second: ch (chapter), place, x, z, hp (her lives), foes, foe (what the first of them has left), fps, late, lines, title, paused, pad
//   SOL_BOT=1       no pad needed: the game plays by itself
//   pad.down('A'); pad.up('A')    by hand      pad.unplug() / pad.plug()
window.pad = (() => {
  const NAMES = ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'BACK', 'START', 'L3', 'R3', 'UP', 'DOWN', 'LEFT', 'RIGHT', 'HOME'];
  const PRESS = 120, wait = ms => new Promise(r => setTimeout(r, ms));
  const state = { id: 'Xbox 360 Controller (XInput STANDARD GAMEPAD)', index: 0, connected: false, mapping: 'standard', timestamp: 0, axes: [0, 0, 0, 0], buttons: NAMES.map(() => ({ pressed: false, touched: false, value: 0 })) };
  const touch = () => { state.timestamp = performance.now(); };
  const tell = name => { const e = new Event(name); e.gamepad = state; window.dispatchEvent(e); };
  Object.defineProperty(navigator, 'getGamepads', { configurable: true, value: () => [state.connected ? state : null, null, null, null] });
  const set = (n, on) => { const b = state.buttons[NAMES.indexOf(n)]; if (!b) throw new Error('no such button: ' + n); b.pressed = b.touched = on; b.value = on ? 1 : 0; touch(); };
  const lean = async (i, x, y, ms) => { state.axes[i] = x; state.axes[i + 1] = y; touch(); await wait(ms); state.axes[i] = state.axes[i + 1] = 0; touch(); };
  const api = {
    state, down: n => set(n, true), up: n => set(n, false),
    press: async (n, ms = PRESS) => { set(n, true); await wait(ms); set(n, false); await wait(PRESS); },
    stick: (x, y, ms = 500) => lean(0, x, y, ms), look: (x, y, ms = 300) => lean(2, x, y, ms),
    plug: () => { state.connected = true; touch(); tell('gamepadconnected'); }, unplug: () => { state.connected = false; tell('gamepaddisconnected'); },
  };
  api.plug();
  return api;
})();
