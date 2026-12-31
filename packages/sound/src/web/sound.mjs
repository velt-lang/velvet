// sound, in a browser: `native_web.velt` calls these. (velvet-platform's platform.mjs says how a page takes such a module in.)
//
// The mixer is the C of all systems, as a WebAssembly module (mixer.mjs), and there are two of it. The page's answers the program at once: which voices
// play, what is heard, a mix into an array. The other lies in the browser's audio thread, which nothing in the page holds up; it is this very file
// again (`Heard`). It is told each order, those of one turn together, and tells every 20 ms how it stands: what is heard is what it says.
//
// A browser plays nothing before the user's first press, and stops when a call comes in or the phone is locked. Meanwhile the page's mixer goes on by the clock,
// unheard, as on a desktop without a device; when there is sound, the other begins from how that one stands.
//
// The page itself (`sound.page`) only has the browser's device, which a press has to start; the program and the audio thread speak past it.

const RATE = 48000;
/** Blocks of 128 frames between two reports. */
const TELLS = 8;
/** What `how` of a start says: sound; none of it, but as if; no device at all, for tests. */
const [AUDIBLE, SILENT, PRETENDED] = [0, 1, 2];
/** So often the mixers that nobody hears go on (ms), and so much at most at once (s). */
const [CLOCK, LEAP] = [20, 1];
/** Samples of a sound that go to the audio thread at once, 0.4 ms of its time, and how long until the next (ms). */
const [SOME, PAUSE] = [1 << 17, 4];

/** One of the two: the module's functions, and its memory. */
class Mixing {
  constructor(module) {
    this.x = new WebAssembly.Instance(module, {}).exports;
  }

  bytes(at, count) {
    return new Uint8Array(this.x.memory.buffer, at, count);
  }

  floats(at, count) {
    return new Float32Array(this.x.memory.buffer, at, count);
  }

  /** A copy of `list` in the memory, for `use`. */
  lent(list, use) {
    const at = this.x.malloc(list.byteLength);
    this.bytes(at, list.byteLength).set(new Uint8Array(list.buffer, list.byteOffset, list.byteLength));
    try {
      return use(at);
    } finally {
      this.x.free(at);
    }
  }

  /** `vsnd_how` as C has it, for `use`. */
  how([volume, pitch, pan, x, y, z, full, gone, from, loopFrom, loopTo, at, fade, placed, group, paused], use) {
    const list = new DataView(new ArrayBuffer(120));
    [volume, pitch, pan, x, y, z, full, gone].forEach((v, i) => list.setFloat64(i * 8, v, true));
    [from, loopFrom, loopTo, at].forEach((v, i) => list.setBigInt64(64 + i * 8, v, true));
    list.setFloat64(96, fade, true);
    [placed, group, paused].forEach((v, i) => list.setInt32(104 + i * 4, v, true));
    return this.lent(list, use);
  }

  /** How mixer `m` stands. */
  told(m) {
    const at = this.x.malloc(this.x.vsnd_web_room(m));
    const all = this.bytes(at, this.x.vsnd_web_tell(m, at)).slice();
    this.x.free(at);
    return all;
  }
}

// In the audio thread.

