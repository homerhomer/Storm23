**Storm23+**contains custom rules, audio/callout controls, lamp/display logic, and lock bug fixes built on top of Storm23 (STORM_MAJOR_VERSION 2023, STORM_MINOR_VERSION 2). Because the original baseline Storm23 file was not attached alongside it, the list below catalogs the custom features, tuning, and explicitly marked fixes directly visible inside Storm23_6MalmO.ino rather than claiming an unverified line-by-line diff against an external repo.
  
 • Lock resync guard (STEP 1 FIX). Pauses lock mismatch checks during active multiballs and re-syncs saucer locks after a 1-second discrepancy in single-ball play.
• Multiball lock qualification guard (STEP 2 FIX). Qualifies standup locks silently during multiball instead of locking a ball or playing the ready callout right away.
• Storm Multiball saucer hold fix. Keeps multiball active when two balls sit in the saucers and kicks both back out if the last loose ball drains.
• Add-a-ball safety check. Checks that a ball is in the trough before serving and re-serves if the third ball drains immediately.
• Display 4 self-test fix. Unmasks all digits on the credit, playfield, and ball-in-play display during display test.
• Callout queue. Spaces out voice callouts with an 8-slot queue and a short delay before jackpot announcements.
• Drain pitch drop. Slows and lowers the music pitch over 900 ms when the last ball drains (unless muted or tilted).
• Music and sound updates. Restores the right background track after timed modes, delays player-add callouts until boot checks finish, and adds sounds for playfield X, outlanes, and extra ball.
• Roaming drop-target banks. Cycles the lit drop-target bank every 3 seconds until hit, then locks the sequence in order.
• Jackpot drop-target points. Awards 250 points times playfield X (plus 1 bonus) on earlier banks instead of zero points, and resets if hit out of order ahead of stage.
• Spinner Multiball jackpots. Lights a jackpot every 15 spins, boosts jackpot value once playfield X hits 4x, and doubles it if a second ball lands during the 3-second saucer hold.
• Storm Super and Mega Jackpots. Awards a 5x Super Jackpot on a double saucer lock with 3 balls in play and opens a 10-second loop window for a 15x Mega Jackpot.
• Feature Extra Ball. Lights Extra Ball on a rotating center drop target after completing any 2 of 5 main features (outside tournament mode).
• Frozen multiball timers. Pauses frenzy and playfield multiplier timers whenever more than one ball is in play.
• Bonus X return lanes and countdown. Keeps completed return lanes lit for 3,000 points times playfield X until collected at the loop, and pulses the active Bonus X lamp during countdown.
If you want, I can format this as release notes for players or a changelog for GitHub.

can you make a bullet list of fixes and gameplay updates


**Fixes**

• Lock resync guard (STEP 1 FIX). Pauses lock mismatch checks during active multiballs and re-syncs saucer locks after a 1000 ms discrepancy in single-ball play.
• Multiball lock qualification guard (STEP 2 FIX). Qualifies standup locks silently during multiball instead of locking a ball or playing the ready callout right away.
• Storm Multiball saucer hold fix. Keeps multiball active when two balls sit in the saucers and kicks both back out if the last loose ball drains.
• Add-a-ball trough check. Checks that a ball is in the trough before serving and re-serves if the third ball drains immediately.
• Display 4 self-test fix. Unmasks all digits on the credit, playfield, and ball-in-play display during display test.
• Outlane and extra ball audio. Adds sound effects and callouts for outlanes, extra ball awards, and playfield multiplier increases.

**Gameplay Updates**

• Roaming drop-target banks. Cycles the lit drop-target bank every 3000 ms until hit, then locks progression in order.
• Jackpot drop-target scoring. Awards 250 points times playfield X (plus 1 bonus) on earlier banks instead of zero points, and resets if hit ahead of stage.
• Spinner Multiball jackpots. Lights a jackpot every 15 spins, boosts jackpot value once playfield X hits 4x, and doubles it if a second ball lands during the 3000 ms saucer hold.
• Storm Super and Mega Jackpots. Awards a 5x Super Jackpot on a double saucer lock with 3 balls in play and opens a 10000 ms loop window for a 15x Mega Jackpot.
• Feature Extra Ball. Lights Extra Ball on a rotating center drop target after completing any 2 of 5 main features outside tournament scoring.
• Frozen multiball timers. Pauses frenzy and playfield multiplier timers whenever more than one ball is in play.
• Bonus X return lanes and countdown. Keeps completed return lanes lit for 3000 points times playfield X until collected at the loop, and pulses the active Bonus X lamp during countdown.
• Callout queue and drain pitch drop. Spaces out voice callouts with an 8-slot queue, restores background music after timed modes, and drops music pitch over 900 ms when the last ball drains.
