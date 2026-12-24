#!/usr/bin/env bash
# ==============================================================================
# HOW TO USE THIS SCRIPT
# ==============================================================================
# 1. Requirements:
#      Install espeak-ng, ffmpeg (includes ffprobe and ffplay), and python3.
#      On Arch Linux:
#        sudo pacman -S espeak-ng ffmpeg python
#
# 2. Make the script executable (once):
#      chmod +x callouts_from_spread_D-7NpN.sh
#
# 3. Prepare your .csv file:
#      Use 3 columns in this order:
#        Column 1: voice_num  (integer matching a key in VOICES below: 1-15)
#        Column 2: filename   (.wav is appended automatically if omitted;
#                              leading 1-2 digit track numbers are zero-padded
#                              to 3 digits, e.g. 1 -> 001, 20 -> 020, 100 -> 100)
#        Column 3: callout    (spoken text)
#
#      A header row is optional and skipped automatically when Column 1 is not
#      digits. Blank rows are also skipped.
#
#      Example CSV:
#        voice_num,filename,callout
#        1,351_storm_mb_ready.wav,"Strike a lit target for Storm!"
#        4,345_drop_frenzy_ready,"One bank left for Frenzy!"
#
# 4. Run the script (defaults to ./callouts.csv if no file is passed):
#      ./callouts_from_spread_D-7NpN.sh
#      ./callouts_from_spread_D-7NpN.sh --preview
#      ./callouts_from_spread_D-7NpN.sh other.csv
#      ./callouts_from_spread_D-7NpN.sh --preview other.csv
#      ./callouts_from_spread_D-7NpN.sh --audition
#      ./callouts_from_spread_D-7NpN.sh --audition "Intruder alert! Intruder alert!"
#      ./callouts_from_spread_D-7NpN.sh --delete
#      ./callouts_from_spread_D-7NpN.sh --delete other.csv
#
# 5. Output:
#      44.1 kHz, 16-bit stereo PCM WAV files with stripped metadata headers
#      are written to ./wav_trigger_out (copy contents to the root of a
#      FAT16/FAT32 microSD card), followed by duration/loudness stats and a
#      suggested GetCalloutDurationMs() return value (longest clip + 100 ms).
# ==============================================================================
set -euo pipefail

#OUT_DIR="./wav_trigger_out"
OUT_DIR="."
PREVIEW=0
DELETE=0
AUDITION=0
AUDITION_TEXT="Intruder alert! Strike a lit target."
INPUT_FILE="callouts.csv"
INPUT_SET=0

while (( $# > 0 )); do
  case "$1" in
    -d|--delete)
      DELETE=1
      shift
      ;;
    --preview)
      PREVIEW=1
      shift
      ;;
    --audition)
      AUDITION=1
      if (( $# > 1 )) && [[ "$2" != -* ]]; then
        AUDITION_TEXT="$2"
        shift 2
      else
        shift
      fi
      ;;
    -h|--help)
      echo "Usage: $0 [--preview|--delete] [callouts.csv] | --audition [\"test phrase\"]"
      exit 0
      ;;
    *)
      if (( INPUT_SET )); then
        echo "Error: unexpected argument '$1'" >&2
        exit 1
      fi
      INPUT_FILE="$1"
      INPUT_SET=1
      shift
      ;;
  esac
done