/** Numbers of the page's for what is here: `sounds`, `streams`, `mixers`. */
const heard = () => class Heard extends AudioWorkletProcessor {
  constructor({ processorOptions: { code } }) {
    super();
    this.mixing = new Mixing(new WebAssembly.Module(code));
    this.sounds = new Map();
    this.streams = new Map();
    this.mixers = new Map();
    this.out = this.mixing.x.malloc(1024);
    this.port.onmessage = ({ data }) => this.take(data);
  }

  take(orders) {
    for (const [what, ...given] of orders) this[what](...given);
  }

  /** The program's end: orders come by it from now on, and reports go there. */
  program(port) {
    this.reports = port;
    port.onmessage = ({ data }) => this.take(data);
  }

  sound(id, frames, channels, rate) {
    this.sounds.set(id, this.mixing.x.vsnd_web_empty(frames, channels, rate));
  }

  some(id, from, samples) {
    if (this.sounds.get(id)) this.mixing.lent(samples, (at) => this.mixing.x.vsnd_web_some(this.sounds.get(id), from, at, samples.length));
  }

  soundEnds(id) {
    if (this.sounds.get(id)) this.mixing.x.vsnd_data_free(this.sounds.get(id));
    this.sounds.delete(id);
  }

  /** `bytes`: all of the page's, with what is written and not yet played. One that is here already is an old state of it. */
  stream(id, bytes) {
    this.streamEnds(id);
    const at = this.mixing.x.malloc(bytes.length);
    this.mixing.bytes(at, bytes.length).set(bytes);
    this.mixing.x.vsnd_web_stream_own(at);
    this.streams.set(id, at);
  }

  write(id, samples, frames) {
    this.mixing.lent(samples, (at) => this.mixing.x.vsnd_stream_write(this.streams.get(id), at, frames));
  }

  streamIsWhole(id) {
    this.mixing.x.vsnd_stream_end(this.streams.get(id));
  }

  streamEnds(id) {
    if (this.streams.has(id)) this.mixing.x.vsnd_stream_free(this.streams.get(id));
    this.streams.delete(id);
  }

  /** `state`: the page's as it told it; `voices`: of each its slot, and the sound or stream it plays. `turn` comes back with each report. */
  begin(id, voices, state, playing, silent, turn) {
    const { mixing: { x }, sounds, streams } = this;
    this.end(id);
    const m = x.vsnd_mixer_new(voices);
    this.mixing.lent(state, (at) => {
      x.vsnd_web_adopt(m, at);
      for (const [slot, sound, stream] of playing) x.vsnd_web_goes_on(m, at, slot, sounds.get(sound) ?? 0, streams.get(stream) ?? 0);
    });
    const seam = x.malloc(24);
    this.mixing.bytes(seam, 24).fill(0);
    this.mixers.set(id, { m, seam, silent, turn, given: new Float32Array(TELLS * 256), blocks: 0, leaves: false });
  }

  play(id, name, sound, stream, how) {
    const it = this.mixers.get(id);
    if (it) this.mixing.how(how, (at) => this.mixing.x.vsnd_web_play(it.m, name, this.sounds.get(sound) ?? 0, this.streams.get(stream) ?? 0, at));
  }

  /** Any function of C that takes a mixer and numbers. */
  call(id, name, given) {
    const it = this.mixers.get(id);
    if (it) this.mixing.x[name](it.m, ...given);
  }

  /** The page's goes on from here; what is heard goes down to silence. */
  leave(id) {
    const it = this.mixers.get(id);
    if (!it) return;
    this.tell(id, it);
    this.mixing.x.vsnd_web_leave(it.m);
    it.leaves = true;
  }

  /** At once. (One that left may be gone already.) */
  end(id) {
    if (!this.mixers.has(id)) return;
    const { m, seam } = this.mixers.get(id);
    this.mixers.delete(id);
    this.mixing.x.vsnd_mixer_free(m);
    this.mixing.x.free(seam);
  }

  /** Tests: how many there are here. */
  count() {
    this.port.postMessage({ count: `${this.mixers.size} mixers, ${this.streams.size} streams` });
  }

  tell(id, it) {
    const state = this.mixing.told(it.m);
    const given = it.given.slice(0, it.blocks * 256);
    this.reports.postMessage({ id, turn: it.turn, state, given }, [state.buffer, given.buffer]);
    it.blocks = 0;
  }

  process(_, [[left, right]]) {
    const { x } = this.mixing;
    for (const [id, it] of this.mixers) {
      const sounds = x.vsnd_web_out(it.m, it.seam, this.out);
      const out = this.mixing.floats(this.out, 256);
      if (!it.silent) for (let i = 0; i < 128; i++) (left[i] += out[i * 2]), (right[i] += out[i * 2 + 1]);
      if (it.leaves) {
        if (!sounds) this.end(id);
        continue;
      }
      it.given.set(out, it.blocks * 256);
      if (++it.blocks === TELLS) this.tell(id, it);
    }
    return true;
  }
};

if (typeof AudioWorkletProcessor !== "undefined") registerProcessor("velvet-mixer", heard());

