#!/bin/bash
# run_cli_tests.sh -- card-free runtime comparison of an original and a rebuilt
# I2JPipeline.exe.  Each case runs both executables under the same file name
# (I2JPipeline.exe, in separate scratch dirs) with the same arguments and the
# same stdin script, then diffs the normalised stdout+stderr and exit codes.
#
# usage (Git Bash):  run_cli_tests.sh <orig.exe> <new.exe> <workdir> [case...]
# Needs PATH to reach the TwcGstSdk\bin DLLs and the vendor API DLLs (the
# original install's I2JrPipeline directory); nothing is written there.
#
# Normalisation: log timestamps "hh:mm:ss.mmm hh:mm:ss.mmm > ", thread ids,
# per-thread CPU times (the totals line is 0/0 = -1.#J in both builds
# when a thread's sampling interval is zero, a race), process ids in GLib "(I2JPipeline.exe:NNNN)" prefixes,
# pointer values printed with %p, the order of the "Threads:" dump, and the text after "TwcEmAudioMgr: " on
# its failure path (TwcEmAudioMgr_Init prints an uninitialised errStr in the
# original, so those bytes are stack garbage and vary run to run).
#
# No window may appear on the user's desktop: every run goes through
# hiddesk.exe (scripts/verify/hiddesk.c), which starts the program on a
# separate invisible desktop and kills it after the case's timeout (rc 124).
# Set HIDDESK to its path; without it nothing is run.  Cases marked "shm" in
# cli_cases.txt reach TwcShmMemory_Init, whose CreateFileMappingA on the
# Global\ namespace needs SeCreateGlobalPrivilege (an elevated process; on
# the unit the pipeline runs as a service/administrator).  Not elevated, the
# original shows the modal MessageBox "Can't create shared Memory / Might
# need to run as administrator" and waits: such cases run only through
# hiddesk (the box stays on the invisible desktop) and are labelled
# "not elevated" in the result.  Run elevated (run_elevated.ps1) to take the
# path the unit takes.
set -u
ORIG=$1; NEW=$2; W=$3; shift 3
HIDDESK=${HIDDESK:-}
if [ -z "$HIDDESK" ] || [ ! -f "$HIDDESK" ] || [ ! -x "$HIDDESK" ]; then
  echo "run_cli_tests.sh: REFUSING to run: HIDDESK must name an existing hiddesk.exe (build: i686-w64-mingw32-gcc -O2 -o hiddesk.exe scripts/verify/hiddesk.c); no program is started without it" >&2
  exit 2
fi
case "$(basename "$HIDDESK")" in hiddesk.exe) ;; *)
  echo "run_cli_tests.sh: REFUSING to run: HIDDESK ($HIDDESK) is not hiddesk.exe" >&2; exit 2;; esac
# Every pipeline start below is "$HIDDESK" <timeout> ./I2JPipeline.exe ...;
# launch() is the only way a case starts the program.
launch() { [ -f "$HIDDESK" ] || { echo "hiddesk vanished: refusing to start $*" >&2; exit 2; }; "$HIDDESK" "$@"; }
# Wildcard socket binds make Windows Defender Firewall show a "Windows
# Security Alert" on the user's desktop (a system dialog: hiddesk cannot keep
# it off the user's desktop), once per new executable path.  The pipeline's TS
# input (TwcTsSrc, original 6.14.1/6.15.1 code) always binds 0.0.0.0, so cases
# with a --bcstin=udp: input run only with I2J_ALLOW_WILDCARD_BIND=1, i.e. when
# the user has agreed to (or already answered) those prompts.  udp_ts.py binds
# 127.0.0.1 only; the telnet server binds 127.0.0.1.
if net session >/dev/null 2>&1; then ELEV=elevated; else ELEV="not elevated"; fi
echo "# $ELEV"

