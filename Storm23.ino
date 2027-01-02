/**************************************************************************
    Storm23 is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.


    See <https://www.gnu.org/licenses/>.
*/

#include "RPU_Config.h"
#include "RPU.h"
#include "DropTargets.h"
#include "Storm23.h"
#include "SelfTestAndAudit.h"
#include "AudioHandler.h"
#include "LampAnimations.h"
#include <EEPROM.h>

//  "Music by Karl Casey @ White Bat Audio"

// Remaining feature ideas
//    extra ball? special?
//

#define STORM_MAJOR_VERSION  2023
#define STORM_MINOR_VERSION  2
#define DEBUG_MESSAGES  0


/*********************************************************************

    Game specific code

*********************************************************************/

// MachineState
//  0 - Attract Mode
//  negative - self-test modes
//  positive - game play
char MachineState = 0;
boolean MachineStateChanged = true;
#define MACHINE_STATE_ATTRACT         0
#define MACHINE_STATE_INIT_GAMEPLAY   1
#define MACHINE_STATE_INIT_NEW_BALL   2
#define MACHINE_STATE_NORMAL_GAMEPLAY 4
#define MACHINE_STATE_COUNTDOWN_BONUS 99
#define MACHINE_STATE_BALL_OVER       100
#define MACHINE_STATE_MATCH_MODE      110
#define MACHINE_STATE_DIAGNOSTICS     120

#define MACHINE_STATE_ADJUST_FREEPLAY             (MACHINE_STATE_TEST_DONE-1)
#define MACHINE_STATE_ADJUST_BALL_SAVE            (MACHINE_STATE_TEST_DONE-2)
#define MACHINE_STATE_ADJUST_SOUND_SELECTOR       (MACHINE_STATE_TEST_DONE-3)
#define MACHINE_STATE_ADJUST_MUSIC_VOLUME         (MACHINE_STATE_TEST_DONE-4)
#define MACHINE_STATE_ADJUST_SFX_VOLUME           (MACHINE_STATE_TEST_DONE-5)
#define MACHINE_STATE_ADJUST_CALLOUTS_VOLUME      (MACHINE_STATE_TEST_DONE-6)
#define MACHINE_STATE_ADJUST_TOURNAMENT_SCORING   (MACHINE_STATE_TEST_DONE-7)
#define MACHINE_STATE_ADJUST_TILT_WARNING         (MACHINE_STATE_TEST_DONE-8)
#define MACHINE_STATE_ADJUST_AWARD_OVERRIDE       (MACHINE_STATE_TEST_DONE-9)
#define MACHINE_STATE_ADJUST_BALLS_OVERRIDE       (MACHINE_STATE_TEST_DONE-10)
#define MACHINE_STATE_ADJUST_SCROLLING_SCORES     (MACHINE_STATE_TEST_DONE-11)
#define MACHINE_STATE_ADJUST_EXTRA_BALL_AWARD     (MACHINE_STATE_TEST_DONE-12)
#define MACHINE_STATE_ADJUST_SPECIAL_AWARD        (MACHINE_STATE_TEST_DONE-13)
#define MACHINE_STATE_ADJUST_RESET_HOLD_TIME      (MACHINE_STATE_TEST_DONE-14)
#define MACHINE_STATE_ADJUST_SOUND_TRACK          (MACHINE_STATE_TEST_DONE-15)
#define MACHINE_STATE_ADJUST_SAUCER_EJECT         (MACHINE_STATE_TEST_DONE-16)
#define MACHINE_STATE_ADJUST_MULTIBALL_BALL_SAVE  (MACHINE_STATE_TEST_DONE-17)
#define MACHINE_STATE_ADJUST_SPINS_UNTIL_MB       (MACHINE_STATE_TEST_DONE-18)
#define MACHINE_STATE_ADJUST_FEATURES_FOR_EB      (MACHINE_STATE_TEST_DONE-19)
#define MACHINE_STATE_ADJUST_DROP_SEQ_FOR_BT      (MACHINE_STATE_TEST_DONE-20)
#define MACHINE_STATE_ADJUST_DONE                 (MACHINE_STATE_TEST_DONE-21)

// 20 base SelfTestAndAudit entries + 20 Storm23 entries + trailing 0 terminator,
// indexed by (-1 - curState).
byte SelfTestStateToCalloutMap[] = {
  136, 137, 135, 134, 133, 140, 141, 142, 139, 143, 144, 145, 146, 147, 148, 149, 138, 150, 151, 152, // <- SelfTestAndAudit modes
  // Starting Storm23 specific modes
  153, 154, 155, 156, 157, 158, // Freeplay through Callouts volume
  159, 160, 161, 162, 163, 164, 165, // through special award
  171, 172, 173, 174, 175, 176, // Allow reset, sound track, saucer eject, mb ball save, spins until mb, features for eb
  177, // Drop sequences for bonus time
  0
};



#define GAME_MODE_SKILL_SHOT                        1
#define GAME_MODE_UNSTRUCTURED_PLAY                 2
#define GAME_MODE_LOCK_SEQUENCE_1                   3
#define GAME_MODE_LOCK_SEQUENCE_2                   4
#define GAME_MODE_STORM_ADD_A_BALL                  5
#define GAME_MODE_WIZARD                            6
#define GAME_MODE_WIZARD_SERVE                      7


#define EEPROM_BALL_SAVE_BYTE           100
#define EEPROM_FREE_PLAY_BYTE           101
#define EEPROM_SOUND_SELECTOR_BYTE      102
#define EEPROM_SKILL_SHOT_BYTE          103
#define EEPROM_TILT_WARNING_BYTE        104
#define EEPROM_AWARD_OVERRIDE_BYTE      105
#define EEPROM_BALLS_OVERRIDE_BYTE      106
#define EEPROM_TOURNAMENT_SCORING_BYTE  107
#define EEPROM_SFX_VOLUME_BYTE          108
#define EEPROM_MUSIC_VOLUME_BYTE        109
#define EEPROM_SCROLLING_SCORES_BYTE    110
#define EEPROM_CALLOUTS_VOLUME_BYTE     111
#define EEPROM_GOALS_UNTIL_WIZ_BYTE     112
#define EEPROM_IDLE_MODE_BYTE           113
#define EEPROM_WIZ_TIME_BYTE            114
#define EEPROM_SPINNER_ACCELERATOR_BYTE 115
#define EEPROM_COMBOS_GOAL_BYTE         116
#define EEPROM_RESET_HOLD_TIME_BYTE     117
#define EEPROM_SOUND_TRACK_BYTE         118
#define EEPROM_SAUCER_EJECT_BYTE        119
#define EEPROM_MB_BALL_SAVE_BYTE        120
#define EEPROM_SPINS_UNTIL_MB_BYTE      121
#define EEPROM_FEATURES_FOR_EB_BYTE     122
#define EEPROM_DROP_SEQ_FOR_BT_BYTE     123
#define EEPROM_EXTRA_BALL_SCORE_UL      140
#define EEPROM_SPECIAL_SCORE_UL         144


#define CALLOUT_QUEUE_SIZE 8
#define CALLOUT_MIN_GAP_MS 2200
#define JACKPOT_CALLOUT_DELAY_MS 600

#define SOUND_EFFECT_NONE                               0
#define SOUND_EFFECT_BONUS_ADD                          1
#define SOUND_EFFECT_BONUS_COLLECT                      2
#define SOUND_EFFECT_TILT_WARNING                       3
#define SOUND_EFFECT_TILT                               4
#define SOUND_EFFECT_SCORE_TICK                         5
#define SOUND_EFFECT_DROP_TARGET_HIT                    6
#define SOUND_EFFECT_DROP_TARGET_NO_POINTS              7
#define SOUND_EFFECT_DROP_TARGET_VALUE_HIT              8
#define SOUND_EFFECT_DROP_TARGET_RESET                  9
#define SOUND_EFFECT_DROP_TARGET_STAGE_COMPLETE         10
#define SOUND_EFFECT_DROP_TARGET_MODE_COMPLETE          11
#define SOUND_EFFECT_MATCH_SPIN                         12
#define SOUND_EFFECT_SLING_SHOT                         13
#define SOUND_EFFECT_SPINNER                            14
#define SOUND_EFFECT_ALTERNATION_ADVANCE                15
#define SOUND_EFFECT_SPINNER_LIT                        16
#define SOUND_EFFECT_LOOP                               17
#define SOUND_EFFECT_LOOP_LIT                           18
#define SOUND_EFFECT_INLANE                             19
#define SOUND_EFFECT_INLANE_LIT                         20
#define SOUND_EFFECT_STANDUP                            21
#define SOUND_EFFECT_STANDUP_LIT                        22
#define SOUND_EFFECT_SAUCER_REJECTED                    23
#define SOUND_EFFECT_DROP_TARGET_STORM_HIT              24
#define SOUND_EFFECT_DROP_TARGET_STORM_CLEARED          25
#define SOUND_EFFECT_ADD_CREDIT                         26
#define SOUND_EFFECT_SPINNER_MAX                        27
#define SOUND_EFFECT_LIGHTNING_1                        28
#define SOUND_EFFECT_LIGHTNING_2                        29
#define SOUND_EFFECT_LIGHTNING_3                        30
#define SOUND_EFFECT_LIGHTNING_4                        31
#define SOUND_EFFECT_LIGHTNING_5                        32
#define SOUND_EFFECT_LIGHTNING_6                        33
#define SOUND_EFFECT_LIGHTNING_7                        34
#define SOUND_EFFECT_LIGHTNING_8                        35
#define SOUND_EFFECT_LIGHTNING_9                        36
#define SOUND_EFFECT_LIGHTNING_10                       37
#define SOUND_EFFECT_LIGHTNING_11                       38
#define SOUND_EFFECT_LIGHTNING_12                       39
#define SOUND_EFFECT_SAUCER_HOLD                        40
#define SOUND_EFFECT_BONUS_X_LIT                        41
#define SOUND_EFFECT_BONUS_X_INCREASED                  42
#define SOUND_EFFECT_PLAYFIELD_X_INCREASED              43
#define SOUND_EFFECT_OUTLANE                            44
#define SOUND_EFFECT_JACKPOT                            45

#define SOUND_EFFECT_COIN_DROP_1                        100
#define SOUND_EFFECT_COIN_DROP_2                        101
#define SOUND_EFFECT_COIN_DROP_3                        102
#define SOUND_EFFECT_MACHINE_START                      120

#define SOUND_EFFECT_SELF_TEST_CPC_START                180
#define SOUND_EFFECT_SELF_TEST_AUDIO_OPTIONS_START      190
#define SOUND_EFFECT_SELF_TEST_CRB_OPTIONS_START        210
#define SOUND_EFFECT_SELF_TEST_MBBS_WARNING             220


// Game play status callouts
#define SOUND_EFFECT_VP_VOICE_NOTIFICATIONS_START                 300
#define SOUND_EFFECT_VP_BALL_MISSING                              300
#define SOUND_EFFECT_VP_PLAYER_ONE_UP                             301
#define SOUND_EFFECT_VP_PLAYER_TWO_UP                             302
#define SOUND_EFFECT_VP_PLAYER_THREE_UP                           303
#define SOUND_EFFECT_VP_PLAYER_FOUR_UP                            304
#define SOUND_EFFECT_VP_JACKPOT                                   305
#define SOUND_EFFECT_VP_DOUBLE_JACKPOT                            306
#define SOUND_EFFECT_VP_SUPER_JACKPOT                             307
#define SOUND_EFFECT_VP_MEGA_JACKPOT                              308
#define SOUND_EFFECT_VP_TIMERS_DOUBLED                            309

#define SOUND_EFFECT_VP_ADD_PLAYER_1                              310
#define SOUND_EFFECT_VP_ADD_PLAYER_2                              (SOUND_EFFECT_VP_ADD_PLAYER_1+1)
#define SOUND_EFFECT_VP_ADD_PLAYER_3                              (SOUND_EFFECT_VP_ADD_PLAYER_1+2)
#define SOUND_EFFECT_VP_ADD_PLAYER_4                              (SOUND_EFFECT_VP_ADD_PLAYER_1+3)

#define SOUND_EFFECT_VP_SHOOT_AGAIN                               314
#define SOUND_EFFECT_VP_EXTRA_BALL                                315
#define SOUND_EFFECT_VP_BALL_LOCKED                               316
#define SOUND_EFFECT_VP_SPINNER_FRENZY                            317
#define SOUND_EFFECT_VP_DROP_TARGET_FRENZY                        318
#define SOUND_EFFECT_VP_COMBO_1                                   319
#define SOUND_EFFECT_VP_COMBO_2                                   320
#define SOUND_EFFECT_VP_COMBO_3                                   321
#define SOUND_EFFECT_VP_COMBO_4                                   322
#define SOUND_EFFECT_VP_COMBO_5                                   323
#define SOUND_EFFECT_VP_COMBO_6                                   324
#define SOUND_EFFECT_VP_COMBO_7                                   325
#define SOUND_EFFECT_VP_COMBO_8                                   326
#define SOUND_EFFECT_VP_BALL_1_LOCKED                             327
#define SOUND_EFFECT_VP_BALL_2_LOCKED                             328
#define SOUND_EFFECT_VP_LOCK_1_READY                              329
#define SOUND_EFFECT_VP_LOCK_2_READY                              330
#define SOUND_EFFECT_VP_SKILL_SHOT                                331
#define SOUND_EFFECT_VP_LOOP_MULTIBALL_START                      332
#define SOUND_EFFECT_VP_SPINNER_MULTIBALL_START                   333
#define SOUND_EFFECT_VP_STORM_MULTIBALL_START                     334
#define SOUND_EFFECT_VP_BONUS_X_HELD                              335
#define SOUND_EFFECT_VP_BONUS_HELD                                336
#define SOUND_EFFECT_VP_CAPTURE_THE_VALKYRIE                      337
#define SOUND_EFFECT_VP_ODIN_PLEASED                              338
#define SOUND_EFFECT_VP_RETURN_TO_VALHALLA                        339
#define SOUND_EFFECT_VP_END_DROP_TARGET_FRENZY                    340
#define SOUND_EFFECT_VP_END_SPINNER_FRENZY                        341
#define SOUND_EFFECT_VP_JAILBREAK_MULTIBALL                       342
#define SOUND_EFFECT_VP_OUTLANE                                   343
#define SOUND_EFFECT_VP_EXTRA_BALL_LIT                            344
#define SOUND_EFFECT_VP_DROP_TARGET_FRENZY_READY                  345
#define SOUND_EFFECT_VP_SPINNER_FRENZY_READY                      346
#define SOUND_EFFECT_VP_LOOP_MULTIBALL_READY                      347
#define SOUND_EFFECT_VP_SPINNER_MULTIBALL_READY                   348
#define SOUND_EFFECT_VP_STORM_MULTIBALL_READY                     349
#define SOUND_EFFECT_VP_DROP_TARGET_JACKPOT                       350
#define SOUND_EFFECT_VP_WIZARD_MODE_READY                         351
#define SOUND_EFFECT_VP_WIZARD_MODE_SERVE                         352
#define SOUND_EFFECT_VP_WIZARD_MODE_START                         353
#define SOUND_EFFECT_VP_BONUS_TIME_EARNED                         354
#define SOUND_EFFECT_VP_BONUS_TIME_START                          355
#define SOUND_EFFECT_VP_BONUS_TIME_OVER                           356
#define SOUND_EFFECT_VP_LOOP_MULTIBALL_OVER                       357
#define SOUND_EFFECT_VP_SPINNER_MULTIBALL_OVER                    358
#define SOUND_EFFECT_VP_STORM_MULTIBALL_OVER                      359
#define SOUND_EFFECT_VP_SHOOT_UPPER_TARGETS                       360
#define SOUND_EFFECT_VP_SHOOT_LOOP_FOR_JACKPOT                    361
#define SOUND_EFFECT_VP_SHOOT_LOOP_TO_LIGHT                       362
#define SOUND_EFFECT_VP_SHOOT_SAUCERS                             363
#define SOUND_EFFECT_VP_SHOOT_DROP_TARGETS                        364

#define SOUND_EFFECT_RALLY_SONG_1                 500
#define SOUND_EFFECT_RALLY_SONG_2                 501
#define SOUND_EFFECT_RALLY_SONG_3                 502
#define SOUND_EFFECT_BACKGROUND_SONG_1            525
#define SOUND_EFFECT_BACKGROUND_SONG_2            526
#define SOUND_EFFECT_BACKGROUND_SONG_3            527
#define SOUND_EFFECT_BACKGROUND_AFTER_MULTI       530
#define SOUND_EFFECT_BACKGROUND_STORM_READY       550
#define SOUND_EFFECT_BACKGROUND_SPINNER_FRENZY    560
#define SOUND_EFFECT_BACKGROUND_DROP_FRENZY       565
#define SOUND_EFFECT_BACKGROUND_MULTIBALL         575
#define SOUND_EFFECT_BACKGROUND_WIZARD            585


#define SOUND_EFFECT_DIAG_START                   1900
#define SOUND_EFFECT_DIAG_CREDIT_RESET_BUTTON     1900
#define SOUND_EFFECT_DIAG_SELECTOR_SWITCH_ON      1901
#define SOUND_EFFECT_DIAG_SELECTOR_SWITCH_OFF     1902
#define SOUND_EFFECT_DIAG_STARTING_ORIGINAL_CODE  1903
#define SOUND_EFFECT_DIAG_STARTING_NEW_CODE       1904
#define SOUND_EFFECT_DIAG_ORIGINAL_CPU_DETECTED   1905
#define SOUND_EFFECT_DIAG_ORIGINAL_CPU_RUNNING    1906
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_U10         1907
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_U11         1908
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_1           1909
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_2           1910
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_3           1911
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_4           1912
#define SOUND_EFFECT_DIAG_PROBLEM_PIA_5           1913
#define SOUND_EFFECT_DIAG_STARTING_DIAGNOSTICS    1914


#define MAX_DISPLAY_BONUS               99
#define TILT_WARNING_DEBOUNCE_TIME      1000

/*********************************************************************

    Machine state and options

*********************************************************************/
byte Credits = 0;
byte SoundSelector = 6;
byte BallSaveNumSeconds = 0;
byte MaximumCredits = 40;
byte BallsPerGame = 3;
byte ScoreAwardReplay = 0;
byte MusicVolume = 6;
byte SoundEffectsVolume = 8;
byte CalloutsVolume = 10;
byte ChuteCoinsInProgress[3];
byte TotalBallsLoaded = 3;
byte TimeRequiredToResetGame = 1;
byte NumberOfBallsInPlay = 0;
byte NumberOfBallsLocked = 0;
byte LampType = 0;
boolean FreePlayMode = false;
boolean HighScoreReplay = true;
boolean MatchFeature = true;
boolean TournamentScoring = false;
boolean ScrollingScores = true;
unsigned long ExtraBallValue = 0;
unsigned long SpecialValue = 0;
unsigned long CurrentTime = 0;
unsigned long HighScore = 0;
unsigned long AwardScores[3];
unsigned long CreditResetPressStarted = 0;
unsigned long Saucer1EjectTime = 0;
unsigned long Saucer2EjectTime = 0;

AudioHandler Audio;



/*********************************************************************

    Game State

*********************************************************************/
byte CurrentPlayer = 0;
byte CurrentBallInPlay = 1;
byte CurrentNumPlayers = 0;
byte Bonus[4];
byte BonusX[4];
byte GameMode = GAME_MODE_SKILL_SHOT;
byte MaxTiltWarnings = 2;
byte NumTiltWarnings = 0;
byte CurrentAchievements[4];

boolean SamePlayerShootsAgain = false;
boolean ExtraBallCollected = false;
boolean SpecialCollected = false;
boolean TimersPaused = true;
boolean CountdownBonusHurryUp = false;


unsigned long CurrentScores[4];
unsigned long BallFirstSwitchHitTime = 0;
unsigned long BallTimeInTrough = 0;
unsigned long GameModeStartTime = 0;
unsigned long GameModeEndTime = 0;
unsigned long LastTiltWarningTime = 0;
unsigned long ScoreAdditionAnimation;
unsigned long ScoreAdditionAnimationStartTime;
unsigned long LastRemainingAnimatedScoreShown;
unsigned long PlayfieldMultiplier;
unsigned long LastTimeThroughLoop;
unsigned long LastSwitchHitTime;
unsigned long BallSaveEndTime;

#define BALL_SAVE_GRACE_PERIOD        2000
#define BALL_SERVE_SOLENOID_TIME      60
#define OUTHOLE_KICKER_SOLENOID_TIME  24
#define KNOCKER_SOLENOID_TIME         16
#define SAUCER_KICKOUT_TIME           0

/*********************************************************************

    Game Specific State Variables

*********************************************************************/
byte TotalSpins[4];
byte SpinnerMaxGoal[4];
byte IdleMode;
byte SkillShotTarget;
byte DropTargetMode[4];
byte DropTargetStage[4];
#define DROP_TARGET_ROAM_INTERVAL_MS  3000

boolean DropTargetRoaming[4];
byte DropTargetBanksCleared[4];
char DropTargetDirection[4];
unsigned long DropTargetRoamLastSwitch = 0;
byte AlternationMode[4];
byte ReturnLaneStatus[4];
byte LoopSpinnerAlternation;
byte StandupLevel[4];
byte LoopMultiballCounter;
byte LoopMulitballGoal[4];
byte BonusXIncreaseAvailable[4];
byte HoldoverAwards[4];
byte SoundTrackNum = 1;
byte SaucerEjectStrength = 1;
byte MultiballBallSave = 0;
byte SpinsUntilMultiball = 50;
byte FeaturesUntilExtraBall = 2;
byte DropSequencesUntilBonusTime = 2;
byte DropSequencesCompleted[4];
boolean BonusTimeEarned[4];
boolean BonusTimePlayed[4];
boolean BonusTimeActive = false;
boolean BonusTimeExpired = false;
unsigned long BonusTimeEndTime = 0;
unsigned long BonusTimeSavedScore = 0;
boolean BonusTimeValkyrieActive = false;
byte BonusTimeValkyriePos = 0;
char BonusTimeValkyrieDir = 1;
byte BonusTimeValkyrieTarget = 0;
byte BonusTimeValkyrieHits = 0;
unsigned long BonusTimeValkyrieLastStep = 0;
unsigned long BonusTimeValkyrieNextDirFlip = 0;
unsigned long BonusTimeValkyrieLastHit = 0;
#define BONUS_TIME_DURATION_MS      60000
#define BONUS_TIME_VALKYRIE_STEP_MS 450

#define HOLDOVER_BONUS_X            0x01
#define HOLDOVER_TIMER_MULTIPLIER   0x04

#define NUM_BALL_SEARCH_SOLENOIDS   4
byte BallSearchSolenoidToTry;
byte BallSearchCyclesCompleted = 0;
byte BallSearchSols[NUM_BALL_SEARCH_SOLENOIDS] = {SOL_LEFT_SLING_TOP, SOL_RIGHT_SLING_TOP, SOL_LEFT_SLING, SOL_RIGHT_SLING};
#define BALL_SEARCH_LEFT_SLING_TOP_INDEX  0
#define BALL_SEARCH_RIGHT_SLING_TOP_INDEX 1
#define BALL_SEARCH_LEFT_SLING_INDEX      2
#define BALL_SEARCH_RIGHT_SLING_INDEX     3


// Machine locks is a curated variable that keeps debounced
// knowledge of how many balls are trapped in different mechanisms.
// It's initialized the first time that attract mode is run,
// and then it's maintained by "UpdateLockStatus", which only 
// registers change when a state is changed for a certain
// amount of time.
byte MachineLocks; 
byte PlayerLockStatus[4];

#define LOCK_1_ENGAGED        0x10
#define LOCK_2_ENGAGED        0x20
#define LOCKS_ENGAGED_MASK    0x30
#define LOCK_1_AVAILABLE      0x01
#define LOCK_2_AVAILABLE      0x02
#define LOCKS_AVAILABLE_MASK  0x03

unsigned long FeaturesCompleted[4];

#define FEATURE_DROP_TARGET_FRENZY    0x01
#define FEATURE_SPINNER_FRENZY        0x02
#define FEATURE_LOOP_MULTIBALL        0x04
#define FEATURE_SPINNER_MULTIBALL     0x08
#define FEATURE_STORM_MULTIBALL       0x10
#define FEATURE_ALL_COMBOS            0x20
#define FEATURE_JACKPOT_AWARDED       0x40
#define ELIGIBLE_EB_FEATURES (FEATURE_DROP_TARGET_FRENZY | FEATURE_SPINNER_FRENZY | FEATURE_LOOP_MULTIBALL | FEATURE_SPINNER_MULTIBALL | FEATURE_STORM_MULTIBALL)


boolean IdleModeEnabled = false;
boolean OutlaneSpecialLit[4];
boolean ExtraBallLit[4];
boolean ExtraBallFeatureAwarded[4];
byte ExtraBallBank[4];
boolean DropTargetHurryLamp[3];
boolean LoopMultiballRunning;
boolean LoopMultiballJackpotReady;
boolean LoopMultiballDoubleJackpotReady;
boolean SpinnerMultiballRunning;
boolean SpinnerMultiballJackpotReady;
boolean SpinnerMultiballDoubleJackpotReady;
unsigned long SpinnerMultiballJackpotValue = 0;
byte SpinnerMultiballJackpotMultiplier = 1;
unsigned long SpinnerMultiballDisplayTime = 0;

boolean StormMultiballReady[4];
boolean StormMultiballRunning;
boolean StormMultiballMegaJackpotReady;
boolean JailBreakMultiballRunning;
boolean JailBreakJackpotReady;
boolean WizardModeReady[4];
boolean PreserveCalloutAcrossNewBall = false;
boolean WizardModeRunning;
boolean WizardBallServed = false;
boolean WizardServeCalloutPlayed = false;
unsigned long LastWizardSaveServe = 0;

boolean IsAnyMultiballRunning() {
  return LoopMultiballRunning || SpinnerMultiballRunning ||
         StormMultiballRunning || JailBreakMultiballRunning ||
         WizardModeRunning;
}

void CheckWizardModeStart(boolean allowOnBallOver = false);
boolean WaitingForFifthFeatureToEnd();
void ResetFeatureReminderTimer();
void QueueFeatureReadyCallout(unsigned int soundId, byte priority = 5);
void QueueLockFeatureAvailableCallout(byte lockIndex);
#define FEATURE_READY_REMINDER_MS 45000
#define MULTIBALL_REMINDER_MS 25000
#define MAX_FEATURE_REMINDERS_PER_BALL 2
unsigned long LastFeatureReminderTime = 0;
byte NextFeatureReminderIndex = 0;
byte FeatureReminderCounts[8] = {0, 0, 0, 0, 0, 0, 0, 0};

extern boolean UpperLockSwitchState[2];
extern unsigned long Saucer1ScheduledEject;
extern unsigned long Saucer2ScheduledEject;
// True while Storm Multiball has both upper saucers occupied or scheduled to eject,
// preventing ManageGameMode() and drain handling from ending multiball early.
boolean StormHasTwoBallsLocked() {
  if (!StormMultiballRunning) return false;
  return (NumberOfBallsLocked >= 2) ||
  (UpperLockSwitchState[0] && UpperLockSwitchState[1]) ||
  (Saucer1ScheduledEject != 0 && Saucer2ScheduledEject != 0);
}

unsigned int StandupHits[4];
#define STANDUP_1             0x0001
#define STANDUP_2             0x0002
#define STANDUP_3             0x0004
#define STANDUP_4             0x0008
#define STANDUP_5             0x0010
#define STANDUP_6             0x0020
#define STANDUP_7             0x0040
#define STANDUP_8             0x0080
#define STANDUP_9             0x0100
#define STANDUPS_FOR_LOCK_1   0x007C
#define STANDUPS_FOR_LOCK_2   0x0183
#define STANDUPS_ALL          0x01FF

unsigned long LoopMultiballCountChangedTime;
unsigned long BonusXAnimationStart;

unsigned long PlayfieldMultiplierExpiration;
unsigned long BallSearchNextSolenoidTime;
unsigned long BallSearchSolenoidFireTime[NUM_BALL_SEARCH_SOLENOIDS];
unsigned long TicksCountedTowardsStatus;
unsigned long BonusChangedTime;
unsigned long BallRampKicked;
unsigned long DropTargetResetTime[3];
unsigned long DropTargetHurryTime[3];
unsigned long DropTargetFrenzyEndTime;
unsigned long SpinnerFrenzyEndTime;
unsigned long LoopSpinnerLastAlternationTime;
unsigned long SpinnerLitEndTime;
unsigned long StandupFlashEndTime[9];
unsigned long Saucer1ScheduledEject;
unsigned long Saucer2ScheduledEject;
unsigned long StormLampsLastChange;
unsigned long FrenzyDropLastHit;
unsigned long FrenzySpinnerAnimStart;
unsigned long FrenzySpinnerAnimEnd;
unsigned long LastTurnaroundHit;
unsigned long LastSaucer1Hit;
unsigned long LastSaucer2Hit;
unsigned long PlayScoreAnimationTick = 2500;

// Combo tracking variables
unsigned long LastLeftInlane;
unsigned long LastRightInlane;
unsigned long CombosAchieved[4];

#define SPINNER_FRENZY_TIME             30000

#define COMBO_LEFT_TO_2BANK             0x01
#define COMBO_RIGHT_TO_2BANK            0x02
#define COMBO_LEFT_TO_LOOP              0x04
#define COMBO_RIGHT_TO_LOOP             0x08
#define COMBO_LEFT_TO_SPINNER           0x10
#define COMBO_RIGHT_TO_UPPER            0x20
#define COMBO_LEFT_TO_RIGHT             0x40
#define COMBO_RIGHT_TO_LEFT             0x80

#define DROP_TARGETS_IN_ORDER           0
#define DROP_TARGETS_FRENZY             1
#define DROP_TARGETS_JACKPOT            2
#define DROP_TARGETS_DOUBLE_JACKPOT     3
#define DROP_TARGETS_SUPER_JACKPOT      4
#define DROP_TARGETS_MEGA_JACKPOT       5
#define DROP_TARGET_FRENZY_TIME         30000
DropTargetBank DropTargets1(3, 1, DROP_TARGET_TYPE_STRN_1, 8);
DropTargetBank DropTargets2(3, 1, DROP_TARGET_TYPE_STRN_1, 8);
DropTargetBank DropTargets3(3, 1, DROP_TARGET_TYPE_STRN_1, 8);

#define IDLE_MODE_NONE                  0
#define IDLE_MODE_BALL_SEARCH           9

#define COMBO_EXPIRATION_TIME     2000
#define SKILL_SHOT_AWARD          25000
#define SUPER_SKILL_SHOT_AWARD    50000


#define DROP_TARGET_JACKPOT_VALUE             50000
#define LOOP_AND_SPINNER_JACKPOT_VALUE        10000
#define STORM_MULTIBALL_JACKPOT_VALUE         20000
#define LOOP_MULTIBALL_JACKPOT_VALUE          10000
#define SPINNER_MULTIBALL_JACKPOT_VALUE       37500


/******************************************************
 * 
 * Adjustments Serialization
 * 
 */


void ReadStoredParameters() {
   for (byte count=0; count<3; count++) {
    ChuteCoinsInProgress[count] = 0;
  }
 
  HighScore = RPU_ReadULFromEEProm(RPU_HIGHSCORE_EEPROM_START_BYTE, 10000);
  Credits = RPU_ReadByteFromEEProm(RPU_CREDITS_EEPROM_BYTE);
  if (Credits > MaximumCredits) Credits = MaximumCredits;

  ReadSetting(EEPROM_FREE_PLAY_BYTE, 0);
  FreePlayMode = (EEPROM.read(EEPROM_FREE_PLAY_BYTE)) ? true : false;

  BallSaveNumSeconds = ReadSetting(EEPROM_BALL_SAVE_BYTE, 15);
  if (BallSaveNumSeconds > 20) BallSaveNumSeconds = 20;

  SoundSelector = ReadSetting(EEPROM_SOUND_SELECTOR_BYTE, 3);
  if (SoundSelector > 9) SoundSelector = 6;

  MusicVolume = ReadSetting(EEPROM_MUSIC_VOLUME_BYTE, 10);
  if (MusicVolume>10) MusicVolume = 10;

  SoundEffectsVolume = ReadSetting(EEPROM_SFX_VOLUME_BYTE, 10);
  if (SoundEffectsVolume>10) SoundEffectsVolume = 10;

  CalloutsVolume = ReadSetting(EEPROM_CALLOUTS_VOLUME_BYTE, 10);
  if (CalloutsVolume>10) CalloutsVolume = 10;

  Audio.SetMusicVolume(MusicVolume);
  Audio.SetSoundFXVolume(SoundEffectsVolume);
  Audio.SetNotificationsVolume(CalloutsVolume);

  TournamentScoring = (ReadSetting(EEPROM_TOURNAMENT_SCORING_BYTE, 0)) ? true : false;

  MaxTiltWarnings = ReadSetting(EEPROM_TILT_WARNING_BYTE, 2);
  if (MaxTiltWarnings > 2) MaxTiltWarnings = 2;

  byte awardOverride = ReadSetting(EEPROM_AWARD_OVERRIDE_BYTE, 99);
  if (awardOverride != 99) {
    ScoreAwardReplay = awardOverride;
  }

  byte ballsOverride = ReadSetting(EEPROM_BALLS_OVERRIDE_BYTE, 99);
  if (ballsOverride == 3 || ballsOverride == 5) {
    BallsPerGame = ballsOverride;
  } else {
    if (ballsOverride != 99) EEPROM.write(EEPROM_BALLS_OVERRIDE_BYTE, 99);
  }

  ScrollingScores = (ReadSetting(EEPROM_SCROLLING_SCORES_BYTE, 1)) ? true : false;

  TimeRequiredToResetGame = ReadSetting(EEPROM_RESET_HOLD_TIME_BYTE, 3);
  if (TimeRequiredToResetGame>3 && TimeRequiredToResetGame<99) {
    TimeRequiredToResetGame = 99;
  }

  SoundTrackNum = ReadSetting(EEPROM_SOUND_TRACK_BYTE, 1);
  if (SoundTrackNum==0 || SoundTrackNum>2) SoundTrackNum = 1;

  SaucerEjectStrength = ReadSetting(EEPROM_SAUCER_EJECT_BYTE, 1);
  if (SaucerEjectStrength==0) SaucerEjectStrength = 1;
  else if (SaucerEjectStrength>3) SaucerEjectStrength = 3;

  MultiballBallSave = ReadSetting(EEPROM_MB_BALL_SAVE_BYTE, 0);
  if (MultiballBallSave > 1) MultiballBallSave = 0;

  SpinsUntilMultiball = ReadSetting(EEPROM_SPINS_UNTIL_MB_BYTE, 50);
  if ((SpinsUntilMultiball%25)!=0 || SpinsUntilMultiball>125) SpinsUntilMultiball = 50;

  FeaturesUntilExtraBall = ReadSetting(EEPROM_FEATURES_FOR_EB_BYTE, 2);
  if (FeaturesUntilExtraBall < 1 || FeaturesUntilExtraBall > 5) FeaturesUntilExtraBall = 2;

  DropSequencesUntilBonusTime = ReadSetting(EEPROM_DROP_SEQ_FOR_BT_BYTE, 2);
  if (DropSequencesUntilBonusTime > 5) DropSequencesUntilBonusTime = 2;

  ExtraBallValue = RPU_ReadULFromEEProm(EEPROM_EXTRA_BALL_SCORE_UL);
  if (ExtraBallValue % 1000 || ExtraBallValue > 100000) ExtraBallValue = 20000;

  SpecialValue = RPU_ReadULFromEEProm(EEPROM_SPECIAL_SCORE_UL);
  if (SpecialValue % 1000 || SpecialValue > 100000) SpecialValue = 40000;

  AwardScores[0] = RPU_ReadULFromEEProm(RPU_AWARD_SCORE_1_EEPROM_START_BYTE);
  AwardScores[1] = RPU_ReadULFromEEProm(RPU_AWARD_SCORE_2_EEPROM_START_BYTE);
  AwardScores[2] = RPU_ReadULFromEEProm(RPU_AWARD_SCORE_3_EEPROM_START_BYTE);

}