// Beside the program.

/** The browser's device, as far as there is one: asked for by the first mixer that plays, and one for all. */
class Device {
  /** `changed`: there is sound now, or none any more. `reported`: a report came. */
  constructor(page, code, changed, reported) {
    // `there`: the audio thread is. `latency`: from there to the ear, in seconds.
    [this.there, this.up, this.latency, this.orders] = [false, false, 0, []];
    const { port1, port2 } = new MessageChannel();
    this.port = port1;
    port1.onmessage = ({ data }) => reported(data);
    page.told = {
      there: () => void (this.there = true),
      latency: (seconds) => void (this.latency = seconds),
      up(up) {
        device.up = up;
        changed(up);
      },
    };
    const device = this;
    page.tell("begin", code, port2);
  }

  /** Those of one turn go together. `moved`: a buffer that goes there, and is gone here. */
  order(what, moved) {
    if (this.orders.length === 0) queueMicrotask(() => this.send());
    this.orders.push(what);
    if (moved) (this.moved ??= []).push(moved);
  }

  send() {
    if (this.orders.length > 0) this.port.postMessage(this.orders, this.moved ?? []);
    [this.orders, this.moved] = [[], undefined];
  }
}

/** What the program made, by the numbers that the page's C gave: a mixer, a sound, a stream. */
class Sounds {
  constructor(host, page, code) {
    [this.host, this.page, this.code, this.mixing] = [host, page, code, new Mixing(new WebAssembly.Module(code))];
    [this.mixers, this.sounds, this.streams, this.lowers, this.device, this.clock] = [new Map(), new Map(), new Map(), new Map(), null, 0];
  }

  /** The program's memory: a list that it lent for this call. */
  theirs(at, count) {
    return new Float32Array(this.host.memory().buffer, at, count);
  }

  /** `use` writes into a piece of this memory, which goes to the program's at `to`. */
  given(to, count, use) {
    const { x } = this.mixing;
    const at = x.malloc(count * 4);
    this.mixing.floats(at, count).set(this.theirs(to, count));
    const answer = use(at);
    this.theirs(to, count).set(this.mixing.floats(at, count));
    x.free(at);
    return answer;
  }

  // Sounds: the page's mixer has everything of one but its samples. These wait here until there is an audio thread, and lie there from then on.

  sound(at, frames, channels, rate) {
    const id = this.mixing.x.vsnd_web_light(frames, channels, rate);
    // `pieces`: where those begin that the audio thread has yet to get; null: it doesn't know the sound.
    const one = { samples: this.theirs(at, Number(frames) * channels).slice(), pieces: null, channels, rate, full: 0, freed: false };
    this.sounds.set(id, one);
    if (this.device?.there) this.needs(id, 0);
    return id;
  }

  /** It goes there piece by piece, from `from` on (a frame) and round: the first is more than a second, so that it may play at once. */
  hand(id, one) {
    one.pieces = Array.from({ length: Math.ceil(one.samples.length / SOME) }, (_, i) => i * SOME);
    this.device.order(["sound", id, BigInt(one.samples.length / one.channels), one.channels, one.rate]);
  }

  some(id, one) {
    clearTimeout(one.next);
    do {
      const at = one.pieces.shift();
      const piece = one.samples.slice(at, at + SOME);
      this.device.order(["some", id, at, piece], piece.buffer);
    } while (one.pieces.length > 0 && globalThis.document?.hidden); // (a page's timers come once a second then)
    if (one.pieces.length > 0) one.next = setTimeout(() => this.some(id, one), PAUSE);
    else one.samples = null;
  }

  /** The audio thread plays it from this frame on: what it needs first goes first. */
  needs(id, from) {
    const one = this.sounds.get(id);
    if (one.pieces === null) this.hand(id, one);
    if (one.samples === null) return;
    const at = Number(from) * one.channels;
    const first = one.pieces.findIndex((piece) => piece + SOME > at);
    if (first > 0) one.pieces.push(...one.pieces.splice(0, first));
    this.some(id, one);
  }

  soundEnds(id) {
    this.sounds.get(id).freed = true;
    this.mixing.x.vsnd_data_free(id);
    this.sweep();
  }

