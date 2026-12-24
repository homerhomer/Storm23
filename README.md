# Storm23  
All new code that can run on Stern Lightning (1981)
  
## How to build this for your machine  
1) build or buy a board to interface an Arduino MEGA 2560 PRO with the MPU processor socket or J5 connector  
2) get this code, put it in a Storm23 folder  
3) update configuration in RPU_config.h to match your board type  
4) compile/install code on the Arduino MEGA 2560 PRO
5) Example audio files*: included in the audio package

     * Music by Karl Casey @ White Bat Audio
  
## More information
See the Pinball Refresh project documentation.
  
## Test / Audit / Settings from coin-door switch
Tests (test number shown in Credits, Ball in Play is blank)  
1 - Lamps  
2 - Displays (unmasks all digits on Display 4)  
3 - Solenoids  
4 - Switches  
5 - Sounds (Credit/Reset button cycles sound effects `1`–`45` and displays ID in Display 1)  

Settings & Audits (page number shown in Ball in Play, Credits is blank)  
1 - Award Score 1  
2 - Award Score 2  
3 - Award Score 3  
4 - High Score  
5 - Credits  
6 - Total Plays  
7 - Total Replays  
8 - High Score Beat  
9 - Chute 2 Coins  
10 - Chute 1 Coins  
11 - Chute 3 Coins  
12 - Reboot (All displays show 8007 (as in "BOOT"), and Credit/Reset button restarts)  
13 - Coins per Credit for Chute 1  
14 - Coins per Credit for Chute 2  
15 - Coins per Credit for Chute 3  
16 - Free Play  
17 - Ball Save (0, 5, 10, 15, or 20 seconds)  
18 - Sound Selector (0, 6, 7, 8, or 9)  
19 - Music Volume (0–10)  
20 - Sound Effects Volume (0–10)  
21 - Callouts Volume (0–10)  
22 - Tournament Scoring  
23 - Tilt Warnings (0–2)  
24 - Award Scores (0 = all extra balls, 7 = all specials)  
25 - Number of Balls Per Game (3, 5, or 99 for DIP default)  
26 - Scrolling Scores  
27 - Extra Ball Award (for tournament scoring, default 250,000)  
28 - Special Award (for tournament scoring, default 40,000)  
29 - Credit/Reset hold time for restart (0=immediate, 1, 2, 3 seconds, or 99 for never)  
30 - Sound Track 1 or 2  
31 - Saucer Eject (1=light, 2=normal, 3=strong)  
32 - Multiball Ball Save* (0 = off, 1 = on using Ball Save duration)  
33 - Spins to Start Spinner Multiball (25, 50, 75, 100, or 125; default 75)  
34 - Features Until Extra Ball (1–5; default 2)  
  
* Warning: because this machine lacks auto-plunge, multiball ball save will serve a ball into the   
  shooter lane during the ball save period and the player will have no incentive to put that ball into   
  play until they've drained the remaining balls.

# Storm 23 Rules  

## Skill Shot
	At ball start, a lit target sweeps back and forth across standups 3–7
	Hitting the active target awards 25,000 * ball number * playfield multiplier and flashes standups 3–7 for 4 seconds

## Multiballs
Complete 5 standups (3–7) to qualify lock #1  
Complete 2 & 2 (1, 2, 8, and 9) standups to qualify lock #2  
Frenzy and playfield multiplier timers will not expire during any multiball  
  
### Multiball #1 (Loop Multiball, 2 ball) -   
	with lock #1 (left saucer), complete loop 3 times without hitting standups 1–7 or drop bank 1  
	on 3rd completion, lock #1 is released (goal increases by 1 per start, up to 9)  
	playfield multiplier is increased by 2 for 30 seconds  
	loop for jackpot (goal * 10k * playfield multiplier), requalified by standups 1–7 or drop bank 1  
	loop for super jackpot (goal * 50k * playfield multiplier) while top saucer is holding a ball  
	top saucer for double jackpot (goal * 20k * playfield multiplier) - ejects after 10 seconds (requalify with loop)  
  
### Multiball #2 (Spinner Multiball, 2 ball) -   
	with lock #2 (right saucer), get 75 spins (adjustable 25–125; increases by 25 per start up to 225+) to eject lock #2  
	keeps current playfield multiplier and adds 30 seconds to the multiplier timer  
	spinner = 1k * playfield multiplier  
	every 15 spins lights saucer jackpot (base 25k) and raises playfield multiplier up to 4x  
	once at 4x, base jackpot increases by +500 per spin and +10k per 15-spin cycle  
	landing a saucer awards jackpot * playfield multiplier and holds 3 seconds  
	landing the second saucer during the 3-second hold upgrades to double jackpot (2x) and resets jackpot to 25k  

### Multiball #3 (Storm Multiball, 3 ball) -  
	With 2 balls locked, hit strobing lamp to start multiball (moves between 9 standups) 
	all drop targets reset  
	playfield multiplier is increased by 3 for 45 seconds  
	landing a saucer = jackpot (20k * playfield multiplier, holds for 15 seconds)  
	if two balls are in play and both are in saucers -- add a ball and double jackpot (40k * playfield multiplier)  
	if three balls are in play and both are in saucers -- super jackpot (100k * playfield multiplier, holds for 10 seconds)  
	all drops down during multiball = double jackpot (100k * playfield multiplier)  
	two balls in saucers and loop within 10 seconds = mega jackpot (300k * playfield multiplier)  
	  