void MoveBallFromOutholeToRamp(boolean sawSwitch = false) {
  if (RPU_ReadSingleSwitchState(SW_OUTHOLE) || sawSwitch) {
    if (CurrentTime==0 || CurrentTime>(BallRampKicked+1100)) {
      RPU_PushToSolenoidStack(SOL_OUTHOLE, OUTHOLE_KICKER_SOLENOID_TIME, true); 
      if (CurrentTime) BallRampKicked = CurrentTime;
      else BallRampKicked = millis();
    }
  }
  
}


void QueueDIAGNotification(unsigned short notificationNum) {
  // This is optional, but the machine can play an audio message at boot
  // time to indicate any errors and whether it's going to boot to original
  // or new code.
  Audio.QueuePrioritizedNotification(notificationNum, 0, 10, CurrentTime);
  if (DEBUG_MESSAGES) {
    char buf[128];
    sprintf(buf, "Diag = %d\n", notificationNum);
    Serial.write(buf);    
  }
}


#ifdef RPU_OS_USE_SB300
void InitSB300Registers() {
  RPU_PlaySB300SquareWave(1, 0x00); // Write 0x00 to CR2 (Timer 2 off, continuous mode, 16-bit, C2 clock, CR3 set)
  RPU_PlaySB300SquareWave(0, 0x00); // Write 0x00 to CR3 (Timer 3 off, continuous mode, 16-bit, C3 clock, not prescaled)
  RPU_PlaySB300SquareWave(1, 0x01); // Write 0x01 to CR2 (CR1 select)
  RPU_PlaySB300SquareWave(0, 0x00); // Write 0x00 to CR1 (Timer 1 off, continuous mode, 16-bit, C1 clock, timers allowed)
}


void PlaySB300StartupBeep() {
  RPU_PlaySB300SquareWave(1, 0x92); // Write 0x92 to CR2 (Timer 2 on, continuous mode, 16-bit, E clock, CR3 set)
  RPU_PlaySB300SquareWave(0, 0x92); // Write 0x92 to CR3 (Timer 3 on, continuous mode, 16-bit, E clock, not prescaled)
  RPU_PlaySB300SquareWave(4, 0x02); // Set Timer 2 to 0x0200
  RPU_PlaySB300SquareWave(5, 0x00); 
  RPU_PlaySB300SquareWave(6, 0x80); // Set Timer 3 to 0x8000
  RPU_PlaySB300SquareWave(7, 0x00);
  RPU_PlaySB300Analog(0, 0x02);
}
#endif


void setup() {

  if (DEBUG_MESSAGES) {
    // If debug is on, set up the Serial port for communication
    Serial.begin(115200);
    Serial.write("Starting\n");
  }

  // Set up the Audio handler in order to play boot messages
  CurrentTime = millis();
  if (DEBUG_MESSAGES) Serial.write("Staring Audio\n");
  Audio.InitDevices(AUDIO_PLAY_TYPE_WAV_TRIGGER | AUDIO_PLAY_TYPE_ORIGINAL_SOUNDS);
  Audio.StopAllAudio();

  // Tell the OS about game-specific lights and switches
  RPU_SetupGameSwitches(NUM_SWITCHES_WITH_TRIGGERS, NUM_PRIORITY_SWITCHES_WITH_TRIGGERS, SolenoidAssociatedSwitches);  

  // Set up the chips and interrupts
  unsigned long initResult = 0;
  if (DEBUG_MESSAGES) Serial.write("Initializing MPU\n");
  if (RPU_OS_HARDWARE_REV<=3) {
    initResult = RPU_InitializeMPU(RPU_CMD_BOOT_ORIGINAL_IF_NOT_SWITCH_CLOSED);
  } else {
    initResult = RPU_InitializeMPU(RPU_CMD_BOOT_ORIGINAL_IF_CREDIT_RESET | RPU_CMD_INIT_AND_RETURN_EVEN_IF_ORIGINAL_CHOSEN | RPU_CMD_PERFORM_MPU_TEST | RPU_CMD_BOOT_ORIGINAL_IF_NOT_SWITCH_CLOSED, SW_CREDIT_RESET);
  }
  
  if (DEBUG_MESSAGES) {
    char buf[128];
    sprintf(buf, "Return from init = 0x%04lX\n", initResult);
    Serial.write(buf);
    if (initResult&RPU_RET_6800_DETECTED) Serial.write("Detected 6800 clock\n");
    else if (initResult&RPU_RET_6802_OR_8_DETECTED) Serial.write("Detected 6802/8 clock\n");
    Serial.write("Back from init\n");
  }

  if (initResult & RPU_RET_SELECTOR_SWITCH_ON) QueueDIAGNotification(SOUND_EFFECT_DIAG_SELECTOR_SWITCH_ON);
  else QueueDIAGNotification(SOUND_EFFECT_DIAG_SELECTOR_SWITCH_OFF);
  if (initResult & RPU_RET_CREDIT_RESET_BUTTON_HIT) QueueDIAGNotification(SOUND_EFFECT_DIAG_CREDIT_RESET_BUTTON);

  if (initResult & RPU_RET_DIAGNOSTIC_REQUESTED) {
    QueueDIAGNotification(SOUND_EFFECT_DIAG_STARTING_DIAGNOSTICS);
    // Run diagnostics here:    
  }

  if (initResult & RPU_RET_ORIGINAL_CODE_REQUESTED) {
    delay(100);
    if (RPU_OS_HARDWARE_REV<=3) delay(2000);
    QueueDIAGNotification(SOUND_EFFECT_DIAG_STARTING_ORIGINAL_CODE);
    delay(100);
    while (Audio.Update(millis()));
    // Arduino should hang if original code is running
    while (1);
  }
  if (RPU_OS_HARDWARE_REV>3) QueueDIAGNotification(SOUND_EFFECT_DIAG_STARTING_NEW_CODE);
  RPU_DisableSolenoidStack();
  RPU_SetDisableFlippers(true);

  // Read parameters from EEProm
  ReadStoredParameters();
  RPU_SetCoinLockout((Credits >= MaximumCredits) ? true : false);

  CurrentScores[0] = STORM_MAJOR_VERSION;
  CurrentScores[1] = STORM_MINOR_VERSION;
  CurrentScores[2] = RPU_OS_MAJOR_VERSION;
  CurrentScores[3] = RPU_OS_MINOR_VERSION;

  CurrentAchievements[0] = 0;
  CurrentAchievements[1] = 0;
  CurrentAchievements[2] = 0;
  CurrentAchievements[3] = 0;

  DropTargets1.DefineSwitch(0, SW_DROP_1_1);
  DropTargets1.DefineSwitch(1, SW_DROP_1_2);
  DropTargets1.DefineSwitch(2, SW_DROP_1_3);
  DropTargets1.DefineResetSolenoid(0, SOL_DROP_1_RESET);

  DropTargets2.DefineSwitch(0, SW_DROP_2_1);
  DropTargets2.DefineSwitch(1, SW_DROP_2_2);
  DropTargets2.DefineSwitch(2, SW_DROP_2_3);
  DropTargets2.DefineResetSolenoid(0, SOL_DROP_2_RESET);

  DropTargets3.DefineSwitch(0, SW_DROP_3_1);
  DropTargets3.DefineSwitch(1, SW_DROP_3_2);
  DropTargets3.DefineSwitch(2, SW_DROP_3_3);
  DropTargets3.DefineResetSolenoid(0, SOL_DROP_3_RESET);

  Audio.SetMusicDuckingGain(25);
#ifdef RPU_OS_USE_SB300
  InitSB300Registers();
  PlaySB300StartupBeep();
#endif
}

byte ReadSetting(byte setting, byte defaultValue) {
  byte value = EEPROM.read(setting);
  if (value == 0xFF) {
    EEPROM.write(setting, defaultValue);
    return defaultValue;
  }
  return value;
}


// This function is useful for checking the status of drop target switches
byte CheckSequentialSwitches(byte startingSwitch, byte numSwitches) {
  byte returnSwitches = 0;
  for (byte count = 0; count < numSwitches; count++) {
    returnSwitches |= (RPU_ReadSingleSwitchState(startingSwitch + count) << count);
  }
  return returnSwitches;
}


////////////////////////////////////////////////////////////////////////////
//
//  Lamp Management functions
//
////////////////////////////////////////////////////////////////////////////

void ShowBonusXLamps() {
  byte curBonusX = BonusX[CurrentPlayer];

  RPU_SetLampState(LAMP_BONUS_MULT_1, curBonusX==1 || curBonusX==6, 0, BonusXAnimationStart ? 100 : 0);
  RPU_SetLampState(LAMP_BONUS_MULT_2, curBonusX==2 || curBonusX==7, 0, BonusXAnimationStart ? 100 : 0);
  RPU_SetLampState(LAMP_BONUS_MULT_3, curBonusX==3 || curBonusX==8, 0, BonusXAnimationStart ? 100 : 0);
  RPU_SetLampState(LAMP_BONUS_MULT_4, curBonusX==4 || curBonusX==9, 0, BonusXAnimationStart ? 100 : 0);
  RPU_SetLampState(LAMP_BONUS_MULT_5, curBonusX>4, 0, BonusXAnimationStart ? 100 : (curBonusX==10?500:0));
}

void ShowPlayfieldMultiplierLamps() {
  boolean aboutToExpire = false;
  if (PlayfieldMultiplierExpiration && (CurrentTime+5000)>PlayfieldMultiplierExpiration) aboutToExpire = true;

  RPU_SetLampState(LAMP_PLAYFIELD_1X, PlayfieldMultiplier==1 || PlayfieldMultiplier==5, 0, aboutToExpire ? 100 : 0);
  RPU_SetLampState(LAMP_PLAYFIELD_2X, PlayfieldMultiplier==2 || PlayfieldMultiplier==6, 0, aboutToExpire ? 100 : 0);
  RPU_SetLampState(LAMP_PLAYFIELD_3X, PlayfieldMultiplier==3 || PlayfieldMultiplier==7, 0, aboutToExpire ? 100 : 0);
  RPU_SetLampState(LAMP_PLAYFIELD_4X, PlayfieldMultiplier>=4, 0, aboutToExpire ? 100 : 0);
  
}


// Upper left standups are 1 & 2
// Upper right (5) standups are 3, 4, 5, 6, 7
// lower right standups are 8 & 9

byte StormLampAnimIndex = 0;


void ShowStandupLamps() {

    if (GameMode==GAME_MODE_SKILL_SHOT && !BonusTimeActive) {
      // targetNum runs 0..4 across LAMP_TARGET_3..7 (0-based standup indices 2..6).
      // SkillShotTarget uses that same 2..6 index to match targetIndex in HandleStandupTarget().
      // specialAnimationRunning is always false in GAME_MODE_SKILL_SHOT, so this updates every loop.
      byte targetNum = ((CurrentTime-GameModeStartTime)/(650 - ((unsigned long)CurrentBallInPlay)*100))%8;
      if (targetNum>4) targetNum = 8 - targetNum;
      SkillShotTarget = targetNum + 2;

      for (byte count=0; count<5; count++) {
        RPU_SetLampState(LAMP_TARGET_3+count, count==targetNum);
      }
      RPU_SetLampState(LAMP_TARGET_1, 0);
      RPU_SetLampState(LAMP_TARGET_2, 0);
      RPU_SetLampState(LAMP_TARGET_8, 0);
      RPU_SetLampState(LAMP_TARGET_9, 0);
    } else if (BonusTimeValkyrieActive) {
      if (BallFirstSwitchHitTime == 0) {
        for (byte count = 0; count < 9; count++) {
          RPU_SetLampState(LAMP_TARGET_1 + count, 0);
        }
        return;
      }

      if ((CurrentTime - BonusTimeValkyrieLastStep) >= BONUS_TIME_VALKYRIE_STEP_MS) {
        BonusTimeValkyrieLastStep = CurrentTime;
        if (CurrentTime >= BonusTimeValkyrieNextDirFlip) {
          if (((CurrentTime >> 3) ^ (CurrentTime >> 7)) & 0x01) BonusTimeValkyrieDir = -BonusTimeValkyrieDir;
          BonusTimeValkyrieNextDirFlip = CurrentTime + 1500 + (CurrentTime % 7501);
        }
        int nextPos = (int)BonusTimeValkyriePos + (int)BonusTimeValkyrieDir;
        if (nextPos > 8) {
          nextPos = 7;
          BonusTimeValkyrieDir = -1;
        } else if (nextPos < 0) {
          nextPos = 1;
          BonusTimeValkyrieDir = 1;
        }
        BonusTimeValkyriePos = (byte)nextPos;
        BonusTimeValkyrieTarget = BonusTimeValkyriePos;
      }

      for (byte count = 0; count < 9; count++) {
        RPU_SetLampState(LAMP_TARGET_1 + count, count == BonusTimeValkyriePos);
      }
    } else if (StormMultiballReady[CurrentPlayer]) {
      unsigned int targetBit = STANDUP_1;
      for (byte count=0; count<9; count++) {
        RPU_SetLampState(LAMP_TARGET_1+count, (targetBit & StandupHits[CurrentPlayer])?true:false);
        targetBit *= 2;
      }
    } else {
      unsigned int targetBit = STANDUP_1;
      for (byte count=0; count<9; count++) {
        RPU_SetLampState(LAMP_TARGET_1+count, (targetBit & StandupHits[CurrentPlayer])||StandupFlashEndTime[count], 0, StandupFlashEndTime[count]?100:0);
        targetBit *= 2;
      }
    }

}


void ShowLaneAndRolloverLamps() {
  if (GameMode==GAME_MODE_SKILL_SHOT) {
    RPU_SetLampState(LAMP_LEFT_RETURN_TOP, 0);
    RPU_SetLampState(LAMP_RIGHT_RETURN_TOP, 0);
    RPU_SetLampState(LAMP_LEFT_INLANE_BOTTOM, 0);
    RPU_SetLampState(LAMP_RIGHT_INLANE_BOTTOM, 0);
  } else if (LastLeftInlane) {
    RPU_SetLampState(LAMP_LEFT_RETURN_TOP, 0);
    RPU_SetLampState(LAMP_RIGHT_RETURN_TOP, 0);
    RPU_SetLampState(LAMP_LEFT_INLANE_BOTTOM, ReturnLaneStatus[CurrentPlayer] & 0x04);
    RPU_SetLampState(LAMP_RIGHT_INLANE_BOTTOM, (CombosAchieved[CurrentPlayer]&COMBO_LEFT_TO_RIGHT)==0, 0, 100);
  } else if (LastRightInlane) {
    RPU_SetLampState(LAMP_LEFT_RETURN_TOP, 0);
    RPU_SetLampState(LAMP_RIGHT_RETURN_TOP, 0);
    RPU_SetLampState(LAMP_LEFT_INLANE_BOTTOM, (CombosAchieved[CurrentPlayer]&COMBO_RIGHT_TO_LEFT)==0, 0, 100);
    RPU_SetLampState(LAMP_RIGHT_INLANE_BOTTOM, ReturnLaneStatus[CurrentPlayer] & 0x08);
  } else {
    RPU_SetLampState(LAMP_LEFT_RETURN_TOP, ReturnLaneStatus[CurrentPlayer] & 0x01);
    RPU_SetLampState(LAMP_RIGHT_RETURN_TOP, ReturnLaneStatus[CurrentPlayer] & 0x02);
    RPU_SetLampState(LAMP_LEFT_INLANE_BOTTOM, ReturnLaneStatus[CurrentPlayer] & 0x04);
    RPU_SetLampState(LAMP_RIGHT_INLANE_BOTTOM, ReturnLaneStatus[CurrentPlayer] & 0x08);
  }

}



void ShowLoopAndSpinnerLamps() {

  if (GameMode==GAME_MODE_SKILL_SHOT) {
    RPU_SetLampState(LAMP_SPINNER, 0);
    RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, 0);
    RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, 0);
    RPU_SetLampState(LAMP_ADV_BONUS_MULTIPLIER, 0);
  } else if (LastLeftInlane) {
    byte lampPhase = (CurrentTime/250)%3;
    if (CombosAchieved[CurrentPlayer]&COMBO_LEFT_TO_LOOP) lampPhase = 0;
    RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, lampPhase==1);
    RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, lampPhase==2);
    RPU_SetLampState(LAMP_SPINNER, (CombosAchieved[CurrentPlayer]&COMBO_LEFT_TO_SPINNER)?0:1, 0, 100);
  } else if (LastRightInlane) {
    byte lampPhase = (CurrentTime/250)%3;
    if (CombosAchieved[CurrentPlayer]&COMBO_RIGHT_TO_LOOP) lampPhase = 0;
    RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, lampPhase==2);
    RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, lampPhase==1);
    RPU_SetLampState(LAMP_SPINNER, 0);
  } else if (SpinnerFrenzyEndTime) {
    byte lampPhase = (CurrentTime/125)%3;
    RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, lampPhase==1);
    RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, lampPhase==2);
    RPU_SetLampState(LAMP_SPINNER, 1, 0, 100);
  } else {

    if ( SpinnerMultiballRunning ) {
      RPU_SetLampState(LAMP_SPINNER, 0);
    } else {
      boolean spinnerMbReady = !IsAnyMultiballRunning() &&
                               !StormMultiballReady[CurrentPlayer] &&
                               !WizardModeReady[CurrentPlayer] &&
                               !WaitingForFifthFeatureToEnd() &&
                               (PlayerLockStatus[CurrentPlayer] & LOCK_2_ENGAGED) &&
                               (MachineLocks & LOCK_2_ENGAGED) &&
                               !(FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_MULTIBALL);
      boolean spinnerOn = (LoopSpinnerAlternation%2) || (SpinnerLitEndTime!=0);
      RPU_SetLampState(LAMP_SPINNER,
                       spinnerOn || spinnerMbReady,
                       0,
                       SpinnerLitEndTime ? 100 : (spinnerMbReady ? 150 : 0));
    }

    if ( LoopSpinnerAlternation>0 && (LoopSpinnerAlternation%2)==0 ) {
      byte lampPhase = (CurrentTime/100)%2;
      RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, lampPhase==0);
      RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, lampPhase==1);
    } else if (LoopMultiballRunning) {
      RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, LoopMultiballJackpotReady, 0, LoopMultiballJackpotReady ? 150 : 0);
      RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, LoopMultiballJackpotReady, 0, LoopMultiballJackpotReady ? 150 : 0);
    } else if (SpinnerMultiballRunning && !SpinnerMultiballJackpotReady &&
               !Saucer1ScheduledEject && !Saucer2ScheduledEject) {
      RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, 1, 0, 150);
      RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, 1, 0, 150);
    } else if (!IsAnyMultiballRunning() &&
               !StormMultiballReady[CurrentPlayer] &&
               !WizardModeReady[CurrentPlayer] &&
               !WaitingForFifthFeatureToEnd() &&
               (PlayerLockStatus[CurrentPlayer] & LOCK_1_ENGAGED) &&
               (MachineLocks & LOCK_1_ENGAGED) &&
               !(FeaturesCompleted[CurrentPlayer] & FEATURE_LOOP_MULTIBALL)) {
      RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, 1, 0, 150);
      RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, 1, 0, 150);
    } else if (StormMultiballRunning && StormMultiballMegaJackpotReady && Saucer1ScheduledEject && Saucer2ScheduledEject) {
      // Rapidly flash both loop lamps while the 10-second Mega Jackpot window is open
      RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, 1, 0, 100);
      RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, 1, 0, 100);
    } else {
      RPU_SetLampState(LAMP_LEFT_ADV_MULTIPLIER, 0);
      RPU_SetLampState(LAMP_RIGHT_ADV_MULTIPLIER, 0);
    }


    RPU_SetLampState(LAMP_ADV_BONUS_MULTIPLIER, BonusXIncreaseAvailable[CurrentPlayer]?1:0, 0, (BonusXIncreaseAvailable[CurrentPlayer]>1)?225:0);
  }

}



void ShowDropTargetLamps() {

  if (GameMode==GAME_MODE_SKILL_SHOT) {
    for (byte count=0; count<3; count++) {
      RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+count, 0);
      RPU_SetLampState(LAMP_TOP_EXTRA_BALL+count, 0);
      RPU_SetLampState(LAMP_TOP_DROP_BANK+count, 0);
      RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+count, 0);
    }
    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 0);
  } else if (LastRightInlane) {
    byte lampPhase = (CurrentTime/100)%3;
    if (CombosAchieved[CurrentPlayer]&COMBO_RIGHT_TO_UPPER) lampPhase = 3;
    RPU_SetLampState(LAMP_TOP_DROP_SPECIAL, lampPhase==0);
    RPU_SetLampState(LAMP_TOP_EXTRA_BALL, lampPhase==1);
    RPU_SetLampState(LAMP_TOP_DROP_BANK, lampPhase==2);
    RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE, 0);

    lampPhase = (CurrentTime/100)%3;
    if (CombosAchieved[CurrentPlayer]&COMBO_RIGHT_TO_2BANK) lampPhase = 3;
    RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+1, lampPhase==0);
    RPU_SetLampState(LAMP_TOP_EXTRA_BALL+1, lampPhase==1);
    RPU_SetLampState(LAMP_TOP_DROP_BANK+1, lampPhase==2);
    RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+1, 0);

    RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+2, 0);
    RPU_SetLampState(LAMP_TOP_EXTRA_BALL+2, 0);
    RPU_SetLampState(LAMP_TOP_DROP_BANK+2, 0);
    RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+2, 0);

    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 0);
  } else if (LastLeftInlane) {
    RPU_SetLampState(LAMP_TOP_DROP_SPECIAL, 0);
    RPU_SetLampState(LAMP_TOP_EXTRA_BALL, 0);
    RPU_SetLampState(LAMP_TOP_DROP_BANK, 0);
    RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE, 0);

    byte lampPhase = (CurrentTime/100)%3;
    if (CombosAchieved[CurrentPlayer]&COMBO_LEFT_TO_2BANK) lampPhase = 3;
    RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+1, lampPhase==0);
    RPU_SetLampState(LAMP_TOP_EXTRA_BALL+1, lampPhase==1);
    RPU_SetLampState(LAMP_TOP_DROP_BANK+1, lampPhase==2);
    RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+1, 0);

    RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+2, 0);
    RPU_SetLampState(LAMP_TOP_EXTRA_BALL+2, 0);
    RPU_SetLampState(LAMP_TOP_DROP_BANK+2, 0);
    RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+2, 0);

    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 0);
  } else if (StormMultiballRunning) {
    DropTargetBank *banks[3] = {&DropTargets1, &DropTargets2, &DropTargets3};
    for (byte count = 0; count < 3; count++) {
      boolean bankCleared = banks[count]->CheckIfBankCleared();
      RPU_SetLampState(LAMP_TOP_DROP_SPECIAL + count, 0);
      RPU_SetLampState(LAMP_TOP_EXTRA_BALL + count, (ExtraBallLit[CurrentPlayer] && ExtraBallBank[CurrentPlayer] == count), 0, 150);
      RPU_SetLampState(LAMP_TOP_DROP_BANK + count, !bankCleared, 0, bankCleared ? 0 : 150);
      RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE + count, 1, 0, bankCleared ? 0 : 150);
    }
    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 1, 0, 150);
  } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_IN_ORDER) {
    DropTargetBank *banks[3] = {&DropTargets1, &DropTargets2, &DropTargets3};
    for (byte count=0; count<3; count++) {
      // Subtract DropTargetDirection * count to walk backward from the current
      // DropTargetStage to banks already cleared in this sequence (forward progression
      // in HandleDropTarget() adds DropTargetDirection). Do not flip this sign.
      byte stepsBack = (DropTargetStage[CurrentPlayer] + 3 - ((DropTargetDirection[CurrentPlayer] == -1 ? -1 : 1) * count)) % 3;
      boolean bankCompleted = !DropTargetRoaming[CurrentPlayer] &&
                              stepsBack > 0 &&
                              stepsBack <= DropTargetBanksCleared[CurrentPlayer];
      boolean isCurrentStage = (count == DropTargetStage[CurrentPlayer]);
      boolean hasPartialHits = (banks[count]->GetStatus(false) != 0) && !banks[count]->CheckIfBankCleared();
      int completeFlash = (isCurrentStage && hasPartialHits) ? 150 : 0;

      RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+count, 0);
      RPU_SetLampState(LAMP_TOP_EXTRA_BALL+count, (ExtraBallLit[CurrentPlayer] && ExtraBallBank[CurrentPlayer]==count), 0, 150);
      RPU_SetLampState(LAMP_TOP_DROP_BANK+count, isCurrentStage, 0, 250);
      RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+count, isCurrentStage || bankCompleted, 0, completeFlash);
    }
    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 0);
  } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_FRENZY) {
    byte lampPhase = (CurrentTime/100)%3;
    for (byte count=0; count<3; count++) {
      RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+count, 0);
      RPU_SetLampState(LAMP_TOP_EXTRA_BALL+count, (ExtraBallLit[CurrentPlayer] && ExtraBallBank[CurrentPlayer]==count), 0, 150);
      if (DropTargetResetTime[count]==0) RPU_SetLampState(LAMP_TOP_DROP_BANK+count, lampPhase==2);
      else RPU_SetLampState(LAMP_TOP_DROP_BANK+count, DropTargetHurryLamp[count]);
      RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+count, count==lampPhase);
    }
    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 0);
  } else if (DropTargetMode[CurrentPlayer]>=DROP_TARGETS_JACKPOT) {
    DropTargetBank *banks[3] = {&DropTargets1, &DropTargets2, &DropTargets3};
    byte lampPhase = (CurrentTime/150)%2;

    for (byte count=0; count<3; count++) {
      // Subtract DropTargetDirection * count to walk backward from the current
      // DropTargetStage to banks already cleared in this sequence (forward progression
      // in HandleDropTarget() adds DropTargetDirection). Do not flip this sign.
      byte stepsBack = (DropTargetStage[CurrentPlayer] + 3 - ((DropTargetDirection[CurrentPlayer] == -1 ? -1 : 1) * count)) % 3;
      boolean bankCompleted = !DropTargetRoaming[CurrentPlayer] &&
                              stepsBack > 0 &&
                              stepsBack <= DropTargetBanksCleared[CurrentPlayer];
      boolean isCurrentStage = (count == DropTargetStage[CurrentPlayer]);
      boolean hasPartialHits = (banks[count]->GetStatus(false) != 0) && !banks[count]->CheckIfBankCleared();
      int completeFlash = (isCurrentStage && hasPartialHits) ? 150 : 0;

      RPU_SetLampState(LAMP_TOP_DROP_SPECIAL+count, 0);
      RPU_SetLampState(LAMP_TOP_EXTRA_BALL+count, (ExtraBallLit[CurrentPlayer] && ExtraBallBank[CurrentPlayer]==count), 0, 150);
      if (DropTargetResetTime[count]==0) RPU_SetLampState(LAMP_TOP_DROP_BANK+count, isCurrentStage && lampPhase==1);
      else RPU_SetLampState(LAMP_TOP_DROP_BANK+count, DropTargetHurryLamp[count]);
      RPU_SetLampState(LAMP_TOP_DROP_BANK_COMPLETE+count, isCurrentStage || bankCompleted, 0, completeFlash);
    }

    int stageFlash = 500;
    if (DropTargetBanksCleared[CurrentPlayer]==1) stageFlash = 250;
    if (DropTargetBanksCleared[CurrentPlayer]==2) stageFlash = 125;
    RPU_SetLampState(LAMP_123_FOR_SPECIAL, 1, 0, stageFlash);
  }

}


void ShowShootAgainLamps() {

  if ( (BallFirstSwitchHitTime==0 && BallSaveNumSeconds) || (BallSaveEndTime && CurrentTime<BallSaveEndTime) ) {
    unsigned long msRemaining = 5000;
    if (BallSaveEndTime!=0) msRemaining = BallSaveEndTime - CurrentTime;
    RPU_SetLampState(LAMP_SHOOT_AGAIN, 1, 0, (msRemaining < 5000) ? 100 : 500);
  } else {
    RPU_SetLampState(LAMP_SHOOT_AGAIN, SamePlayerShootsAgain);
  }
}




////////////////////////////////////////////////////////////////////////////
//
//  Display Management functions
//
////////////////////////////////////////////////////////////////////////////
unsigned long StormCreditBIPDisplay;
byte StormDisplayMask = 0x00;

// This machine has a playfield display that changes the way that credits are shown...
void STORM23_SetDisplayCredits(int value, boolean displayOn=true, boolean showBothDigits=true) {

  unsigned long newDisplayValue = StormCreditBIPDisplay%10000;
  newDisplayValue += ((unsigned long)(value%100))*10000;  

  byte newMask = StormDisplayMask & ~0x06;
  if (displayOn) {
    newMask |= 0x04;
    if (value>9 || showBothDigits) newMask |= 0x02;
  }
  StormDisplayMask = newMask;
  StormCreditBIPDisplay = newDisplayValue;
  
  RPU_SetDisplay(4, StormCreditBIPDisplay, false, 0);
  RPU_SetDisplayBlank(4, newMask);
}

void STORM23_SetDisplayBallInPlay(int value, boolean displayOn=true, boolean showBothDigits=true) {

  unsigned long newDisplayValue = StormCreditBIPDisplay - (StormCreditBIPDisplay%100);
  newDisplayValue += ((unsigned long)(value%100));  

  byte newMask = StormDisplayMask & ~0x60;
  if (displayOn) {
    newMask |= 0x40;
    if (value>9 || showBothDigits) newMask |= 0x20;
  }
  StormDisplayMask = newMask;
  StormCreditBIPDisplay = newDisplayValue;
  
  RPU_SetDisplay(4, StormCreditBIPDisplay, false, 0);
  RPU_SetDisplayBlank(4, newMask);
}


void STORM23_SetPlayfieldDisplay(int value, boolean displayOn=true, boolean showBothDigits=true, boolean showTrailingZeroes=true) {

  unsigned long newDisplayValue = (StormCreditBIPDisplay%100) + ((StormCreditBIPDisplay/10000)%100)*10000;
  newDisplayValue += ((unsigned long)(value%100))*100;

  byte newMask = StormDisplayMask & ~0x18;
  if (displayOn) {
    newMask |= 0x10;
    if (value>9 || showBothDigits) newMask |= 0x08;
  }

  StormDisplayMask = newMask;
  StormCreditBIPDisplay = newDisplayValue;
  
  RPU_SetDisplay(4, StormCreditBIPDisplay, false, 0);
  RPU_SetDisplayBlank(4, newMask);

  RPU_SetContinuousSolenoidBit(showTrailingZeroes, CONTSOL_BONUS_BOARD_TOGGLE);
}

unsigned long BonusLastSetTime = 0;
unsigned long TimerLastSetTime = 0;
unsigned long SpinsLastSetTime = 0;
unsigned long NewTimerValue = 0;
byte LastBonusValueShown = 0;
byte LastTimerValueShown = 0;
byte LastSpinsValueShown = 0;

void ShowBonusInDisplay() {
  BonusLastSetTime = CurrentTime;
  LastBonusValueShown = 0;
}

void ShowTimerInDisplay(unsigned long timerValue) {
  TimerLastSetTime = CurrentTime;
  NewTimerValue = timerValue;
}

void ShowSpinsInDisplay(byte spinsValue) {
  if (spinsValue>99) LastSpinsValueShown = 99;
  else LastSpinsValueShown = spinsValue;
  SpinsLastSetTime = CurrentTime;
}

void UpdatePlayfieldDisplay() {

  if (SpinsLastSetTime) {
    if (CurrentTime>(SpinsLastSetTime+3000)) {
      SpinsLastSetTime = 0;
    } else {
      byte displayPhase = (CurrentTime/100)%2;
      STORM23_SetPlayfieldDisplay(LastSpinsValueShown, displayPhase, false, false);
    }
    LastBonusValueShown = 0;
  } else if (SpinnerMultiballRunning && SpinnerMultiballJackpotReady) {
    byte displayPhase = (CurrentTime / 125) % 2;
    unsigned long jpValue = (SpinnerMultiballJackpotValue == 0) ? SPINNER_MULTIBALL_JACKPOT_VALUE : SpinnerMultiballJackpotValue;
    unsigned long jpThousands = (jpValue * PlayfieldMultiplier) / 1000;
    if (jpThousands > 99) jpThousands = 99;
    STORM23_SetPlayfieldDisplay((int)jpThousands, displayPhase, false, true);
    LastBonusValueShown = 0;
  } else if (BonusTimeValkyrieActive && !BonusTimeExpired && BonusTimeEndTime != 0) {
    byte hitsLeft = (BonusTimeValkyrieHits < 3) ? (3 - BonusTimeValkyrieHits) : 0;
    if (BonusTimeEndTime > CurrentTime && ((CurrentTime / 1000) % 4) == 3) {
      byte secsLeft = (byte)((BonusTimeEndTime - CurrentTime) / 1000);
      if (secsLeft > 99) secsLeft = 99;
      STORM23_SetPlayfieldDisplay(secsLeft, true, false, false);
    } else {
      STORM23_SetPlayfieldDisplay(hitsLeft, true, false, false);
    }
    LastBonusValueShown = 0;
    LastTimerValueShown = 0;
  } else if (BonusLastSetTime) {
    if (CurrentTime>(BonusLastSetTime+2000)) {
      BonusLastSetTime = 0;
    } else {
      if (LastBonusValueShown==0) {
        LastBonusValueShown = Bonus[CurrentPlayer];
        STORM23_SetPlayfieldDisplay(LastBonusValueShown, true, false, true);
      }
    }
  } else if (TimerLastSetTime) {
    if (CurrentTime > (TimerLastSetTime+1000)) {
      TimerLastSetTime = 0;
    } else {
      byte newTimerValueToShow;
      if (NewTimerValue<1000) {
        newTimerValueToShow = NewTimerValue / 10;
      } else {
        newTimerValueToShow = NewTimerValue / 1000;
      }
      if (newTimerValueToShow!=LastTimerValueShown) {
        if (NewTimerValue<10000) {
          // For the last 10 seconds, always show the timer
          LastTimerValueShown = newTimerValueToShow;
          STORM23_SetPlayfieldDisplay(newTimerValueToShow, true, false, false);
        } else {
          // If greater than 10 seconds out, show timer alternating with bonus
          if ( ((NewTimerValue/1000)%4)==3 ) {
            STORM23_SetPlayfieldDisplay(Bonus[CurrentPlayer], true, false, true);
            LastTimerValueShown = 0;
          } else {
            LastTimerValueShown = newTimerValueToShow;
            STORM23_SetPlayfieldDisplay(LastTimerValueShown, true, false, false);
          }
        }
      }

    }
    LastBonusValueShown = 0;
  } else {
    if (LastBonusValueShown==0) {
      LastBonusValueShown = Bonus[CurrentPlayer];
      STORM23_SetPlayfieldDisplay(LastBonusValueShown, true, false, true);
    }
  }
}