  /** Lets go of sounds that nobody has, and of which no voice plays any more. */
  sweep() {
    const { x } = this.mixing;
    for (const [id, one] of this.sounds) {
      if (!one.freed || !x.vsnd_web_alone(id)) continue;
      // (Not before: a voice may have to begin anew there.)
      clearTimeout(one.next);
      if (one.pieces !== null) this.device.order(["soundEnds", id]);
      if (one.full) x.vsnd_data_free(one.full);
      x.vsnd_data_free(id);
      this.sounds.delete(id);
    }
  }

  // Streams: whole in both, as they are short. The audio thread gets one when a voice plays it there.

  stream(channels, rate) {
    const id = this.mixing.x.vsnd_stream_new(channels, rate);
    if (id) this.streams.set(id, { channels, there: false });
    return id;
  }

  handStream(id) {
    this.streams.get(id).there = true;
    this.device.order(["stream", id, this.mixing.bytes(id, this.mixing.x.vsnd_web_stream_size(id)).slice()]);
  }

  write(id, at, frames) {
    const { channels, there } = this.streams.get(id);
    const samples = this.theirs(at, Number(frames) * channels).slice();
    this.mixing.lent(samples, (here) => this.mixing.x.vsnd_stream_write(id, here, frames));
    if (there) this.device.order(["write", id, samples, frames], samples.buffer);
  }

  streamIsWhole(id) {
    this.mixing.x.vsnd_stream_end(id);
    if (this.streams.get(id).there) this.device.order(["streamIsWhole", id]);
  }

  streamEnds(id) {
    if (this.streams.get(id).there) this.device.order(["streamEnds", id]);
    this.streams.delete(id);
    this.mixing.x.vsnd_stream_free(id);
  }

  /** Tests: how many sounds and streams hold memory. */
  living() {
    this.sweep();
    return this.mixing.x.vsnd_test_living() - [...this.sounds.values()].filter((one) => one.full).length;
  }

  // Mixers.

  mixer(voices) {
    const m = this.mixing.x.vsnd_mixer_new(voices);
    if (m) this.mixers.set(m, { voices, playing: null, away: false, turn: 0, last: 0, time: 0 });
    return m;
  }

  mixerEnds(m) {
    this.stop(m);
    this.mixers.delete(m);
    this.mixing.x.vsnd_mixer_free(m);
    this.sweep();
  }

  start(m, how) {
    const it = this.mixers.get(m);
    if (it.playing !== null) return;
    [it.playing, it.last] = [how, performance.now()];
    this.mixing.x.vsnd_start_output(m, how, 0);
    this.clock ||= setInterval(() => this.tick(), CLOCK);
    if (how === PRETENDED) return void this.mixing.x.vsnd_web_device(m, 1, 0.02);
    this.device ??= new Device(this.page, this.code, (up) => this.changed(up), (report) => this.told(report));
    if (this.device.up) this.away(m, it);
  }

  stop(m) {
    const it = this.mixers.get(m);
    if (it.playing === null) return;
    if (it.away) this.device.order(["leave", m]);
    [it.playing, it.away] = [null, false];
    this.mixing.x.vsnd_stop_output(m);
    if (![...this.mixers.values()].some((other) => other.playing !== null)) this.clock = void clearInterval(this.clock);
  }

  changed(up) {
    if (!up) this.back();
    for (const [m, it] of this.mixers) {
      if (it.playing === null || it.playing === PRETENDED) continue;
      if (up) this.away(m, it);
      else {
        [it.away, it.last] = [false, performance.now()];
        this.mixing.x.vsnd_web_device(m, 0, 0);
      }
    }
  }

  /** Nobody hears the audio thread any more: what it has of mixers and streams goes, or it would play on, whatever became of them here meanwhile. */
  back() {
    for (const [m, it] of this.mixers) if (it.away) this.device.order(["end", m]);
    for (const [id, one] of this.streams) {
      if (one.there) this.device.order(["streamEnds", id]);
      one.there = false;
    }
  }

