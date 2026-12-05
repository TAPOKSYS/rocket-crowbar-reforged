# Weapons and PowerUp

Numbers are damage values from the code. This is an alpha: balance is not final and not every number has been checked in play.


### How it works

Every weapon has two attacks: left mouse button (LMB) and right mouse button (RMB). Picking up a **PowerUp** replaces both with stronger ones. PowerUp attacks cost **energy** (the lambda icon next to health and armor shows it).

- The player who receives a PowerUp (randomly, for killing the holder, or as the last survivor) gets a full 100 energy. Energy does not drain over time.
- Energy cells lie on the map: +35 each. Without a PowerUp, energy is kept in a stash of up to 200. Maximum energy is 200.
- When energy runs out, the PowerUp passes to another random living player.
- The killer of a holder takes the holder's remaining energy if it is above 100, otherwise 100.
- Attack costs (below) are for Medium. Difficulty multiplies them: Easy ×0.75, Hard ×1.25, Hardcore ×1.5. Ammo use scales the same way.
- Difficulty is chosen in the F4 window (command `rcr_difficulty`). It also sets aim assist for human players: strong on Easy, light on Medium, none above.

### Weapons

| Weapon | LMB | RMB | PowerUp LMB (energy) | PowerUp RMB (energy) |
|---|---|---|---|---|
| Crowbar | strike | roaming rocket (90) | strike that sends a shock wave (40, radius 250, 3 s pause) (10) | homing rocket (8) |
| Glock | piece of meat (30) | sticky charge, explodes after 2 s (50) | acid piece (60 + splash 40) (5) | gas sticky charge (35 + 6×20) (8) |
| Magnum (Python) | lightning (55) | chain lightning (75, 3 jumps) | lightning with a flash (40) (8) | ball, 6 rounds (150), with a sight and a point (25) |
| MP5 | blaster (25) | explosive blaster, 1 round, 0.5 s (50, radius 200, detonates on a living target) | bouncing charges (30, 5 bounces) (2) | impulse: 5 rounds + grenade, 0.5 s charge (160, radius 200) (20) |
| Shotgun (clip 6) | thrown scientist (80), 1 shell | flying HEV suit (90, 75 without pull), 2 shells | running scientist (150), 1 shell (14) | crate, 2 s charge, 6 shells (300, radius 625) (35) |
| Crossbow (no zoom) | squealing bolt, explodes after 1.5 s (85) | gas cloud, 4 s | + 5 shards (30) (10) | wider cloud, 7 s (12) |
| RPG | mine (scientist or barney) | turret (200 HP) | homing ball (20) | "candle" (lasts 60 s or 5 kills) (25) |
| Gauss | discharge (60 to the target or the nearest one within 150) | ball lightning (350 speed, 4 s; every 0.2 s hits up to 3 targets within 300 for 20; explosion 40) | chain lightning, 0.5 s charge: 100/75/55/40/30 over jumps (10) | thunderstorm: a cloud above the aim point for 10 s, every 0.5 s a random visible enemy within 400 takes 35 (25) |
| Egon | blob (35 + 15, radiation 3×5) | shrinker, 8 s (a shrunk target can be crushed) | "living bomb" (300) (25) | guided nuclear rocket (400, radius 1200, also hits the shooter) (34) |
| Hivehand | ice shot (30; freezes a target left with ≤ 60 HP for 6 s) | charge 0.5–5 s: 30–150, freezes ≤ 90–600 HP for 12–36 s; held over 5 s it hurts you | ice grenade, radius 256 (12) | swarm of ice bugs, +5 s of freeze per bug (25) |
| Snark (spider) | laser-guided, 15 s | kamikaze (95) | swarm of 3, splits on bite (15) | chain kamikaze 80→60→45→32 (20) |
| Satchel | pack mine (120) | thief bug, 1 min | "Fake stock": an invulnerable headcrab places up to 5 decoys (90 each) (15) | "Initiation": a headcrab (20) |
| Hand grenade | blinding, 3 s | toss up 900 high, the landing is hard (double gravity on the way down, screen shake, dust ring) and costs 100 health | sticky pull 5 s + explosion 100 (12) | gravity grenade 8 s + 90 (12) |
| Lightsaber (slot 16) | strike 25, armor works | hold: 1.5 s charge and a shield (damage −50 %); release: full 250 through armor, gibs; partial 25–75; under 0.2 s is a normal strike | strike 40 through armor, a deadly hit tears the target apart (4) | hold: grab an enemy within 280 of the aim point and hold it; release: lightning 250 through armor (50) |
| Trip mine | trip mines and trampolines | | | |

### Frozen players

A frozen player is not stopped: he moves at a tenth of the speed, cannot jump, and his weapon timers run ten times slower. His screen turns blue until the thaw. Bots are slowed the same way.

### Grenades and the thrower

Hand grenades spare teammates. The thrower is hurt too while `rcr_grenade_self` is 1 (the default for now).

### Map rotation

At the end of a round the next map is picked at random from `mapcycle.txt`: every map once per round, never the current one.