# Format: [number]="espeak_voice pitch pitch_range speed gap highpass_hz lowpass_hz resample_hz crunch"
# Use "none" for resample_hz to keep native sample rate, and "none" for crunch to skip bitcrushing.
declare -A VOICES=(
  [1]="en 50 50 175 0 none none none none"
  [2]="en-us 50 50 160 2 none none none none"
  [3]="en-rp 42 35 150 4 220 4200 none none"
  [4]="en-us+klatt 25 0 132 10 300 3200 12800 acrusher=bits=4:samples=2:mix=0.9:mode=lin"
  [5]="en-us+klatt2 28 0 135 9 350 2800 8000 acrusher=bits=4:samples=6:mix=0.85:mode=lin"
  [6]="en-us+klatt3 24 0 130 9 340 2800 8000 acrusher=bits=6:samples=1:mix=0.8:mode=log"
  [7]="en-us+klatt4 38 10 142 8 450 2600 8000 acrusher=bits=7:samples=1:mix=0.6:mode=lin"
  [8]="en+croak 18 5 122 11 260 2300 8000 acrusher=bits=5:samples=2:mix=0.85:mode=log"
  [9]="en-us+klatt2 66 8 150 7 500 3200 8000 acrusher=bits=7:samples=1:mix=0.55:mode=lin"
  [10]="en-us+m3 40 15 138 10 420 3400 8000 acrusher=bits=5:samples=4:mix=0.75:mode=lin"
  [11]="en-us+klatt 25 0 132 10 300 3200 12800 acrusher=bits=4:samples=2:mix=0.9:mode=lin,tremolo=f=42:d=0.65"
  [12]="en-us+klatt 25 0 132 10 300 3200 12800 acrusher=bits=4:samples=2:mix=0.85:mode=lin,aecho=0.8:0.88:8:0.75"
  [13]="en-us+klatt2 28 0 135 9 320 3200 12800 acrusher=bits=5:samples=2:mix=0.8:mode=lin,aecho=0.8:0.88:70|140:0.35|0.18"
  [14]="en-us+klatt 25 0 132 10 350 2800 12800 acrusher=bits=4:samples=2:mix=0.9:mode=lin,equalizer=f=1250:t=q:w=1.8:g=7"
  [15]="en-us+klatt3 24 0 130 9 300 3200 12800 acrusher=bits=5:samples=2:mix=0.85:mode=log,vibrato=f=5.5:d=0.25"
)

declare -A VOICE_LABELS=(
  [1]="Stock eSpeak NG default (en)"
  [2]="Classic eSpeak US narrator (en-us)"
  [3]="Classic British mainframe announcer (en-rp)"
  [4]="TSI S14001A speech synthesizer chip (Berzerk-style)"
  [5]="Warm Berzerk cabinet speaker (klatt2 + sample-hold)"
  [6]="Crunchy 8-bit arcade robot (klatt3 + log DAC)"
  [7]="Thin nasal tabletop-arcade chip (klatt4)"
  [8]="Heavy arcade boss / mech droid (croak)"
  [9]="High-pitched coin-op probe / alert terminal"
  [10]="Classic deep male announcer (en-us+m3)"
  [11]="S14001A + 42 Hz metallic ring modulator"
  [12]="S14001A + 8 ms coin-door metal resonance"
  [13]="Arcade robot + backbox slapback echo (70/140 ms)"
  [14]="S14001A + 1.25 kHz paper-cone speaker honk"
  [15]="Klatt3 robot + 5.5 Hz analog clock warble"
)

required_cmds=(python3)
if (( ! DELETE )); then
  required_cmds+=(espeak-ng ffmpeg ffprobe)
fi

for cmd in "${required_cmds[@]}"; do
  if ! command -v "$cmd" >/dev/null 2>&1; then
    echo "Error: $cmd is required (on Arch: sudo pacman -S espeak-ng ffmpeg python)." >&2
    exit 1
  fi
done

if (( PREVIEW || AUDITION )) && ! command -v ffplay >/dev/null 2>&1; then
  echo "Error: ffplay is required for --preview and --audition." >&2
  exit 1
fi

render_callout() {
  local voice_num="$1"
  local script_text="$2"
  local out_wav="$3"
  local voice pitch pitch_range speed gap hp_hz lp_hz resample_hz crunch

  read -r voice pitch pitch_range speed gap hp_hz lp_hz resample_hz crunch <<< "${VOICES[$voice_num]}"

  local -a af_parts=()
  [[ "$resample_hz" != "none" ]] && af_parts+=("aresample=${resample_hz}")
  [[ "$hp_hz" != "none" ]] && af_parts+=("highpass=f=${hp_hz}")
  [[ "$lp_hz" != "none" ]] && af_parts+=("lowpass=f=${lp_hz}")
  [[ "$crunch" != "none" ]] && af_parts+=("${crunch}")
  af_parts+=(
    "silenceremove=start_periods=1:start_silence=0.03:start_threshold=-45dB"
    "areverse"
    "silenceremove=start_periods=1:start_silence=0.05:start_threshold=-45dB"
    "areverse"
    "acompressor=threshold=-20dB:ratio=4:attack=5:release=50:makeup=4dB"
    "alimiter=limit=0.89:attack=2:release=25:level=false"
    "loudnorm=I=-13:dual_mono=true:TP=-1.0:LRA=5"
  )
  local af_chain
  af_chain="$(IFS=,; echo "${af_parts[*]}")"

  espeak-ng -v "$voice" -p "$pitch" -P "$pitch_range" -s "$speed" -g "$gap" --stdout "$script_text" \
    | ffmpeg -y -loglevel error -i pipe:0 \
      -af "$af_chain" \
      -map_metadata -1 -fflags +bitexact -flags:a +bitexact \
      -ar 44100 -ac 2 -c:a pcm_s16le -rf64 never \
      "$out_wav"
}