  /** The audio thread's mixer goes on from here. */
  away(m, it) {
    const { x } = this.mixing;
    for (const [id, one] of this.sounds) if (one.pieces === null) this.needs(id, 0);
    const playing = [];
    for (let slot = 0; slot < it.voices; slot++) {
      const [sound, stream] = [x.vsnd_web_data_at(m, slot), x.vsnd_web_stream_at(m, slot)];
      if (stream) this.handStream(stream);
      if (sound) this.needs(sound, x.vsnd_web_place_at(m, slot));
      if (sound || stream) playing.push([slot, sound, stream]);
    }
    [it.away, it.turn] = [true, it.turn + 1];
    this.device.order(["begin", m, it.voices, this.mixing.told(m), playing, it.playing === SILENT, it.turn]);
    x.vsnd_web_device(m, 1, this.device.latency);
    [it.heardAt, it.time] = [performance.now(), x.vsnd_time(m)];
  }

  told({ id: m, turn, state, given }) {
    const it = this.mixers.get(m);
    // (After `stop` the last one still counts, unless the mixer began anew or was used since.)
    if (!it || it.turn !== turn || (!it.away && it.playing !== null)) return;
    // (Once it is left there is silence, whatever came before.)
    const frames = it.away ? BigInt(given.length / 2) : 0n;
    this.mixing.lent(state, (at) => this.mixing.lent(given, (samples) => this.mixing.x.vsnd_web_told(m, at, state.length, samples, frames)));
    it.heardAt = performance.now();
    if (it.away) this.mixing.x.vsnd_web_device(m, 1, this.device.latency);
    else it.turn += 1;
    this.sweep();
  }

  /** The mixers that play and that nobody hears go on. (In a page that nobody sees this comes once a second or less: there they fall behind.) */
  tick() {
    const { x } = this.mixing;
    const now = performance.now();
    for (const [m, it] of this.mixers) {
      if (it.playing === null || it.away) continue;
      const frames = Math.floor(Math.min((now - it.last) / 1000, LEAP) * RATE);
      it.last = now;
      if (it.playing === PRETENDED) this.fill(m, it);
      const at = x.malloc(frames * 8);
      x.vsnd_mix(m, at, BigInt(frames));
      x.free(at);
    }
    this.sweep();
  }

  /** Frames given out since the last report, by the clock: no more than there are between two of them. */
  since(it) {
    return it.away ? BigInt(Math.floor(Math.min((performance.now() - it.heardAt) / 1000 * RATE, TELLS * 128))) : 0n;
  }

  /** Never less than it was. */
  time(m) {
    const it = this.mixers.get(m);
    const now = this.mixing.x.vsnd_time(m) + this.since(it);
    if (now > it.time) it.time = now;
    return it.time;
  }

  /** Its voices get the samples of their sounds here: for what is mixed into an array, and for tests. */
  fill(m, it) {
    const { x } = this.mixing;
    for (let slot = 0; slot < it.voices; slot++) {
      const id = x.vsnd_web_data_at(m, slot);
      const one = id && this.sounds.get(id);
      if (!one) continue;
      if (one.samples === null) {
        this.said ??= console.warn("sound: a mix into an array has none of the sounds that the page's audio thread has: not in a browser") ?? true;
        continue;
      }
      one.full ||= this.mixing.lent(one.samples, (at) => x.vsnd_data_new(at, BigInt(one.samples.length / one.channels), one.channels, one.rate));
      x.vsnd_web_sees(m, slot, one.full);
    }
  }

  mix(m, to, frames) {
    const it = this.mixers.get(m);
    it.turn += 1; // a report that is still on its way comes too late
    this.fill(m, it);
    this.given(to, Number(frames) * 2, (at) => this.mixing.x.vsnd_mix(m, at, frames));
    this.sweep();
  }

  /** An order: here, and where it is heard. */
  call(m, name, ...given) {
    this.mixing.x[name](m, ...given);
    if (this.mixers.get(m).away) this.device.order(["call", m, name, given]);
  }
}