HERE=$(cd "$(dirname "$0")" && pwd)
VDIR=${VDIR:-$(dirname "$ORIG")}   # where udpin files live (the verify dir)
CASES_FILE=${CASES_FILE:-$HERE/cli_cases.txt}
mkdir -p "$W/orig" "$W/new"
cp "$ORIG" "$W/orig/I2JPipeline.exe"; cp "$NEW" "$W/new/I2JPipeline.exe"
norm() {
  # the original prints the "(attaching)." message without a newline, so the
  # next log line's timestamp lands mid-line: split it off first
  sed -E -e 's/\(attaching\)\.([0-9]{2}:[0-9]{2}:)/(attaching).\n\1/' | sed -E -e 's/^[0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{3} [0-9]{2}:[0-9]{2}:[0-9]{2}\.[0-9]{3} > /T > /' \
         -e 's/ID= *[0-9]+/ID=N/g' -e 's#u/k/t +[-0-9.#JIND ()]+#u/k/t X #' \
         -e 's/\(I2JPipeline\.exe:[0-9]+\)/(I2JPipeline.exe:PID)/g' \
         -e 's/0x[0-9a-fA-F]{6,8}\b/0xPTR/g' -e 's/self=[0-9a-f]+, callback=[0-9a-f]+, callback_data=[0-9a-f]+/self=PTR, callback=PTR, callback_data=PTR/' -e 's#\\(orig|new)\\I2JPipeline\.exe#\\SIDE\\I2JPipeline.exe#' -e 's/\r$//' \
         -e 's/TwcEmAudioMgr: [^\n]*$/TwcEmAudioMgr: <errStr>/' |
  # the "Threads:" dump lists threads in registration order, which races
  # between the logger threads: sort that block
  gawk '/^T > Threads:/{print; t=1; n=0; next}
        t && /^T > ID=/{b[++n]=$0; next}
        t{asort(b); for(i=1;i<=n;i++) print b[i]; delete b; t=0}
        {print}'
}
# live-* cases run the pipeline to PLAYING (bars source, no card) and drive
# the console.  What depends on wall-clock timing or scheduling is dropped:
# clock/latency/state-change lines, and the queue/probe/pool/thread dump that
# Cleanup prints after "Cleanup: Normal exit." (levels and counters), and
# the telnet server's connect/close notices (asynchronous to the console).
# I2jPcMgr_Start writes with stdio printf, so its line lands wherever the
# buffer is flushed: it is moved to the end.
# The "Periodic Summary" dump is printed when the wall-clock minute is a
# multiple of its interval.  Inside it the numbers (levels, bytes, probe
# counters, clock) depend on timing: digits become N, up to "Version:".  If
# only one side crosses such a minute the case still differs: rerun it.
# 6.15.1's "Audio Sync PTS to the input" line reports the audio/video offset
# measured at start-up, which depends on scheduling: offset/new become X.
# With a TS input, the first Dolby metadata update's stream time also varies.
live() {
  # A crash ends the output at the command that caused it: keep the command
  # and the exit code.  Whether stdio's buffer (the I2jPcMgr line) was
  # flushed before the crash varies.  (Earlier rebuilds also had exchndl
  # print "BFD: Dwarf Error: found dwarf version '5'" here, from Debian's
  # DWARF 5 CRT objects; link.sh now links debug-stripped copies, so every
  # CU is DWARF 2 as in the original.  live-gfx is not filtered this way:
  # such lines would show up as a difference.)
  gawk 'skip && !/^rc=/{next}
        /^T > rpcstatus$/{print; skip=1; npc=0; next}
        /^rc=/{print; next}
        /^T > Cleanup: /{print; done=1; next}
        done{next}
        /^T > (New clock|Latency:|TwcLog: +Switching|Pipeline state change|Set pipeline to)/{next}
        /^T > Periodic Summary/{per=1; print "T > Periodic Summary"; next}
        per && /^T > Version:/{per=0}
        per{gsub(/[0-9]+/, "N"); print; next}
        /^T > Audio Sync PTS to the input:/{sub(/offset=-?[0-9]+/, "offset=X"); sub(/new=[0-9]+/, "new=X")}
        /^T > A52 MDQ: Dolby metadata update at /{sub(/at [0-9.]+/, "at X")}
        /^(T > )?Telnet: (Listening|Client connected|connection closed)/{next}
        /^I2jPcMgr: /{pc[++npc]=$0; next}
        /^T >   Misc: /{sub(/ts=.*/, "ts=X, tsOs=X, UdpLates=X, Mem=X, Cpu=X")}
        {print}
        END{for(i=1;i<=npc;i++) print "(moved) " pc[i]}'
}
# total multicast packets sent by all network adapters (loopback traffic is
# not counted by any adapter)
lan_mc() {
  powershell -NoProfile -Command "(Get-NetAdapterStatistics | Measure-Object -Property SentMulticastPackets -Sum).Sum" | tr -d '\r'
}
pass=0; fail=0
while IFS='|' read -r name tmo stdin args flags; do
  case "$name" in ''|\#*) continue;; esac
  if [ $# -gt 0 ]; then echo " $* " | grep -q " $name " || continue; fi
  # never drive a real audio device: the default local audio sink is
  # waveformsink (I2JPipeline.c localAudio=1 -> the PC speakers) and the bars
  # source plays a 1000 Hz tone.  Every case gets --localaudio=3 (fakesink)
  # unless it sets --localaudio itself, and a case that builds a pipeline
  # without --videoout=2 (fakesink) is refused.
  # elevation-dependent cases (flags): a GOption error makes the program
  # continue with ALL options at their defaults (GLib reverts the parsed
  # ones), i.e. waveformsink and the auto video sink.  Not elevated it stops
  # at TwcShmMemory_Init; elevated it would go on to real devices, so those
  # cases are "unelevated-only".  "elevated-only" cases need the Global\
  # shared memory to get anywhere.
  case " ${flags:-} " in
    *" unelevated-only "*) [ "$ELEV" = elevated ] && { echo "SKIP $name: would reach real audio/video sinks when elevated"; continue; };;
    *" elevated-only "*) [ "$ELEV" = elevated ] || { echo "SKIP $name: needs an elevated run (Global\\ shared memory)"; continue; };;
  esac
  case " $args " in *" --localaudio="*) ;; *) args="$args --localaudio=3";; esac
  case " $args " in *" --localaudio=3 "*) ;; *) echo "SKIP $name: --localaudio must be 3 (fakesink)"; continue;; esac
  case " $args " in *" --bcstin="*|*" --videoout="*)
    case " $args " in *" --videoout=2 "*) ;; *) echo "SKIP $name: needs --videoout=2 (fakesink)"; continue;; esac;;
  esac
  # UDP / multicast transport-stream cases (flags udpout=<addr>:<port>,
  # udpin=<addr>:<port>:<mbps>:<file in the verify dir>): the TS the program
  # sends is captured by udp_ts.py and compared structurally (PAT/PMT,
  # stream types, PIDs, PCR cadence, CC errors), the input is played by
  # udp_ts.py.  NETWORK SAFETY, enforced here before anything runs: every
  # udp: address in the arguments is 127.0.0.1 or a 239.x.x.x group; a
  # multicast input needs --bcstinif=127.0.0.1 (join on the loopback
  # interface); every UDP output needs --encoutif=127.0.0.1 (IP_MULTICAST_IF
  # = the loopback adapter) and --encoutttl=1 (the TwcUdp sink's "ttl-mc"
  # property rejects 0 and would keep its default); --encoutjoin=0; no TS2
  # input, data-PID forwarding filters or helper processes.  An output to
  # udp:127.x is turned by the program itself into multicast 239.9.9.9 on
  # interface 127.0.0.1 ("Reconfiguring for local loopback", ProcessCommandLine),
  # so its capture address is 239.9.9.9.  udp_ts.py itself only talks to
  # 127.0.0.1 / 239.x on the loopback interface with TTL 0.  As a last
  # check, the multicast packets sent by all network adapters are counted
  # before and after each UDP case: if they grew by more than 200 (the cases
  # send thousands per second), the run stops.
  udpout=""; udpin=""
  for f in ${flags:-}; do
    case "$f" in udpout=*) udpout=${f#udpout=};; udpin=*) udpin=${f#udpin=};; esac
  done
  bad=""
  for a in $args; do
    case "$a" in
      *=udp:127.0.0.1:*|*=udp:239.*) ;;
      *=udp:*) bad="$bad $a";;
      --helperproc*|--ts2in*|--ts1datafilter*|--ts2datafilter*) bad="$bad $a";;
    esac
  done
  case " $args " in *" --bcstin=udp:"*)
    [ "${I2J_ALLOW_WILDCARD_BIND:-0}" = 1 ] || { echo "SKIP $name: UDP input binds 0.0.0.0 -> Windows Firewall prompt on the user's desktop (set I2J_ALLOW_WILDCARD_BIND=1 to run)"; continue; };; esac
  case " $args " in *" --bcstin=udp:239."*)
    case " $args " in *" --bcstinif=127.0.0.1 "*) ;; *) bad="$bad (multicast input without --bcstinif=127.0.0.1)";; esac;; esac
  case " $args " in *" --encout=udp:"*)
    case " $args " in *" --encoutif=127.0.0.1 "*) ;; *) bad="$bad (UDP output without --encoutif=127.0.0.1)";; esac
    case " $args " in *" --encoutttl=1 "*) ;; *) bad="$bad (UDP output without --encoutttl=1)";; esac;; esac
  case " $args " in *" --encout="*)
    case " $args " in *" --encoutjoin=0 "*) ;; *) bad="$bad (--encout without --encoutjoin=0)";; esac;; esac
  for u in $udpout $udpin; do case "$u" in 127.0.0.1:*|239.*) ;; *) bad="$bad $u";; esac; done
  [ -n "$bad" ] && { echo "SKIP $name: refused for network safety:$bad"; continue; }
  [ -n "$udpout$udpin" ] && mc0=$(lan_mc)
  for side in orig new; do
    ( cd "$W/$side" && rm -f out-$name.txt cap-$name.ts
      rm -f tel-$name.raw
      if [ -n "$udpout" ]; then
        python -I "$HERE/udp_ts.py" recv "${udpout%%:*}" "${udpout#*:}" cap-$name.ts "$tmo" > /dev/null 2>&1 &
      fi
      if [ -n "$udpin" ]; then
        IFS=: read -r ua up um uf <<EOF2
$udpin
EOF2
        # 8 s: the file once, no loop (a loop is a PTS/CC jump on the input)
        ( sleep 2; python -I "$HERE/udp_ts.py" send "$VDIR/$uf" "$ua" "$up" "$um" 8 > /dev/null 2>&1 ) &
      fi
      if [ -n "$stdin" ]; then
        # console lines go to stdin; lines starting with @ are sent to the
        # telnet server (--telnet default port 6789) and its replies saved
        { sleep 3; printf "$stdin" | {
            tel=0
            while IFS= read -r l; do
              case "$l" in
                "~"*) sleep "${l#"~"}"; continue;;
                @*) [ $tel = 1 ] || {
                      # connect only once this process's server listens
                      k=0; until grep -aq "Telnet: Listening" out-$name.raw 2>/dev/null || [ $k -ge 20 ]; do sleep 0.5; k=$((k+1)); done
                      exec 3<>/dev/tcp/127.0.0.1/6789; tel=1; sleep 1; }
                    printf '%s\r\n' "${l#@}" >&3;;
                *)  [ $tel = 1 ] && { timeout 2 cat <&3 > tel-$name.raw; exec 3>&-; tel=0; sleep 1; }
                    printf '%s\r\n' "$l";;
              esac
              sleep 1
            done; }
          sleep 10; } \
          | launch "$tmo" ./I2JPipeline.exe $args > out-$name.raw 2>&1
      else
        launch "$tmo" ./I2JPipeline.exe $args < /dev/null > out-$name.raw 2>&1
      fi
      rc=$?
      # the exit code goes on a line of its own even when the program's last
      # output line was cut off by a crash (no trailing newline): otherwise
      # "rc=" lands mid-line and the live filter drops it on one side only
      [ -s out-$name.raw ] && [ "$(tail -c1 out-$name.raw | od -An -c | tr -d ' ')" != '\n' ] && echo >> out-$name.raw
      echo "rc=$rc" >> out-$name.raw
      wait
      case "$name" in live-*) norm < out-$name.raw | live > out-$name.txt;; *) norm < out-$name.raw > out-$name.txt;; esac
      # mixerout: keep only the mixer diagnostics and the exit code.  The xD mixer stress
      # case (SimViz gfx audio + broadcast audio on the two TwcAudioMixer pads) is judged
      # on whether the mixer emitted error/warning lines (Mix!/Mixer attempted overwrite/
      # ns/Split), not on thread-interleaved startup or the one timing-variable Drift line.
      case " ${flags:-} " in *" mixerout "*)
        { grep -E '(liveadder|^rc=)' out-$name.txt | grep -v 'liveadder  Drift' | sort; } > out-$name.mx || true
        mv out-$name.mx out-$name.txt;;
      esac
      if [ -n "$udpout" ]; then
        { echo "--- udp output $udpout (structure) ---"; python -I "$HERE/udp_ts.py" summary cap-$name.ts 2>&1; } >> out-$name.txt
      fi
      if [ -f tel-$name.raw ]; then
        { echo "--- telnet session ---"; tr -d '\r' < tel-$name.raw | norm | sed -E 's/^(  Misc: +)ts=.*/\1ts=X, tsOs=X, UdpLates=X, Mem=X, Cpu=X/'; } >> out-$name.txt
      fi )
  done
  if [ -n "$udpout$udpin" ]; then
    mc1=$(lan_mc)
    if [ $((mc1 - mc0)) -gt 200 ]; then
      echo "ABORT $name: adapters sent $((mc1 - mc0)) multicast packets during the case -- stopping"; exit 3
    fi
  fi
  if diff -q "$W/orig/out-$name.txt" "$W/new/out-$name.txt" >/dev/null; then
    lbl=""; case " ${flags:-} " in *" shm "*) lbl=", shm: $ELEV";; esac
    echo "PASS $name ($(wc -l < "$W/orig/out-$name.txt") lines, $(tail -1 "$W/orig/out-$name.txt")$lbl)"; pass=$((pass+1))
  else
    echo "FAIL $name"; diff "$W/orig/out-$name.txt" "$W/new/out-$name.txt" | head -20; fail=$((fail+1))
  fi
done < "$CASES_FILE"
echo "passed $pass failed $fail"