if (( AUDITION )); then
  tmp_dir="$(mktemp -d)"
  trap 'rm -rf "$tmp_dir"' EXIT

  for n in $(seq 1 15); do
    printf '[%2d] %s\n' "$n" "${VOICE_LABELS[$n]}"
    sample_wav="$tmp_dir/voice_${n}.wav"
    render_callout "$n" "$AUDITION_TEXT" "$sample_wav"
    ffplay -nodisp -autoexit -loglevel error "$sample_wav"
    sleep 0.35
  done
  exit 0
fi

if [[ ! -f "$INPUT_FILE" ]]; then
  echo "Error: file not found: $INPUT_FILE" >&2
  exit 1
fi

mkdir -p "$OUT_DIR"

read_rows() {
  python3 - "$1" <<'PY'
import csv
import os
import sys

path = sys.argv[1]
ext = os.path.splitext(path)[1].lower()
if ext != ".csv":
    sys.exit(f"Error: unsupported file type '{ext}' (use .csv).")

with open(path, "r", encoding="utf-8-sig", newline="") as f:
    for row in csv.reader(f):
        cols = [str(c).replace("\r", " ").replace("\n", " ").strip() for c in row[:3]]
        if not any(cols) or len(cols) < 3:
            continue
        # Skip optional header row if column 1 isn't a number
        if not cols[0].isdigit():
            continue
        print(f"{cols[0]}\x1f{cols[1]}\x1f{cols[2]}")
PY
}

max_ms=0
deleted_count=0

while IFS=$'\x1f' read -r voice_num filename script_text; do
  if [[ -z "${VOICES[$voice_num]:-}" ]]; then
    echo "Skipping '$filename': unknown voice number '$voice_num'" >&2
    continue
  fi

  if [[ "$filename" != *.wav ]]; then
    filename="${filename}.wav"
  fi

  if [[ "$filename" =~ ^([0-9]{1,2})_(.*)$ ]]; then
    filename="$(printf '%03d_%s' "$((10#${BASH_REMATCH[1]}))" "${BASH_REMATCH[2]}")"
  fi

  final_wav="$OUT_DIR/$filename"

  if (( DELETE )); then
    if [[ -f "$final_wav" ]]; then
      rm -f -- "$final_wav"
      printf 'Deleted %s\n' "$filename"
      deleted_count=$(( deleted_count + 1 ))
    else
      printf 'Not found %s\n' "$filename"
    fi
    continue
  fi

  render_callout "$voice_num" "$script_text" "$final_wav"

  dur_ms="$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$final_wav" | awk '{ printf "%d", ($1 * 1000) + 0.5 }')"
  stats="$(ffmpeg -hide_banner -i "$final_wav" -af loudnorm=I=-13:TP=-1.0:LRA=5:print_format=summary -f null - 2>&1 \
    | awk '/Input Integrated:/ { lufs = $3 } /Input True Peak:/ { tp = $4 } END { printf "%s LUFS, %s dBTP", lufs, tp }')"
  printf '%-30s %5d ms  (%s)\n' "$filename" "$dur_ms" "$stats"

  if (( PREVIEW )); then
    ffplay -nodisp -autoexit -loglevel error "$final_wav"
  fi

  if (( dur_ms > max_ms )); then
    max_ms="$dur_ms"
  fi
done < <(read_rows "$INPUT_FILE")

if (( DELETE )); then
  printf '\nDeleted %d file(s).\n' "$deleted_count"
else
  printf '\nSuggested GetCalloutDurationMs() return value: %d\n' "$(( max_ms + 100 ))"
fi
``` [0.1.2]

<FollowUp>
If you'd like me to add a **confirmation prompt** or **dry-run** option before deleting files, let me know and I can update the script.
</FollowUp>