### Jailbreak Multiball -  
	Knocking a locked ball from saucer  
	+1x playfield multiplier for 60 seconds  
	all standups lit  
  

## Modes  
Timers add together if multiple modes are started at once  
  
### Drop Frenzy  
	Start on the currently roaming lit drop bank (rotates every 3 seconds), then clear the remaining 2 banks in cyclic order (1 -> 2 -> 3 -> 1)  
	30 seconds  
	+1x playfield  
	All drops worth 2.5k * playfield multiplier and reset 3 seconds after being hit  
  
### Drop Jackpot (after completing Drop Frenzy)  
	After drop frenzy, drops reset and the starting bank roams every 3 seconds until hit  
	Clear 3 banks in cyclic order starting from the locked-in bank; hitting an out-of-order bank scores no points and can reset progress  
	After 3 banks are completed, player gets a jackpot of 50k * playfield multiplier  
  
### Drop Double Jackpot (after completing Drop Jackpot)  
	Same cyclic bank rules with a 20-second per-bank reset timer after hitting a target; pays 100k * playfield multiplier  
  
### Drop Super & Mega (as above, with less time)  
	Super Jackpot: 15-second reset timer, pays 250k * playfield multiplier  
	Mega Jackpot: 10-second reset timer, pays 500k * playfield multiplier, then loops back to normal drop order  
  

### Turnaround / Spinner Alternation (aka Spinner frenzy)  
	Starts with turnaround (lights spinner for 5 seconds)  
	Spinner lights turnaround  
	Alternate 3 times (6 hits) for spinner/turnaround frenzy  
	2.5k * playfield multiplier per spin  
	10k * playfield multiplier per turnaround  
	25 seconds  
	+1x playfield  
  
### Combos  
	Left inlane - turnaround  
	Left inlane - spinner  
	Left inlane - 2s drop  
	Left to right  
	right inlane - turnaround  
	right inlane - 1s drop  
	right inlane - 2s drop  
	right to left  

  3 combos achieved = holdover bonus x  
  6 combos achieved = holdover bonus  
  8 combos achieved = double timers  

### Return Lanes, Bonus X & Extra Ball
	Completing all 4 top/bottom return lanes lights Bonus X on the loop (up to 5x); lit lanes pay 3,000 * playfield multiplier while waiting to collect  
	Clearing any drop target bank spots one unlit return lane  
	Completing 2 eligible features (adjustable 1–5: Drop Frenzy, Spinner Frenzy, Loop Multiball, Spinner Multiball, Storm Multiball) lights Extra Ball on a rotating center drop target (slingshots cycle the lit bank)  
  
## Spinner Value  
	Unlit = 100  
	Lit = 1000  
	Spinner Multiball = 1000  
	Frenzy = 2500  

## Changelog (vs. Earlier README Draft)
- **Tests & Settings:** Documented Display 4 unmasking in Display Test (Test 2), sound cycling (`1`–`45`) in Sound Test (Test 5), updated Setting 32 (`Multiball Ball Save`) to an on/off toggle (`0` or `1`) using the Ball Save timer, updated Setting 33 default to `75` spins (`25`–`125`), and added Setting 34 (`Features Until Extra Ball`, `1`–`5`, default `2`).
- **Skill Shot, Return Lanes & Extra Ball:** Added documentation for the sweeping standups `3`–`7` Skill Shot, 4-lane Bonus X qualification on the loop (with drop-bank lane spotting), and feature-based Extra Ball qualification on rotating center drop targets.
- **Loop Multiball:** Clarified standup `1`–`7` / drop bank `1` reset and jackpot requalification rules, goal-scaled jackpot values (`10k` / `20k` / `50k` base), and Super Jackpot scoring while Saucer 1 holds a ball.
- **Spinner Multiball:** Updated start requirement to `75` spins (adjustable `25`–`125`), multiplier retention with `+30s` timer extension, `1k` base spin value, 15-spin saucer jackpot lighting (`25k` base with `+500`/spin and `+10k`/cycle scaling at `4x`), and the 3-second dual-saucer Double Jackpot window.
- **Storm Multiball:** Updated saucer and drop-bank jackpot payouts (`20k` single saucer, `40k` 2-ball Add-a-Ball Double Jackpot, `100k` 3-ball Super Jackpot, `100k` all-drops Double Jackpot, and `300k` 10-second loop Mega Jackpot).
- **Drop Targets & Spinner Frenzy:** Replaced fixed `1 -> 2 -> 3` drop bank wording with 3-second roaming start and cyclic progression, updated Drop Frenzy (`2.5k`) and escalating jackpot values (`50k`, `100k`, `250k`, `500k`) with per-bank reset timers (`20s`, `15s`, `10s`), and updated Spinner Frenzy duration (`25s`) and turnaround scoring (`10k`).