unsigned long LastTimeScoreChanged = 0;
unsigned long LastFlashOrDash = 0;
unsigned long ScoreOverrideValue[4] = {0, 0, 0, 0};
byte LastAnimationSeed[4] = {0, 0, 0, 0};
byte AnimationStartSeed[4] = {0, 0, 0, 0};
byte ScoreOverrideStatus = 0;
byte ScoreAnimation[4] = {0, 0, 0, 0};
byte AnimationDisplayOrder[4] = {0, 1, 2, 3};
#define DISPLAY_OVERRIDE_BLANK_SCORE 0xFFFFFFFF
#define DISPLAY_OVERRIDE_ANIMATION_NONE     0
#define DISPLAY_OVERRIDE_ANIMATION_BOUNCE   1
#define DISPLAY_OVERRIDE_ANIMATION_FLUTTER  2
#define DISPLAY_OVERRIDE_ANIMATION_FLYBY    3
#define DISPLAY_OVERRIDE_ANIMATION_CENTER   4
byte LastScrollPhase = 0;

byte MagnitudeOfScore(unsigned long score) {
  if (score == 0) return 0;

  byte retval = 0;
  while (score > 0) {
    score = score / 10;
    retval += 1;
  }
  return retval;
}


void OverrideScoreDisplay(byte displayNum, unsigned long value, byte animationType) {
  if (displayNum > 3) return;

  ScoreOverrideStatus |= (0x01 << displayNum);
  ScoreAnimation[displayNum] = animationType;
  ScoreOverrideValue[displayNum] = value;
  LastAnimationSeed[displayNum] = 255;
}


void ClearDisplayOverride(byte displayNum) {
  ScoreOverrideStatus &= ~(0x01 << displayNum);
  ScoreAnimation[displayNum] = DISPLAY_OVERRIDE_ANIMATION_NONE;
}

byte GetDisplayMask(byte numDigits) {
  byte displayMask = 0;
  for (byte digitCount = 0; digitCount < numDigits; digitCount++) {
#if (RPU_OS_NUM_DIGITS==7)
    displayMask |= (0x40 >> digitCount);
#else
    displayMask |= (0x20 >> digitCount);
#endif
  }
  return displayMask;
}


void SetAnimationDisplayOrder(byte disp0, byte disp1, byte disp2, byte disp3) {
  AnimationDisplayOrder[0] = disp0;
  AnimationDisplayOrder[1] = disp1;
  AnimationDisplayOrder[2] = disp2;
  AnimationDisplayOrder[3] = disp3;
}


void ShowAnimatedValue(byte displayNum, unsigned long displayScore, byte animationType) {
  byte overrideAnimationSeed;
  byte displayMask = RPU_OS_ALL_DIGITS_MASK;

  byte numDigits = MagnitudeOfScore(displayScore);
  if (numDigits == 0) numDigits = 1;
  if (numDigits < (RPU_OS_NUM_DIGITS - 1) && animationType == DISPLAY_OVERRIDE_ANIMATION_BOUNCE) {
    // This score is going to be animated (back and forth)
    overrideAnimationSeed = (CurrentTime / 250) % (2 * RPU_OS_NUM_DIGITS - 2 * numDigits);
    if (overrideAnimationSeed != LastAnimationSeed[displayNum]) {

      LastAnimationSeed[displayNum] = overrideAnimationSeed;
      byte shiftDigits = (overrideAnimationSeed);
      if (shiftDigits >= ((RPU_OS_NUM_DIGITS + 1) - numDigits)) shiftDigits = (RPU_OS_NUM_DIGITS - numDigits) * 2 - shiftDigits;
      byte digitCount;
      displayMask = GetDisplayMask(numDigits);
      for (digitCount = 0; digitCount < shiftDigits; digitCount++) {
        displayScore *= 10;
        displayMask = displayMask >> 1;
      }
      //RPU_SetDisplayBlank(displayNum, 0x00);
      RPU_SetDisplay(displayNum, displayScore, false);
      RPU_SetDisplayBlank(displayNum, displayMask);
    }
  } else if (animationType == DISPLAY_OVERRIDE_ANIMATION_FLUTTER) {
    overrideAnimationSeed = CurrentTime / 50;
    if (overrideAnimationSeed != LastAnimationSeed[displayNum]) {
      LastAnimationSeed[displayNum] = overrideAnimationSeed;
      displayMask = GetDisplayMask(numDigits);
      if (overrideAnimationSeed % 2) {
        displayMask &= 0x55;
      } else {
        displayMask &= 0xAA;
      }
      RPU_SetDisplay(displayNum, displayScore, false);
      RPU_SetDisplayBlank(displayNum, displayMask);
    }
  } else if (animationType == DISPLAY_OVERRIDE_ANIMATION_FLYBY) {
    overrideAnimationSeed = (CurrentTime / 75) % 256;
    if (overrideAnimationSeed != LastAnimationSeed[displayNum]) {
      if (LastAnimationSeed[displayNum] == 255) {
        AnimationStartSeed[displayNum] = overrideAnimationSeed;
      }
      LastAnimationSeed[displayNum] = overrideAnimationSeed;

      byte realAnimationSeed = overrideAnimationSeed - AnimationStartSeed[displayNum];
      if (overrideAnimationSeed < AnimationStartSeed[displayNum]) realAnimationSeed = (255 - AnimationStartSeed[displayNum]) + overrideAnimationSeed;

      if (realAnimationSeed > 34) {
        RPU_SetDisplayBlank(displayNum, 0x00);
        ScoreOverrideStatus &= ~(0x01 << displayNum);
      } else {
        int shiftDigits = (-6 * ((int)AnimationDisplayOrder[displayNum] + 1)) + realAnimationSeed;
        displayMask = GetDisplayMask(numDigits);
        if (shiftDigits < 0) {
          shiftDigits = 0 - shiftDigits;
          byte digitCount;
          for (digitCount = 0; digitCount < shiftDigits; digitCount++) {
            displayScore /= 10;
            displayMask = displayMask << 1;
          }
        } else if (shiftDigits > 0) {
          byte digitCount;
          for (digitCount = 0; digitCount < shiftDigits; digitCount++) {
            displayScore *= 10;
            displayMask = displayMask >> 1;
          }
        }
        RPU_SetDisplay(displayNum, displayScore, false);
        RPU_SetDisplayBlank(displayNum, displayMask);
      }
    }
  } else if (animationType == DISPLAY_OVERRIDE_ANIMATION_CENTER) {
    overrideAnimationSeed = CurrentTime / 250;
    if (overrideAnimationSeed != LastAnimationSeed[displayNum]) {
      LastAnimationSeed[displayNum] = overrideAnimationSeed;
      byte shiftDigits = (RPU_OS_NUM_DIGITS - numDigits) / 2;

      byte digitCount;
      displayMask = GetDisplayMask(numDigits);
      for (digitCount = 0; digitCount < shiftDigits; digitCount++) {
        displayScore *= 10;
        displayMask = displayMask >> 1;
      }
      //RPU_SetDisplayBlank(displayNum, 0x00);
      RPU_SetDisplay(displayNum, displayScore, false);
      RPU_SetDisplayBlank(displayNum, displayMask);
    }
  } else {
    RPU_SetDisplay(displayNum, displayScore, true, 1);
  }

}

void ShowPlayerScores(byte displayToUpdate, boolean flashCurrent, boolean dashCurrent, unsigned long allScoresShowValue = 0) {

  if (displayToUpdate == 0xFF) ScoreOverrideStatus = 0;
  byte displayMask = RPU_OS_ALL_DIGITS_MASK;
  unsigned long displayScore = 0;
  byte scrollPhaseChanged = false;

  byte scrollPhase = ((CurrentTime - LastTimeScoreChanged) / 125) % 16;
  if (scrollPhase != LastScrollPhase) {
    LastScrollPhase = scrollPhase;
    scrollPhaseChanged = true;
  }

  for (byte scoreCount = 0; scoreCount < 4; scoreCount++) {

    // If this display is currently being overriden, then we should update it
    if (allScoresShowValue == 0 && (ScoreOverrideStatus & (0x01 << scoreCount))) {
      displayScore = ScoreOverrideValue[scoreCount];
      if (displayScore != DISPLAY_OVERRIDE_BLANK_SCORE) {
        ShowAnimatedValue(scoreCount, displayScore, ScoreAnimation[scoreCount]);
      } else {
        RPU_SetDisplayBlank(scoreCount, 0);
      }

    } else {
      boolean showingCurrentAchievement = false;
      // No override, update scores designated by displayToUpdate
      if (allScoresShowValue == 0) {
        displayScore = CurrentScores[scoreCount];
        displayScore += (CurrentAchievements[scoreCount] % 10);
        if (CurrentAchievements[scoreCount]) showingCurrentAchievement = true;
      }
      else displayScore = allScoresShowValue;

      // If we're updating all displays, or the one currently matching the loop, or if we have to scroll
      if (displayToUpdate == 0xFF || displayToUpdate == scoreCount || displayScore > RPU_OS_MAX_DISPLAY_SCORE || showingCurrentAchievement) {

        // Don't show this score if it's not a current player score (even if it's scrollable)
        if (displayToUpdate == 0xFF && (scoreCount >= CurrentNumPlayers && CurrentNumPlayers != 0) && allScoresShowValue == 0) {
          RPU_SetDisplayBlank(scoreCount, 0x00);
          continue;
        }

        if (displayScore > RPU_OS_MAX_DISPLAY_SCORE) {
          // Score needs to be scrolled
          if ((CurrentTime - LastTimeScoreChanged) < 2000) {
            // Hold the lower digits steady for 2 seconds after a score change before scrolling
            RPU_SetDisplay(scoreCount, displayScore % (RPU_OS_MAX_DISPLAY_SCORE + 1), false);
            byte blank = RPU_OS_ALL_DIGITS_MASK;
            if (showingCurrentAchievement && (CurrentTime / 200) % 2) {
              blank &= ~(0x01 << (RPU_OS_NUM_DIGITS - 1));
            }
            RPU_SetDisplayBlank(scoreCount, blank);
          } else {
            // Scores are scrolled 10 digits and then we wait for 6
            if (scrollPhase < 11 && scrollPhaseChanged) {
              byte numDigits = MagnitudeOfScore(displayScore);

              // Figure out top part of score
              unsigned long tempScore = displayScore;
              if (scrollPhase < RPU_OS_NUM_DIGITS) {
                displayMask = RPU_OS_ALL_DIGITS_MASK;
                for (byte scrollCount = 0; scrollCount < scrollPhase; scrollCount++) {
                  displayScore = (displayScore % (RPU_OS_MAX_DISPLAY_SCORE + 1)) * 10;
                  displayMask = displayMask >> 1;
                }
              } else {
                displayScore = 0;
                displayMask = 0x00;
              }

              // Add in lower part of score
              if ((numDigits + scrollPhase) > 10) {
                byte numDigitsNeeded = (numDigits + scrollPhase) - 10;
                for (byte scrollCount = 0; scrollCount < (numDigits - numDigitsNeeded); scrollCount++) {
                  tempScore /= 10;
                }
                displayMask |= GetDisplayMask(MagnitudeOfScore(tempScore));
                displayScore += tempScore;
              }
              RPU_SetDisplayBlank(scoreCount, displayMask);
              RPU_SetDisplay(scoreCount, displayScore);
            }
          }
        } else {
          if (flashCurrent && displayToUpdate == scoreCount) {
            unsigned long flashSeed = CurrentTime / 250;
            if (flashSeed != LastFlashOrDash) {
              LastFlashOrDash = flashSeed;
              if (((CurrentTime / 250) % 2) == 0) RPU_SetDisplayBlank(scoreCount, 0x00);
              else RPU_SetDisplay(scoreCount, displayScore, true, 2);
            }
          } else if (dashCurrent && displayToUpdate == scoreCount) {
            unsigned long dashSeed = CurrentTime / 50;
            if (dashSeed != LastFlashOrDash) {
              LastFlashOrDash = dashSeed;
              byte dashPhase = (CurrentTime / 60) % (2 * RPU_OS_NUM_DIGITS * 3);
              byte numDigits = MagnitudeOfScore(displayScore);
              if (dashPhase < (2 * RPU_OS_NUM_DIGITS)) {
                displayMask = GetDisplayMask((numDigits == 0) ? 2 : numDigits);
                if (dashPhase < (RPU_OS_NUM_DIGITS + 1)) {
                  for (byte maskCount = 0; maskCount < dashPhase; maskCount++) {
                    displayMask &= ~(0x01 << maskCount);
                  }
                } else {
                  for (byte maskCount = (2 * RPU_OS_NUM_DIGITS); maskCount > dashPhase; maskCount--) {                    
                    byte firstDigit;
                    firstDigit = (0x20) << (RPU_OS_NUM_DIGITS - 6);                   
                    displayMask &= ~(firstDigit >> (maskCount - dashPhase - 1));
                  }
                }
                RPU_SetDisplay(scoreCount, displayScore);
                RPU_SetDisplayBlank(scoreCount, displayMask);
              } else {
                RPU_SetDisplay(scoreCount, displayScore, true, 2);
              }
            }
          } else {
            byte blank;
            blank = RPU_SetDisplay(scoreCount, displayScore, false, 2);
            if (showingCurrentAchievement && (CurrentTime / 200) % 2) {
              blank &= ~(0x01 << (RPU_OS_NUM_DIGITS - 1));
            }
            RPU_SetDisplayBlank(scoreCount, blank);
          }
        }
      } // End if this display should be updated
    } // End on non-overridden
  } // End loop on scores

}

void ShowFlybyValue(byte numToShow, unsigned long timeBase) {
  byte shiftDigits = (CurrentTime - timeBase) / 120;
  byte rightSideBlank = 0;

  unsigned long bigVersionOfNum = (unsigned long)numToShow;
  for (byte count = 0; count < shiftDigits; count++) {
    bigVersionOfNum *= 10;
    rightSideBlank /= 2;
    if (count > 2) rightSideBlank |= 0x20;
  }
  bigVersionOfNum /= 1000;

  byte curMask = RPU_SetDisplay(CurrentPlayer, bigVersionOfNum, false, 0);
  if (bigVersionOfNum == 0) curMask = 0;
  RPU_SetDisplayBlank(CurrentPlayer, ~(~curMask | rightSideBlank));
}

void StartScoreAnimation(unsigned long scoreToAnimate, boolean playTick = true) {
  if (BonusTimeActive) return;
  if (ScoreAdditionAnimation != 0) {
    //CurrentScores[CurrentPlayer] += ScoreAdditionAnimation;
  }
  ScoreAdditionAnimation += scoreToAnimate;
  ScoreAdditionAnimationStartTime = CurrentTime;
  LastRemainingAnimatedScoreShown = 0;
  if (playTick) {
    PlayScoreAnimationTick = 10000;
    if (scoreToAnimate<=10000) PlayScoreAnimationTick = 2500;
    else if (scoreToAnimate<=25000) PlayScoreAnimationTick = 5000;
    else if (scoreToAnimate<=50000) PlayScoreAnimationTick = 7500;
    else if (scoreToAnimate<=100000) PlayScoreAnimationTick = 15000;
    else if (scoreToAnimate<=1000000) PlayScoreAnimationTick = 50000;
    else PlayScoreAnimationTick = 100000;
  } else {
    PlayScoreAnimationTick = 1;
  }
}


////////////////////////////////////////////////////////////////////////////
//
//  Machine State Helper functions
//
////////////////////////////////////////////////////////////////////////////

byte PendingPlayerCallouts = 0;

boolean AddPlayer(boolean resetNumPlayers = false) {

  if (Credits < 1 && !FreePlayMode) return false;
  if (resetNumPlayers) {
    CurrentNumPlayers = 0;
    PendingPlayerCallouts = 0;
  }
  if (CurrentNumPlayers >= 4) return false;

  CurrentNumPlayers += 1;
  RPU_SetDisplay(CurrentNumPlayers - 1, 0, true, 2);

  if (!FreePlayMode) {
    Credits -= 1;
    RPU_WriteByteToEEProm(RPU_CREDITS_EEPROM_BYTE, Credits);
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);
    RPU_SetCoinLockout(false);
  }
  if (CurrentNumPlayers == 1) {
    Audio.StopAllAudio();
    ClearCalloutQueue();
    PendingPlayerCallouts |= (1 << (CurrentNumPlayers - 1));
  } else if (MachineState == MACHINE_STATE_INIT_GAMEPLAY) {
    PendingPlayerCallouts |= (1 << (CurrentNumPlayers - 1));
  } else {
    QueueNotification(SOUND_EFFECT_VP_ADD_PLAYER_1 + (CurrentNumPlayers - 1), 10);
  }

  RPU_WriteULToEEProm(RPU_TOTAL_PLAYS_EEPROM_START_BYTE, RPU_ReadULFromEEProm(RPU_TOTAL_PLAYS_EEPROM_START_BYTE) + 1);

  return true;
}





unsigned short ChuteAuditByte[] = {RPU_CHUTE_1_COINS_START_BYTE, RPU_CHUTE_2_COINS_START_BYTE, RPU_CHUTE_3_COINS_START_BYTE};
void AddCoinToAudit(byte chuteNum) {
  if (chuteNum>2) return;
  unsigned short coinAuditStartByte = ChuteAuditByte[chuteNum];
  RPU_WriteULToEEProm(coinAuditStartByte, RPU_ReadULFromEEProm(coinAuditStartByte) + 1);
}


void AddCredit(boolean playSound = false, byte numToAdd = 1) {
  if (Credits < MaximumCredits) {
    Credits += numToAdd;
    if (Credits > MaximumCredits) Credits = MaximumCredits;
    RPU_WriteByteToEEProm(RPU_CREDITS_EEPROM_BYTE, Credits);
    if (playSound) {
      PlaySoundEffect(SOUND_EFFECT_ADD_CREDIT);
      //RPU_PushToSolenoidStack(SOL_KNOCKER, KNOCKER_SOLENOID_TIME, true); 
    }
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);
    RPU_SetCoinLockout(false);
  } else {
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);
    RPU_SetCoinLockout(true);
  }

}

byte SwitchToChuteNum(byte switchHit) {
  byte chuteNum = 0;
  if (switchHit==SW_COIN_2) chuteNum = 1;
  else if (switchHit==SW_COIN_3) chuteNum = 2;
  return chuteNum;
}

boolean AddCoin(byte chuteNum) {
  boolean creditAdded = false;
  if (chuteNum>2) return false;
  byte cpcSelection = GetCPCSelection(chuteNum);

  // Find the lowest chute num with the same ratio selection
  // and use that ChuteCoinsInProgress counter
  byte chuteNumToUse;
  for (chuteNumToUse=0; chuteNumToUse<=chuteNum; chuteNumToUse++) {
    if (GetCPCSelection(chuteNumToUse)==cpcSelection) break;
  }

  PlaySoundEffect(SOUND_EFFECT_COIN_DROP_1+(CurrentTime%3));

  byte cpcCoins = GetCPCCoins(cpcSelection);
  byte cpcCredits = GetCPCCredits(cpcSelection);
  byte coinProgressBefore = ChuteCoinsInProgress[chuteNumToUse];
  ChuteCoinsInProgress[chuteNumToUse] += 1;

  if (ChuteCoinsInProgress[chuteNumToUse]==cpcCoins) {
    if (cpcCredits>cpcCoins) AddCredit(true, cpcCredits - coinProgressBefore);
    else AddCredit(true, cpcCredits);
    ChuteCoinsInProgress[chuteNumToUse] = 0;
    creditAdded = true;
  } else {
    if (cpcCredits>cpcCoins) {
      AddCredit(true, 1);
      creditAdded = true;
    }
  }

  return creditAdded;
}



void AddSpecialCredit() {
  AddCredit(false, 1);
  RPU_PushToTimedSolenoidStack(SOL_KNOCKER, KNOCKER_SOLENOID_TIME, CurrentTime, true);
  RPU_WriteULToEEProm(RPU_TOTAL_REPLAYS_EEPROM_START_BYTE, RPU_ReadULFromEEProm(RPU_TOTAL_REPLAYS_EEPROM_START_BYTE) + 1);
}

void AwardSpecial() {
  if (SpecialCollected) return;
  SpecialCollected = true;
  if (TournamentScoring) {
    CurrentScores[CurrentPlayer] += SpecialValue * PlayfieldMultiplier;
  } else {
    AddSpecialCredit();
  }
}

boolean AwardExtraBall() {
  if (ExtraBallCollected) return false;
  ExtraBallCollected = true;
  ExtraBallLit[CurrentPlayer] = false; // Turns off any lit EB target if score EB is won first
  if (TournamentScoring) {
    CurrentScores[CurrentPlayer] += ExtraBallValue * PlayfieldMultiplier;
  } else {
    SamePlayerShootsAgain = true;
    RPU_SetLampState(LAMP_SHOOT_AGAIN, SamePlayerShootsAgain);
    QueueNotification(SOUND_EFFECT_VP_EXTRA_BALL, 8);
  }
  return true;
}


void IncreasePlayfieldMultiplier(unsigned long duration) {

  if (HoldoverAwards[CurrentPlayer]&HOLDOVER_TIMER_MULTIPLIER) duration *= 2;

  if (PlayfieldMultiplierExpiration) PlayfieldMultiplierExpiration += duration;
  else PlayfieldMultiplierExpiration = CurrentTime + duration;
  PlayfieldMultiplier += 1;
  if (PlayfieldMultiplier > 4) {
    PlayfieldMultiplier = 4;
  } else {
    PlaySoundEffect(SOUND_EFFECT_PLAYFIELD_X_INCREASED); // <-- Add this line
  }
}



void StartJailBreakMultiball(byte switchIndex) {
  IncreasePlayfieldMultiplier(60000);
  JailBreakMultiballRunning = true;

  if (GameMode == GAME_MODE_LOCK_SEQUENCE_1 || GameMode == GAME_MODE_LOCK_SEQUENCE_2) {
    SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
  }

  // Clear the broken lock from the machine and player state
  MachineLocks &= ~(LOCK_1_ENGAGED << switchIndex);
  PlayerLockStatus[CurrentPlayer] &= ~(LOCK_1_ENGAGED << switchIndex);
  NumberOfBallsLocked = CountBits(MachineLocks & LOCKS_ENGAGED_MASK);
  NumberOfBallsInPlay += 1;

  PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_MULTIBALL);
  QueueNotification(SOUND_EFFECT_VP_JAILBREAK_MULTIBALL, 10);
  unsigned int startingHits = StandupHits[CurrentPlayer];
  StandupHits[CurrentPlayer] = STANDUPS_ALL;
  UpdateLocksBasedOnStandups(startingHits);
}


unsigned long UpperLockSwitchDownTime[2] = {0, 0};
unsigned long UpperLockSwitchUpTime[2] = {0, 0};
unsigned long UpperLockLastChecked = 0;
unsigned long MachineLockDiscrepancyTime = 0;
boolean UpperLockSwitchState[2] = {false, false};

byte InitializeMachineLocksBasedOnSwitches() {
  byte returnLocks = 0;

  if (RPU_ReadSingleSwitchState(SW_SAUCER_1)) {
    returnLocks |= LOCK_1_ENGAGED;
    // Also update the UpperLockSwitchState variable
    UpperLockSwitchState[0] = true;
  }
  if (RPU_ReadSingleSwitchState(SW_SAUCER_2)) {
    returnLocks |= LOCK_2_ENGAGED;
    // Also update the UpperLockSwitchState variable
    UpperLockSwitchState[1] = true;
  }

  if (DEBUG_MESSAGES) {
    char buf[256];
    sprintf(buf, "Initializing Machine Locks = 0x%04X\n", returnLocks);
    Serial.write(buf);
  }
  
  return returnLocks;
}

void UpdateLockStatus() {
  boolean lockSwitchDownTransition;
  boolean lockSwitchUpTransition;

  for (byte count=0; count<2; count++) {
    lockSwitchDownTransition = false;
    lockSwitchUpTransition = false;

    byte saucerSwitch = (count==0) ? SW_SAUCER_1 : SW_SAUCER_2;
    if (RPU_ReadSingleSwitchState(saucerSwitch)) {
      UpperLockSwitchUpTime[count] = 0;
      if (UpperLockSwitchDownTime[count]==0) {
        UpperLockSwitchDownTime[count] = CurrentTime;
      } else if (CurrentTime > (UpperLockSwitchDownTime[count] + 250)) {
        lockSwitchDownTransition = true;
      }
    } else {
      UpperLockSwitchDownTime[count] = 0;
      if (UpperLockSwitchUpTime[count]==0) {
        UpperLockSwitchUpTime[count] = CurrentTime;
      } else if (CurrentTime > (UpperLockSwitchUpTime[count] + 250)) {
        lockSwitchUpTransition = true;
      }
    }

    if (lockSwitchUpTransition && UpperLockSwitchState[count]) {
      if (DEBUG_MESSAGES) {
        char buf[128];
        sprintf(buf, "ULS - saw up on %d (%ld)\n", count, CurrentTime);
        Serial.write(buf);
      }
      // if we used to be down & now we're up
      UpperLockSwitchState[count] = false;
      HandleSaucerUpSwitch(count);
    } else if (lockSwitchDownTransition && !UpperLockSwitchState[count]) {
      if (DEBUG_MESSAGES) {
        char buf[128];
        sprintf(buf, "ULS - saw down on %d (%ld)\n", count, CurrentTime);
        Serial.write(buf);
      }
      // if we used to be up & now we're down
      UpperLockSwitchState[count] = true;
      HandleSaucerDownSwitch(count);
    }
  }

  // --- START OF STEP 1 FIX ---
  boolean anyMultiballActive = IsAnyMultiballRunning() ||
  (GameMode == GAME_MODE_STORM_ADD_A_BALL) ||
  (GameMode == GAME_MODE_WIZARD_SERVE);

  // Skip lock-switch resync during multiball/serve sequences so held or kicking
  // saucer balls are not mistaken for stuck/missing locks.
  if (anyMultiballActive) {
    MachineLockDiscrepancyTime = 0;
  } else if (UpperLockLastChecked==0 || CurrentTime>(UpperLockLastChecked+500) || MachineLockDiscrepancyTime) {
    UpperLockLastChecked = CurrentTime;
    byte curUpperLock = 0;
    if (UpperLockSwitchState[0] && !Saucer1ScheduledEject) curUpperLock |= LOCK_1_ENGAGED;
    if (UpperLockSwitchState[1] && !Saucer2ScheduledEject) curUpperLock |= LOCK_2_ENGAGED;

    if ( (MachineLocks&LOCKS_ENGAGED_MASK)!=curUpperLock ) {
      if (MachineLockDiscrepancyTime==0) {
        MachineLockDiscrepancyTime = CurrentTime;
      } else if (CurrentTime>(MachineLockDiscrepancyTime+1000)) {

        if (DEBUG_MESSAGES) {
          char buf[128];
          sprintf(buf, "** MachineLocks out of sync (0x%02X versus 0x%02X)\n", MachineLocks, curUpperLock);
          Serial.write(buf);
        }

        // If "MachineLocks" has been out of sync
        // for 1000ms, we should re-sync it
        // to the switches
        for (byte count=0; count<2; count++) UpperLockSwitchState[count] = false;
        MachineLocks = InitializeMachineLocksBasedOnSwitches();
        NumberOfBallsLocked = CountBits(MachineLocks & LOCKS_ENGAGED_MASK);
        byte ballsAccountedFor = NumberOfBallsLocked + CountBallsInTrough();
        NumberOfBallsInPlay = (TotalBallsLoaded > ballsAccountedFor) ? (TotalBallsLoaded - ballsAccountedFor) : 0;

        // Adjust player locks as necessary
        UpdatePlayerLocks();

        if (DEBUG_MESSAGES) {
          char buf[128];
          sprintf(buf, "Now ML=%d, BL=%d, BIP=%d, T=%d, PL=%d\n", MachineLocks, NumberOfBallsLocked, NumberOfBallsInPlay, CountBallsInTrough(), PlayerLockStatus[CurrentPlayer]);
          Serial.write(buf);
        }

      }
    } else {
      MachineLockDiscrepancyTime = 0;
    }
  }
  // --- END OF STEP 1 FIX ---
}


void UpdatePlayerLocks() {
  byte curLockEngagedStatus = PlayerLockStatus[CurrentPlayer] & LOCKS_ENGAGED_MASK;
  if (curLockEngagedStatus) {
    // Check to see if a lock has been stolen
    if ( (curLockEngagedStatus & MachineLocks)!=curLockEngagedStatus ) {
      byte lockToCheck = LOCK_1_ENGAGED;
      byte lockAvail = LOCK_1_AVAILABLE;
      for (byte count=0; count<2; count++) {
        if ( (curLockEngagedStatus&lockToCheck) && !(MachineLocks&lockToCheck) ) {
          // If a lock has been stolen, move it from locked to available
          // Intentionally keep StandupHits[CurrentPlayer] set when a lock is stolen:
          // moving LOCK_x_ENGAGED back to LOCK_x_AVAILABLE lets the player re-lock
          // immediately without having to re-complete the standup bank.
          PlayerLockStatus[CurrentPlayer] &= ~lockToCheck;
          PlayerLockStatus[CurrentPlayer] |= lockAvail;
          StormMultiballReady[CurrentPlayer] = false;
        }
        lockToCheck *= 2;
        lockAvail *= 2;
      }
    }
  }

  byte curLockReadyStatus = PlayerLockStatus[CurrentPlayer] & LOCKS_AVAILABLE_MASK;
  if (curLockReadyStatus) {
    // Check to see if a ready lock has been filled by someone else
    if ( (curLockReadyStatus & LOCK_1_AVAILABLE) && (MachineLocks & LOCK_1_ENGAGED) ) {
      QueueNotification(SOUND_EFFECT_VP_BALL_1_LOCKED, 8);
      QueueLockFeatureAvailableCallout(0);
      PlayerLockStatus[CurrentPlayer] |= LOCK_1_ENGAGED;
      PlayerLockStatus[CurrentPlayer] &= ~LOCK_1_AVAILABLE;
    }

    if ( (curLockReadyStatus & LOCK_2_AVAILABLE) && (MachineLocks & LOCK_2_ENGAGED) ) {
      QueueNotification(SOUND_EFFECT_VP_BALL_2_LOCKED, 8);
      QueueLockFeatureAvailableCallout(1);
      PlayerLockStatus[CurrentPlayer] |= LOCK_2_ENGAGED;
      PlayerLockStatus[CurrentPlayer] &= ~LOCK_2_AVAILABLE;
    }  
  }
}

void LockBall(byte lockIndex, boolean updateNumberOfBallsLocked = true) {
  PlayerLockStatus[CurrentPlayer] &= ~(LOCK_1_AVAILABLE<<lockIndex);
  PlayerLockStatus[CurrentPlayer] |= (LOCK_1_ENGAGED<<lockIndex);
  MachineLocks |= (LOCK_1_ENGAGED<<lockIndex);
  if (updateNumberOfBallsLocked) NumberOfBallsLocked = CountBits(MachineLocks & LOCKS_ENGAGED_MASK);
}

