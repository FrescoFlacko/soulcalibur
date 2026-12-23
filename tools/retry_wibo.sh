#!/bin/sh
# Run one SDK command, keeping the final log and any retried attempts.
set -u
if [ "$#" -lt 3 ]; then
    echo "Usage: $0 <log> <allowed_warning_regex> <cmd> [args...]" >&2
    exit 2
fi
log=$1
allowed=$2
shift 2
HUNG=${HUNG:-${WIBO_HUNG:-120}}
GRACE=${GRACE:-${WIBO_GRACE:-10}}
RETRIES=${RETRIES:-${WIBO_RETRIES:-2}}
case $RETRIES in
    ''|*[!0-9]*) echo "$0: RETRIES must be a nonnegative integer" >&2; exit 2 ;;
esac

# Callers can name disposable artifacts, one path per line. A crash may
# leave a partial output even if a later attempt returns zero without writing.
remove_outputs() (
    IFS='
'
    set -f
    for output in ${WIBO_RETRY_OUTPUTS:-}; do
        rm -f -- "$output" || exit
    done
)

monitor=$(mktemp "${log}.monitor.XXXXXX") || exit 1
trap 'rm -f -- "$monitor"' 0
pid=
interrupted() {
    if [ -n "$pid" ]; then
        kill -TERM "$pid" 2>/dev/null || :
        wait "$pid" 2>/dev/null || :
    fi
    remove_outputs
    exit "$1"
}
trap 'interrupted 129' HUP
trap 'interrupted 130' INT
trap 'interrupted 143' TERM

timer=none
if command -v timeout >/dev/null 2>&1; then
    if LC_ALL=C timeout --verbose -k 0 0 true >/dev/null 2>&1; then
        timer=verbose
    else
        timer=quiet
    fi
fi

attempt() {
    # Only the monitor writes timeout's stderr. A tool cannot fake the
    # monitor line by printing it or returning 124/137 itself.
    case $timer in
        verbose) LC_ALL=C exec timeout --verbose -k "$GRACE" "$HUNG" sh -c 'exec "$@" 2>&1' sh "$@" ;;
        quiet) LC_ALL=C exec timeout -k "$GRACE" "$HUNG" sh -c 'exec "$@" 2>&1' sh "$@" ;;
        none) exec "$@" 2>&1 ;;
    esac
}

has_diagnostic() {
    WIBO_ALLOWED=$allowed LC_ALL=C awk '
        BEGIN { allowed = ENVIRON["WIBO_ALLOWED"] }
        { sub(/\r$/, "") }
        /^\*\*\* Analyzing Source Program \(f\) \*\*\*$/ { next }
        {
            upper = toupper($0)
            if (upper ~ /\([EF]\)|UNDEFINED|\*\*[[:space:]]*[0-9]+|INVALID COMMAND PARAMETER/)
                bad = 1
            while (match(upper, /\(W\)/)) {
                before = substr(upper, 1, RSTART - 1)
                upper = substr(upper, RSTART + RLENGTH)
                if (allowed == "" || before !~ ("(^|[[:space:]:])(" allowed ")[[:space:]]+$"))
                    bad = 1
            }
        }
        END { exit !bad }
    ' "$log"
}

n=1
while :; do
    remove_outputs || exit 1
    attempt "$@" <&0 >"$log" 2>"$monitor" &
    pid=$!
    wait "$pid"
    status=$?
    pid=
    if [ -s "$monitor" ]; then cat "$monitor" >>"$log" || exit 1; fi
    [ "$status" -eq 0 ] && exit 0
    remove_outputs || exit 1
    [ "$n" -le "$RETRIES" ] || exit "$status"
    case $status in
        124|137)
            grep -q '^timeout: sending signal TERM to command ' "$monitor" || exit "$status"
            reason="timed out"
            ;;
        132|134|135|139) reason="crashed (status $status)" ;;
        *)
            grep -Eiq '^[[:space:]]*(wibo:|Segmentation fault|Aborted)([[:space:](]|$)' "$log" || exit "$status"
            reason="crashed (status $status)"
            ;;
    esac
    # Refuse a retry on diagnostics or on a diagnostic scan that fails.
    has_diagnostic
    [ "$?" -eq 1 ] || exit "$status"
    cp -- "$log" "$log.attempt$n" || exit 1
    echo "$log: wibo $reason, retrying (output in $log.attempt$n)" >&2
    n=$((n + 1))
done
