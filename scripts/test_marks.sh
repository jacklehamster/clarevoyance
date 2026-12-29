#!/bin/sh
# Goes back to every landmark of the story (src/solstice/bookmark.cpp), with what was remembered there, and lets the bot
# play on for a few more: nobody may be stuck where they left the game. The landmarks are those that the bot printed as it
# played the chapters (make test-solstice-N). Usage: test_marks.sh PROGRAM FOLDER JOBS LOG...
if [ "$1" = one ]; then
    prog=$2; dir=$3; mark=${4%%|*}; vars=${4#*|}; name=$(echo "$mark" | cut -d' ' -f1-4 | tr ' ' _); chapter=${mark%% *}; long=450; [ "$chapter" = 7 ] && long=1500
    SOL_MARK="$mark" SOL_VARS="$vars" SOL_CHAPTER=$chapter SOL_ONE=1 SOL_NEXT=3 SOL_BOT=1 SOL_SHOTS="$dir" SOL_TIME=$long SOL_EVERY=99999 SOL_W=320 "$prog" > "$dir/$name.log" 2>&1
    echo "$name $(tail -1 "$dir/$name.log" | cut -c1-190)"; exit 0
fi
prog=$1; dir=$2; jobs=$3; shift 3; mkdir -p "$dir"
# the first landmark of a chapter is its beginning; a landmark is printed once more when it is over
cat "$@" | grep '^MARK' | sed 's/^MARK //' | awk '{ c = $1; k = $1 " " $2 " " $3 " " $4 } !(c in first) { first[c] = k } k == first[c] { next } !seen[k]++' | tr '\n' '\0' | xargs -0 -P "$jobs" -n 1 "$0" one "$prog" "$dir" > "$dir/all.txt"
echo "$(grep -c 'finished=1 gl=0' "$dir/all.txt") of $(wc -l < "$dir/all.txt") landmarks: she goes on"; ! grep -v 'finished=1 gl=0' "$dir/all.txt"