void ReleaseLockedBall(byte lockIndex) {

  if (PlayerLockStatus[CurrentPlayer]&(LOCK_1_ENGAGED<<lockIndex)) {
    // This ball can be released
    if (NumberOfBallsLocked) NumberOfBallsLocked -= 1;
    NumberOfBallsInPlay += 1;
    
    if (lockIndex==0) RPU_PushToSolenoidStack(SOL_SAUCER_1, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
    else RPU_PushToSolenoidStack(SOL_SAUCER_2, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);

    PlayerLockStatus[CurrentPlayer] &= ~(LOCK_1_ENGAGED<<lockIndex);
    MachineLocks &= ~(LOCK_1_ENGAGED<<lockIndex);

    if (DEBUG_MESSAGES) {
      char buf[256];
      sprintf(buf, "Releasing %d - Machine Locks = 0x%04X\n", lockIndex, MachineLocks);
      Serial.write(buf);
    }  
  }
}

void EjectUnlockedBall(byte saucerIndex) {

  if (MachineLocks & (LOCK_1_ENGAGED<<saucerIndex)) {
    if (DEBUG_MESSAGES) {
      char buf[128];
      sprintf(buf, "** eject requested, but %d is machine locked (0x%02X)\n", saucerIndex, MachineLocks);
      Serial.write(buf);
    }
    return;
  }
  
  if (saucerIndex==0) {
    RPU_PushToSolenoidStack(SOL_SAUCER_1, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
  } else {
    RPU_PushToSolenoidStack(SOL_SAUCER_2, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
  }

  if (DEBUG_MESSAGES) {
    char buf[128];
    sprintf(buf, "Eject %d\n", saucerIndex);
    Serial.write(buf);
  }

}



#define ADJ_TYPE_LIST                 1
#define ADJ_TYPE_MIN_MAX              2
#define ADJ_TYPE_MIN_MAX_DEFAULT      3
#define ADJ_TYPE_SCORE                4
#define ADJ_TYPE_SCORE_WITH_DEFAULT   5
#define ADJ_TYPE_SCORE_NO_DEFAULT     6
byte AdjustmentType = 0;
byte NumAdjustmentValues = 0;
byte AdjustmentValues[8];
byte CurrentAdjustmentStorageByte = 0;
byte TempValue = 0;
byte *CurrentAdjustmentByte = NULL;
unsigned long *CurrentAdjustmentUL = NULL;
unsigned long SoundSettingTimeout = 0;
unsigned long AdjustmentScore;



int RunSelfTest(int curState, boolean curStateChanged) {
  int returnState = curState;
  CurrentNumPlayers = 0;

  if (curStateChanged) {
    // Send a stop-all command and reset the sample-rate offset, in case we have
    //  reset while the WAV Trigger was already playing.
    Audio.StopAllAudio();
    RPU_TurnOffAllLamps();
    int modeMapping = SelfTestStateToCalloutMap[-1 - curState];
    Audio.PlaySound((unsigned short)modeMapping, AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
  } else {
    if (SoundSettingTimeout && CurrentTime>SoundSettingTimeout) {
      SoundSettingTimeout = 0;
      Audio.StopAllAudio();
    }
  }

  // Any state that's greater than MACHINE_STATE_TEST_DONE is handled by the Base Self-test code
  // Any that's less, is machine specific, so we handle it here.
  if (curState >= MACHINE_STATE_TEST_DONE) {
    byte cpcSelection = 0xFF;
    byte chuteNum = 0xFF;
    if (curState==MACHINE_STATE_ADJUST_CPC_CHUTE_1) chuteNum = 0;
    if (curState==MACHINE_STATE_ADJUST_CPC_CHUTE_2) chuteNum = 1;
    if (curState==MACHINE_STATE_ADJUST_CPC_CHUTE_3) chuteNum = 2;
    if (chuteNum!=0xFF) cpcSelection = GetCPCSelection(chuteNum);
    returnState = RunBaseSelfTest(returnState, curStateChanged, CurrentTime, SW_CREDIT_RESET, SW_SLAM);

    if (curState<=MACHINE_STATE_TEST_SCORE_LEVEL_1) {
      STORM23_SetDisplayCredits(0, false);
      STORM23_SetDisplayBallInPlay(MACHINE_STATE_TEST_SOUNDS-curState);
    } else if (curState!=MACHINE_STATE_TEST_DISPLAYS) {
      STORM23_SetDisplayCredits(0 - curState, true);
      STORM23_SetDisplayBallInPlay(0, false);
    } else {
      // Unmask all digits on Display 4 (Credits, Playfield, Ball in Play)
      RPU_SetDisplayBlank(4, RPU_OS_ALL_DIGITS_MASK);
    }
    
    if (chuteNum!=0xFF) {
      if (cpcSelection != GetCPCSelection(chuteNum)) {
        byte newCPC = GetCPCSelection(chuteNum);
        Audio.StopAllAudio();
        Audio.PlaySound(SOUND_EFFECT_SELF_TEST_CPC_START+newCPC, AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
      }
    }

    static byte lastSoundTestPress = 0;
    static unsigned long lastSoundTestTime = 0;
    static unsigned int soundTestIndex = SOUND_EFFECT_BONUS_ADD;
    static unsigned int activeSoundTestId = 0;

    if (curState == MACHINE_STATE_TEST_SOUNDS) {
      byte btnDown = RPU_ReadSingleSwitchState(SW_CREDIT_RESET);
      if (curStateChanged) {
        soundTestIndex = SOUND_EFFECT_BONUS_ADD;
        activeSoundTestId = 0;
        lastSoundTestPress = btnDown;
      } else if (btnDown && !lastSoundTestPress && (CurrentTime - lastSoundTestTime) > 200) {
        lastSoundTestTime = CurrentTime;
        activeSoundTestId = soundTestIndex;
        byte vol = SoundEffectsVolume ? SoundEffectsVolume : 10;
        Audio.StopAllAudio();
        Audio.PlaySound(activeSoundTestId, AUDIO_PLAY_TYPE_WAV_TRIGGER, vol);
        soundTestIndex += 1;
        if (soundTestIndex > SOUND_EFFECT_JACKPOT) {
          soundTestIndex = SOUND_EFFECT_BONUS_ADD;
        }
      }
      if (activeSoundTestId) {
        RPU_SetDisplay(0, activeSoundTestId, true);
      }
      lastSoundTestPress = btnDown;
    }
  } else {
    byte curSwitch = RPU_PullFirstFromSwitchStack();

    if (curSwitch == SW_SELF_TEST_SWITCH && (CurrentTime - GetLastSelfTestChangedTime()) > 250) {
      SetLastSelfTestChangedTime(CurrentTime);
      if (RPU_GetUpDownSwitchState()) returnState -= 1;
      else returnState += 1;
    }

    if (curSwitch == SW_SLAM) {
      returnState = MACHINE_STATE_ATTRACT;
    }

    if (curStateChanged) {
      for (int count = 0; count < 4; count++) {
        RPU_SetDisplay(count, 0);
        RPU_SetDisplayBlank(count, 0x00);
      }

      STORM23_SetDisplayCredits(0, false);
      STORM23_SetDisplayBallInPlay(MACHINE_STATE_TEST_SOUNDS - curState);
      CurrentAdjustmentByte = NULL;
      CurrentAdjustmentUL = NULL;
      CurrentAdjustmentStorageByte = 0;

      AdjustmentType = ADJ_TYPE_MIN_MAX;
      AdjustmentValues[0] = 0;
      AdjustmentValues[1] = 1;
      TempValue = 0;

      switch (curState) {
        case MACHINE_STATE_ADJUST_FREEPLAY:
          CurrentAdjustmentByte = (byte *)&FreePlayMode;
          CurrentAdjustmentStorageByte = EEPROM_FREE_PLAY_BYTE;
          break;
        case MACHINE_STATE_ADJUST_BALL_SAVE:
          // Intentionally inherits AdjustmentValues[0] = 0 set above the switch -> {0, 5, 10, 15, 20}.
          AdjustmentType = ADJ_TYPE_LIST;
          NumAdjustmentValues = 5;
          AdjustmentValues[1] = 5;
          AdjustmentValues[2] = 10;
          AdjustmentValues[3] = 15;
          AdjustmentValues[4] = 20;
          CurrentAdjustmentByte = &BallSaveNumSeconds;
          CurrentAdjustmentStorageByte = EEPROM_BALL_SAVE_BYTE;
          break;
        case MACHINE_STATE_ADJUST_SOUND_SELECTOR:
          // Intentionally inherits AdjustmentValues[0] = 0 set above the switch -> {0, 6, 7, 8, 9}.
          // Note: ReadStoredParameters() defaults fresh EEPROM byte 102 to 3, so the first press
          // finds no list match and snaps to index 0.
          AdjustmentType = ADJ_TYPE_LIST;
          NumAdjustmentValues = 5;
          AdjustmentValues[1] = 6;
          AdjustmentValues[2] = 7;
          AdjustmentValues[3] = 8;
          AdjustmentValues[4] = 9;
          CurrentAdjustmentByte = &SoundSelector;
          CurrentAdjustmentStorageByte = EEPROM_SOUND_SELECTOR_BYTE;
          break;
        case MACHINE_STATE_ADJUST_MUSIC_VOLUME:
          AdjustmentType = ADJ_TYPE_MIN_MAX;
          AdjustmentValues[0] = 0;
          AdjustmentValues[1] = 10;
          CurrentAdjustmentByte = &MusicVolume;
          CurrentAdjustmentStorageByte = EEPROM_MUSIC_VOLUME_BYTE;
          break;
        case MACHINE_STATE_ADJUST_SFX_VOLUME:
          AdjustmentType = ADJ_TYPE_MIN_MAX;
          AdjustmentValues[0] = 0;
          AdjustmentValues[1] = 10;
          CurrentAdjustmentByte = &SoundEffectsVolume;
          CurrentAdjustmentStorageByte = EEPROM_SFX_VOLUME_BYTE;
          break;
        case MACHINE_STATE_ADJUST_CALLOUTS_VOLUME:
          AdjustmentType = ADJ_TYPE_MIN_MAX;
          AdjustmentValues[0] = 0;
          AdjustmentValues[1] = 10;
          CurrentAdjustmentByte = &CalloutsVolume;
          CurrentAdjustmentStorageByte = EEPROM_CALLOUTS_VOLUME_BYTE;
          break;
        case MACHINE_STATE_ADJUST_TOURNAMENT_SCORING:
          CurrentAdjustmentByte = (byte *)&TournamentScoring;
          CurrentAdjustmentStorageByte = EEPROM_TOURNAMENT_SCORING_BYTE;
          break;
        case MACHINE_STATE_ADJUST_TILT_WARNING:
          AdjustmentValues[1] = 2;
          CurrentAdjustmentByte = &MaxTiltWarnings;
          CurrentAdjustmentStorageByte = EEPROM_TILT_WARNING_BYTE;
          break;
        case MACHINE_STATE_ADJUST_AWARD_OVERRIDE:
          AdjustmentType = ADJ_TYPE_MIN_MAX_DEFAULT;
          AdjustmentValues[1] = 7;
          CurrentAdjustmentByte = &ScoreAwardReplay;
          CurrentAdjustmentStorageByte = EEPROM_AWARD_OVERRIDE_BYTE;
          break;
        case MACHINE_STATE_ADJUST_BALLS_OVERRIDE:
          AdjustmentType = ADJ_TYPE_LIST;
          NumAdjustmentValues = 3;
          AdjustmentValues[0] = 3;
          AdjustmentValues[1] = 5;
          AdjustmentValues[2] = 99;
          CurrentAdjustmentByte = &BallsPerGame;
          CurrentAdjustmentStorageByte = EEPROM_BALLS_OVERRIDE_BYTE;
          break;
        case MACHINE_STATE_ADJUST_SCROLLING_SCORES:
          CurrentAdjustmentByte = (byte *)&ScrollingScores;
          CurrentAdjustmentStorageByte = EEPROM_SCROLLING_SCORES_BYTE;
          break;
        case MACHINE_STATE_ADJUST_EXTRA_BALL_AWARD:
          AdjustmentType = ADJ_TYPE_SCORE_WITH_DEFAULT;
          CurrentAdjustmentUL = &ExtraBallValue;
          CurrentAdjustmentStorageByte = EEPROM_EXTRA_BALL_SCORE_UL;
          break;
        case MACHINE_STATE_ADJUST_SPECIAL_AWARD:
          AdjustmentType = ADJ_TYPE_SCORE_WITH_DEFAULT;
          CurrentAdjustmentUL = &SpecialValue;
          CurrentAdjustmentStorageByte = EEPROM_SPECIAL_SCORE_UL;
          break;
        case MACHINE_STATE_ADJUST_RESET_HOLD_TIME:
          AdjustmentType = ADJ_TYPE_MIN_MAX_DEFAULT;
          AdjustmentValues[1] = 3;
          CurrentAdjustmentByte = &TimeRequiredToResetGame;
          CurrentAdjustmentStorageByte = EEPROM_RESET_HOLD_TIME_BYTE;
          break;
        case MACHINE_STATE_ADJUST_SOUND_TRACK:
          AdjustmentValues[0] = 1;
          AdjustmentValues[1] = 2;
          CurrentAdjustmentByte = &SoundTrackNum;
          CurrentAdjustmentStorageByte = EEPROM_SOUND_TRACK_BYTE;
          break;
        case MACHINE_STATE_ADJUST_SAUCER_EJECT:
          AdjustmentType = ADJ_TYPE_MIN_MAX;
          AdjustmentValues[0] = 1;
          AdjustmentValues[1] = 3;
          CurrentAdjustmentByte = &SaucerEjectStrength;
          CurrentAdjustmentStorageByte = EEPROM_SAUCER_EJECT_BYTE;
          break;
        case MACHINE_STATE_ADJUST_MULTIBALL_BALL_SAVE:
          AdjustmentType = ADJ_TYPE_MIN_MAX;
          CurrentAdjustmentByte = &MultiballBallSave;
          CurrentAdjustmentStorageByte = EEPROM_MB_BALL_SAVE_BYTE;
          break;
        case MACHINE_STATE_ADJUST_SPINS_UNTIL_MB:
          AdjustmentType = ADJ_TYPE_LIST;
          NumAdjustmentValues = 5;
          AdjustmentValues[0] = 25;
          AdjustmentValues[1] = 50;
          AdjustmentValues[2] = 75;
          AdjustmentValues[3] = 100;
          AdjustmentValues[4] = 125;
          CurrentAdjustmentByte = &SpinsUntilMultiball;
          CurrentAdjustmentStorageByte = EEPROM_SPINS_UNTIL_MB_BYTE;
          break;
        case MACHINE_STATE_ADJUST_FEATURES_FOR_EB:
          AdjustmentValues[0] = 1;
          AdjustmentValues[1] = 5;
          CurrentAdjustmentByte = &FeaturesUntilExtraBall;
          CurrentAdjustmentStorageByte = EEPROM_FEATURES_FOR_EB_BYTE;
          break;
        case MACHINE_STATE_ADJUST_DROP_SEQ_FOR_BT:
          AdjustmentValues[0] = 0;
          AdjustmentValues[1] = 5;
          CurrentAdjustmentByte = &DropSequencesUntilBonusTime;
          CurrentAdjustmentStorageByte = EEPROM_DROP_SEQ_FOR_BT_BYTE;
          break;
        case MACHINE_STATE_ADJUST_DONE:
          returnState = MACHINE_STATE_ATTRACT;
          break;
      }
    }

    // Change value, if the switch is hit
    if (curSwitch == SW_CREDIT_RESET) {

      if (CurrentAdjustmentByte && (AdjustmentType == ADJ_TYPE_MIN_MAX || AdjustmentType == ADJ_TYPE_MIN_MAX_DEFAULT) ) {
        byte curVal = *CurrentAdjustmentByte;

        if (RPU_GetUpDownSwitchState()) {
          curVal += 1;
          if (curVal > AdjustmentValues[1]) {
            if (AdjustmentType == ADJ_TYPE_MIN_MAX) curVal = AdjustmentValues[0];
            else {
              if (curVal > 99) curVal = AdjustmentValues[0];
              else curVal = 99;
            }
          }
        } else {
          if (curVal==AdjustmentValues[0]) {            
            if (AdjustmentType==ADJ_TYPE_MIN_MAX_DEFAULT) curVal = 99;
            else curVal = AdjustmentValues[1];
          } else {
            curVal -= 1;
          }
        }

        *CurrentAdjustmentByte = curVal;
        if (CurrentAdjustmentStorageByte) EEPROM.write(CurrentAdjustmentStorageByte, curVal);

        if (curState==MACHINE_STATE_ADJUST_SOUND_SELECTOR) {
          Audio.StopAllAudio();
          Audio.PlaySound(SOUND_EFFECT_SELF_TEST_AUDIO_OPTIONS_START+curVal, AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
        } else if (curState==MACHINE_STATE_ADJUST_MUSIC_VOLUME) {
          if (SoundSettingTimeout) Audio.StopAllAudio();
          Audio.PlaySound(SOUND_EFFECT_BACKGROUND_SONG_1, AUDIO_PLAY_TYPE_WAV_TRIGGER, curVal);
          Audio.SetMusicVolume(curVal);
          SoundSettingTimeout = CurrentTime+5000;
        } else if (curState==MACHINE_STATE_ADJUST_SFX_VOLUME) {
          if (SoundSettingTimeout) Audio.StopAllAudio();
          Audio.PlaySound(SOUND_EFFECT_BONUS_COLLECT, AUDIO_PLAY_TYPE_WAV_TRIGGER, curVal);
          Audio.SetSoundFXVolume(curVal);
          SoundSettingTimeout = CurrentTime+5000;
        } else if (curState==MACHINE_STATE_ADJUST_CALLOUTS_VOLUME) {
          if (SoundSettingTimeout) Audio.StopAllAudio();
          Audio.PlaySound(SOUND_EFFECT_VP_JACKPOT, AUDIO_PLAY_TYPE_WAV_TRIGGER, curVal);
          Audio.SetNotificationsVolume(curVal);
          SoundSettingTimeout = CurrentTime+3000;
        } else if (curState==MACHINE_STATE_ADJUST_RESET_HOLD_TIME) {
          Audio.StopAllAudio();
          if (curVal==99) {
            Audio.PlaySound(SOUND_EFFECT_SELF_TEST_CRB_OPTIONS_START, AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
          } else {
            Audio.PlaySound(SOUND_EFFECT_SELF_TEST_CRB_OPTIONS_START+curVal+1, AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
          }
        } else if (curState==MACHINE_STATE_ADJUST_MULTIBALL_BALL_SAVE) {
          if (curVal==1) {
            Audio.PlaySound(SOUND_EFFECT_SELF_TEST_MBBS_WARNING, AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
          }
        }
        
      } else if (CurrentAdjustmentByte && AdjustmentType == ADJ_TYPE_LIST) {
        byte valCount = 0;
        byte curVal = *CurrentAdjustmentByte;
        byte newIndex = 0;
        boolean upDownState = RPU_GetUpDownSwitchState();
        for (valCount = 0; valCount < (NumAdjustmentValues); valCount++) {
          if (curVal == AdjustmentValues[valCount]) {
            if (upDownState) {
              if (valCount<(NumAdjustmentValues-1)) newIndex = valCount + 1;
            } else {
              if (valCount>0) newIndex = valCount - 1;
            }
          }
        }

        if (curState==MACHINE_STATE_ADJUST_SOUND_SELECTOR) {
          Audio.StopAllAudio();
          Audio.PlaySound(SOUND_EFFECT_SELF_TEST_AUDIO_OPTIONS_START+AdjustmentValues[newIndex], AUDIO_PLAY_TYPE_WAV_TRIGGER, 10);
        }
        
        *CurrentAdjustmentByte = AdjustmentValues[newIndex];
        if (CurrentAdjustmentStorageByte) EEPROM.write(CurrentAdjustmentStorageByte, AdjustmentValues[newIndex]);
      } else if (CurrentAdjustmentUL && (AdjustmentType == ADJ_TYPE_SCORE_WITH_DEFAULT || AdjustmentType == ADJ_TYPE_SCORE_NO_DEFAULT)) {
        unsigned long curVal = *CurrentAdjustmentUL;
        if (RPU_GetUpDownSwitchState()) curVal += 25000;
        else if (curVal>=25000) curVal -= 25000;
        if (curVal > 2000000) curVal = 0;
        if (AdjustmentType == ADJ_TYPE_SCORE_NO_DEFAULT && curVal == 0) curVal = 25000;
        *CurrentAdjustmentUL = curVal;
        if (CurrentAdjustmentStorageByte) RPU_WriteULToEEProm(CurrentAdjustmentStorageByte, curVal);
      }

    }

    // Show current value
    if (CurrentAdjustmentByte != NULL) {
      RPU_SetDisplay(0, (unsigned long)(*CurrentAdjustmentByte), true);
    } else if (CurrentAdjustmentUL != NULL) {
      RPU_SetDisplay(0, (*CurrentAdjustmentUL), true);
    }

  }

  if (returnState == MACHINE_STATE_ATTRACT) {
    // If any variables have been set to non-override (99), return
    // them to dip switch settings
    // Balls Per Game, Player Loses On Ties, Novelty Scoring, Award Score
    //    DecodeDIPSwitchParameters();
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);
    ReadStoredParameters();
  }

  return returnState;
}




////////////////////////////////////////////////////////////////////////////
//
//  Audio Output functions
//
////////////////////////////////////////////////////////////////////////////
unsigned int ActiveBaseSong = 0;
boolean BaseSongPaused = false;

boolean IsBaseBallSong(unsigned int songNum) {
  return (songNum >= SOUND_EFFECT_BACKGROUND_SONG_1 &&
          songNum <= SOUND_EFFECT_BACKGROUND_SONG_3);
}

unsigned int GetBaseBackgroundSongId() {
  byte trackNum = CurrentBallInPlay - 1;
  if (BallsPerGame != 3) {
    trackNum = (CurrentBallInPlay > 1) ? ((CurrentBallInPlay == 5) ? 2 : 1) : 0;
  }
  return (SOUND_EFFECT_BACKGROUND_SONG_1 + trackNum) + ((unsigned int)SoundTrackNum - 1) * 100;
}

void PlayBackgroundSong(unsigned int songNum) {

  if (MusicVolume==0) return;

  unsigned int mappedSong = songNum + ((unsigned int)SoundTrackNum - 1) * 100;

  if (DEBUG_MESSAGES) {
    char buf[128];
    sprintf(buf, "Music = %d\n", mappedSong);
    Serial.write(buf);
  }

  if (IsBaseBallSong(songNum)) {
    ActiveBaseSong = mappedSong;
    BaseSongPaused = false;
    Audio.PlayBackgroundSong(mappedSong);
  } else if (ActiveBaseSong != 0 && !BaseSongPaused) {
    BaseSongPaused = true;
    Audio.PauseBackgroundSong(mappedSong);
  } else {
    Audio.PlayBackgroundSong(mappedSong);
  }
}

void RestoreBackgroundSong() {
  if (IsAnyMultiballRunning()) {
    return;
  } else if (SpinnerFrenzyEndTime) {
    PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_SPINNER_FRENZY);
  } else if (DropTargetFrenzyEndTime) {
    PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_DROP_FRENZY);
  } else if (StormMultiballReady[CurrentPlayer]) {
    PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_STORM_READY);
  } else {
    unsigned int baseSong = GetBaseBackgroundSongId();
    if (ActiveBaseSong == baseSong && MusicVolume > 0) {
      if (BaseSongPaused) {
        BaseSongPaused = false;
        Audio.ResumeBackgroundSong(baseSong);
        Audio.SetMusicVolume(MusicVolume);
      }
      return;
    } else {
      byte trackNum = CurrentBallInPlay - 1;
      if (BallsPerGame != 3) {
        trackNum = (CurrentBallInPlay > 1) ? ((CurrentBallInPlay == 5) ? 2 : 1) : 0;
      }
      PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_SONG_1 + trackNum);
    }
  }
}



unsigned long NextSoundEffectTime = 0;

void PlaySoundEffect(unsigned int soundEffectNum) {

  if (MachineState==MACHINE_STATE_INIT_GAMEPLAY) return;
  Audio.PlaySound(soundEffectNum, AUDIO_PLAY_TYPE_WAV_TRIGGER);

}

struct PendingCallout {
  unsigned int soundNum;
  byte priority;
};

PendingCallout CalloutQueue[CALLOUT_QUEUE_SIZE];
byte CalloutQueueHead = 0;
byte CalloutQueueCount = 0;
unsigned long NextCalloutAllowedTime = 0;

unsigned long GetCalloutDurationMs(unsigned int soundEffectNum) {
  switch (soundEffectNum) {
    case SOUND_EFFECT_VP_COMBO_1:
    case SOUND_EFFECT_VP_COMBO_2:
    case SOUND_EFFECT_VP_COMBO_3:
    case SOUND_EFFECT_VP_COMBO_4:
    case SOUND_EFFECT_VP_COMBO_5:
    case SOUND_EFFECT_VP_COMBO_6:
    case SOUND_EFFECT_VP_COMBO_7:
    case SOUND_EFFECT_VP_COMBO_8:
      return 1200;
    case SOUND_EFFECT_VP_LOOP_MULTIBALL_START:
    case SOUND_EFFECT_VP_SPINNER_MULTIBALL_START:
    case SOUND_EFFECT_VP_STORM_MULTIBALL_START:
    case SOUND_EFFECT_VP_WIZARD_MODE_START:
      return 2600;
    case SOUND_EFFECT_VP_DROP_TARGET_FRENZY_READY:
    case SOUND_EFFECT_VP_SPINNER_FRENZY_READY:
    case SOUND_EFFECT_VP_LOOP_MULTIBALL_READY:
    case SOUND_EFFECT_VP_SPINNER_MULTIBALL_READY:
    case SOUND_EFFECT_VP_STORM_MULTIBALL_READY:
      return 1500;
    case SOUND_EFFECT_VP_WIZARD_MODE_READY:
    case SOUND_EFFECT_VP_WIZARD_MODE_SERVE:
    case SOUND_EFFECT_VP_DROP_TARGET_JACKPOT:
      return 2600;
    default:
      return CALLOUT_MIN_GAP_MS;
  }
}

void ClearCalloutQueue() {
  CalloutQueueHead = 0;
  CalloutQueueCount = 0;
  NextCalloutAllowedTime = 0;
}


boolean IsJackpotCallout(unsigned int soundEffectNum) {
  return soundEffectNum == SOUND_EFFECT_VP_JACKPOT ||
  soundEffectNum == SOUND_EFFECT_VP_DOUBLE_JACKPOT ||
  soundEffectNum == SOUND_EFFECT_VP_SUPER_JACKPOT ||
  soundEffectNum == SOUND_EFFECT_VP_MEGA_JACKPOT ||
  soundEffectNum == SOUND_EFFECT_VP_DROP_TARGET_JACKPOT;
}

void QueueNotification(unsigned int soundEffectNum, byte priority) {
  if (CalloutsVolume==0) return;
  if (SoundSelector<3 || SoundSelector==4 || SoundSelector==7 || SoundSelector==9) return;
  LastFeatureReminderTime = CurrentTime;

  if (IsJackpotCallout(soundEffectNum)) {
    unsigned long earliest = CurrentTime + JACKPOT_CALLOUT_DELAY_MS;
    if (NextCalloutAllowedTime < earliest) {
      NextCalloutAllowedTime = earliest;
    }
  }

  if (CalloutQueueCount == 0 && CurrentTime >= NextCalloutAllowedTime) {
    Audio.QueuePrioritizedNotification(soundEffectNum, 0, priority, CurrentTime);
    NextCalloutAllowedTime = CurrentTime + GetCalloutDurationMs(soundEffectNum);
    return;
  }

  if (CalloutQueueCount >= CALLOUT_QUEUE_SIZE) return;
  byte tail = (CalloutQueueHead + CalloutQueueCount) % CALLOUT_QUEUE_SIZE;
  CalloutQueue[tail].soundNum = soundEffectNum;
  CalloutQueue[tail].priority = priority;
  CalloutQueueCount += 1;
}


void UpdateCalloutQueue() {
  if (CalloutQueueCount == 0 || CurrentTime < NextCalloutAllowedTime) return;

  PendingCallout next = CalloutQueue[CalloutQueueHead];
  CalloutQueueHead = (CalloutQueueHead + 1) % CALLOUT_QUEUE_SIZE;
  CalloutQueueCount -= 1;

  Audio.QueuePrioritizedNotification(next.soundNum, 0, next.priority, CurrentTime);
  NextCalloutAllowedTime = CurrentTime + GetCalloutDurationMs(next.soundNum);
}


void AlertPlayerUp(byte playerNum) {
//  (void)playerNum;
//  QueueNotification(SOUND_EFFECT_VP_PLAYER, 1);
  QueueNotification(SOUND_EFFECT_VP_PLAYER_ONE_UP + playerNum, 1);
//  QueueNotification(SOUND_EFFECT_VP_LAUNCH_WHEN_READY, 1); 
}





////////////////////////////////////////////////////////////////////////////
//
//  Diagnostics Mode
//
////////////////////////////////////////////////////////////////////////////

int RunDiagnosticsMode(int curState, boolean curStateChanged) {

  int returnState = curState;

  if (curStateChanged) {

//    RPU_EnableSolenoidStack();
//    RPU_SetDisableFlippers(false);
        
  }

  return returnState;
}



////////////////////////////////////////////////////////////////////////////
//
//  Attract Mode
//
////////////////////////////////////////////////////////////////////////////

unsigned long AttractLastLadderTime = 0;
byte AttractLastLadderBonus = 0;
unsigned long AttractDisplayRampStart = 0;
byte AttractLastHeadMode = 255;
byte AttractLastPlayfieldMode = 255;
byte InAttractMode = false;
byte CurrentAttractAnimationStep = 255;

unsigned long Saucer1Down = 0;
unsigned long Saucer2Down = 0;
unsigned long ThorPlayTime = 0;


int RunAttractMode(int curState, boolean curStateChanged) {

  int returnState = curState;

  if (curStateChanged) {
    //PlaySoundEffect(SOUND_EFFECT_STOP_BACKGROUND);
    RPU_DisableSolenoidStack();
    RPU_TurnOffAllLamps();
    RPU_SetDisableFlippers(true);
    if (DEBUG_MESSAGES) {
      Serial.write("Entering Attract Mode\n\r");
    }
    AttractLastHeadMode = 0;
    AttractLastPlayfieldMode = 0;
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);

    MachineLocks = 0;
    ThorPlayTime = CurrentTime + 30000;
    STORM23_SetPlayfieldDisplay(99, true, true, true);
    ShowPlayerScores(0xFF, false, false);
  }

  if (CurrentTime>ThorPlayTime) {
    ThorPlayTime = CurrentTime + 360000;
    PlaySoundEffect(SOUND_EFFECT_MACHINE_START);
  }

  
  if (RPU_ReadSingleSwitchState(SW_SAUCER_1)) {
    if (Saucer1Down && CurrentTime>(Saucer1Down+250)) {
      if (Saucer1EjectTime==0 || CurrentTime > (Saucer1EjectTime+2500)) {
        if (DEBUG_MESSAGES) {
          Serial.write("kicking saucker 1 a\n");
        }
        RPU_PushToSolenoidStack(SOL_SAUCER_1, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
        Saucer1EjectTime = CurrentTime;
      }
    } else {
      if (Saucer1Down==0) Saucer1Down = CurrentTime;
    }
  } else {
    Saucer1Down = 0;
  }

  if (RPU_ReadSingleSwitchState(SW_SAUCER_2)) {
    if (Saucer2Down && CurrentTime>(Saucer2Down+250)) {
      if (Saucer2EjectTime==0 || CurrentTime > (Saucer2EjectTime+2500)) {
        if (DEBUG_MESSAGES) {
          Serial.write("kicking saucker 2 a\n");
        }
        RPU_PushToSolenoidStack(SOL_SAUCER_2, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
        Saucer2EjectTime = CurrentTime;
      }
    } else {
      if (Saucer2Down==0) Saucer2Down = CurrentTime;
    }
  } else {
    Saucer2Down = 0;
  }

  MoveBallFromOutholeToRamp();
 
  // Alternate displays between high score and blank
  if (CurrentTime < 16000) {
    if (AttractLastHeadMode != 1) {
      ShowPlayerScores(0xFF, false, false);
      STORM23_SetDisplayCredits(Credits, !FreePlayMode);
      STORM23_SetDisplayBallInPlay(0, true);
      STORM23_SetPlayfieldDisplay(99, true, true, true);
    }
  } else if ((CurrentTime / 8000) % 2 == 0) {

    boolean playfieldDisplayPhase = ((CurrentTime/250)%2) ? true : false;
    STORM23_SetPlayfieldDisplay(99, playfieldDisplayPhase, true, playfieldDisplayPhase);

    if (AttractLastHeadMode != 2) {
      RPU_SetLampState(LAMP_HEAD_HIGH_SCORE, 1, 0, 250);
      RPU_SetLampState(LAMP_HEAD_GAME_OVER, 0);
      LastTimeScoreChanged = CurrentTime;
    }
    AttractLastHeadMode = 2;
    ShowPlayerScores(0xFF, false, false, HighScore);
  } else {
    if (AttractLastHeadMode != 3) {
      if (CurrentTime < 32000) {
        for (int count = 0; count < 4; count++) {
          CurrentScores[count] = 0;
        }
        CurrentNumPlayers = 0;
      }
      RPU_SetLampState(LAMP_HEAD_HIGH_SCORE, 0);
      RPU_SetLampState(LAMP_HEAD_GAME_OVER, 1);
      LastTimeScoreChanged = CurrentTime;
    }
    ShowPlayerScores(0xFF, false, false);

    AttractLastHeadMode = 3;
  }

  byte attractPlayfieldPhase = ((CurrentTime / 5000) % 5);

  if (attractPlayfieldPhase != AttractLastPlayfieldMode) {
    RPU_TurnOffAllLamps();
    AttractLastPlayfieldMode = attractPlayfieldPhase;
    if (attractPlayfieldPhase == 2) GameMode = GAME_MODE_SKILL_SHOT;
    else GameMode = GAME_MODE_UNSTRUCTURED_PLAY;
    AttractLastLadderBonus = 1;
    AttractLastLadderTime = CurrentTime;
  }

  byte animStep = ((CurrentTime/30)%LAMP_ANIMATION_STEPS);
  if (animStep!=CurrentAttractAnimationStep) {
    CurrentAttractAnimationStep = animStep;
    ShowLampAnimationSingleStep(attractPlayfieldPhase, animStep);
  }

  byte switchHit;
  while ((switchHit = RPU_PullFirstFromSwitchStack()) != SWITCH_STACK_EMPTY ) {
    if (switchHit == SW_CREDIT_RESET) {
      if (AddPlayer(true)) returnState = MACHINE_STATE_INIT_GAMEPLAY;
    }
    if (switchHit == SW_COIN_1 || switchHit == SW_COIN_2 || switchHit == SW_COIN_3) {
      AddCoinToAudit(SwitchToChuteNum(switchHit));
      AddCoin(SwitchToChuteNum(switchHit));
    }
    if (switchHit == SW_SELF_TEST_SWITCH && (CurrentTime - GetLastSelfTestChangedTime()) > 250) {
      returnState = MACHINE_STATE_TEST_LAMPS;
      SetLastSelfTestChangedTime(CurrentTime);
    }
  }

  return returnState;
}





////////////////////////////////////////////////////////////////////////////
//
//  Game Play functions
//
////////////////////////////////////////////////////////////////////////////
byte CountBits(unsigned short intToBeCounted) {
  byte numBits = 0;

  for (byte count = 0; count < 16; count++) {
    numBits += (intToBeCounted & 0x01);
    intToBeCounted = intToBeCounted >> 1;
  }

  return numBits;
}

void ResetMultiballFlags() {
  LoopMultiballRunning = false;
  LoopMultiballJackpotReady = false;
  LoopMultiballDoubleJackpotReady = false;
  SpinnerMultiballRunning = false;
  SpinnerMultiballJackpotReady = false;
  SpinnerMultiballDoubleJackpotReady = false;
  SpinnerMultiballJackpotValue = 0;
  SpinnerMultiballJackpotMultiplier = 1;
  SpinnerMultiballDisplayTime = 0;
  StormMultiballRunning = false;
  StormMultiballMegaJackpotReady = false;
  JailBreakMultiballRunning = false;
  JailBreakJackpotReady = false;
  WizardModeRunning = false;
}



void SetGameMode(byte newGameMode) {
  GameMode = newGameMode;
  GameModeStartTime = 0;
  GameModeEndTime = 0;
}


byte LastBallsInTrough = 0;
byte LastSteadyBallsInTrough = 0;
unsigned long LastTroughSteadyTime = 0;

byte CountBallsInTrough() {
  // RPU_ReadSingleSwitchState(SW_OUTHOLE) + 
  
  byte numBalls = RPU_ReadSingleSwitchState(SW_TROUGH_1) + 
                  RPU_ReadSingleSwitchState(SW_TROUGH_2) +
                  RPU_ReadSingleSwitchState(SW_TROUGH_3);

  if (numBalls==LastBallsInTrough) {
    if (LastTroughSteadyTime) {
      if (CurrentTime>(LastTroughSteadyTime+250)) {
        LastSteadyBallsInTrough = numBalls;
        return numBalls;
      }
    } else {
      LastTroughSteadyTime = CurrentTime;
    }
  } else {
    LastTroughSteadyTime = 0;
  }
  
  LastBallsInTrough = numBalls;

  return LastSteadyBallsInTrough;
}



void AddToBonus(byte bonus) {
  Bonus[CurrentPlayer] += bonus;
  if (Bonus[CurrentPlayer]>MAX_DISPLAY_BONUS) {
    Bonus[CurrentPlayer] = MAX_DISPLAY_BONUS;
  } else {
    ShowBonusInDisplay();
  }
  BonusChangedTime = CurrentTime;
}



void IncreaseBonusX() {
  if (BonusX[CurrentPlayer] < 5) {
    BonusX[CurrentPlayer] += 1;
    BonusXAnimationStart = CurrentTime;
    PlaySoundEffect(SOUND_EFFECT_BONUS_X_INCREASED);
  }
}

unsigned long GameStartNotificationTime = 0;
boolean WaitForBallToReachOuthole = false;
unsigned long UpperBallEjectTime = 0;


int InitGamePlay(boolean curStateChanged) {

  if (curStateChanged) {
    RPU_DisableSolenoidStack();
    RPU_TurnOffAllLamps();
    RPU_SetDisableFlippers(true);
    STORM23_SetPlayfieldDisplay(0, false, false, false);
    GameStartNotificationTime = CurrentTime;
    STORM23_SetDisplayBallInPlay(1);

    // Reset displays & game state variables
    for (int count = 0; count < 4; count++) {
      // Initialize game-specific variables
      ExtraBallFeatureAwarded[count] = false;
      ExtraBallLit[count] = false;
      ExtraBallBank[count] = 0;
      Bonus[count] = 0;
      BonusX[count] = 1;
      PlayerLockStatus[count] = 0;
      CombosAchieved[count] = 0;
      RPU_SetDisplayBlank(count, 0x00);
      CurrentScores[count] = 0;
      DropTargetMode[count] = 0;
      DropTargetStage[count] = 0;
      DropTargetRoaming[count] = true;
      DropTargetBanksCleared[count] = 0;
      DropTargetDirection[count] = 1;
      AlternationMode[count] = 0;
      ReturnLaneStatus[count] = 0;
      StandupHits[count] = 0;
      StandupLevel[count] = 0;
      LoopMulitballGoal[count] = 3;
      SpinnerMaxGoal[count] = SpinsUntilMultiball;
      HoldoverAwards[count] = 0;
      BonusXIncreaseAvailable[count] = 0;
      StormMultiballReady[count] = false;
      WizardModeReady[count] = false;
      FeaturesCompleted[count] = 0;
      DropSequencesCompleted[count] = 0;
      BonusTimeEarned[count] = false;
      BonusTimePlayed[count] = false;
    }
    ShowPlayerScores(0xFF, false, false);

  }

  if (RPU_ReadSingleSwitchState(SW_SAUCER_1)) {
    if (Saucer1EjectTime==0 || CurrentTime > (Saucer1EjectTime+2500)) {
      if (DEBUG_MESSAGES) {
        Serial.write("kicking saucker 1 b\n");
      }
      RPU_PushToSolenoidStack(SOL_SAUCER_1, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
      Saucer1EjectTime = CurrentTime;
    }
  }

  if (RPU_ReadSingleSwitchState(SW_SAUCER_2)) {
    if (Saucer2EjectTime==0 || CurrentTime > (Saucer2EjectTime+2500)) {
      if (DEBUG_MESSAGES) {
        Serial.write("kicking saucker 2 b\n");
      }
      RPU_PushToSolenoidStack(SOL_SAUCER_2, SAUCER_KICKOUT_TIME + SaucerEjectStrength*3, true);
      Saucer2EjectTime = CurrentTime;
    }
  }

  NumberOfBallsInPlay = 0;
  UpdateLockStatus();
  STORM23_SetDisplayBallInPlay(1, (CurrentTime/250)%2);

  // Should always be zero
  NumberOfBallsLocked = CountBits(MachineLocks & LOCKS_ENGAGED_MASK);

  if (NumberOfBallsLocked) {
    // We need to come back to this function because something is wrong
    return MACHINE_STATE_INIT_GAMEPLAY;
  }

  if (CountBallsInTrough()<TotalBallsLoaded) {

    MoveBallFromOutholeToRamp();

    if (CurrentTime>(GameStartNotificationTime+5000)) {
      if (DEBUG_MESSAGES) {
        char buf[128];
        sprintf(buf, "(ball missing) %d balls in trough (%d locked, %d in play)\n", CountBallsInTrough(), NumberOfBallsLocked, NumberOfBallsInPlay);
        Serial.write(buf);
      }
      GameStartNotificationTime = CurrentTime;
      QueueNotification(SOUND_EFFECT_VP_BALL_MISSING, 10);
    }

    return MACHINE_STATE_INIT_GAMEPLAY;
  }

  if (DEBUG_MESSAGES) {
    char buf[128];
    sprintf(buf, "Continuing with %d balls in trough (%d locked, %d in play)\n", CountBallsInTrough(), NumberOfBallsLocked, NumberOfBallsInPlay);
    Serial.write(buf);
  }

  if (PendingPlayerCallouts) {
    for (byte count = 0; count < 4; count++) {
      if (PendingPlayerCallouts & (1 << count)) {
        QueueNotification(SOUND_EFFECT_VP_ADD_PLAYER_1 + count, 10);
      }
    }
    PendingPlayerCallouts = 0;
  }

  RPU_EnableSolenoidStack();
  RPU_SetCoinLockout((Credits >= MaximumCredits) ? true : false);

  SamePlayerShootsAgain = false;
  BonusTimeActive = false;
  BonusTimeExpired = false;
  BonusTimeEndTime = 0;
  BonusTimeValkyrieActive = false;
  CurrentBallInPlay = 1;
  if (CurrentNumPlayers == 0) CurrentNumPlayers = 1;
  CurrentPlayer = 0;

  return MACHINE_STATE_INIT_NEW_BALL;
}




// Duration and resolution of the downward "tape-stop" pitch shift on drain
#define BALL_DRAIN_PITCH_DROP_MS      900      // Total length of the pitch drop in milliseconds
#define BALL_DRAIN_PITCH_STEP_MS      45       // Interval between serial offset updates (~20 steps total)
#define BALL_DRAIN_PITCH_MIN_OFFSET   (-16384) // Target WAV Trigger offset (-32767 = 1 octave down)

boolean BallDrainPitchDropActive = false;      // True while ramping music pitch down before bonus countdown
unsigned long BallDrainPitchDropStart = 0;     // Timestamp (ms) when the pitch drop began
unsigned long BallDrainPitchLastStep = 0;      // Timestamp (ms) of the most recent offset update

#define VALKYRIE_WARP_MS           2000
#define VALKYRIE_WARP_STEP_MS      45
#define VALKYRIE_WARP_MIN_OFFSET   (-12000)
#define VALKYRIE_WARP_EXIT_PEAK    4500
boolean ValkyrieWarpActive = false;
boolean ValkyrieWarpExitMode = false;
unsigned long ValkyrieWarpStart = 0;
unsigned long ValkyrieWarpLastStep = 0;





int InitNewBall(bool curStateChanged) {

  // If we're coming into this mode for the first time
  // then we have to do everything to set up the new ball
  if (curStateChanged) {
    ActiveBaseSong = 0;
    BaseSongPaused = false;
    if (PreserveCalloutAcrossNewBall) {
      PreserveCalloutAcrossNewBall = false;
    } else {
      ClearCalloutQueue();
    }
    RPU_TurnOffAllLamps();
    BallFirstSwitchHitTime = 0;

    BallDrainPitchDropActive = false; // Ensure pitch drop is cleared at the start of every ball
    ValkyrieWarpActive = false;
    ValkyrieWarpExitMode = false;
    Audio.SetSampleRateOffset(0);

    RPU_SetDisableFlippers(false);
    RPU_EnableSolenoidStack();
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);
    if (CurrentNumPlayers > 1 && (CurrentBallInPlay != 1 || CurrentPlayer != 0) && !SamePlayerShootsAgain) AlertPlayerUp(CurrentPlayer);
    SamePlayerShootsAgain = false;

    STORM23_SetDisplayBallInPlay(CurrentBallInPlay);
    RPU_SetLampState(LAMP_HEAD_TILT, 0);

    if (BallSaveNumSeconds > 0) {
      RPU_SetLampState(LAMP_SHOOT_AGAIN, 1, 0, 500);
    }

    BallTimeInTrough = 0;
    NumTiltWarnings = 0;
    LastTiltWarningTime = 0;

    // Initialize game-specific start-of-ball lights & variables
    GameModeStartTime = 0;
    GameModeEndTime = 0;
    GameMode = GAME_MODE_SKILL_SHOT;

    for (byte count=0; count<3; count++) {
      DropTargetResetTime[count] = 0;
      DropTargetHurryTime[count] = 0;
      DropTargetHurryLamp[count] = false;
    }
    DropTargetFrenzyEndTime = 0;
    SpinnerFrenzyEndTime = 0;
    LoopMultiballCounter = 0;
    LoopMultiballCountChangedTime = 0;

    ExtraBallCollected = false;
    ExtraBallLit[CurrentPlayer] = false;
    ExtraBallBank[CurrentPlayer] = 0;
    SpecialCollected = false;

    PlayfieldMultiplier = 1;
    PlayfieldMultiplierExpiration = 0;
    ScoreAdditionAnimation = 0;
    ScoreAdditionAnimationStartTime = 0;
    BonusXAnimationStart = 0;
    LoopSpinnerAlternation = 0;
    LoopSpinnerLastAlternationTime = 0;
    SpinnerLitEndTime = 0;


    BonusChangedTime = 0;
    if (Bonus[CurrentPlayer] == 0) Bonus[CurrentPlayer] = 1;
    if (!(HoldoverAwards[CurrentPlayer]&HOLDOVER_BONUS_X)) BonusX[CurrentPlayer] = 1;
    ReturnLaneStatus[CurrentPlayer] = 0;           // Clears the 4 return/inlane rollovers
    BonusXIncreaseAvailable[CurrentPlayer] = 0;    // Clears any uncollected Bonus X on the loop
    ShowBonusInDisplay();


    Saucer1ScheduledEject = 0;
    Saucer2ScheduledEject = 0;

    BallSaveEndTime = 0;
    IdleMode = IDLE_MODE_NONE;
    BallSearchCyclesCompleted = 0;
    LastFeatureReminderTime = CurrentTime;
    NextFeatureReminderIndex = 0;
    for (byte count = 0; count < 8; count++) {
      FeatureReminderCounts[count] = 0;
    }

    LastLeftInlane = 0;
    LastRightInlane = 0;
    SkillShotTarget = 2;

    BonusLastSetTime = 0;
    TimerLastSetTime = 0;
    SpinsLastSetTime = 0;
    LastBonusValueShown = 0;
    LastTimerValueShown = 0;
    LastSpinsValueShown = 0;

    for (byte count = 0; count < NUM_BALL_SEARCH_SOLENOIDS; count++) {
      BallSearchSolenoidFireTime[count] = 0;
    }

    for (byte count=0; count<9; count++) {
      StandupFlashEndTime[count] = 0;
    }

    DropTargetRoamLastSwitch = 0;
    if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_FRENZY) {
      DropTargetMode[CurrentPlayer] += 1;
      DropTargetStage[CurrentPlayer] = 0;
      DropTargetRoaming[CurrentPlayer] = true;
      DropTargetBanksCleared[CurrentPlayer] = 0;
    } else if (DropTargetBanksCleared[CurrentPlayer] == 0) {
      DropTargetStage[CurrentPlayer] = 0;
      DropTargetRoaming[CurrentPlayer] = true;
    }

    // Reset Drop Targets
    DropTargets1.ResetDropTargets(CurrentTime + 100, true);
    DropTargets2.ResetDropTargets(CurrentTime + 250, true);
    DropTargets3.ResetDropTargets(CurrentTime + 400, true);

    RPU_PushToTimedSolenoidStack(SOL_BALL_SERVE, BALL_SERVE_SOLENOID_TIME, CurrentTime + 600);
    NumberOfBallsInPlay = 1;


    ResetMultiballFlags();


    FrenzyDropLastHit = 0;
    FrenzySpinnerAnimStart = 0;
    FrenzySpinnerAnimEnd = 0;
    LastTurnaroundHit = 0;
    LastSaucer1Hit = 0;
    LastSaucer2Hit = 0;

    // See if any locks have been stolen and move them from locked to availble
    UpdatePlayerLocks();
//    byte rallyNum = CurrentBallInPlay - 1;
//    if (BallsPerGame>3) rallyNum = (CurrentBallInPlay>1) ? ((CurrentBallInPlay==5)?2:1) : 0;
    if (BonusTimeActive) {
      BonusTimeEndTime = 0;
      BonusTimeExpired = false;
      BonusTimeSavedScore = CurrentScores[CurrentPlayer];
      BonusTimeValkyrieActive = true;
      BonusTimeValkyriePos = 0;
      BonusTimeValkyrieDir = 1;
      BonusTimeValkyrieTarget = 0;
      BonusTimeValkyrieHits = 0;
      BonusTimeValkyrieLastStep = 0;
      BonusTimeValkyrieNextDirFlip = 0;
      BonusTimeValkyrieLastHit = 0;
      PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_AFTER_MULTI);
    } else {
      PlayBackgroundSong(SOUND_EFFECT_RALLY_SONG_1);
    }
  }

  if (CountBallsInTrough()<(TotalBallsLoaded-NumberOfBallsLocked)) {
    return MACHINE_STATE_NORMAL_GAMEPLAY;
  }

  LastTimeThroughLoop = CurrentTime;

  return MACHINE_STATE_INIT_NEW_BALL;
}



void AnnounceStatus() {
  if (TicksCountedTowardsStatus > 15000) {
    if (IdleMode != IDLE_MODE_BALL_SEARCH) {
      if (BallSearchCyclesCompleted >= 5) return;
      BallSearchSolenoidToTry = 0;
      BallSearchNextSolenoidTime = CurrentTime;
      IdleMode = IDLE_MODE_BALL_SEARCH;
    }
    if (CurrentTime >= BallSearchNextSolenoidTime) {
      BallSearchSolenoidFireTime[BallSearchSolenoidToTry] = CurrentTime;
      RPU_PushToSolenoidStack(BallSearchSols[BallSearchSolenoidToTry], 10, true);
      BallSearchSolenoidToTry += 1;
      if (BallSearchSolenoidToTry >= NUM_BALL_SEARCH_SOLENOIDS) {
        BallSearchSolenoidToTry = 0;
        BallSearchCyclesCompleted += 1;
        if (BallSearchCyclesCompleted >= 5) {
          IdleMode = IDLE_MODE_NONE;
          return;
        }
      }
      BallSearchNextSolenoidTime = CurrentTime + 600;
    }
  }
}




boolean AddABall(boolean ballLocked = false, boolean ballSave = true) {
  // Balls that are in play *or* locked are already accounted for
  if ((NumberOfBallsInPlay + NumberOfBallsLocked) >= TotalBallsLoaded) return false;

  // Nothing to serve unless there's a ball in the trough. Check before touching
  // the counters so a failed add can't leave them off by one.
  if (CountBallsInTrough()==0) return false;

  if (ballLocked) {
    NumberOfBallsLocked += 1;
  } else {
    NumberOfBallsInPlay += 1;
  }

  RPU_PushToTimedSolenoidStack(SOL_BALL_SERVE, BALL_SERVE_SOLENOID_TIME, CurrentTime + 100);

  if (ballSave) {
    if (BallSaveEndTime) BallSaveEndTime += 10000;
    else BallSaveEndTime = CurrentTime + 20000;
  }

  return true;
}


void UpdateDropTargets() {
  DropTargets1.Update(CurrentTime);
  DropTargets2.Update(CurrentTime);
  DropTargets3.Update(CurrentTime);

  if (GameMode != GAME_MODE_SKILL_SHOT &&
      DropTargetMode[CurrentPlayer] != DROP_TARGETS_FRENZY &&
      DropTargetRoaming[CurrentPlayer]) {
    if (DropTargetRoamLastSwitch == 0) {
      DropTargetRoamLastSwitch = CurrentTime;
    } else if ((CurrentTime - DropTargetRoamLastSwitch) >= DROP_TARGET_ROAM_INTERVAL_MS) {
      DropTargetRoamLastSwitch = CurrentTime;
      byte step = 1 + (CurrentTime % 2);
      DropTargetStage[CurrentPlayer] = (DropTargetStage[CurrentPlayer] + step) % 3;
    }
  }

  if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_FRENZY) {
    if (DropTargetFrenzyEndTime && NumberOfBallsInPlay > 1) {
      DropTargetFrenzyEndTime += (CurrentTime - LastTimeThroughLoop);
    }

    if (DropTargetFrenzyEndTime && CurrentTime > DropTargetFrenzyEndTime && NumberOfBallsInPlay <= 1) {
      QueueNotification(SOUND_EFFECT_VP_END_DROP_TARGET_FRENZY, 5);
      DropTargetFrenzyEndTime = 0;
      DropTargetMode[CurrentPlayer] += 1;
      DropTargetStage[CurrentPlayer] = 0;
      DropTargetRoaming[CurrentPlayer] = true;
      DropTargetBanksCleared[CurrentPlayer] = 0;
      DropTargetRoamLastSwitch = CurrentTime;

      RestoreBackgroundSong();

      if (DropTargets3.GetStatus(false)) DropTargets3.ResetDropTargets(CurrentTime + 250, true);
      if (DropTargets2.GetStatus(false)) DropTargets2.ResetDropTargets(CurrentTime + 500, true);
      if (DropTargets1.GetStatus(false)) DropTargets1.ResetDropTargets(CurrentTime + 750, true);
      DropTargetResetTime[0] = 0;
      DropTargetResetTime[1] = 0;
      DropTargetResetTime[2] = 0;
    }
  }


  // Hurry up for drops
  for (byte count=0; count<3; count++) {
    if (DropTargetResetTime[count]) {
      if (CurrentTime>(DropTargetResetTime[count])) {
        DropTargetResetTime[count] = 0;
        if (count==0) DropTargets1.ResetDropTargets(CurrentTime);
        if (count==1) DropTargets2.ResetDropTargets(CurrentTime);
        if (count==2) DropTargets3.ResetDropTargets(CurrentTime);
      } else {
        // Figure out if hurry lamp should be on (and if sound should play)
        if (CurrentTime>DropTargetHurryTime[count]) {
          unsigned long timeUntilNext = (DropTargetResetTime[count] - CurrentTime)/32;
          if (timeUntilNext<50) timeUntilNext = 50;
          DropTargetHurryTime[count] = CurrentTime + timeUntilNext;
          DropTargetHurryLamp[count] ^= 1;
        }
      }
    }
  }


}


byte GameModeStage;
boolean DisplaysNeedRefreshing = false;
unsigned long LastTimePromptPlayed = 0;
unsigned short CurrentBattleLetterPosition = 0xFF;

#define NUM_GI_FLASH_SEQUENCE_ENTRIES 10
byte GIFlashIndex = 0;
unsigned long GIFlashTimer = 0;
unsigned int GIFlashChangeState[NUM_GI_FLASH_SEQUENCE_ENTRIES] = {1000, 1250, 2000, 2250, 3000, 3300, 3500, 3900, 5000, 6500};
boolean StormAddABallServed = false;



void ResetFeatureReminderTimer() {
  LastFeatureReminderTime = CurrentTime;
}

void QueueFeatureReadyCallout(unsigned int soundId, byte priority) {
  QueueNotification(soundId, priority);
  ResetFeatureReminderTimer();
}

void QueueLockFeatureAvailableCallout(byte lockIndex) {
  if (lockIndex == 0 && !(FeaturesCompleted[CurrentPlayer] & FEATURE_LOOP_MULTIBALL)) {
    QueueFeatureReadyCallout(SOUND_EFFECT_VP_LOOP_MULTIBALL_READY, 8);
  } else if (lockIndex == 1 && !(FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_MULTIBALL)) {
    QueueFeatureReadyCallout(SOUND_EFFECT_VP_SPINNER_MULTIBALL_READY, 8);
  }
}

unsigned int GetNextAvailableFeatureCallout() {
  const byte numSlots = 8;
  byte spinnerAlternationsNeeded = 6 + AlternationMode[CurrentPlayer] * 2;
  boolean lockFeatureBlocked =
      StormMultiballReady[CurrentPlayer] ||
      WizardModeReady[CurrentPlayer] ||
      WaitingForFifthFeatureToEnd();

  for (byte offset = 0; offset < numSlots; offset++) {
    byte slot = (NextFeatureReminderIndex + offset) % numSlots;
    if (FeatureReminderCounts[slot] >= MAX_FEATURE_REMINDERS_PER_BALL) continue;
    unsigned int soundId = 0;

    if (slot == 0 &&
        !lockFeatureBlocked &&
        (PlayerLockStatus[CurrentPlayer] & LOCK_1_ENGAGED) &&
        (MachineLocks & LOCK_1_ENGAGED) &&
        !(FeaturesCompleted[CurrentPlayer] & FEATURE_LOOP_MULTIBALL)) {
      soundId = SOUND_EFFECT_VP_LOOP_MULTIBALL_READY;
    } else if (slot == 1 &&
               !lockFeatureBlocked &&
               (PlayerLockStatus[CurrentPlayer] & LOCK_2_ENGAGED) &&
               (MachineLocks & LOCK_2_ENGAGED) &&
               !(FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_MULTIBALL)) {
      soundId = SOUND_EFFECT_VP_SPINNER_MULTIBALL_READY;
    } else if (slot == 2 && StormMultiballReady[CurrentPlayer]) {
      soundId = SOUND_EFFECT_VP_STORM_MULTIBALL_READY;
    } else if (slot == 3 &&
               WizardModeReady[CurrentPlayer] &&
               !StormMultiballReady[CurrentPlayer]) {
      soundId = SOUND_EFFECT_VP_WIZARD_MODE_READY;
    } else if (slot == 4 &&
               DropTargetMode[CurrentPlayer] == DROP_TARGETS_IN_ORDER &&
               !DropTargetRoaming[CurrentPlayer] &&
               DropTargetBanksCleared[CurrentPlayer] == 2 &&
               !(FeaturesCompleted[CurrentPlayer] & FEATURE_DROP_TARGET_FRENZY)) {
      soundId = SOUND_EFFECT_VP_DROP_TARGET_FRENZY_READY;
    } else if (slot == 5 &&
               SpinnerFrenzyEndTime == 0 &&
               !(FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_FRENZY) &&
               LoopSpinnerAlternation == (spinnerAlternationsNeeded - 1)) {
      soundId = SOUND_EFFECT_VP_SPINNER_FRENZY_READY;
    } else if (slot == 6 &&
               !lockFeatureBlocked &&
               (PlayerLockStatus[CurrentPlayer] & LOCK_1_AVAILABLE) &&
               !(PlayerLockStatus[CurrentPlayer] & LOCK_1_ENGAGED) &&
               !(FeaturesCompleted[CurrentPlayer] & FEATURE_STORM_MULTIBALL)) {
      soundId = SOUND_EFFECT_VP_LOCK_1_READY;
    } else if (slot == 7 &&
               !lockFeatureBlocked &&
               (PlayerLockStatus[CurrentPlayer] & LOCK_2_AVAILABLE) &&
               !(PlayerLockStatus[CurrentPlayer] & LOCK_2_ENGAGED) &&
               !(FeaturesCompleted[CurrentPlayer] & FEATURE_STORM_MULTIBALL)) {
      soundId = SOUND_EFFECT_VP_LOCK_2_READY;
    }

    if (soundId != 0) {
      FeatureReminderCounts[slot] += 1;
      NextFeatureReminderIndex = (slot + 1) % numSlots;
      return soundId;
    }
  }
  return 0;
}

unsigned int GetActiveMultiballDirectionCallout() {
  if (StormMultiballRunning) {
    if (StormMultiballMegaJackpotReady && Saucer1ScheduledEject && Saucer2ScheduledEject) {
      return SOUND_EFFECT_VP_SHOOT_LOOP_FOR_JACKPOT;
    }
    static boolean toggleDropCallout = false;
    toggleDropCallout = !toggleDropCallout;
    return toggleDropCallout ? SOUND_EFFECT_VP_SHOOT_DROP_TARGETS
                             : SOUND_EFFECT_VP_SHOOT_SAUCERS;
  }
  if (SpinnerMultiballRunning) {
    if (SpinnerMultiballJackpotReady || Saucer1ScheduledEject || Saucer2ScheduledEject) {
      return SOUND_EFFECT_VP_SHOOT_SAUCERS;
    }
    return SOUND_EFFECT_VP_SHOOT_LOOP_TO_LIGHT;
  }
  if (LoopMultiballRunning) {
    if (LoopMultiballJackpotReady) {
      return SOUND_EFFECT_VP_SHOOT_LOOP_FOR_JACKPOT;
    }
    return SOUND_EFFECT_VP_SHOOT_UPPER_TARGETS;
  }
  return 0;
}

void UpdateFeatureReadyReminders() {
  if (CalloutsVolume == 0) return;
  if (SoundSelector < 3 || SoundSelector == 4 || SoundSelector == 7 || SoundSelector == 9) return;
  if (BonusTimeActive) return;
  if (GameMode != GAME_MODE_UNSTRUCTURED_PLAY) return;
  if (BallFirstSwitchHitTime == 0 || BallTimeInTrough != 0) return;
  if (NumTiltWarnings > MaxTiltWarnings) return;
  if (CalloutQueueCount > 0 || CurrentTime < NextCalloutAllowedTime) return;

  boolean multiballRunning = IsAnyMultiballRunning();
  unsigned long intervalMs = multiballRunning ? MULTIBALL_REMINDER_MS : FEATURE_READY_REMINDER_MS;
  if ((CurrentTime - LastFeatureReminderTime) < intervalMs) return;

  unsigned int soundId = multiballRunning ? GetActiveMultiballDirectionCallout()
                                          : GetNextAvailableFeatureCallout();
  if (soundId != 0) {
    QueueNotification(soundId, 4);
    LastFeatureReminderTime = CurrentTime;
  }
}


// This function manages all timers, flags, and lights
int ManageGameMode() {

  int returnState = MACHINE_STATE_NORMAL_GAMEPLAY;
















  // If the last ball in play drained, ramp music pitch down before counting bonus
  if (BallDrainPitchDropActive) {
    unsigned long elapsed = CurrentTime - BallDrainPitchDropStart;

    if (elapsed >= BALL_DRAIN_PITCH_DROP_MS) {
      // Drop complete: silence audio and restore normal pitch for bonus/next ball
      BallDrainPitchDropActive = false;
      Audio.StopAllAudio();
      Audio.SetSampleRateOffset(0); // Reset WAV Trigger offset to 0 (normal speed/pitch)
      ClearCalloutQueue();
      return MACHINE_STATE_COUNTDOWN_BONUS;
    }

    // Throttle updates so we don't flood the WAV Trigger serial link every loop
    if ((CurrentTime - BallDrainPitchLastStep) >= BALL_DRAIN_PITCH_STEP_MS) {
      BallDrainPitchLastStep = CurrentTime;
      // Linearly interpolate from 0 down to BALL_DRAIN_PITCH_MIN_OFFSET
      long offset = ((long)elapsed * BALL_DRAIN_PITCH_MIN_OFFSET) / BALL_DRAIN_PITCH_DROP_MS;
      Audio.SetSampleRateOffset((int)offset);
    }

    // Keep loop timing accurate and hold in normal gameplay until the drop ends
    LastTimeThroughLoop = CurrentTime;
    return MACHINE_STATE_NORMAL_GAMEPLAY;
  }



  boolean specialAnimationRunning = false;
  UpdateDropTargets();


  // Freeze active frenzy and playfield multiplier timers during multiball
  if (NumberOfBallsInPlay > 1) {
    unsigned long loopDelta = CurrentTime - LastTimeThroughLoop;
    if (SpinnerFrenzyEndTime) SpinnerFrenzyEndTime += loopDelta;
    if (PlayfieldMultiplierExpiration) PlayfieldMultiplierExpiration += loopDelta;
  }

  // Update timed variables
  if (SpinnerLitEndTime && CurrentTime > SpinnerLitEndTime) SpinnerLitEndTime = 0;
  if (SpinnerFrenzyEndTime && CurrentTime > SpinnerFrenzyEndTime && NumberOfBallsInPlay <= 1) {
    SpinnerFrenzyEndTime = 0;
    FrenzySpinnerAnimStart = 0;
    FrenzySpinnerAnimEnd = 0;
    QueueNotification(SOUND_EFFECT_VP_END_SPINNER_FRENZY, 5);
    RestoreBackgroundSong();
  }

  // Figure out if we need to show a timer in the display
  if (PlayfieldMultiplierExpiration || SpinnerFrenzyEndTime || DropTargetFrenzyEndTime || BallSaveEndTime) {
    unsigned long millisecondsLeft = 0;
    if (BallSaveEndTime && BallSaveEndTime > CurrentTime) {
      millisecondsLeft = BallSaveEndTime - CurrentTime;
    } else if (SpinnerFrenzyEndTime && SpinnerFrenzyEndTime > CurrentTime) {
      if (NumberOfBallsInPlay == 1) millisecondsLeft = SpinnerFrenzyEndTime - CurrentTime;
    } else if (DropTargetFrenzyEndTime && DropTargetFrenzyEndTime > CurrentTime) {
      if (NumberOfBallsInPlay == 1) millisecondsLeft = DropTargetFrenzyEndTime - CurrentTime;
    } else if (PlayfieldMultiplierExpiration && PlayfieldMultiplierExpiration > CurrentTime) {
      if (NumberOfBallsInPlay == 1) millisecondsLeft = PlayfieldMultiplierExpiration - CurrentTime;
    }

    // Frenzy and playfield multiplier timers intentionally stack past 99 s internally
    // (unsigned long millis() avoids overflow); only the 2-digit playfield display clamps to 99 s.
    if (millisecondsLeft > 99000) millisecondsLeft = 99000;
    if (millisecondsLeft) ShowTimerInDisplay(millisecondsLeft);
  }

  if (LastLeftInlane && CurrentTime>(LastLeftInlane+COMBO_EXPIRATION_TIME)) LastLeftInlane = 0;
  if (LastRightInlane && CurrentTime>(LastRightInlane+COMBO_EXPIRATION_TIME)) LastRightInlane = 0;

  if (ReturnLaneStatus[CurrentPlayer] == 0x0F && BonusXIncreaseAvailable[CurrentPlayer] == 0 && BonusX[CurrentPlayer] < 5) {
    // They've gotten all the return lanes, so light Bonus X on the loop
    // and keep all 4 lanes lit (scoring 3,000) until the loop collects it
    BonusXIncreaseAvailable[CurrentPlayer] = 1;
    PlaySoundEffect(SOUND_EFFECT_BONUS_X_LIT);
  }


  for (byte count=0; count<9; count++) {
    if (StandupFlashEndTime[count] && CurrentTime>StandupFlashEndTime[count]) StandupFlashEndTime[count] = 0;
  }

  if (LoopMultiballCountChangedTime && CurrentTime>(LoopMultiballCountChangedTime+1500)) {
    LoopMultiballCountChangedTime = 0;
  }


  boolean saucerHoldingBall =
      (Saucer1ScheduledEject != 0) ||
      (Saucer2ScheduledEject != 0) ||
      (UpperLockSwitchState[0] && !(MachineLocks & LOCK_1_ENGAGED)) ||
      (UpperLockSwitchState[1] && !(MachineLocks & LOCK_2_ENGAGED));

  if (NumberOfBallsInPlay==1 && !saucerHoldingBall && !StormHasTwoBallsLocked()) {
    // If we drop into single ball and no saucer is holding a ball, turn off any multiballs running
    if (IsAnyMultiballRunning()) {
      boolean wasWizardMode = WizardModeRunning;
      if (LoopMultiballRunning) {
        QueueNotification(SOUND_EFFECT_VP_LOOP_MULTIBALL_OVER, 5);
      }
      if (StormMultiballRunning) {
        QueueNotification(SOUND_EFFECT_VP_STORM_MULTIBALL_OVER, 5);
        // Drop targets need to be reset at end of storm
        if (DropTargets1.GetStatus(false)) DropTargets1.ResetDropTargets(CurrentTime + 250, true);
        if (DropTargets2.GetStatus(false)) DropTargets2.ResetDropTargets(CurrentTime + 500, true);
        if (DropTargets3.GetStatus(false)) DropTargets3.ResetDropTargets(CurrentTime + 750, true);
        DropTargetResetTime[0] = 0;
        DropTargetResetTime[1] = 0;
        DropTargetResetTime[2] = 0;
      }

      if (SpinnerMultiballRunning) {
        QueueNotification(SOUND_EFFECT_VP_SPINNER_MULTIBALL_OVER, 5);
        TotalSpins[CurrentPlayer] = 0;
      }

      ResetMultiballFlags();
      PlayfieldMultiplierExpiration = 0;
      PlayfieldMultiplier = 1;
      RPU_TurnOffAllLamps();

      if (wasWizardMode) {
        SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
        ActiveBaseSong = 0;
        BaseSongPaused = false;
        Audio.SetMusicVolume(MusicVolume);
      }

      if (DEBUG_MESSAGES) Serial.write("Dropped multiballs because BIP=1\n");
      RestoreBackgroundSong();
    }
  } else if (NumberOfBallsInPlay > 1) {
    if (MultiballBallSave == 0 && !WizardModeRunning) BallSaveEndTime = 0;
  }

  if ((CurrentTime - LastSwitchHitTime) > 3000) TimersPaused = true;
  else TimersPaused = false;

  // Note: StormMultiballMegaJackpotReady is not cleared when Saucer1ScheduledEject
  // or Saucer2ScheduledEject fires; it stays set until ResetMultiballFlags() or a
  // loop collection. All readers (SW_LOOP, ShowLoopAndSpinnerLamps(), and
  // GetActiveMultiballDirectionCallout()) also require both eject timers to be
  // non-zero, so the Mega Jackpot window closes as soon as either saucer kicks.
  if (Saucer1ScheduledEject && (CurrentTime>Saucer1ScheduledEject || NumberOfBallsInPlay==0)) {
    Saucer1ScheduledEject = 0;
    EjectUnlockedBall(0);
    Audio.StopSound(SOUND_EFFECT_SAUCER_HOLD);
    if (DEBUG_MESSAGES) {
      char buf[128];
      sprintf(buf, "Eject 0, l=%d, t=%d, bip=%d\n", NumberOfBallsLocked, CountBallsInTrough(), NumberOfBallsInPlay);
      Serial.write(buf);
    }
  }

  if (Saucer2ScheduledEject && (CurrentTime>Saucer2ScheduledEject || NumberOfBallsInPlay==0)) {
    Saucer2ScheduledEject = 0;
    EjectUnlockedBall(1);
    Audio.StopSound(SOUND_EFFECT_SAUCER_HOLD);
    if (DEBUG_MESSAGES) {
      char buf[128];
      sprintf(buf, "Eject 1, l=%d, t=%d, bip=%d\n", NumberOfBallsLocked, CountBallsInTrough(), NumberOfBallsInPlay);
      Serial.write(buf);
    }
  }

  if (BonusXAnimationStart && CurrentTime>(BonusXAnimationStart+3000)) {
    BonusXAnimationStart = 0;
  }

  if (StormMultiballReady[CurrentPlayer] && CurrentTime>(StormLampsLastChange+380)) {
    StormLampsLastChange = CurrentTime;
    StandupHits[CurrentPlayer] = ((StandupHits[CurrentPlayer] << 1) & STANDUPS_ALL) |
    ((StandupHits[CurrentPlayer] & STANDUP_9) ? STANDUP_1 : 0);
  }




  if (FrenzyDropLastHit && CurrentTime>(FrenzyDropLastHit+600)) {
    FrenzyDropLastHit = 0;
    if (BonusTimeValkyrieActive) RPU_TurnOffAllLamps();
  }
  if (FrenzySpinnerAnimEnd && CurrentTime > FrenzySpinnerAnimEnd) {
    FrenzySpinnerAnimStart = 0;
    FrenzySpinnerAnimEnd = 0;
  }
  if (LastTurnaroundHit && CurrentTime>(LastTurnaroundHit+600)) LastTurnaroundHit = 0;
  if (LastSaucer1Hit && CurrentTime>(LastSaucer1Hit+600)) LastSaucer1Hit = 0;
  if (LastSaucer2Hit && CurrentTime>(LastSaucer2Hit+600)) LastSaucer2Hit = 0;

  if (BonusTimeActive && BonusTimeEndTime != 0) {
    if (CurrentTime < BonusTimeEndTime) {
      ShowTimerInDisplay(BonusTimeEndTime - CurrentTime);
    } else if (!BonusTimeExpired) {
      BonusTimeExpired = true;
      BonusTimeValkyrieActive = false;
      ValkyrieWarpActive = false;
      ValkyrieWarpExitMode = false;
      Audio.SetSampleRateOffset(0);
      BallSaveEndTime = 0;
      QueueNotification(SOUND_EFFECT_VP_BONUS_TIME_OVER, 8);
      // Intentionally kill flippers when Bonus Time expires so the ball drains
      // straight into bonus countdown.
      RPU_SetDisableFlippers(true);
    }
  }

  if (ValkyrieWarpActive && !BallDrainPitchDropActive) {
    unsigned long elapsed = CurrentTime - ValkyrieWarpStart;
    if (elapsed >= VALKYRIE_WARP_MS) {
      ValkyrieWarpActive = false;
      ValkyrieWarpExitMode = false;
      Audio.SetSampleRateOffset(0);
    } else if ((CurrentTime - ValkyrieWarpLastStep) >= VALKYRIE_WARP_STEP_MS) {
      ValkyrieWarpLastStep = CurrentTime;
      long offset;
      if (ValkyrieWarpExitMode) {
        // Hit 3: rise out of the portal (-12000 -> +4500) then settle to 0
        unsigned long riseMs = (VALKYRIE_WARP_MS * 7UL) / 10UL;
        if (elapsed <= riseMs) {
          offset = VALKYRIE_WARP_MIN_OFFSET +
                   (((long)elapsed * (VALKYRIE_WARP_EXIT_PEAK - VALKYRIE_WARP_MIN_OFFSET)) / (long)riseMs);
        } else {
          unsigned long settleMs = VALKYRIE_WARP_MS - riseMs;
          offset = ((long)(VALKYRIE_WARP_MS - elapsed) * VALKYRIE_WARP_EXIT_PEAK) / (long)settleMs;
        }
      } else {
        // Hits 1 & 2: dip down to -12000 and bounce back to 0
        unsigned long half = VALKYRIE_WARP_MS / 2;
        if (elapsed <= half) {
          offset = ((long)elapsed * VALKYRIE_WARP_MIN_OFFSET) / (long)half;
        } else {
          offset = ((long)(VALKYRIE_WARP_MS - elapsed) * VALKYRIE_WARP_MIN_OFFSET) / (long)half;
        }
      }
      Audio.SetSampleRateOffset((int)offset);
    }
  }

  switch ( GameMode ) {
    case GAME_MODE_SKILL_SHOT:
      if (GameModeStartTime == 0) {
        GameModeStartTime = CurrentTime;
        GameModeEndTime = 0;
        LastTimePromptPlayed = CurrentTime;
        GameModeStage = 0;
      }

      if (BallFirstSwitchHitTime != 0) {
        SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
        if (BonusTimeActive) {
          unsigned long bonusTimeDuration = BONUS_TIME_DURATION_MS;
          if (HoldoverAwards[CurrentPlayer] & HOLDOVER_TIMER_MULTIPLIER) bonusTimeDuration *= 2;
          BonusTimeEndTime = CurrentTime + bonusTimeDuration;
          BonusTimeValkyrieLastStep = CurrentTime;
          BonusTimeValkyrieNextDirFlip = CurrentTime + 1500 + (CurrentTime % 7501);
          RPU_TurnOffAllLamps();
          ShowStandupLamps();
          PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_AFTER_MULTI);
          QueueNotification(SOUND_EFFECT_VP_CAPTURE_THE_VALKYRIE, 10);
        } else if (BallsPerGame==3) {
          PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_SONG_1 + (CurrentBallInPlay-1));
        } else {
          byte trackNum = CurrentBallInPlay - 1;
          if (CurrentBallInPlay>1 && CurrentBallInPlay<5) trackNum = 1;
          if (CurrentBallInPlay==5) trackNum = 2;
          PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_SONG_1 + trackNum);
        }
      }
      break;

    case GAME_MODE_UNSTRUCTURED_PLAY:
      // If this is the first time in this mode
      if (GameModeStartTime == 0) {
        GameModeStartTime = CurrentTime;
        DisplaysNeedRefreshing = true;
        TicksCountedTowardsStatus = 0;
        IdleMode = IDLE_MODE_NONE;
        if (DEBUG_MESSAGES) {
          Serial.write("Entering unstructured play\n");
        }
      }

      if (TimersPaused && IdleModeEnabled) {
        TicksCountedTowardsStatus += (CurrentTime - LastTimeThroughLoop);
        AnnounceStatus();
      } else {
        TicksCountedTowardsStatus = 0;
        BallSearchCyclesCompleted = 0;
        IdleMode = IDLE_MODE_NONE;
      }

      // Playfield X value is only reset during unstructured play
      if (LoopMultiballCountChangedTime) {
        DisplaysNeedRefreshing = true;
        for (byte count = 0; count < 4; count++) {
          OverrideScoreDisplay(count, 1111111*((unsigned long)LoopMultiballCounter), DISPLAY_OVERRIDE_ANIMATION_FLUTTER);
        }
      } else if (PlayfieldMultiplierExpiration) {
        if (CurrentTime > PlayfieldMultiplierExpiration && NumberOfBallsInPlay==1) {
          PlayfieldMultiplierExpiration = 0;
          PlayfieldMultiplier = 1;
          RestoreBackgroundSong();
        } else {

          ClearDisplayOverride(CurrentPlayer);
          for (byte count = 0; count < 4; count++) {
            if (count != CurrentPlayer) OverrideScoreDisplay(count, PlayfieldMultiplier, DISPLAY_OVERRIDE_ANIMATION_BOUNCE);
          }
          DisplaysNeedRefreshing = true;
        }
      } else if (DisplaysNeedRefreshing) {
        DisplaysNeedRefreshing = false;
        ShowPlayerScores(0xFF, false, false);
      }

      if (BonusTimeValkyrieActive) {
        if (FrenzyDropLastHit) {
          specialAnimationRunning = true;
          ShowLampAnimationSingleStep(2, ((CurrentTime - FrenzyDropLastHit) / 25) % LAMP_ANIMATION_STEPS);
        }
      } else {
        if (FrenzyDropLastHit) {
          specialAnimationRunning = true;
          ShowLampAnimationSingleStep(2, (LAMP_ANIMATION_STEPS-1) - ((CurrentTime-FrenzyDropLastHit)/25));
        } else if (FrenzySpinnerAnimEnd) {
          specialAnimationRunning = true;
          ShowLampAnimationSingleStep(0, ((CurrentTime - FrenzySpinnerAnimStart) / 25) % LAMP_ANIMATION_STEPS);
        } else if (LastTurnaroundHit) {
          specialAnimationRunning = true;
          ShowLampAnimationSingleStep(0, ((CurrentTime-LastTurnaroundHit)/25)%LAMP_ANIMATION_STEPS);
        } else if (LastSaucer1Hit) {
          specialAnimationRunning = true;
          ShowLampAnimationSingleStep(3, ((CurrentTime-LastSaucer1Hit)/25)%LAMP_ANIMATION_STEPS);
        } else if (LastSaucer2Hit) {
          specialAnimationRunning = true;
          ShowLampAnimationSingleStep(4, ((CurrentTime-LastSaucer2Hit)/25)%LAMP_ANIMATION_STEPS);
        } else if (LoopMultiballRunning || SpinnerMultiballRunning || StormMultiballRunning) {
          static byte lastMultiballAnimStep = 255;
          byte animStep = (CurrentTime / 45) % LAMP_ANIMATION_STEPS;
          if (animStep != lastMultiballAnimStep) {
            lastMultiballAnimStep = animStep;
            byte animIndex = StormMultiballRunning ? 2 : (SpinnerMultiballRunning ? 0 : 3);
            ShowLampAnimationSingleStep(animIndex, animStep);
          }
        }
      }

      break;
      case GAME_MODE_LOCK_SEQUENCE_1:
        if (GameModeStartTime == 0) {
          GameModeStartTime = CurrentTime;
          GameModeEndTime = CurrentTime + 4000;
          GameModeStage = 0;
          if (DEBUG_MESSAGES) {
            Serial.write("Ball 1 lock sequence\n");
          }
        }

        if (GameModeStage==0 && CurrentTime>(GameModeStartTime+2000)) {
          GameModeStage = 1;
          NumberOfBallsLocked = CountBits(MachineLocks & LOCKS_ENGAGED_MASK);
          if (DEBUG_MESSAGES) {
            Serial.write("Set switch hit time to 0\n");
          }
        }

        if (GameModeStage==1 && CurrentTime>(GameModeStartTime+6000)) {
          GameModeStage = 2;
        }

        // Intentionally run the lock celebration lamp animation on every physical lock,
        // even after FEATURE_STORM_MULTIBALL is complete.
        if ( (((CurrentTime-GameModeStartTime)/2000)%2)==0 ) {
          specialAnimationRunning = true;
          ShowLampAnimation(4, 41, (CurrentTime-GameModeStartTime), 21, false, false);
        }

        if (GameModeStage && BallFirstSwitchHitTime) {
          if (DEBUG_MESSAGES) {
            char buf[128];
            sprintf(buf, "Number of balls in play (1) = %d\n", NumberOfBallsInPlay);
            Serial.write(buf);
          }
          SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
          RestoreBackgroundSong();
        }
        break;
      case GAME_MODE_LOCK_SEQUENCE_2:
        if (GameModeStartTime == 0) {
          GameModeStartTime = CurrentTime;
          GameModeEndTime = CurrentTime + 4000;
          GameModeStage = 0;
          if (DEBUG_MESSAGES) {
            Serial.write("Ball 2 lock sequence\n");
          }
          if (!(FeaturesCompleted[CurrentPlayer] & FEATURE_STORM_MULTIBALL) || WizardModeReady[CurrentPlayer]) {
            PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_STORM_READY);
          }
        }
        // Intentionally run the lock celebration lamp animation on every physical lock,
        // even after FEATURE_STORM_MULTIBALL is complete.
        if ( (((CurrentTime-GameModeStartTime)/3000)%2)==0 ) {
          specialAnimationRunning = true;
          ShowLampAnimation(3, 41, (CurrentTime-GameModeStartTime), 22, false, false);
        }
        if (GameModeStage==0 && CurrentTime>(GameModeStartTime+3000)) {
          GameModeStage = 1;
          NumberOfBallsLocked = CountBits(MachineLocks & LOCKS_ENGAGED_MASK);
          if (DEBUG_MESSAGES) {
            char buf[128];
            sprintf(buf, "seq2 ML=0x%02X, BL=%d, BIP=%d, T=%d, PL=0x%02X\n", MachineLocks, NumberOfBallsLocked, NumberOfBallsInPlay, CountBallsInTrough(), PlayerLockStatus[CurrentPlayer]);
            Serial.write(buf);
          }
        }
        if (GameModeStage==1 && CurrentTime>(GameModeStartTime+6000)) {
          GameModeStage = 2;
          if (!(FeaturesCompleted[CurrentPlayer] & FEATURE_STORM_MULTIBALL) || WizardModeReady[CurrentPlayer]) {
            QueueNotification(SOUND_EFFECT_VP_ODIN_PLEASED, 10);
          }
        }
        if (GameModeStage && BallFirstSwitchHitTime) {
          if (!(FeaturesCompleted[CurrentPlayer] & FEATURE_STORM_MULTIBALL)) {
            StormMultiballReady[CurrentPlayer] = true;
            StormLampsLastChange = CurrentTime;
            StandupHits[CurrentPlayer] = STANDUP_1;
            if (!IsAnyMultiballRunning()) {
              QueueFeatureReadyCallout(SOUND_EFFECT_VP_STORM_MULTIBALL_READY, 5);
            }
          } else {
            RestoreBackgroundSong();
          }
          SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
        }
        break;

      case GAME_MODE_STORM_ADD_A_BALL:
        if (GameModeStartTime == 0) {
          GameModeStartTime = CurrentTime;
          GameModeEndTime = CurrentTime + 3000;
          // Make sure neither ball kicks
          Saucer1ScheduledEject = 0;
          Saucer2ScheduledEject = 0;
          GameModeStage = 0;
          if (DEBUG_MESSAGES) {
            Serial.write("Storm add a ball sequence\n");
          }
          if (!StormMultiballRunning) {
            PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_MULTIBALL);
          }


          // Serve the third ball from the trough if available
          StormAddABallServed = AddABall(false, MultiballBallSave != 0);

          // Immediately treat the new ball as untouched so an instant drain re-serves it
          if (StormAddABallServed) {
            BallFirstSwitchHitTime = 0;
            NumberOfBallsLocked = 2;
            NumberOfBallsInPlay = 1;
          }
        }
        specialAnimationRunning = true;
        ShowLampAnimation(0, 20, (CurrentTime-GameModeStartTime), 20, false, false);

        if (GameModeStage==0 && CurrentTime>(GameModeStartTime+3000)) {
          GameModeStage = 1;
          BallFirstSwitchHitTime = 0;
          if (DEBUG_MESSAGES) {
            char buf[128];
            sprintf(buf, "addaball ML=%d, BL=%d, BIP=%d, T=%d, PL=%d\n", MachineLocks, NumberOfBallsLocked, NumberOfBallsInPlay, CountBallsInTrough(), PlayerLockStatus[CurrentPlayer]);
            Serial.write(buf);
          }
        }
        if (GameModeStage==1 && CurrentTime>(GameModeStartTime+6000)) {
          GameModeStage = 2;
          QueueNotification(SOUND_EFFECT_VP_RETURN_TO_VALHALLA, 10);
        }
        if (GameModeStage && (BallFirstSwitchHitTime || !StormAddABallServed)) {
          // Kick the saucer balls
          Saucer1ScheduledEject = CurrentTime + 250;
          Saucer2ScheduledEject = CurrentTime + 750;
          MachineLocks = 0;
          NumberOfBallsLocked = 0;
          byte ballsInTrough = CountBallsInTrough();
          NumberOfBallsInPlay = (TotalBallsLoaded > ballsInTrough) ? (TotalBallsLoaded - ballsInTrough) : 2;
          IncreasePlayfieldMultiplier(30000);
          if (MultiballBallSave==0) BallSaveEndTime = 0;
          SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
        }
        break;

      case GAME_MODE_WIZARD_SERVE:
        if (GameModeStartTime == 0) {
          GameModeStartTime = CurrentTime;
          GameModeEndTime = CurrentTime + 3000;
          Saucer1ScheduledEject = 0;
          Saucer2ScheduledEject = 0;
          GameModeStage = 0;

          NumberOfBallsLocked = 2;
          NumberOfBallsInPlay = 0;
          WizardBallServed = false;
          WizardServeCalloutPlayed = false;
          LastWizardSaveServe = 0;
        }
        // Fast raw switch pre-check before calling AddABall(), which then enforces
        // the 250 ms debounced CountBallsInTrough() check before serving. Retries
        // each loop until the trough switch reading settles.
        if (!WizardBallServed &&
            (RPU_ReadSingleSwitchState(SW_TROUGH_1) +
             RPU_ReadSingleSwitchState(SW_TROUGH_2) +
             RPU_ReadSingleSwitchState(SW_TROUGH_3)) > 0) {
          WizardBallServed = AddABall(false, false);
          if (WizardBallServed) {
            BallFirstSwitchHitTime = 0;
            GameModeEndTime = CurrentTime;
          }
        }
        if (!WizardServeCalloutPlayed &&
            ((WizardBallServed && CurrentTime > (GameModeEndTime + 400)) ||
             (!WizardBallServed && CurrentTime > (GameModeStartTime + 400)))) {
          WizardServeCalloutPlayed = true;
          QueueNotification(SOUND_EFFECT_VP_WIZARD_MODE_SERVE, 10);
        }
        specialAnimationRunning = true;
        ShowLampAnimation(0, 20, (CurrentTime - GameModeStartTime), 20, false, false);

        if (GameModeStage == 0 && CurrentTime > (GameModeStartTime + 3000)) {
          GameModeStage = 1;
          BallFirstSwitchHitTime = 0;
        }
        if (GameModeStage && (BallFirstSwitchHitTime || !WizardBallServed)) {
          Saucer1ScheduledEject = CurrentTime + 250;
          Saucer2ScheduledEject = CurrentTime + 750;
          MachineLocks &= ~LOCKS_ENGAGED_MASK;
          PlayerLockStatus[CurrentPlayer] &= ~LOCKS_ENGAGED_MASK;
          NumberOfBallsLocked = 0;
          byte ballsInTrough = CountBallsInTrough();
          NumberOfBallsInPlay = (TotalBallsLoaded > ballsInTrough) ? (TotalBallsLoaded - ballsInTrough) : 2;
          StormMultiballReady[CurrentPlayer] = false;
          WizardModeReady[CurrentPlayer] = false;
          FeaturesCompleted[CurrentPlayer] &= ~ELIGIBLE_EB_FEATURES;
          ExtraBallFeatureAwarded[CurrentPlayer] = false;
          LoopSpinnerAlternation = 0;
          LoopMultiballCounter = 0;
          TotalSpins[CurrentPlayer] = 0;
          WizardModeRunning = true;
          PlayfieldMultiplier = 4;
          PlayfieldMultiplierExpiration = CurrentTime + 60000;
          if (BallSaveNumSeconds > 0) BallSaveEndTime = CurrentTime + ((unsigned long)BallSaveNumSeconds) * 3000;
          else BallSaveEndTime = 0;
          PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_WIZARD);
          QueueNotification(SOUND_EFFECT_VP_WIZARD_MODE_START, 10);
          SetGameMode(GAME_MODE_WIZARD);
        }
        break;

      case GAME_MODE_WIZARD:
        if (GameModeStartTime == 0) {
          GameModeStartTime = CurrentTime;
          GameModeEndTime = 0;
          GameModeStage = 0;
        }
        specialAnimationRunning = true;
        ShowLampAnimationSingleStep(0, ((CurrentTime - GameModeStartTime) / 30) % LAMP_ANIMATION_STEPS);
        break;

  }
  if (GameMode != GAME_MODE_SKILL_SHOT) {
    CheckWizardModeStart();
  }
  if ( !specialAnimationRunning && NumTiltWarnings <= MaxTiltWarnings ) {
    if (BonusTimeValkyrieActive) {
      ShowStandupLamps();
    } else {
      ShowBonusXLamps();
      ShowPlayfieldMultiplierLamps();
      ShowStandupLamps();
      ShowLaneAndRolloverLamps();
      ShowLoopAndSpinnerLamps();
      ShowDropTargetLamps();
      ShowShootAgainLamps();
    }
  }
  if (NumTiltWarnings <= MaxTiltWarnings && GameMode == GAME_MODE_WIZARD && BallSaveEndTime && CurrentTime < BallSaveEndTime) {
    ShowShootAgainLamps();
  }
  UpdatePlayfieldDisplay();
  // Three types of display modes are shown here:
  // 1) score animation
  // 2) fly-bys
  // 3) normal scores
  if (ScoreAdditionAnimationStartTime != 0) {
    // Score animation
    unsigned long holdDuration = (ScoreAdditionAnimation <= 25000) ? 1000 : 2000;
    unsigned long countDuration = (ScoreAdditionAnimation <= 25000) ? 1500 : 3000;
    unsigned long elapsedAnim = CurrentTime - ScoreAdditionAnimationStartTime;
    if (elapsedAnim < holdDuration) {
      byte countdownDisplay = (1 + CurrentPlayer) % 4;
      for (byte count = 0; count < 4; count++) {
        if (count == countdownDisplay) OverrideScoreDisplay(count, ScoreAdditionAnimation, DISPLAY_OVERRIDE_ANIMATION_NONE);
        else if (count != CurrentPlayer) OverrideScoreDisplay(count, DISPLAY_OVERRIDE_BLANK_SCORE, DISPLAY_OVERRIDE_ANIMATION_NONE);
      }
    } else {
      byte countdownDisplay = (1 + CurrentPlayer) % 4;
      unsigned long remainingScore = 0;
      if (elapsedAnim < (holdDuration + countDuration)) {
        remainingScore = ((elapsedAnim - holdDuration) * ScoreAdditionAnimation) / countDuration;
        if (PlayScoreAnimationTick>1 && (remainingScore / PlayScoreAnimationTick) != (LastRemainingAnimatedScoreShown / PlayScoreAnimationTick)) {
          LastRemainingAnimatedScoreShown = remainingScore;
          PlaySoundEffect(SOUND_EFFECT_SCORE_TICK);
        }
      } else {
        CurrentScores[CurrentPlayer] += ScoreAdditionAnimation;
        remainingScore = 0;
        ScoreAdditionAnimationStartTime = 0;
        ScoreAdditionAnimation = 0;
      }
      for (byte count = 0; count < 4; count++) {
        if (count == countdownDisplay) OverrideScoreDisplay(count, ScoreAdditionAnimation - remainingScore, DISPLAY_OVERRIDE_ANIMATION_NONE);
        else if (count != CurrentPlayer) OverrideScoreDisplay(count, DISPLAY_OVERRIDE_BLANK_SCORE, DISPLAY_OVERRIDE_ANIMATION_NONE);
        else OverrideScoreDisplay(count, CurrentScores[CurrentPlayer] + remainingScore, DISPLAY_OVERRIDE_ANIMATION_NONE);
      }
    }
    if (ScoreAdditionAnimationStartTime) ShowPlayerScores(CurrentPlayer, false, false);
    else ShowPlayerScores(0xFF, false, false);
  } else if (SpinnerMultiballRunning && SpinnerMultiballDisplayTime != 0) {
    OverrideScoreDisplay(CurrentPlayer, SpinnerMultiballJackpotValue * PlayfieldMultiplier, DISPLAY_OVERRIDE_ANIMATION_NONE);
    if (CurrentTime > (SpinnerMultiballDisplayTime + 2500)) {
      SpinnerMultiballDisplayTime = 0;
      ShowPlayerScores(0xFF, false, false);
    } else {
      ShowPlayerScores(CurrentPlayer, false, false);
    }
  } else {
    ShowPlayerScores(CurrentPlayer, (BallFirstSwitchHitTime == 0) ? true : false, (BallFirstSwitchHitTime > 0 && ((CurrentTime - LastTimeScoreChanged) > 2000)) ? true : false);
  }

  // Check to see if ball is in the outhole
  if ( CountBallsInTrough()>(TotalBallsLoaded-(NumberOfBallsInPlay+NumberOfBallsLocked))) {
    if (BallTimeInTrough == 0) {
      // If this is the first time we're seeing too many balls in the trough, we'll wait to make sure
      // everything is settled
      BallTimeInTrough = CurrentTime;
    } else {
      // Make sure the ball stays on the sensor for at least
      // 1 second to be sure that it's not bouncing or passing through
      if (CurrentTime > (BallTimeInTrough+1000)) {
        if (BallFirstSwitchHitTime == 0 && NumTiltWarnings <= MaxTiltWarnings) {
          // Nothing hit yet, so return the ball to the player
          if (DEBUG_MESSAGES) {
            char buf[128];
            sprintf(buf, "Kick b/c trough=%d, BIP=%d, Lock=%d\n", CountBallsInTrough(), NumberOfBallsInPlay, NumberOfBallsLocked);
            Serial.write(buf);
          }
          RPU_PushToTimedSolenoidStack(SOL_BALL_SERVE, BALL_SERVE_SOLENOID_TIME, CurrentTime);
          BallTimeInTrough = 0;
          returnState = MACHINE_STATE_NORMAL_GAMEPLAY;
        } else {
          // if we haven't used the ball save, and we're under the time limit, then save the ball
          if (BallSaveEndTime && CurrentTime<(BallSaveEndTime+BALL_SAVE_GRACE_PERIOD)) {
            unsigned long serveAt = CurrentTime + 100;
            if (WizardModeRunning && LastWizardSaveServe != 0 && (long)(serveAt - LastWizardSaveServe) < 2500) {
              serveAt = LastWizardSaveServe + 2500;
            }
            if (WizardModeRunning) LastWizardSaveServe = serveAt;
            RPU_PushToTimedSolenoidStack(SOL_BALL_SERVE, BALL_SERVE_SOLENOID_TIME, serveAt);
            ClearCalloutQueue();
            QueueNotification(SOUND_EFFECT_VP_SHOOT_AGAIN, 10);
            RPU_SetLampState(LAMP_SHOOT_AGAIN, 0);
            BallTimeInTrough = CurrentTime;
            returnState = MACHINE_STATE_NORMAL_GAMEPLAY;
            if (DEBUG_MESSAGES) {
              char buf[255];
              sprintf(buf, "BIT=%d, ML=0x%02X, LS=0x%02X, Numlocks=%d, NumBIP=%d\n", CountBallsInTrough(), MachineLocks, PlayerLockStatus[CurrentPlayer], NumberOfBallsLocked, NumberOfBallsInPlay);
              Serial.write(buf);
            }
            if (!WizardModeRunning) {
              BallSaveEndTime = 0;
            } else if (CountBallsInTrough() >= 2) {
              unsigned long minEndForQueuedBall = serveAt + 1250;
              if (BallSaveEndTime < minEndForQueuedBall) {
                BallSaveEndTime = minEndForQueuedBall;
              }
            }
          } else {
            if (NumberOfBallsInPlay) NumberOfBallsInPlay -= 1;
            if (NumberOfBallsInPlay==0) {
              if (StormHasTwoBallsLocked() && NumTiltWarnings <= MaxTiltWarnings) {
                if (WizardModeReady[CurrentPlayer]) {
                  StartWizardMode();
                } else {
                  Saucer1ScheduledEject = 0;
                  Saucer2ScheduledEject = 0;
                  MachineLocks = 0;
                  NumberOfBallsLocked = 0;
                  byte ballsInTrough = CountBallsInTrough();
                  NumberOfBallsInPlay = (TotalBallsLoaded > ballsInTrough) ? (TotalBallsLoaded - ballsInTrough) : 2;
                  EjectUnlockedBall(0);
                  EjectUnlockedBall(1);
                  Audio.StopSound(SOUND_EFFECT_SAUCER_HOLD);
                  if (GameMode == GAME_MODE_STORM_ADD_A_BALL) {
                    SetGameMode(GAME_MODE_UNSTRUCTURED_PLAY);
                  }
                }
                BallTimeInTrough = 0;
                returnState = MACHINE_STATE_NORMAL_GAMEPLAY;
              } else {
                // Flush any score animation still counting up before ending the ball
                if (ScoreAdditionAnimationStartTime != 0) {
                  CurrentScores[CurrentPlayer] += ScoreAdditionAnimation;
                  ScoreAdditionAnimation = 0;
                  ScoreAdditionAnimationStartTime = 0;
                }
                ShowPlayerScores(0xFF, false, false);
                ClearCalloutQueue();
                ActiveBaseSong = 0;
                BaseSongPaused = false;

                // Play the dropping pitch shift when music is audible and the ball wasn't tilted
                if (MusicVolume > 0 && NumTiltWarnings <= MaxTiltWarnings) {
                  BallDrainPitchDropActive = true;
                  BallDrainPitchDropStart = CurrentTime;
                  BallDrainPitchLastStep = 0; // Forces the first step on the very next loop
                } else {
                  // Skip the pitch shift when muted or tilted and go straight to bonus
                  ValkyrieWarpActive = false;
                  ValkyrieWarpExitMode = false;
                  Audio.SetSampleRateOffset(0);
                  Audio.StopAllAudio();
                  returnState = MACHINE_STATE_COUNTDOWN_BONUS;
                }
              }
            }
          }
        }
      }
    }
  } else {
    BallTimeInTrough = 0;
  }
  UpdateFeatureReadyReminders();
  LastTimeThroughLoop = CurrentTime;
  return returnState;
}