export default function sound(host, page) {
  let all = null;
  const it = () => (all ??= new Sounds(host, page, host.mixerCode()));
  const x = () => it().mixing.x;
  /** Files that are loaded, by their paths: where they lie here, and how many hold them. */
  const files = new Map();
  const opened = (path, open) => (files.has(path) ? x()[open](files.get(path).at) : 0);
  const imports = {
    sound_hold(path, bytes) {
      const one = files.get(path) ?? { at: it().mixing.lent(bytes, (at) => x().vsnd_web_hold(at, bytes.length)), holds: 0 };
      if (!one.at) return 0;
      one.holds++;
      files.set(path, one);
      return one.at;
    },
    sound_let_go(path) {
      const one = files.get(path);
      if (--one.holds > 0) return;
      files.delete(path);
      x().vsnd_web_let_go(one.at);
    },
    sound_open_bytes: (path) => opened(path, "vsnd_web_bytes"),
    sound_open_file: (path) => opened(path, "vsnd_web_file"),

    sound_data_new: (at, frames, channels, rate) => it().sound(at, frames, channels, rate),
    sound_data_free: (id) => it().soundEnds(id),

    sound_stream_new: (channels, rate) => it().stream(channels, rate),
    sound_stream_room: (id) => x().vsnd_stream_room(id),
    sound_stream_write: (id, at, frames) => it().write(id, at, frames),
    sound_stream_end: (id) => it().streamIsWhole(id),
    sound_stream_free: (id) => it().streamEnds(id),
    sound_test_living: () => it().living(),

    sound_mixer_new: (voices) => it().mixer(voices),
    sound_mixer_free: (m) => it().mixerEnds(m),
    sound_mix: (m, to, frames) => it().mix(m, to, frames),
    sound_mix_out(m, turn, seam, to, frames) {
      const own = it().theirs(seam, 6).slice();
      return all.mixing.lent(own, (s) => {
        const mixed = all.given(to, Number(frames) * 2, (at) => x().vsnd_mix_out(m, turn, s, at, frames));
        all.theirs(seam, 6).set(all.mixing.floats(s, 6));
        return mixed;
      });
    },
    sound_recent(m, to, frames, back) {
      const later = it().since(all.mixers.get(m));
      all.given(to, Number(frames) * 2, (at) => x().vsnd_recent(m, at, frames, back > later ? back - later : 0n));
    },
    sound_time: (m) => it().time(m),
    sound_playing: (m) => x().vsnd_playing(m),
    sound_starved: (m) => x().vsnd_starved(m),
    sound_play(m, sound, stream, ...how) {
      const name = it().mixing.how(how, (at) => x().vsnd_play(m, sound, stream, at));
      if (name === 0n) return name;
      if (sound) x().vsnd_web_sees(m, Number(name & 0xffffffffn), 0);
      if (!all.mixers.get(m).away) return name;
      if (stream) all.handStream(stream);
      else all.needs(sound, how[8]);
      all.device.order(["play", m, name, sound, stream, how]);
      return name;
    },
    sound_voice_playing: (m, voice) => x().vsnd_voice_playing(m, voice),
    sound_voice_at: (m, voice) => x().vsnd_voice_at(m, voice),
    sound_voice_volume: (m, ...given) => it().call(m, "vsnd_voice_volume", ...given),
    sound_voice_pitch: (m, ...given) => it().call(m, "vsnd_voice_pitch", ...given),
    sound_voice_pan: (m, ...given) => it().call(m, "vsnd_voice_pan", ...given),
    sound_voice_place: (m, ...given) => it().call(m, "vsnd_voice_place", ...given),
    sound_voice_pause: (m, ...given) => it().call(m, "vsnd_voice_pause", ...given),
    sound_voice_stop: (m, ...given) => it().call(m, "vsnd_voice_stop", ...given),
    sound_group_volume: (m, ...given) => it().call(m, "vsnd_group_volume", ...given),
    sound_group_pause: (m, ...given) => it().call(m, "vsnd_group_pause", ...given),
    sound_listener: (m, ...given) => it().call(m, "vsnd_listener", ...given),

    sound_start_output: (m, how) => it().start(m, how),
    sound_stop_output: (m) => it().stop(m),
    sound_heard: (m) => x().vsnd_heard(m),
    sound_latency: (m) => x().vsnd_latency(m),
    sound_test_cuts: () => 0,
    sound_test_break: () => {},

    sound_unpack(at, kind, channels, frames, to) {
      const each = [1, 2, 3, 4, 4, 8][kind];
      const bytes = new Uint8Array(host.memory().buffer, at, Number(frames) * channels * each).slice();
      it().mixing.lent(bytes, (from) => all.given(to, Number(frames) * Math.min(channels, 2), (into) => x().vsnd_unpack(from, kind, channels, frames, into)));
    },
    sound_bytes_size: (b) => x().vsnd_bytes_size(b),
    sound_bytes_read(b, at, to, count) {
      const into = x().malloc(Number(count));
      const n = x().vsnd_bytes_read(b, at, into, count);
      if (n > 0n) new Uint8Array(host.memory().buffer, to, Number(n)).set(all.mixing.bytes(into, Number(n)));
      x().free(into);
      return n;
    },
    sound_bytes_close: (b) => x().vsnd_bytes_close(b),
    sound_file_channels: (f) => x().vsnd_file_channels(f),
    sound_file_rate: (f) => x().vsnd_file_rate(f),
    sound_file_frames: (f) => x().vsnd_file_frames(f),
    sound_file_read: (f, to, frames) => all.given(to, Number(frames) * x().vsnd_file_channels(f), (at) => x().vsnd_file_read(f, at, frames)),
    sound_file_seek: (f, frame) => x().vsnd_file_seek(f, frame),
    sound_file_close: (f) => x().vsnd_file_close(f),

    sound_lower_new(channels, rate) {
      const l = x().vsnd_lower_new(channels, rate);
      all.lowers.set(l, channels);
      return l;
    },
    sound_lower_free: (l) => (all.lowers.delete(l), x().vsnd_lower_free(l)),
    sound_lower_seek: (l, frame) => x().vsnd_lower_seek(l, frame),
    sound_lower_give: (l, at, frames) => all.mixing.lent(all.theirs(at, Number(frames) * all.lowers.get(l)).slice(), (from) => x().vsnd_lower_give(l, from, frames)),
    sound_lower_take: (l, to, frames) => all.given(to, Number(frames) * all.lowers.get(l), (at) => x().vsnd_lower_take(l, at, frames)),
  };
  return imports;
}

