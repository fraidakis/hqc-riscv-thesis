#!/usr/bin/env bash
# wait_remote.sh HOST STATUS_FILE [--tail LOG] [--max MIN] [--every SEC] [--grace MIN]
#   Run on the dev machine. Waits for a remote job that writes a status file through
#   exp_status_file (scripts/experiments/lib_exp.sh): k3_screen.sh, every k3_run.sh.
#   The file holds "running PID ..." during the run and "done RC ..." after any exit.
#
#   One ssh per poll reads the file and checks the PID with kill -0. Never use
#   pgrep -f over ssh: the pattern also matches the remote bash -c that runs pgrep,
#   so it reports "running" forever.
#
#   An ssh failure (exit 255: DNS, network, sshd) means "unknown, retry", never done.
#   STATUS_FILE: absolute path on HOST (no ~). LOG (absolute, on HOST): its last lines
#   are printed at the end. --max: give up after MIN minutes (default 240). --every:
#   poll interval (default 30 s). --grace: give up when the file still doesn't exist
#   after MIN minutes (default 5): a k3_run.sh that aborts at its busy check exits
#   before exp_k3_time writes the file, and a wrong path never appears.
#
# Exit: 0 job done with rc 0 | 1 job done with rc != 0 | 2 usage | 3 job died without
#   writing its status (SIGKILL, reboot) | 4 timed out, job still running |
#   5 status file never appeared (job aborted before writing it, or wrong path)
set -uo pipefail
[[ $# -ge 2 ]] || { sed -n '2,20p' "$0"; exit 2; }
HOST=$1 F=$2; shift 2
LOG="" MAX=240 EVERY=30 GRACE=5
while [[ $# -gt 0 ]]; do
  case $1 in
    --tail) LOG=$2; shift 2 ;;
    --max) MAX=$2; shift 2 ;;
    --every) EVERY=$2; shift 2 ;;
    --grace) GRACE=$2; shift 2 ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
  esac
done
[[ $F == /* ]] || { echo "STATUS_FILE must be absolute: $F" >&2; exit 2; }

# shellcheck disable=SC2016  # expanded on HOST
CHECK='f=$1; [ -f "$f" ] || { echo MISSING; exit 0; }
read -r s a rest <"$f"
case $s in
  done) echo "DONE $a $rest" ;;
  running) if kill -0 "$a" 2>/dev/null; then echo RUNNING; else echo "DIED $a $rest"; fi ;;
  *) echo "BAD $s" ;;
esac'

athens() { TZ=Europe/Athens date '+%F %T'; }
show_log() {
  [[ -n $LOG ]] || return 0
  echo "--- tail of $HOST:$LOG"
  ssh -o ConnectTimeout=15 "$HOST" "tail -45 $(printf %q "$LOG")"
}

t0=$(date +%s); deadline=$(( t0 + MAX * 60 )); fails=0; last=""
while :; do
  r=$(ssh -o ConnectTimeout=15 -o BatchMode=yes "$HOST" sh -s -- "$(printf %q "$F")" <<<"$CHECK" 2>/dev/null)
  rc=$?
  if (( rc == 255 )) || [[ -z $r ]]; then
    (( ++fails % 10 == 1 )) && echo "$(athens) ssh to $HOST failing (x$fails), retrying"
  else
    fails=0
    case $r in
      DONE*)
        read -r _ jrc when <<<"$r"
        echo "$(athens) done: rc=$jrc (remote: $when)"
        show_log
        [[ $jrc == 0 ]] && exit 0 || exit 1 ;;
      DIED*)
        echo "$(athens) job PID ${r#DIED } is gone without writing its status"
        show_log; exit 3 ;;
      MISSING)
        if (( $(date +%s) - t0 >= GRACE * 60 )); then
          echo "$(athens) $F still missing after $GRACE min: the job aborted before writing it, or the path is wrong"
          show_log; exit 5
        fi
        [[ $r != "$last" ]] && echo "$(athens) $r" ;;
      RUNNING)
        [[ $r != "$last" ]] && echo "$(athens) $r" ;;
      *) echo "$(athens) unexpected status: $r" ;;
    esac
    last=$r
  fi
  (( $(date +%s) >= deadline )) && { echo "$(athens) timed out after $MAX min (last: ${last:-no answer})"; show_log; exit 4; }
  sleep "$EVERY"
done