unsigned long CountdownStartTime = 0;
unsigned long LastCountdownReportTime = 0;
unsigned long BonusCountDownEndTime = 0;
byte DecrementingBonusCounter;
byte IncrementingBonusXCounter;
byte TotalBonus = 0;
byte TotalBonusX = 0;

int CountDownDelayTimes[] = {175, 130, 105, 90, 80, 70, 60, 40, 30, 20};

unsigned long BonusCountdownLampOffTime = 0;
#define BONUS_LAMP_MIN_ON_MS 35


void ShowCountdownBonusXLamp(boolean lampOn) {
  byte curBonusX = BonusX[CurrentPlayer];
  RPU_SetLampState(LAMP_BONUS_MULT_1, lampOn && (curBonusX==1 || curBonusX==6));
  RPU_SetLampState(LAMP_BONUS_MULT_2, lampOn && (curBonusX==2 || curBonusX==7));
  RPU_SetLampState(LAMP_BONUS_MULT_3, lampOn && (curBonusX==3 || curBonusX==8));
  RPU_SetLampState(LAMP_BONUS_MULT_4, lampOn && (curBonusX==4 || curBonusX==9));
  RPU_SetLampState(LAMP_BONUS_MULT_5, lampOn && (curBonusX>4));
}


int CountdownBonus(boolean curStateChanged) {

  // If this is the first time through the countdown loop
  if (curStateChanged) {

    CountdownStartTime = CurrentTime;
    LastCountdownReportTime = CurrentTime;
    RPU_TurnOffAllLamps();
    BonusXAnimationStart = 0;





    BonusCountdownLampOffTime = 0;
    ShowCountdownBonusXLamp(false);
    ShowBonusInDisplay();
    IncrementingBonusXCounter = 1;
    DecrementingBonusCounter = Bonus[CurrentPlayer];
    TotalBonus = Bonus[CurrentPlayer];
    TotalBonusX = BonusX[CurrentPlayer];
    CountdownBonusHurryUp = false;
    CreditResetPressStarted = 0;

    BonusCountDownEndTime = 0xFFFFFFFF;
  }

  unsigned long countdownDelayTime = (unsigned long)(CountDownDelayTimes[IncrementingBonusXCounter-1]);
  if (CountdownBonusHurryUp && countdownDelayTime>((unsigned long)CountDownDelayTimes[9])) countdownDelayTime=CountDownDelayTimes[9];

  if (BonusCountdownLampOffTime && CurrentTime >= BonusCountdownLampOffTime) {
    BonusCountdownLampOffTime = 0;
    ShowCountdownBonusXLamp(false);
  }

  if ((CurrentTime - LastCountdownReportTime) > countdownDelayTime) {

    if (DecrementingBonusCounter) {

      // Only give sound, score & lamp pulse if this isn't a tilt
      if (NumTiltWarnings <= MaxTiltWarnings) {
        PlaySoundEffect(SOUND_EFFECT_BONUS_COLLECT);
        CurrentScores[CurrentPlayer] += 1000;

        unsigned long onMs = countdownDelayTime / 2;
        if (onMs < BONUS_LAMP_MIN_ON_MS) onMs = BONUS_LAMP_MIN_ON_MS;
        ShowCountdownBonusXLamp(true);
        BonusCountdownLampOffTime = (onMs < countdownDelayTime) ? (CurrentTime + onMs) : 0;
      }

      DecrementingBonusCounter -= 1;
      Bonus[CurrentPlayer] = DecrementingBonusCounter;
      if (Bonus[CurrentPlayer]) ShowBonusInDisplay();
      else STORM23_SetPlayfieldDisplay(0, false, false, false);
      UpdatePlayfieldDisplay();

    } else if (BonusCountDownEndTime==0xFFFFFFFF) {
      IncrementingBonusXCounter += 1;
      if (BonusX[CurrentPlayer]>1) {
        DecrementingBonusCounter = TotalBonus;
        Bonus[CurrentPlayer] = TotalBonus;
        ShowBonusInDisplay();
        BonusX[CurrentPlayer] -= 1;
        BonusCountdownLampOffTime = 0;
        ShowCountdownBonusXLamp(false);
      } else {
        BonusX[CurrentPlayer] = TotalBonusX;
        Bonus[CurrentPlayer] = TotalBonus;
        BonusCountdownLampOffTime = 0;
        ShowCountdownBonusXLamp(false);
        BonusCountDownEndTime = CurrentTime + 1000;
      }
    }

    LastCountdownReportTime = CurrentTime;
  }

  if (CurrentTime > BonusCountDownEndTime) {

    // Reset any lights & variables of goals that weren't completed
    BonusCountDownEndTime = 0xFFFFFFFF;
    return MACHINE_STATE_BALL_OVER;
  }

  return MACHINE_STATE_COUNTDOWN_BONUS;
}





