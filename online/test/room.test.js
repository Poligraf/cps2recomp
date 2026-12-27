// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
// The waiting room's countries: a chosen one is passed on to the others; none, or anything not two letters, is not.

import assert from "node:assert/strict";
import test from "node:test";
import { Room } from "../src/index.js";

test("a chosen country is passed on, in capitals; none or a bad one is not", async () => {
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const here = async (secret, more) => (await room.fetch(new Request("https://room/here", { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3"], protocol: 10, version: "v", ...more }) }))).json();
  await here("a", { country: "fr" });
  let seen = await here("b", {});
  assert.equal(seen.players[0].country, "FR");
  seen = await here("a", {});
  assert.equal(seen.players[0].country, undefined);
  for (const country of ["FRA", "1x", "<b", 7, null]) {
    await here("b", { country });
    assert.equal((await here("a", {})).players[0].country, undefined, JSON.stringify(country));
  }
});

test("one lost check-in from a launcher in the background doesn't hide its player; one gone is let go", async (t) => {
  t.mock.timers.enable({ apis: ["Date"], now: 1e12 });
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const here = async (secret) => (await room.fetch(new Request("https://room/here", { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3"], protocol: 10, version: "v" }) }))).json();
  await here("b");
  t.mock.timers.tick(28 * 1000); // (10 seconds, 8 without an answer, 10 more)
  assert.deepEqual((await here("a")).players.map((p) => p.name), ["b"]);
  t.mock.timers.tick(3 * 1000);
  assert.deepEqual((await here("a")).players, []);
});

test("players on another version are told apart, with it; one who blocked or takes no invitations is not", async () => {
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const here = async (secret, more) => (await room.fetch(new Request("https://room/here", { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3"], protocol: 10, version: "2.2.0", ...more }) }))).json();
  const me = await here("a", {});
  await here("b", {});
  await here("c", { version: "2.1.0", protocol: 9 });
  await here("d", { version: "2.1.0", invitable: false });
  await here("e", { version: "2.1.0", blocked: [me.id] });
  const seen = await here("a", {});
  assert.deepEqual(seen.players.map((p) => [p.name, p.version]), [["b", "2.2.0"]]);
  assert.deepEqual(seen.others.map((p) => [p.name, p.version]), [["c", "2.1.0"]]);
});

// Challenges: an invitation made in the launcher, no game started until it is accepted
function challengeRoom() {
  const room = new Room({ storage: { async get() {}, async put() {}, async setAlarm() {} } }, {});
  const post = async (path, secret, more) => (await room.fetch(new Request(`https://room/${path}`, { method: "POST",
    body: JSON.stringify({ secret: secret.repeat(16), name: secret, games: ["sfa3", "vsav"], protocol: 10, version: "v", asks: true, ...more }) }))).json();
  return { room, post };
}

test("a challenge waits for the player asked; accepting it tells the asker, and ends the others to either", async () => {
  const { post } = challengeRoom();
  const a = await post("here", "a", {}), b = await post("here", "b", {}), c = await post("here", "c", {});
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "sfa3", title: "Alpha 3" } })).ask.state, "waiting");
  assert.equal((await post("here", "c", { ask: { to: b.id, game: "vsav" } })).ask.state, "waiting");
  const seen = await post("here", "b", {});
  assert.deepEqual(seen.invitations.map((i) => [i.code, i.name, i.game, i.ask]), [[`ask:${a.id}`, "a", "sfa3", true], [`ask:${c.id}`, "c", "vsav", true]]);
  assert.equal(seen.players.find((p) => p.name === "a").asks, true);
  assert.deepEqual(await post("accept", "b", { from: a.id }), { accepted: true });
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "sfa3" } })).ask.state, "accepted");
  assert.equal((await post("here", "c", { ask: { to: b.id, game: "vsav" } })).ask.state, "busy");
  assert.deepEqual((await post("here", "b", {})).invitations, []);
  // (both busy while the match starts: a new challenge to either is told so)
  assert.equal((await post("here", "c", { ask: { to: a.id, game: "vsav" } })).ask.state, "busy");
  assert.equal((await post("here", "c", {})).players.find((p) => p.name === "b").busy, true);
});

test("a challenge declined, unanswered, taken back, or to a player away or busy", async (t) => {
  t.mock.timers.enable({ apis: ["Date"], now: 1e12 });
  const { post } = challengeRoom();
  const a = await post("here", "a", {}), b = await post("here", "b", {});
  await post("here", "a", { ask: { to: b.id, game: "sfa3" } });
  await post("decline", "b", { code: `ask:${a.id}` });
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "sfa3" } })).ask.state, "declined");
  await post("here", "a", {}); // (taken back: gone)
  assert.equal((await post("here", "a", {})).ask, undefined);
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "vsav" } })).ask.state, "waiting");
  for (let n = 0; n < 4; n++) { // (both launchers checking in, the asker saying its challenge, for 32 seconds)
    t.mock.timers.tick(8 * 1000);
    await post("here", "b", {});
    if (n < 3) {
      assert.equal((await post("here", "a", { ask: { to: b.id, game: "vsav" } })).ask.state, "waiting");
    }
  }
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "vsav" } })).ask.state, "unanswered");
  assert.deepEqual(await post("accept", "b", { from: a.id }), { accepted: false, state: "unanswered" });
  await post("here", "b", { away: true });
  await post("here", "a", {});
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "sfa3" } })).ask.state, "away");
  assert.equal((await post("here", "a", {})).players.find((p) => p.name === "b").away, true);
});

test("two players challenging each other to the same game: the first challenge is accepted, the second joins it", async () => {
  const { post } = challengeRoom();
  const a = await post("here", "a", {}), b = await post("here", "b", {});
  await post("here", "a", { ask: { to: b.id, game: "sfa3" } });
  assert.equal((await post("here", "b", { ask: { to: a.id, game: "sfa3" } })).ask.state, "crossed");
  assert.equal((await post("here", "a", { ask: { to: b.id, game: "sfa3" } })).ask.state, "accepted");
});

test("an older launcher is given no challenges, and sees no away players", async () => {
  const { post } = challengeRoom();
  const a = await post("here", "a", {});
  const old = await post("here", "o", { asks: false });
  await post("here", "b", { away: true });
  assert.equal((await post("here", "a", { ask: { to: old.id, game: "sfa3" } })).ask.state, "away");
  const seen = await post("here", "o", { asks: false, ask: { to: a.id, game: "sfa3" } });
  assert.deepEqual(seen.invitations, []);
  assert.equal(seen.ask, undefined);
  assert.deepEqual(seen.players.map((p) => p.name), ["a"]);
});
