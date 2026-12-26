#!/bin/sh
# Who is on, who is banned; ban somebody, let him in again. For the window "Calypso Bans" (tools/ban_app) and by hand:
#   sh bans.sh show
#   sh bans.sh ban NAME [forever | SECONDS [REASON in base64]]
#   sh bans.sh unban NAME
export LC_ALL=C
cd "$(dirname "$0")" || exit 1
L=etc/banned; now=$(date +%s)
[ -e $L ] || { echo '# who is kept out: NAME, until when (seconds since 1970, or forever), why' > $L; chmod 644 $L; }
if [ "$1" != show ]; then
    case "$2" in ''|[!A-Za-z]*|*[!A-Za-z0-9_-]*) echo "not a name"; exit 2;; esac
    # one at a time, and the server never sees half a file
    exec 9> .bans.lock && flock 9 || exit 1
    # all lines but his; those that are over go, too
    tr -d '\000' < $L | grep -aviE "^[[:space:]]*$2([^A-Za-z0-9_-].*)?$" | awk -v now="$now" '!($2 ~ /^[0-9]+$/ && $1 !~ /^#/ && $2 + 0 <= now)' > .banned.new || exit 1
    case "$1" in
        ban)
            case "$3" in ''|forever) until=forever;; *[!0-9]*) echo "not a time"; exit 2;; *) until=$((now + $3));; esac
            case "$4" in *[!A-Za-z0-9+/=]*) echo "not a reason"; exit 2;; esac
            why=$(printf %s "$4" | base64 -d 2>/dev/null | tr -d '\000-\037\177' | head -c 300)
            printf '%s %s %s\n' "$2" "$until" "$why" >> .banned.new || exit 1;;
        unban) ;;
        *) echo "show, ban or unban"; exit 2;;
    esac
    [ -s .banned.new ] || echo '# who is kept out: NAME, until when (seconds since 1970, or forever), why' > .banned.new || exit 1
    chmod 644 .banned.new && mv .banned.new $L || exit 1
fi
tr -d '\r' < $L | awk -v now="$now" '/^[[:space:]]*(#|$)/ { next } { n = $1; $1 = ""; sub(/^ +/, "") }
    $0 == "" || /^#/ { print "banned", n, "forever"; next }
    $1 ~ /^[0-9]+$/ { if ($1 + 0 > now) print "banned", n, $0; next }
    $1 == "forever" { print "banned", n, $0; next }
    { print "banned", n, "forever", $0 }'
grep -aE '^(here|try) [A-Za-z0-9_ -]+$' keep/status 2>/dev/null
echo "end $now $(docker inspect -f '{{.State.Status}}' calypso-server 2>/dev/null)"