void CheckHighScores() {
  unsigned long highestScore = 0;
  int highScorePlayerNum = 0;
  for (int count = 0; count < CurrentNumPlayers; count++) {
    if (CurrentScores[count] > highestScore) {
      highestScore = CurrentScores[count];
      highScorePlayerNum = count;
    }
  }

  if (highestScore > HighScore) {
    HighScore = highestScore;
    if (HighScoreReplay) {
      AddCredit(false, 3);
      RPU_WriteULToEEProm(RPU_TOTAL_REPLAYS_EEPROM_START_BYTE, RPU_ReadULFromEEProm(RPU_TOTAL_REPLAYS_EEPROM_START_BYTE) + 3);
    }
    RPU_WriteULToEEProm(RPU_HIGHSCORE_EEPROM_START_BYTE, highestScore);
    RPU_WriteULToEEProm(RPU_TOTAL_HISCORE_BEATEN_START_BYTE, RPU_ReadULFromEEProm(RPU_TOTAL_HISCORE_BEATEN_START_BYTE) + 1);

    for (int count = 0; count < 4; count++) {
      if (count == highScorePlayerNum) {
        RPU_SetDisplay(count, CurrentScores[count], true, 2);
      } else {
        RPU_SetDisplayBlank(count, 0x00);
      }
    }

    RPU_PushToTimedSolenoidStack(SOL_KNOCKER, KNOCKER_SOLENOID_TIME, CurrentTime, true);
    RPU_PushToTimedSolenoidStack(SOL_KNOCKER, KNOCKER_SOLENOID_TIME, CurrentTime + 300, true);
    RPU_PushToTimedSolenoidStack(SOL_KNOCKER, KNOCKER_SOLENOID_TIME, CurrentTime + 600, true);
  }
}