/** The page's half (platform.mjs says what that is): the browser's device. */
sound.page = (_, program) => {
  /** So often it is looked whether the way to the ear became longer: with other headphones (ms). */
  const LOOKS = 1000;
  let [context, node, up, latency] = [null, null, false, 0];
  const wake = () => context.state !== "running" && context.resume().catch(() => {});
  const measure = () => {
    const now = context.baseLatency + (context.outputLatency || 0);
    if (now !== latency) program.tell("latency", (latency = now));
  };
  const look = () => {
    if (up === (node !== null && context.state === "running")) return;
    up = !up;
    measure();
    program.tell("up", up);
  };
  const thread = async (code, port) => {
    if (!isSecureContext) return void console.warn("sound: a page has sound only over https or on localhost: it goes on unheard");
    await context.audioWorklet.addModule(import.meta.url);
    node = new AudioWorkletNode(context, "velvet-mixer", { numberOfInputs: 0, outputChannelCount: [2], processorOptions: { code } });
    node.port.postMessage([["program", port]], [port]);
    node.connect(context.destination);
    program.tell("there");
    setInterval(() => up && measure(), LOOKS);
    look();
  };
  program.told = {
    begin(code, port) {
      try {
        context = new AudioContext({ sampleRate: RATE, latencyHint: "interactive" });
      } catch {
        return void console.warn("sound: this browser gives none: it goes on unheard");
      }
      context.onstatechange = look;
      // Only a press may start it, on a phone also again after a call.
      for (const press of ["pointerdown", "pointerup", "touchend", "keydown"]) addEventListener(press, wake, { capture: true, passive: true });
      document.addEventListener("visibilitychange", () => document.hidden || wake());
      wake();
      thread(code, port).catch((error) => console.warn(`sound: the browser's audio thread doesn't start: it goes on unheard (${error.message})`));
    },
  };
};