unsigned long MatchSequenceStartTime = 0;
unsigned long MatchDelay = 150;
byte MatchDigit = 0;
byte NumMatchSpins = 0;
byte ScoreMatches = 0;

int ShowMatchSequence(boolean curStateChanged) {
  if (!MatchFeature) return MACHINE_STATE_ATTRACT;

  if (curStateChanged) {
    MatchSequenceStartTime = CurrentTime;
    MatchDelay = 1500;
    MatchDigit = CurrentTime % 10;
    NumMatchSpins = 0;
//    RPU_SetLampState(LAMP_HEAD_MATCH, 1, 0);
    RPU_SetDisableFlippers();
    ScoreMatches = 0;
  }

  if (NumMatchSpins < 40) {
    if (CurrentTime > (MatchSequenceStartTime + MatchDelay)) {
      MatchDigit += 1;
      if (MatchDigit > 9) MatchDigit = 0;
      //PlaySoundEffect(10+(MatchDigit%2));
      PlaySoundEffect(SOUND_EFFECT_MATCH_SPIN);
      STORM23_SetDisplayBallInPlay((int)MatchDigit * 10);
      MatchDelay += 50 + 4 * NumMatchSpins;
      NumMatchSpins += 1;
//      RPU_SetLampState(LAMP_HEAD_MATCH, NumMatchSpins % 2, 0);

      if (NumMatchSpins == 40) {
//        RPU_SetLampState(LAMP_HEAD_MATCH, 0);
        MatchDelay = CurrentTime - MatchSequenceStartTime;
      }
    }
  }

  if (NumMatchSpins >= 40 && NumMatchSpins <= 43) {
    if (CurrentTime > (MatchSequenceStartTime + MatchDelay)) {
      if ( (CurrentNumPlayers > (NumMatchSpins - 40)) && ((CurrentScores[NumMatchSpins - 40] / 10) % 10) == MatchDigit) {
        ScoreMatches |= (1 << (NumMatchSpins - 40));
        AddSpecialCredit();
        MatchDelay += 1000;
        NumMatchSpins += 1;
//        RPU_SetLampState(LAMP_HEAD_MATCH, 1);
      } else {
        NumMatchSpins += 1;
      }
      if (NumMatchSpins == 44) {
        MatchDelay += 5000;
      }
    }
  }

  if (NumMatchSpins > 43) {
    if (CurrentTime > (MatchSequenceStartTime + MatchDelay)) {
      return MACHINE_STATE_ATTRACT;
    }
  }

  for (int count = 0; count < 4; count++) {
    if ((ScoreMatches >> count) & 0x01) {
      // If this score matches, we're going to flash the last two digits
      byte upperMask = 0x0F;
      byte lowerMask = 0x30;
      if (RPU_OS_NUM_DIGITS==7) {
        upperMask = 0x1F;
        lowerMask = 0x60;      
      }
      if ( (CurrentTime / 200) % 2 ) {
        RPU_SetDisplayBlank(count, RPU_GetDisplayBlank(count) & upperMask);
      } else {
        RPU_SetDisplayBlank(count, RPU_GetDisplayBlank(count) | lowerMask);
      }
    }
  }

  return MACHINE_STATE_MATCH_MODE;
}




////////////////////////////////////////////////////////////////////////////
//
//  Switch Handling functions
//
////////////////////////////////////////////////////////////////////////////
void HandleSaucerUpSwitch(byte switchIndex) {

  if (MachineState==MACHINE_STATE_NORMAL_GAMEPLAY) {
    // see if this up switch is unexpected
    byte saucerMask = LOCK_1_ENGAGED<<switchIndex;

    if (DEBUG_MESSAGES) {
      char buf[128];
      sprintf(buf, "Saw up on %d, ML=0x%02X, SM=0x%02X\n", switchIndex, MachineLocks, saucerMask);
      Serial.write(buf);
    }

    if (MachineLocks & saucerMask) {
      // We're supposed to have a lock on the ball in this saucer, so this is unexpected
      StartJailBreakMultiball(switchIndex);
    }
  }

}


void HandleSaucerDownSwitch(byte switchIndex) {

  // This switch is only "new" if it's not reflected in MachineLocks
  if (MachineLocks & (LOCK_1_ENGAGED<<switchIndex)) {
    if (DEBUG_MESSAGES) {
      char buf[128];
      sprintf(buf, "Ignoring lock switch %d because ML=0x%04X\n", switchIndex, MachineLocks);
      Serial.write(buf);
    }
    return;
  }

  if (MachineState==MACHINE_STATE_NORMAL_GAMEPLAY) {

    if (DEBUG_MESSAGES) {
      char buf[128];
      sprintf(buf, "handling lock index %d (bip=%d, pl=0x%02X, ml=0x%02X)\n", switchIndex, NumberOfBallsInPlay, PlayerLockStatus[CurrentPlayer], MachineLocks);
      Serial.write(buf);
    }

    if (NumberOfBallsInPlay<2 && !WaitingForFifthFeatureToEnd() &&
        (PlayerLockStatus[CurrentPlayer] & (LOCK_1_AVAILABLE<<switchIndex))) {
      // Our lock is available, so we should lock
      if (GameMode == GAME_MODE_SKILL_SHOT && !BonusTimeActive) {
        byte trackNum = CurrentBallInPlay - 1;
        if (BallsPerGame != 3) {
          trackNum = (CurrentBallInPlay > 1) ? ((CurrentBallInPlay == 5) ? 2 : 1) : 0;
        }
        PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_SONG_1 + trackNum);
      }
      LockBall(switchIndex, true);
      BallFirstSwitchHitTime = 0;
      QueueNotification(SOUND_EFFECT_VP_BALL_LOCKED, 10);
      QueueLockFeatureAvailableCallout(switchIndex);
      if (CountBits(PlayerLockStatus[CurrentPlayer]&LOCKS_ENGAGED_MASK)==1) SetGameMode(GAME_MODE_LOCK_SEQUENCE_1);
      else SetGameMode(GAME_MODE_LOCK_SEQUENCE_2);
      boolean enteringWizardServe =
        WizardModeReady[CurrentPlayer] &&
        ((PlayerLockStatus[CurrentPlayer] & LOCKS_ENGAGED_MASK) == LOCKS_ENGAGED_MASK) &&
        ((MachineLocks & LOCKS_ENGAGED_MASK) == LOCKS_ENGAGED_MASK);
      if (!enteringWizardServe && CountBallsInTrough() > 0) {
        RPU_PushToTimedSolenoidStack(SOL_BALL_SERVE, BALL_SERVE_SOLENOID_TIME, CurrentTime + 600);
      }

      if (DEBUG_MESSAGES) {
        char buf[128];
        sprintf(buf, "lock ML=0x%02X, BL=%d, BIP=%d, T=%d, PL=0x%02X\n", MachineLocks, NumberOfBallsLocked, NumberOfBallsInPlay, CountBallsInTrough(), PlayerLockStatus[CurrentPlayer]);
        Serial.write(buf);
      }

    } else if (StormMultiballRunning && NumberOfBallsInPlay>1) {
      FeaturesCompleted[CurrentPlayer] |= FEATURE_JACKPOT_AWARDED;

      // Storm multiball handler
      // Figure out if there are one or two balls in saucers
      byte numBallsInSaucers = 1;
      if (switchIndex==0 && UpperLockSwitchState[1]) numBallsInSaucers += 1;
      if (switchIndex==1 && UpperLockSwitchState[0]) numBallsInSaucers += 1;

      if (numBallsInSaucers==2) {
        // Stop the single-saucer hold loop now (GAME_MODE_STORM_ADD_A_BALL zeroes both eject timers).
        Audio.StopSound(SOUND_EFFECT_SAUCER_HOLD);
        StormMultiballMegaJackpotReady = true;

        if (NumberOfBallsInPlay==2) {
          // Add a ball & award Double Jackpot
          SetGameMode(GAME_MODE_STORM_ADD_A_BALL);
          StartScoreAnimation( PlayfieldMultiplier * 2 * STORM_MULTIBALL_JACKPOT_VALUE );
          PlaySoundEffect(SOUND_EFFECT_JACKPOT);
          QueueNotification(SOUND_EFFECT_VP_DOUBLE_JACKPOT, 10);
        } else {
          // Score a Super Jackpot and open the 10-second Mega Jackpot window
          Saucer1ScheduledEject = CurrentTime + 10000;
          Saucer2ScheduledEject = CurrentTime + 10000;
          StartScoreAnimation( PlayfieldMultiplier * 5 * STORM_MULTIBALL_JACKPOT_VALUE );
          PlaySoundEffect(SOUND_EFFECT_JACKPOT);
          QueueNotification(SOUND_EFFECT_VP_SUPER_JACKPOT, 10);
          QueueFeatureReadyCallout(SOUND_EFFECT_VP_SHOOT_LOOP_FOR_JACKPOT, 9);
        }
      } else {
        // Single saucer hit during Storm Multiball: hold for 15 s (giving time to lock the
        // second ball in the other saucer) and award 2x Double Jackpot.
        if (switchIndex==0) Saucer1ScheduledEject = CurrentTime + 15000;
        else if (switchIndex==1) Saucer2ScheduledEject = CurrentTime + 15000;
        PlaySoundEffect(SOUND_EFFECT_SAUCER_HOLD);
        StartScoreAnimation( PlayfieldMultiplier * 2 * STORM_MULTIBALL_JACKPOT_VALUE );
        QueueNotification(SOUND_EFFECT_VP_DOUBLE_JACKPOT, 10);
      }
    } else if (LoopMultiballRunning && switchIndex==0 && LoopMultiballDoubleJackpotReady) {
      // During loop multiball, the top saucer can award a jackpot
      LoopMultiballDoubleJackpotReady = false;
      Saucer1ScheduledEject = CurrentTime + 10000;
      StartScoreAnimation( ((unsigned long)LoopMulitballGoal[CurrentPlayer]) * PlayfieldMultiplier * 2 * LOOP_MULTIBALL_JACKPOT_VALUE );
      PlaySoundEffect(SOUND_EFFECT_JACKPOT);
      QueueNotification(SOUND_EFFECT_VP_DOUBLE_JACKPOT, 10);


    } else if (SpinnerMultiballRunning && NumberOfBallsInPlay > 1 &&
      (SpinnerMultiballJackpotReady ||
      (switchIndex == 0 && Saucer2ScheduledEject != 0) ||
      (switchIndex == 1 && Saucer1ScheduledEject != 0))) {

      boolean secondSaucerHitDuringHold =
      ((switchIndex == 0 && Saucer2ScheduledEject != 0) ||
      (switchIndex == 1 && Saucer1ScheduledEject != 0));

    SpinnerMultiballJackpotReady = false;

    if (SpinnerMultiballJackpotValue == 0) SpinnerMultiballJackpotValue = SPINNER_MULTIBALL_JACKPOT_VALUE;
    unsigned long award = SpinnerMultiballJackpotValue * PlayfieldMultiplier;
      FeaturesCompleted[CurrentPlayer] |= FEATURE_JACKPOT_AWARDED;

      if (secondSaucerHitDuringHold) {
        // Second ball landed in the other saucer while first was holding: upgrade to Double Jackpot
        award *= 2;
        PlaySoundEffect(SOUND_EFFECT_JACKPOT);
        QueueNotification(SOUND_EFFECT_VP_DOUBLE_JACKPOT, 10);
        Saucer1ScheduledEject = CurrentTime;
        Saucer2ScheduledEject = CurrentTime;
      } else {
        // First saucer hit during Spinner Multiball: award 1x Jackpot and hold for 10 s
        // so hitting the opposite saucer upgrades to a Double Jackpot.
        PlaySoundEffect(SOUND_EFFECT_JACKPOT);
        QueueNotification(SOUND_EFFECT_VP_JACKPOT, 10);
        if (switchIndex == 0) Saucer1ScheduledEject = CurrentTime + 10000;
        else Saucer2ScheduledEject = CurrentTime + 10000;
      }

      StartScoreAnimation(award);
      SpinnerMultiballDisplayTime = CurrentTime;

      // Reset jackpot value back to base once both saucers eject
      if (secondSaucerHitDuringHold) {
        SpinnerMultiballJackpotValue = SPINNER_MULTIBALL_JACKPOT_VALUE;
        SpinnerMultiballJackpotMultiplier = 1;
      }

      } else {


      // Have to request eject before spotting standup target
      // or else the eject will fail based on locks
      if (DEBUG_MESSAGES) {
        Serial.write("default = eject and spot (when applicable)\n");
      }
      EjectUnlockedBall(switchIndex);

      if (NumTiltWarnings <= MaxTiltWarnings) {
        // Set to (switchIndex == 0) for SW_SAUCER_1 only,
        // (switchIndex == 1) for SW_SAUCER_2 only, or true for both.
        boolean validateOnSaucer = true;

        if (BallFirstSwitchHitTime != 0 || validateOnSaucer) {
          CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 1000;
          PlaySoundEffect(SOUND_EFFECT_SAUCER_REJECTED);
          if (NumberOfBallsInPlay < 2) SpotStandupTarget(switchIndex);
          if (switchIndex == 0) LastSaucer1Hit = CurrentTime;
          else LastSaucer2Hit = CurrentTime;
          LastSwitchHitTime = CurrentTime;
          if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
        }
      }
    }
  } else {
    if (DEBUG_MESSAGES) {
      Serial.write("Handling saucer outside of game play\n");
    }
  }
}

boolean AwardCombo(byte comboFlag) {

  if ( (CombosAchieved[CurrentPlayer]&comboFlag)==0 ) {
    CombosAchieved[CurrentPlayer] |= comboFlag;
    byte numCombos = CountBits(CombosAchieved[CurrentPlayer]);
    StartScoreAnimation(10000 * ((unsigned long)numCombos) * PlayfieldMultiplier);
    QueueNotification(SOUND_EFFECT_VP_COMBO_1 + (numCombos-1), 5);

    if (comboFlag & (COMBO_LEFT_TO_2BANK | COMBO_LEFT_TO_LOOP | COMBO_LEFT_TO_SPINNER | COMBO_LEFT_TO_RIGHT)) {
      LastLeftInlane = 0;
    } else {
      LastRightInlane = 0;
    }

    if (numCombos==3) {
      HoldoverAwards[CurrentPlayer] |= HOLDOVER_BONUS_X;
      QueueNotification(SOUND_EFFECT_VP_BONUS_X_HELD, 5);
    } else if (numCombos==6) {
      HoldoverAwards[CurrentPlayer] |= HOLDOVER_TIMER_MULTIPLIER;
      QueueNotification(SOUND_EFFECT_VP_TIMERS_DOUBLED, 5);
    } else if (numCombos==8) {
      FeaturesCompleted[CurrentPlayer] |= FEATURE_ALL_COMBOS;
      unsigned long bonusCollect = (unsigned long)Bonus[CurrentPlayer] * (unsigned long)BonusX[CurrentPlayer] * 1000;
      StartScoreAnimation(bonusCollect);
      PlaySoundEffect(SOUND_EFFECT_BONUS_COLLECT);
    }
    
    return true;    
  }

  // Player has already gotten this combo
  return false;  
}


int HandleSystemSwitches(int curState, byte switchHit) {
  int returnState = curState;
  switch (switchHit) {
    case SW_SELF_TEST_SWITCH:
      returnState = MACHINE_STATE_TEST_LAMPS;
      SetLastSelfTestChangedTime(CurrentTime);
      break;
    case SW_COIN_1:
    case SW_COIN_2:
    case SW_COIN_3:
      AddCoinToAudit(SwitchToChuteNum(switchHit));
      AddCoin(SwitchToChuteNum(switchHit));
      break;
    case SW_CREDIT_RESET:
      if (MachineState == MACHINE_STATE_COUNTDOWN_BONUS) {
        CountdownBonusHurryUp = true;
      } else if (MachineState == MACHINE_STATE_MATCH_MODE) {
        if (AddPlayer(true)) {
          returnState = MACHINE_STATE_INIT_GAMEPLAY;
        }
      } else {
        CreditResetPressStarted = CurrentTime;
      }
      break;
    case SW_OUTHOLE:
      MoveBallFromOutholeToRamp(true);
      break;
    case SW_PLUMB_TILT:
      if (IdleMode != IDLE_MODE_BALL_SEARCH && (CurrentTime - LastTiltWarningTime) > TILT_WARNING_DEBOUNCE_TIME) {
        LastTiltWarningTime = CurrentTime;
        NumTiltWarnings += 1;
        if (NumTiltWarnings > MaxTiltWarnings) {
          BallDrainPitchDropActive = false;
          ValkyrieWarpActive = false;
          ValkyrieWarpExitMode = false;
          Audio.SetSampleRateOffset(0);
          Audio.StopAllAudio();
          ActiveBaseSong = 0;
          BaseSongPaused = false;
          ClearCalloutQueue();
          FrenzySpinnerAnimStart = 0;
          FrenzySpinnerAnimEnd = 0;
          // Note: Saucer1ScheduledEject / Saucer2ScheduledEject are not cleared here.
          // The disabled solenoid stack blocks any kick on expiry, though saucerHoldingBall
          // stays true in ManageGameMode() until those timestamps pass.
          RPU_DisableSolenoidStack();
          RPU_SetDisableFlippers(true);
          RPU_TurnOffAllLamps();
          RPU_SetLampState(LAMP_HEAD_TILT, 1);
        }
        PlaySoundEffect(SOUND_EFFECT_TILT_WARNING);
      }
      break;
  }

  return returnState;
}


void SpotReturnLane() {
  for (byte count = 0; count < 4; count++) {
    byte laneMask = (0x01 << count);
    if ((ReturnLaneStatus[CurrentPlayer] & laneMask) == 0) {
      ReturnLaneStatus[CurrentPlayer] |= laneMask;
      PlaySoundEffect(SOUND_EFFECT_INLANE);
      break;
    }
  }
}

void ResetAllDropTargetBanks(unsigned long baseDelayMs, boolean onlyIfDown, boolean forceReset = true) {
  if (!onlyIfDown || DropTargets1.GetStatus(false)) DropTargets1.ResetDropTargets(CurrentTime + baseDelayMs, forceReset);
  if (!onlyIfDown || DropTargets2.GetStatus(false)) DropTargets2.ResetDropTargets(CurrentTime + baseDelayMs + 250, forceReset);
  if (!onlyIfDown || DropTargets3.GetStatus(false)) DropTargets3.ResetDropTargets(CurrentTime + baseDelayMs + 500, forceReset);
  DropTargetResetTime[0] = 0;
  DropTargetResetTime[1] = 0;
  DropTargetResetTime[2] = 0;
}

void CompleteDropSequence() {
  DropSequencesCompleted[CurrentPlayer] += 1;
  if (!BonusTimeEarned[CurrentPlayer] && DropSequencesUntilBonusTime > 0 && DropSequencesCompleted[CurrentPlayer] >= DropSequencesUntilBonusTime) {
    BonusTimeEarned[CurrentPlayer] = true;
    QueueNotification(SOUND_EFFECT_VP_BONUS_TIME_EARNED, 8);
  }
}

boolean HandleDropTarget(byte bankNum, byte switchHit) {

  DropTargetBank *curBank;
  if (bankNum==0) curBank = &DropTargets1;
  else if (bankNum==1) curBank = &DropTargets2;
  else if (bankNum==2) curBank = &DropTargets3;
  else return false;

  byte result;
  unsigned long numTargetsDown = 0;
  result = curBank->HandleDropTargetHit(switchHit);
  numTargetsDown = (unsigned long)CountBits(result);

  if (numTargetsDown==0) return false; // dupe hit -- ignore

  AddToBonus(numTargetsDown);

  boolean centerTargetHit = (switchHit == SW_DROP_1_2 || switchHit == SW_DROP_2_2 || switchHit == SW_DROP_3_2);

  if (centerTargetHit && ExtraBallLit[CurrentPlayer] && bankNum == ExtraBallBank[CurrentPlayer]) {
    if (AwardExtraBall()) {
      ExtraBallLit[CurrentPlayer] = false;
    }
  }

  if (StormMultiballRunning) {
    CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 1000;
    boolean cleared = curBank->CheckIfBankCleared();
    if (cleared) {
      SpotReturnLane();
      // Check to see if all are cleared
      if (DropTargets1.CheckIfBankCleared() && DropTargets2.CheckIfBankCleared() && DropTargets3.CheckIfBankCleared()) {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 2 * DROP_TARGET_JACKPOT_VALUE;
        PlaySoundEffect(SOUND_EFFECT_JACKPOT);
        QueueNotification(SOUND_EFFECT_VP_DOUBLE_JACKPOT, 6);
        FeaturesCompleted[CurrentPlayer] |= FEATURE_JACKPOT_AWARDED;
        DropTargetResetTime[0] = 2000 + CurrentTime;
        DropTargetResetTime[1] = 4000 + CurrentTime;
        DropTargetResetTime[2] = 6000 + CurrentTime;
      } else {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 5000;
        PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_STORM_CLEARED);
      }

    } else {
      PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_STORM_HIT);
    }


  } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_IN_ORDER) {
    CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 100;

    if (DropTargetRoaming[CurrentPlayer] && bankNum == DropTargetStage[CurrentPlayer]) {
      DropTargetRoaming[CurrentPlayer] = false;
      DropTargetBanksCleared[CurrentPlayer] = 0;
      DropTargetDirection[CurrentPlayer] = 1;

      if (bankNum != 0 && DropTargets1.GetStatus(false)) {
        DropTargets1.ResetDropTargets(CurrentTime + 250, true);
        DropTargetResetTime[0] = 0;
      }
      if (bankNum != 1 && DropTargets2.GetStatus(false)) {
        DropTargets2.ResetDropTargets(CurrentTime + 500, true);
        DropTargetResetTime[1] = 0;
      }
      if (bankNum != 2 && DropTargets3.GetStatus(false)) {
        DropTargets3.ResetDropTargets(CurrentTime + 750, true);
        DropTargetResetTime[2] = 0;
      }
    }

    boolean cleared = curBank->CheckIfBankCleared();
    if (cleared) {
      SpotReturnLane();
      if (!DropTargetRoaming[CurrentPlayer] && bankNum==DropTargetStage[CurrentPlayer]) {
        DropTargetBanksCleared[CurrentPlayer] += 1;
        if (DropTargetBanksCleared[CurrentPlayer] < 3) {
          DropTargetStage[CurrentPlayer] = (DropTargetStage[CurrentPlayer] + 3 + DropTargetDirection[CurrentPlayer]) % 3;
          curBank->ResetDropTargets(CurrentTime + 500, true);
          DropTargetResetTime[bankNum] = 0;
          PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_STAGE_COMPLETE);
          if (DropTargetBanksCleared[CurrentPlayer] == 2 && !IsAnyMultiballRunning()) {
            QueueFeatureReadyCallout(SOUND_EFFECT_VP_DROP_TARGET_FRENZY_READY, 4);
          }
        } else {
          CompleteDropSequence();
          FeaturesCompleted[CurrentPlayer] |= FEATURE_DROP_TARGET_FRENZY;
          CheckFeatureExtraBall();
          DropTargetStage[CurrentPlayer] = 0;
          DropTargetBanksCleared[CurrentPlayer] = 0;
          DropTargetMode[CurrentPlayer] = DROP_TARGETS_FRENZY;
          IncreasePlayfieldMultiplier(DROP_TARGET_FRENZY_TIME);
          unsigned long timerMultiplier = 1;
          if (HoldoverAwards[CurrentPlayer]&HOLDOVER_TIMER_MULTIPLIER) timerMultiplier = 2;
          if (SpinnerFrenzyEndTime) {
            DropTargetFrenzyEndTime = SpinnerFrenzyEndTime + DROP_TARGET_FRENZY_TIME * timerMultiplier;
            SpinnerFrenzyEndTime = DropTargetFrenzyEndTime;
          } else {
            DropTargetFrenzyEndTime = CurrentTime + DROP_TARGET_FRENZY_TIME * timerMultiplier;
          }
          DropTargets3.ResetDropTargets(CurrentTime + 250, true);
          if (DropTargets2.GetStatus(false)) DropTargets2.ResetDropTargets(CurrentTime + 500, true);
          if (DropTargets1.GetStatus(false)) DropTargets1.ResetDropTargets(CurrentTime + 750, true);
          DropTargetResetTime[0] = 0;
          DropTargetResetTime[1] = 0;
          DropTargetResetTime[2] = 0;
          PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_MODE_COMPLETE);
          QueueNotification(SOUND_EFFECT_VP_DROP_TARGET_FRENZY, 8);
          if (!IsAnyMultiballRunning()) {
            PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_DROP_FRENZY);
          }
        }
      } else {
        curBank->ResetDropTargets(CurrentTime + 500, true);
        DropTargetResetTime[bankNum] = 0;
        PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_RESET);
      }
    } else {
      PlaySoundEffect(SOUND_EFFECT_LIGHTNING_1 + CurrentTime%12);
    }

  } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_FRENZY) {
    CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 2500;
    boolean cleared = curBank->CheckIfBankCleared();
    if (cleared) {
      SpotReturnLane();
      curBank->ResetDropTargets(CurrentTime + 500, true);
      DropTargetResetTime[bankNum] = 0;
      PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_RESET);
    } else {
      if (DropTargetResetTime[bankNum]==0) DropTargetResetTime[bankNum] = 3000 + CurrentTime;
      PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_VALUE_HIT);
      FrenzyDropLastHit = CurrentTime;
    }
  } else if (DropTargetMode[CurrentPlayer]>=DROP_TARGETS_JACKPOT) {

    if (DropTargetRoaming[CurrentPlayer] && bankNum == DropTargetStage[CurrentPlayer]) {
      DropTargetRoaming[CurrentPlayer] = false;
      DropTargetBanksCleared[CurrentPlayer] = 0;
      DropTargetDirection[CurrentPlayer] = 1;

      if (bankNum != 0 && DropTargets1.GetStatus(false)) {
        DropTargets1.ResetDropTargets(CurrentTime + 250, true);
        DropTargetResetTime[0] = 0;
      }
      if (bankNum != 1 && DropTargets2.GetStatus(false)) {
        DropTargets2.ResetDropTargets(CurrentTime + 500, true);
        DropTargetResetTime[1] = 0;
      }
      if (bankNum != 2 && DropTargets3.GetStatus(false)) {
        DropTargets3.ResetDropTargets(CurrentTime + 750, true);
        DropTargetResetTime[2] = 0;
      }
    }

    if (!DropTargetRoaming[CurrentPlayer] && bankNum==DropTargetStage[CurrentPlayer]) {
      CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 1000;

      boolean cleared = curBank->CheckIfBankCleared();
      if (cleared) {
        SpotReturnLane();
        DropTargetBanksCleared[CurrentPlayer] += 1;

        if (DropTargetBanksCleared[CurrentPlayer] < 3) {
          DropTargetStage[CurrentPlayer] = (DropTargetStage[CurrentPlayer] + 3 + DropTargetDirection[CurrentPlayer]) % 3;
          DropTargetResetTime[bankNum] = 0;
        } else {
          CompleteDropSequence();
          DropTargetStage[CurrentPlayer] = 0;
          DropTargetBanksCleared[CurrentPlayer] = 0;
          DropTargetRoaming[CurrentPlayer] = true;
          DropTargetRoamLastSwitch = CurrentTime;
          if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_JACKPOT) {
            PlaySoundEffect(SOUND_EFFECT_JACKPOT);
            QueueNotification(SOUND_EFFECT_VP_JACKPOT, 10);
            FeaturesCompleted[CurrentPlayer] |= FEATURE_JACKPOT_AWARDED;
            StartScoreAnimation(PlayfieldMultiplier * DROP_TARGET_JACKPOT_VALUE);
            DropTargetMode[CurrentPlayer] += 1;
          } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_DOUBLE_JACKPOT) {
            PlaySoundEffect(SOUND_EFFECT_JACKPOT);
            QueueNotification(SOUND_EFFECT_VP_DOUBLE_JACKPOT, 10);
            StartScoreAnimation(PlayfieldMultiplier * 2 * DROP_TARGET_JACKPOT_VALUE);
            DropTargetMode[CurrentPlayer] += 1;
          } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_SUPER_JACKPOT) {
            PlaySoundEffect(SOUND_EFFECT_JACKPOT);
            QueueNotification(SOUND_EFFECT_VP_SUPER_JACKPOT, 10);
            StartScoreAnimation(PlayfieldMultiplier * 5 * DROP_TARGET_JACKPOT_VALUE);
            DropTargetMode[CurrentPlayer] += 1;
          } else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_MEGA_JACKPOT) {
            PlaySoundEffect(SOUND_EFFECT_JACKPOT);
            QueueNotification(SOUND_EFFECT_VP_MEGA_JACKPOT, 10);
            StartScoreAnimation(PlayfieldMultiplier * 10 * DROP_TARGET_JACKPOT_VALUE);
            DropTargetMode[CurrentPlayer] = 0;
          }

          ResetAllDropTargetBanks(250, true);
        }

      } else {
        PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_HIT);

        if (DropTargetMode[CurrentPlayer]>DROP_TARGETS_JACKPOT) {
          unsigned long resetTime = 20000; // DROP_TARGETS_DOUBLE_JACKPOT
          if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_SUPER_JACKPOT) resetTime = 15000;
          else if (DropTargetMode[CurrentPlayer]==DROP_TARGETS_MEGA_JACKPOT) resetTime = 10000;

          DropTargetResetTime[bankNum] = CurrentTime + resetTime;
        }


      }

    } else {
      CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 250;
      if (curBank->CheckIfBankCleared()) {
        curBank->ResetDropTargets(CurrentTime + 500, true);
        DropTargetResetTime[bankNum] = 0;
        PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_RESET);
      } else {
        PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_HIT);
      }
    }
  }



  return true;
}


void HandleSpinnerMultiball() {
  if (FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_MULTIBALL) return;
  if (PlayerLockStatus[CurrentPlayer] & LOCK_2_ENGAGED) {
    TotalSpins[CurrentPlayer] += 1;
    ShowSpinsInDisplay(SpinnerMaxGoal[CurrentPlayer] - TotalSpins[CurrentPlayer]);

    // SpinnerMaxGoal starts in 25..125 and steps by +25 only while < 226 (max 250),
    // so TotalSpins resets before reaching byte overflow.
    if (TotalSpins[CurrentPlayer] == SpinnerMaxGoal[CurrentPlayer]) {
      FeaturesCompleted[CurrentPlayer] |= FEATURE_SPINNER_MULTIBALL;
      CheckFeatureExtraBall();
      SpinsLastSetTime = 0;
      TotalSpins[CurrentPlayer] = 0;
      SpinnerMultiballDoubleJackpotReady = false;
      if (SpinnerMaxGoal[CurrentPlayer] < 226) SpinnerMaxGoal[CurrentPlayer] += 25;
      QueueNotification(SOUND_EFFECT_VP_SPINNER_MULTIBALL_START, 10);
      QueueFeatureReadyCallout(SOUND_EFFECT_VP_SHOOT_SAUCERS, 9);

      // Intentionally called once per multiplier step (+1X and +15s per call, capped at 4X).
      IncreasePlayfieldMultiplier(15000);
      IncreasePlayfieldMultiplier(15000);

      ReleaseLockedBall(1);
      byte ballsAccountedFor = NumberOfBallsLocked + CountBallsInTrough();
      NumberOfBallsInPlay = (TotalBallsLoaded > ballsAccountedFor) ? (TotalBallsLoaded - ballsAccountedFor) : 2;

      // Relinquish locked standups
      StandupHits[CurrentPlayer] &= ~STANDUPS_FOR_LOCK_2;

      SpinnerMultiballRunning = true;
      if (MultiballBallSave) {
        BallSaveEndTime = CurrentTime + ((unsigned long)BallSaveNumSeconds) * 1000;
      }
      SpinnerMultiballJackpotReady = true;
      PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_MULTIBALL);
    }
  }
}



void HandleLoopMultiball() {
  if ((PlayerLockStatus[CurrentPlayer] & LOCK_1_ENGAGED) &&
      !(FeaturesCompleted[CurrentPlayer] & FEATURE_LOOP_MULTIBALL)) {
    LoopMultiballCounter += 1;
    LoopMultiballCountChangedTime = CurrentTime;

    if (LoopMultiballCounter==LoopMulitballGoal[CurrentPlayer]) {
      FeaturesCompleted[CurrentPlayer] |= FEATURE_LOOP_MULTIBALL;
      CheckFeatureExtraBall();
      LoopMulitballGoal[CurrentPlayer] += 1;
      if (LoopMulitballGoal[CurrentPlayer]>9) LoopMulitballGoal[CurrentPlayer] = 9;

      QueueNotification(SOUND_EFFECT_VP_LOOP_MULTIBALL_START, 10);
      QueueFeatureReadyCallout(SOUND_EFFECT_VP_SHOOT_UPPER_TARGETS, 9);

      // Intentionally called once per multiplier step (+1X and +15s per call, capped at 4X).
      IncreasePlayfieldMultiplier(15000);
      IncreasePlayfieldMultiplier(15000);
      ReleaseLockedBall(0);
      // Relinquish locked standups
      StandupHits[CurrentPlayer] &= ~STANDUPS_FOR_LOCK_1;

      LoopMultiballRunning = true;
      if (MultiballBallSave) {
        BallSaveEndTime = CurrentTime + ((unsigned long)BallSaveNumSeconds)*1000;
      }
      LoopMultiballJackpotReady = false;
      PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_MULTIBALL);
    }
  } else if (LoopMultiballRunning) {
    if (LoopMultiballJackpotReady) {
      LoopMultiballJackpotReady = false;
      PlaySoundEffect(SOUND_EFFECT_JACKPOT);
      if (Saucer1ScheduledEject) {
        QueueNotification(SOUND_EFFECT_VP_MEGA_JACKPOT, 10);
        StartScoreAnimation( ((unsigned long)LoopMulitballGoal[CurrentPlayer]) * PlayfieldMultiplier * 10 * LOOP_AND_SPINNER_JACKPOT_VALUE );
      } else {
        QueueNotification(SOUND_EFFECT_VP_JACKPOT, 9);
        FeaturesCompleted[CurrentPlayer] |= FEATURE_JACKPOT_AWARDED;
        StartScoreAnimation( ((unsigned long)LoopMulitballGoal[CurrentPlayer]) * PlayfieldMultiplier * LOOP_AND_SPINNER_JACKPOT_VALUE );
      }
    }
  }
}


void HandleLoopSpinnerAlternation(byte switchHit) {

  byte numAlternationsNeeded = 6 + AlternationMode[CurrentPlayer]*2;

  if (SpinnerFrenzyEndTime || (FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_FRENZY)) return;

  if ( (LoopSpinnerAlternation%2)==0 ) {
    // only way to advance is to hit the loop
    if (switchHit==SW_LOOP) {
      LoopSpinnerAlternation += 1;
      PlaySoundEffect(SOUND_EFFECT_ALTERNATION_ADVANCE);
      if (LoopSpinnerAlternation == (numAlternationsNeeded - 1) && !IsAnyMultiballRunning()) {
        QueueFeatureReadyCallout(SOUND_EFFECT_VP_SPINNER_FRENZY_READY, 4);
      }
    }
  } else {
    // only way to advance is to hit the spinner
    if (switchHit==SW_SPINNER) {
      LoopSpinnerAlternation += 1;
      PlaySoundEffect(SOUND_EFFECT_ALTERNATION_ADVANCE);
      SpinnerLitEndTime = CurrentTime + 5000;
      if (LoopSpinnerAlternation == (numAlternationsNeeded - 1) && !IsAnyMultiballRunning()) {
        QueueFeatureReadyCallout(SOUND_EFFECT_VP_SPINNER_FRENZY_READY, 4);
      }
    }
  }

  if (LoopSpinnerAlternation==numAlternationsNeeded) {
    FeaturesCompleted[CurrentPlayer] |= FEATURE_SPINNER_FRENZY;
    CheckFeatureExtraBall();
    LoopSpinnerAlternation = 0;
    if (FrenzySpinnerAnimEnd == 0) FrenzySpinnerAnimStart = CurrentTime;
    FrenzySpinnerAnimEnd = CurrentTime + 600;
    QueueNotification(SOUND_EFFECT_VP_SPINNER_FRENZY, 10);
    if (!IsAnyMultiballRunning()) {
      PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_SPINNER_FRENZY);
    }
    
    unsigned long timerMultiplier = 1;
    if (HoldoverAwards[CurrentPlayer]&HOLDOVER_TIMER_MULTIPLIER) timerMultiplier = 2;
    if (DropTargetFrenzyEndTime) {
      SpinnerFrenzyEndTime = DropTargetFrenzyEndTime + SPINNER_FRENZY_TIME * timerMultiplier;
      DropTargetFrenzyEndTime = SpinnerFrenzyEndTime;
    } else {
      SpinnerFrenzyEndTime = CurrentTime + SPINNER_FRENZY_TIME * timerMultiplier;
    }

    IncreasePlayfieldMultiplier(SPINNER_FRENZY_TIME);
  }
}


// Hold off Wizard Mode qualification and new ball locks once all 5 eligible features
// are complete until any active frenzy or multiball finishes.
boolean WaitingForFifthFeatureToEnd() {
  return (CountBits(FeaturesCompleted[CurrentPlayer] & ELIGIBLE_EB_FEATURES) >= 5) &&
         IsAnyEligibleFeatureActive();
}

void UpdateLocksBasedOnStandups(unsigned int startingHits) {

  boolean multiballRunning = IsAnyMultiballRunning();

  // Check to see if either lock is ready or engaged now
  if ( (startingHits&STANDUPS_FOR_LOCK_1)!=STANDUPS_FOR_LOCK_1 && (StandupHits[CurrentPlayer]&STANDUPS_FOR_LOCK_1)==STANDUPS_FOR_LOCK_1 ) {
    // Lock one is now ready/engaged
    if ( !(PlayerLockStatus[CurrentPlayer]&LOCK_1_ENGAGED) && !(PlayerLockStatus[CurrentPlayer]&LOCK_1_AVAILABLE) ) {
      // --- START OF STEP 2 FIX (LOCK 1) ---
      if ((MachineLocks&LOCK_1_ENGAGED) && !multiballRunning) {
        // Ball is already there during single-ball play, so announce lock
        QueueNotification(SOUND_EFFECT_VP_BALL_1_LOCKED, 10);
        LockBall(0);
        QueueLockFeatureAvailableCallout(0);
      } else {
        // Announce lock ready (or silently qualify if multiball is active)
        if (!multiballRunning) QueueFeatureReadyCallout(SOUND_EFFECT_VP_LOCK_1_READY, 10);
        PlayerLockStatus[CurrentPlayer] |= LOCK_1_AVAILABLE;
      }
      // --- END OF STEP 2 FIX (LOCK 1) ---
      LoopMultiballCounter = 0;
    }

    for (byte count=2; count<7; count++) {
      StandupFlashEndTime[count] = CurrentTime + 5000;
    }

  }

  if ( (startingHits&STANDUPS_FOR_LOCK_2)!=STANDUPS_FOR_LOCK_2 && (StandupHits[CurrentPlayer]&STANDUPS_FOR_LOCK_2)==STANDUPS_FOR_LOCK_2 ) {
    // Lock two is now ready/engaged
    if ( !(PlayerLockStatus[CurrentPlayer]&LOCK_2_ENGAGED) && !(PlayerLockStatus[CurrentPlayer]&LOCK_2_AVAILABLE) ) {
      // --- START OF STEP 2 FIX (LOCK 2) ---
      if ((MachineLocks&LOCK_2_ENGAGED) && !multiballRunning) {
        // Ball is already there during single-ball play, so announce lock
        QueueNotification(SOUND_EFFECT_VP_BALL_2_LOCKED, 10);
        LockBall(1);
        QueueLockFeatureAvailableCallout(1);
      } else {
        // Announce lock ready (or silently qualify if multiball is active)
        if (!multiballRunning) QueueFeatureReadyCallout(SOUND_EFFECT_VP_LOCK_2_READY, 10);
        PlayerLockStatus[CurrentPlayer] |= LOCK_2_AVAILABLE;
      }
      // --- END OF STEP 2 FIX (LOCK 2) ---
      TotalSpins[CurrentPlayer] = 0;
    }
    for (byte count=0; count<2; count++) {
      StandupFlashEndTime[count] = CurrentTime + 5000;
    }
    for (byte count=7; count<9; count++) {
      StandupFlashEndTime[count] = CurrentTime + 5000;
    }
  }

}



void SpotStandupTarget(byte targetBank) {
  if (WaitingForFifthFeatureToEnd()) return;
  if (!WizardModeReady[CurrentPlayer]) {
    if (FeaturesCompleted[CurrentPlayer] & FEATURE_STORM_MULTIBALL) return;
    if ((FeaturesCompleted[CurrentPlayer] & FEATURE_LOOP_MULTIBALL) && targetBank==0) return;
    if ((FeaturesCompleted[CurrentPlayer] & FEATURE_SPINNER_MULTIBALL) && targetBank==1) return;
  }
  if (targetBank==0 && (StandupHits[CurrentPlayer]&STANDUPS_FOR_LOCK_1)==STANDUPS_FOR_LOCK_1) return;
  if (targetBank==1 && (StandupHits[CurrentPlayer]&STANDUPS_FOR_LOCK_2)==STANDUPS_FOR_LOCK_2) return;

  unsigned short startingHits = StandupHits[CurrentPlayer];
  unsigned int targetsNeeded = STANDUPS_FOR_LOCK_1;
  if (targetBank==1) targetsNeeded = STANDUPS_FOR_LOCK_2;
  unsigned int curTargets = StandupHits[CurrentPlayer];

  byte spotIndex = 0xFF;
  for (byte count=0; count<9; count++) {
    if ( (targetsNeeded & 0x01) && (curTargets & 0x01)==0) {
      spotIndex = count;
      break;
    }

    targetsNeeded /= 2;
    curTargets /= 2;
  }

  if (spotIndex!=0xFF) {
    StandupHits[CurrentPlayer] |= (0x01<<spotIndex);
    StandupFlashEndTime[spotIndex] = CurrentTime + 5000;
    
    if (targetBank==0 && (StandupHits[CurrentPlayer]&STANDUPS_FOR_LOCK_1)==STANDUPS_FOR_LOCK_1) {
      for (byte count=2; count<7; count++) {
        StandupFlashEndTime[count] = CurrentTime + 5000;
      }
    }
    if (targetBank==1 && (StandupHits[CurrentPlayer]&STANDUPS_FOR_LOCK_2)==STANDUPS_FOR_LOCK_2) {
      for (byte count=0; count<2; count++) {
        StandupFlashEndTime[count] = CurrentTime + 5000;
      }
      for (byte count=7; count<9; count++) {
        StandupFlashEndTime[count] = CurrentTime + 5000;
      }
    }

    UpdateLocksBasedOnStandups(startingHits);
  }
}


void HandleStandupTarget(byte switchHit) {
  byte targetIndex = 255;
  switch (switchHit) {
    case SW_TARGET_1: targetIndex = 0; break;
    case SW_TARGET_2: targetIndex = 1; break;
    case SW_TARGET_3: targetIndex = 2; break;
    case SW_TARGET_4: targetIndex = 3; break;
    case SW_TARGET_5: targetIndex = 4; break;
    case SW_TARGET_6: targetIndex = 5; break;
    case SW_TARGET_7: targetIndex = 6; break;
    case SW_TARGET_8: targetIndex = 7; break;
    case SW_TARGET_9: targetIndex = 8; break;
    default: return;
  }

  unsigned short startingHits = StandupHits[CurrentPlayer];
  unsigned int targetBit = STANDUP_1 << targetIndex;
  unsigned long targetAlreadyFlashingMultiplier = (StandupFlashEndTime[targetIndex]) ? 2 : 1;
  StandupFlashEndTime[targetIndex] = CurrentTime + 2000;

  if (BonusTimeValkyrieActive && !BonusTimeExpired) {
    if (BallFirstSwitchHitTime != 0 &&
        targetIndex == BonusTimeValkyrieTarget &&
        (BonusTimeValkyrieLastHit == 0 || (CurrentTime - BonusTimeValkyrieLastHit) > 250)) {
      BonusTimeValkyrieLastHit = CurrentTime;
      BonusTimeValkyrieHits += 1;
      PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_VALUE_HIT);
      FrenzyDropLastHit = CurrentTime;
      ValkyrieWarpActive = true;
      ValkyrieWarpExitMode = (BonusTimeValkyrieHits >= 3);
      ValkyrieWarpStart = CurrentTime;
      ValkyrieWarpLastStep = 0;
      if (BonusTimeValkyrieHits >= 3) {
        BonusTimeValkyrieActive = false;
        // Clear BonusTimeActive BEFORE calling StartScoreAnimation() below:
        // both StartScoreAnimation() and the end-of-loop score freeze in
        // RunGamePlayMode() guard on BonusTimeActive, so clearing it first
        // lets the 25,000 * PlayfieldMultiplier reward queue and pay out on
        // top of BonusTimeSavedScore instead of being ignored or clamped.
        BonusTimeActive = false;
        BonusTimeExpired = false;
        BonusTimeEndTime = 0;
        BonusTimeValkyrieHits = 0;
        TimerLastSetTime = 0;
        LastTimerValueShown = 0;
        LastBonusValueShown = 0;
        ShowBonusInDisplay();
        BallSaveEndTime = 0;
        PlaySoundEffect(SOUND_EFFECT_JACKPOT);
        if (CurrentTime + JACKPOT_CALLOUT_DELAY_MS > NextCalloutAllowedTime) {
          NextCalloutAllowedTime = CurrentTime + JACKPOT_CALLOUT_DELAY_MS;
        }
        QueueNotification(SOUND_EFFECT_VP_RETURN_TO_VALHALLA, 10);
        StartScoreAnimation(PlayfieldMultiplier * 25000);
        RestoreBackgroundSong();
      }
    } else {
      PlaySoundEffect(SOUND_EFFECT_STANDUP);
    }
    return;
  }

  if (GameMode==GAME_MODE_SKILL_SHOT && !BonusTimeActive && SkillShotTarget==targetIndex) {
    QueueNotification(SOUND_EFFECT_VP_SKILL_SHOT, 6);
    StartScoreAnimation(PlayfieldMultiplier * ((unsigned long)CurrentBallInPlay) * 25000);
    for (byte count=2; count<7; count++) {
      StandupFlashEndTime[count] = CurrentTime + 4000;
    }
  }


  if (StandupHits[CurrentPlayer]&targetBit) {
    // Already hit this one
    CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 1000 * targetAlreadyFlashingMultiplier;
    PlaySoundEffect(SOUND_EFFECT_STANDUP_LIT);

    // If we hit a lit target w/storm ready, start storm
    if (StormMultiballReady[CurrentPlayer]) {
      FeaturesCompleted[CurrentPlayer] |= FEATURE_STORM_MULTIBALL;
      StormMultiballRunning = true;
      QueueNotification(SOUND_EFFECT_VP_STORM_MULTIBALL_START, 10);
      QueueFeatureReadyCallout(SOUND_EFFECT_VP_SHOOT_DROP_TARGETS, 9);
      CheckFeatureExtraBall();

      // Intentionally called once per multiplier step (+1X and +15s per call, capped at 4X).
      IncreasePlayfieldMultiplier(15000);
      IncreasePlayfieldMultiplier(15000);
      IncreasePlayfieldMultiplier(15000);
      ReleaseLockedBall(0);
      ReleaseLockedBall(1);
      // Relinquish locked standups
      StandupHits[CurrentPlayer] &= ~STANDUPS_FOR_LOCK_1;
      StandupHits[CurrentPlayer] &= ~STANDUPS_FOR_LOCK_2;

      // Reset drops
      ResetAllDropTargetBanks(250, true);

      StormMultiballReady[CurrentPlayer] = false;
      if (MultiballBallSave) {
        BallSaveEndTime = CurrentTime + ((unsigned long)BallSaveNumSeconds)*1000;
      }
      PlayBackgroundSong(SOUND_EFFECT_BACKGROUND_MULTIBALL);
    }
  } else {
    // Hitting target for first time
    CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 100 * targetAlreadyFlashingMultiplier;
    PlaySoundEffect(SOUND_EFFECT_STANDUP);
    if (!WaitingForFifthFeatureToEnd()) {
      StandupHits[CurrentPlayer] |= targetBit;
      UpdateLocksBasedOnStandups(startingHits);
    }
  }
  
}


void HandleGamePlaySwitches(byte switchHit) {

  if (MachineState!=MACHINE_STATE_NORMAL_GAMEPLAY) return;

  switch (switchHit) {

    case SW_LEFT_SLING_BOTTOM:
    case SW_RIGHT_SLING_BOTTOM:
      if (CurrentTime < (BallSearchSolenoidFireTime[BALL_SEARCH_LEFT_SLING_INDEX] + 150)) break;
      if (CurrentTime < (BallSearchSolenoidFireTime[BALL_SEARCH_RIGHT_SLING_INDEX] + 150)) break;
      CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 10;
    PlaySoundEffect(SOUND_EFFECT_SLING_SHOT);
    if (ExtraBallLit[CurrentPlayer]) {
      ExtraBallBank[CurrentPlayer] = (ExtraBallBank[CurrentPlayer] + 1) % 3;
    }
    LastSwitchHitTime = CurrentTime;
    if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
    break;

    case SW_LEFT_SLING_TOP:
    case SW_RIGHT_SLING_TOP:
      CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 10;
      PlaySoundEffect(SOUND_EFFECT_SLING_SHOT);
      if (ExtraBallLit[CurrentPlayer]) {
        ExtraBallBank[CurrentPlayer] = (ExtraBallBank[CurrentPlayer] + 1) % 3;
      }
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_DROP_1_1:
    case SW_DROP_1_2:
    case SW_DROP_1_3:
      // Upper drop bank intentionally resets consecutive Loop Multiball progress
      // and re-lights the Loop Multiball jackpot. Safe to set outside Loop Multiball:
      // all readers check LoopMultiballRunning first, and starting Loop Multiball resets it to false.
      if (HandleDropTarget(0, switchHit)) {
        LoopMultiballCounter = 0;
        LoopMultiballJackpotReady = true;
        if (LastRightInlane) AwardCombo(COMBO_RIGHT_TO_UPPER);
        LastSwitchHitTime = CurrentTime;
        if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      }
      break;

    case SW_DROP_2_1:
    case SW_DROP_2_2:
    case SW_DROP_2_3:
      if (HandleDropTarget(1, switchHit)) {
        if (LastLeftInlane) AwardCombo(COMBO_LEFT_TO_2BANK);
        else if (LastRightInlane) AwardCombo(COMBO_RIGHT_TO_2BANK);
        LastSwitchHitTime = CurrentTime;
        if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      }
      break;

    case SW_DROP_3_1:
    case SW_DROP_3_2:
    case SW_DROP_3_3:
      if (HandleDropTarget(2, switchHit)) {
        LastSwitchHitTime = CurrentTime;
        if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      }
      break;

    case SW_TARGET_1:
    case SW_TARGET_2:
    case SW_TARGET_3:
    case SW_TARGET_4:
    case SW_TARGET_5:
    case SW_TARGET_6:
    case SW_TARGET_7:
      // Upper standups (1-7) intentionally reset consecutive Loop Multiball progress
      // and re-light the Loop Multiball jackpot; lower standups (8-9) do not.
      LoopMultiballCounter = 0;
      LoopMultiballJackpotReady = true;
      HandleStandupTarget(switchHit);
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_TARGET_8:
    case SW_TARGET_9:
      HandleStandupTarget(switchHit);
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_LOOP:
      if (LastTurnaroundHit==0) {
        LastTurnaroundHit = CurrentTime;
        boolean wasLoopMultiballRunning = LoopMultiballRunning;
        boolean wasLoopJackpotReady = LoopMultiballJackpotReady;
        HandleLoopMultiball();
        HandleLoopSpinnerAlternation(SW_LOOP);
        if (wasLoopMultiballRunning && LoopMultiballRunning && wasLoopJackpotReady) LoopMultiballDoubleJackpotReady = true;
        if (SpinnerMultiballRunning) SpinnerMultiballJackpotReady = true;
        if (StormMultiballRunning && StormMultiballMegaJackpotReady) {
          if (Saucer1ScheduledEject && Saucer2ScheduledEject) {
            StormMultiballMegaJackpotReady = false;
            Saucer1ScheduledEject = CurrentTime; // <-- Kicks Saucer 1 immediately
            Saucer2ScheduledEject = CurrentTime; // <-- Kicks Saucer 2 immediately
            PlaySoundEffect(SOUND_EFFECT_JACKPOT);
            QueueNotification(SOUND_EFFECT_VP_MEGA_JACKPOT, 10);
            StartScoreAnimation(PlayfieldMultiplier * 10 * STORM_MULTIBALL_JACKPOT_VALUE);
          }
        }
        if (BonusXIncreaseAvailable[CurrentPlayer]) {
          BonusXIncreaseAvailable[CurrentPlayer] -= 1;
          IncreaseBonusX();
          if (BonusXIncreaseAvailable[CurrentPlayer] == 0 && BonusX[CurrentPlayer] < 5) {
            ReturnLaneStatus[CurrentPlayer] = 0x00;
          }
        }


        if (LastLeftInlane) AwardCombo(COMBO_LEFT_TO_LOOP);
        else if (LastRightInlane) AwardCombo(COMBO_RIGHT_TO_LOOP);
        if (SpinnerFrenzyEndTime) {
          CurrentScores[CurrentPlayer] += 10000 * PlayfieldMultiplier;
          PlaySoundEffect(SOUND_EFFECT_LOOP_LIT);
        } else {
          CurrentScores[CurrentPlayer] += 5000 * PlayfieldMultiplier;
          PlaySoundEffect(SOUND_EFFECT_LOOP);
        }
      }
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_SPINNER:
      HandleSpinnerMultiball();
      HandleLoopSpinnerAlternation(SW_SPINNER);
      if (LastLeftInlane) AwardCombo(COMBO_LEFT_TO_SPINNER);
      if (SpinnerMultiballRunning) {
        if (Saucer2ScheduledEject == 0) {
          CurrentScores[CurrentPlayer] += 5000 * PlayfieldMultiplier;
        } else {
          CurrentScores[CurrentPlayer] += 10000 * PlayfieldMultiplier;
        }
        PlaySoundEffect(SOUND_EFFECT_SPINNER_MAX);
      } else if (SpinnerFrenzyEndTime) {
        CurrentScores[CurrentPlayer] += 2500 * PlayfieldMultiplier;
        PlaySoundEffect(SOUND_EFFECT_SPINNER_LIT);
        if (FrenzySpinnerAnimEnd == 0) FrenzySpinnerAnimStart = CurrentTime;
        FrenzySpinnerAnimEnd = CurrentTime + 600;
      } else if (SpinnerLitEndTime) {
        CurrentScores[CurrentPlayer] += 1000 * PlayfieldMultiplier;
        PlaySoundEffect(SOUND_EFFECT_SPINNER_LIT);
        if ( (CurrentTime+500)>SpinnerLitEndTime ) {
          SpinnerLitEndTime += 500;
        }
      } else {
        CurrentScores[CurrentPlayer] += 100 * PlayfieldMultiplier;
        PlaySoundEffect(SOUND_EFFECT_SPINNER);
      }
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_LEFT_RETURN_LANE_TOP:
      if (ReturnLaneStatus[CurrentPlayer]&0x01) {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 3000;
        PlaySoundEffect(SOUND_EFFECT_INLANE_LIT);
      } else {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 300;
        ReturnLaneStatus[CurrentPlayer] |= 0x01;
        PlaySoundEffect(SOUND_EFFECT_INLANE);
      }
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_RIGHT_RETURN_LANE_TOP:
      if (ReturnLaneStatus[CurrentPlayer]&0x02) {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 3000;
        PlaySoundEffect(SOUND_EFFECT_INLANE_LIT);
      } else {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 300;
        ReturnLaneStatus[CurrentPlayer] |= 0x02;
        PlaySoundEffect(SOUND_EFFECT_INLANE);
      }
      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;


    case SW_LEFT_INLANE_BOTTOM:
      if (LastRightInlane) {
        AwardCombo(COMBO_RIGHT_TO_LEFT);
        LastRightInlane = 0;
      }
      LastLeftInlane = CurrentTime;
      if (ReturnLaneStatus[CurrentPlayer]&0x04) {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 3000;
        PlaySoundEffect(SOUND_EFFECT_INLANE_LIT);
      } else {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 300;
        ReturnLaneStatus[CurrentPlayer] |= 0x04;
        PlaySoundEffect(SOUND_EFFECT_INLANE);
      }

      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_RIGHT_INLANE_BOTTOM:
      if (LastLeftInlane) {
        AwardCombo(COMBO_LEFT_TO_RIGHT);
        LastLeftInlane = 0;
      }
      LastRightInlane = CurrentTime;
      if (ReturnLaneStatus[CurrentPlayer]&0x08) {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 3000;
        PlaySoundEffect(SOUND_EFFECT_INLANE_LIT);
      } else {
        CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 300;
        ReturnLaneStatus[CurrentPlayer] |= 0x08;
        PlaySoundEffect(SOUND_EFFECT_INLANE);
      }

      LastSwitchHitTime = CurrentTime;
      if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
      break;

    case SW_OUTLANES_BOTTOM:
      PlaySoundEffect(SOUND_EFFECT_OUTLANE);
      if (NumberOfBallsInPlay <= 1 && !CurrentPlayerHasMorePlay()) {
        if (CurrentTime + 600 > NextCalloutAllowedTime) {
          NextCalloutAllowedTime = CurrentTime + 600;
        }
        QueueNotification(SOUND_EFFECT_VP_OUTLANE, 6);
      }
      if (BallSaveEndTime) BallSaveEndTime += 3000;
      CurrentScores[CurrentPlayer] += PlayfieldMultiplier * 5000;
    LastSwitchHitTime = CurrentTime;
    if (BallFirstSwitchHitTime == 0) BallFirstSwitchHitTime = CurrentTime;
    break;
  }
}


void StartWizardMode() {
  if (WizardModeRunning || GameMode == GAME_MODE_WIZARD_SERVE) return;
  SetGameMode(GAME_MODE_WIZARD_SERVE);
}

boolean IsAnyEligibleFeatureActive() {
  return (DropTargetFrenzyEndTime != 0) ||
         (SpinnerFrenzyEndTime != 0) ||
         LoopMultiballRunning ||
         SpinnerMultiballRunning ||
         StormMultiballRunning;
}

boolean CurrentPlayerHasMorePlay() {
  if (SamePlayerShootsAgain) return true;
  if (CurrentBallInPlay < BallsPerGame) return true;
  if (DropSequencesUntilBonusTime > 0 &&
      BonusTimeEarned[CurrentPlayer] &&
      !BonusTimePlayed[CurrentPlayer]) {
    return true;
  }
  return false;
}

void CheckWizardModeStart(boolean allowOnBallOver) {
  if (WizardModeRunning || GameMode == GAME_MODE_WIZARD_SERVE) return;

  if (!WizardModeReady[CurrentPlayer] &&
      CountBits(FeaturesCompleted[CurrentPlayer] & ELIGIBLE_EB_FEATURES) >= 5 &&
      !IsAnyEligibleFeatureActive()) {
    WizardModeReady[CurrentPlayer] = true;
    for (byte lockIndex = 0; lockIndex < 2; lockIndex++) {
      byte engagedBit = LOCK_1_ENGAGED << lockIndex;
      if (!(PlayerLockStatus[CurrentPlayer] & engagedBit)) {
        if (MachineLocks & engagedBit) LockBall(lockIndex);
        else PlayerLockStatus[CurrentPlayer] |= (LOCK_1_AVAILABLE << lockIndex);
      }
    }
    PlaySoundEffect(SOUND_EFFECT_DROP_TARGET_MODE_COMPLETE);
    QueueFeatureReadyCallout(SOUND_EFFECT_VP_WIZARD_MODE_READY, 8);
    return;
  }

  if (allowOnBallOver) return;

  boolean twoBallsLocked =
    ((PlayerLockStatus[CurrentPlayer] & LOCKS_ENGAGED_MASK) == LOCKS_ENGAGED_MASK) &&
    ((MachineLocks & LOCKS_ENGAGED_MASK) == LOCKS_ENGAGED_MASK);

  if (WizardModeReady[CurrentPlayer] && !StormMultiballReady[CurrentPlayer] &&
      twoBallsLocked &&
      NumberOfBallsInPlay < 2 && !IsAnyMultiballRunning()) {
    StartWizardMode();
  }
}

void CheckFeatureExtraBall() {
  if (TournamentScoring || ExtraBallCollected || ExtraBallLit[CurrentPlayer] || ExtraBallFeatureAwarded[CurrentPlayer]) {
    return;
  }

  byte completedCount = CountBits(FeaturesCompleted[CurrentPlayer] & ELIGIBLE_EB_FEATURES);
  if (completedCount >= FeaturesUntilExtraBall) {
    ExtraBallFeatureAwarded[CurrentPlayer] = true;
    ExtraBallLit[CurrentPlayer] = true;
    ExtraBallBank[CurrentPlayer] = 0;
    QueueNotification(SOUND_EFFECT_VP_EXTRA_BALL_LIT, 8);
  }
}




int RunGamePlayMode(int curState, boolean curStateChanged) {
  int returnState = curState;
  unsigned long scoreAtTop = CurrentScores[CurrentPlayer];

  // Very first time into gameplay loop
  if (curState == MACHINE_STATE_INIT_GAMEPLAY) {
    returnState = InitGamePlay(curStateChanged);
  } else if (curState == MACHINE_STATE_INIT_NEW_BALL) {
    returnState = InitNewBall(curStateChanged);
  } else if (curState == MACHINE_STATE_NORMAL_GAMEPLAY) {
    returnState = ManageGameMode();
  } else if (curState == MACHINE_STATE_COUNTDOWN_BONUS) {
    returnState = CountdownBonus(curStateChanged);
    ShowPlayerScores(0xFF, false, false);
  } else if (curState == MACHINE_STATE_BALL_OVER) {
    STORM23_SetDisplayCredits(Credits, !FreePlayMode);

    if (BonusTimeActive) {
      BonusTimeActive = false;
      BonusTimeExpired = false;
      BonusTimeEndTime = 0;
      BonusTimeValkyrieActive = false;
    }

    // End any eligible feature still active when this ball drained
    DropTargetFrenzyEndTime = 0;
    SpinnerFrenzyEndTime = 0;
    ResetMultiballFlags();

    if (!WizardModeReady[CurrentPlayer] && CurrentPlayerHasMorePlay()) {
      CheckWizardModeStart(true);
      if (WizardModeReady[CurrentPlayer]) {
        PreserveCalloutAcrossNewBall = true;
      }
    }

    if (SamePlayerShootsAgain) {
      QueueNotification(SOUND_EFFECT_VP_SHOOT_AGAIN, 10);
      returnState = MACHINE_STATE_INIT_NEW_BALL;
    } else if (CurrentBallInPlay >= BallsPerGame && DropSequencesUntilBonusTime > 0 && BonusTimeEarned[CurrentPlayer] && !BonusTimePlayed[CurrentPlayer]) {
      BonusTimePlayed[CurrentPlayer] = true;
      BonusTimeActive = true;
      returnState = MACHINE_STATE_INIT_NEW_BALL;
    } else {

      CurrentPlayer += 1;
      if (CurrentPlayer >= CurrentNumPlayers) {
        CurrentPlayer = 0;
        CurrentBallInPlay += 1;
      }

      scoreAtTop = CurrentScores[CurrentPlayer];

      if (CurrentBallInPlay > BallsPerGame) {
        CheckHighScores();
        for (int count = 0; count < CurrentNumPlayers; count++) {
          RPU_SetDisplay(count, CurrentScores[count], true, 2);
        }

        returnState = MACHINE_STATE_MATCH_MODE;
      }
      else returnState = MACHINE_STATE_INIT_NEW_BALL;
    }
  } else if (curState == MACHINE_STATE_MATCH_MODE) {
    returnState = ShowMatchSequence(curStateChanged);
  }

  UpdateLockStatus();
  MoveBallFromOutholeToRamp();

  byte switchHit;
  unsigned long lastBallFirstSwitchHitTime = BallFirstSwitchHitTime;

  while ( (switchHit = RPU_PullFirstFromSwitchStack()) != SWITCH_STACK_EMPTY ) {
    returnState = HandleSystemSwitches(returnState, switchHit);
    if (NumTiltWarnings <= MaxTiltWarnings) HandleGamePlaySwitches(switchHit);
  }

  if (BonusTimeActive) {
    CurrentScores[CurrentPlayer] = BonusTimeSavedScore;
  }

  if (CreditResetPressStarted) {
    // If AddPlayer() returns false (e.g., 0 credits when not on Free Play), falling
    // through to the reset-hold branch is safe because AddPlayer(true) enforces the
    // same credit check before resetting.
    if (CurrentBallInPlay < 2 && CurrentNumPlayers < 4 && AddPlayer()) {
      // Added a player on Ball 1 (when fewer than 4 players are in the game)
      if (DEBUG_MESSAGES) {
        Serial.write("Start game button pressed\n\r");
      }
      CreditResetPressStarted = 0;
    } else if (MachineState != MACHINE_STATE_INIT_GAMEPLAY) {
      // Ball 2+, or 4 players already in game: require holding button for full reset duration
      if (RPU_ReadSingleSwitchState(SW_CREDIT_RESET)) {
        if (TimeRequiredToResetGame != 99 && (CurrentTime - CreditResetPressStarted) >= ((unsigned long)TimeRequiredToResetGame*1000)) {
          if (AddPlayer(true)) {
            returnState = MACHINE_STATE_INIT_GAMEPLAY;
            CreditResetPressStarted = 0;
          }
        }
      } else {
        CreditResetPressStarted = 0;
      }
    } else {
      CreditResetPressStarted = 0;
    }
  }

  // Only start the initial ball save once per ball (when GameMode is still Skill Shot)
  if (lastBallFirstSwitchHitTime==0 && BallFirstSwitchHitTime!=0 && GameMode==GAME_MODE_SKILL_SHOT && !BonusTimeActive) {
    BallSaveEndTime = BallFirstSwitchHitTime + ((unsigned long)BallSaveNumSeconds)*1000;
  }
  if (BallSaveEndTime && CurrentTime>(BallSaveEndTime+BALL_SAVE_GRACE_PERIOD)) {
    BallSaveEndTime = 0;
  }


  if (!ScrollingScores && CurrentScores[CurrentPlayer] > RPU_OS_MAX_DISPLAY_SCORE) {
    CurrentScores[CurrentPlayer] -= (RPU_OS_MAX_DISPLAY_SCORE + 1);
    if (!TournamentScoring) AddSpecialCredit();
  }

  if (scoreAtTop != CurrentScores[CurrentPlayer]) {
    LastTimeScoreChanged = CurrentTime;

    if (!TournamentScoring) {
      for (int awardCount = 0; awardCount < 3; awardCount++) {
        if (AwardScores[awardCount] != 0 && scoreAtTop < AwardScores[awardCount] && CurrentScores[CurrentPlayer] >= AwardScores[awardCount]) {
          // Player has just passed an award score, so we need to award it
          if (((ScoreAwardReplay >> awardCount) & 0x01)) {
            AddSpecialCredit();
          } else if (!ExtraBallCollected) {
            AwardExtraBall();
          }
        }
      }
    }
  }

  return returnState;
}



unsigned long LastLEDUpdateTime = 0;
byte LEDPhase = 0;
unsigned long NumLoops = 0;
unsigned long LastLoopReportTime = 0;

void loop() {

  if (0 && DEBUG_MESSAGES) {
    NumLoops += 1;
    if (CurrentTime>(LastLoopReportTime+1000)) {
      LastLoopReportTime = CurrentTime;
      char buf[128];
      sprintf(buf, "Loop running at %lu Hz\n", NumLoops);
      Serial.write(buf);
      NumLoops = 0;
    }
  }

  
  CurrentTime = millis();
  int newMachineState = MachineState;

  if (MachineState < 0) {
    newMachineState = RunSelfTest(MachineState, MachineStateChanged);
  } else if (MachineState == MACHINE_STATE_ATTRACT) {
    newMachineState = RunAttractMode(MachineState, MachineStateChanged);
  } else if (MachineState == MACHINE_STATE_DIAGNOSTICS) {
    newMachineState = RunDiagnosticsMode(MachineState, MachineStateChanged);
  } else {
    newMachineState = RunGamePlayMode(MachineState, MachineStateChanged);
  }

  if (newMachineState != MachineState) {
    MachineState = newMachineState;
    MachineStateChanged = true;
  } else {
    MachineStateChanged = false;
  }

  UpdateCalloutQueue();
  RPU_Update(CurrentTime);
  Audio.Update(CurrentTime);

}
