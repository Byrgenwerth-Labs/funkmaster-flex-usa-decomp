#!/bin/bash
# carry.sh -- take the functions that a finished project has into our drafts, and keep those that match here.
# Run it from Git Bash in the project folder, after draft_measure.sh: bash tools/carry.sh [FINISHED SOURCE FOLDER]...
#
# Several folders are tried in turn, each for what doesn't match yet. build/carry/src then has all drafts, with a finished function in
# place of the draft wherever its bytes are the same. build/carry/map.txt says which: file, first line, last line, name, where it comes
# from ("-": still the draft). Nothing is written to src/.
#
# The default is Music 3000 (Europe), the same game from another compiler: https://github.com/lemiur/music-3000-europe-decomp, next to this project.
export MSYS_NO_PATHCONV=1 WSLENV=HH_GAME
ROOT=$(cd "$(dirname "$0")/.." && pwd -W 2>/dev/null || pwd)
cd "$ROOT/${HH_GAME:+games/$HH_GAME}" || exit 2
[ $# != 0 ] || set -- ../music-3000-europe-decomp/src
OUT=build/carry
LINUX=/mnt/$(echo "${ROOT:0:1}" | tr A-Z a-z)${ROOT:2}
HERE=$LINUX${HH_GAME:+/games/$HH_GAME}                    # carry reads and writes paths of the release's folder
[ -s build/draft/map.txt ] || { echo "no drafts yet: run tools/draft_measure.sh first"; exit 2; }
mkdir -p $OUT
run() { wsl.exe -e bash -c "cd '$LINUX' && $1"; }
run "make -s -C tools ../build/bin/carry" || exit 2
for h in $(cd build/draft/src && find . -name '*.h'); do mkdir -p "$OUT/src/$(dirname "$h")"; cp "build/draft/src/$h" "$OUT/src/$h"; done

# the names whose line range in map.txt covers one of the "file line" pairs on standard input
blame() {
    awk -F'\t' 'NR == FNR { n++; f[n] = $1; a[n] = $2; b[n] = $3; name[n] = $4; next }
        { split($0, at, " "); for (i = 1; i <= n; i++) if (f[i] == at[1] && at[2] >= a[i] && at[2] <= b[i]) print name[i] }' $OUT/map.txt - | sort -u
}

matching() { grep "^  MATCH" "$1" | tr -d '\r' | awk '{ print $3 }' | sort; }

DRAFT=build/draft
: > $OUT/skip.txt
for FROM; do
    echo "from $FROM"
    ok=
    for round in 1 2 3 4 5 6 7 8; do
        run "cd '$HERE' && '$LINUX/build/bin/carry' '$FROM' $DRAFT $OUT -skip $OUT/skip.txt" || exit 2
        HH_JOBS=12 HH_SRC=$OUT/src HH_BUILD=$OUT/out python "$ROOT/tools/compare.py" > $OUT/compare.txt 2>&1
        if grep -q "^build failed" $OUT/compare.txt; then
            # "game/game_cam.c:120: parse error" -> the function that line belongs to
            grep -E "^[A-Za-z0-9_/]+\.c:[0-9]+: " $OUT/compare.txt | grep -v "warning:" | tr -d '\r' | awk -F: '{ print $1, $2 }' | blame > $OUT/new.txt
            why="don't compile"
        else
            # what differs, if it was taken from there
            grep "^  DIFFERS" $OUT/compare.txt | tr -d '\r' | awk '{ print $3 }' | sort > $OUT/differs.txt
            awk -F'\t' '$5 != "-" { print $4 }' $OUT/map.txt | sort | comm -12 - $OUT/differs.txt > $OUT/new.txt
            why="differ"
            [ -s $OUT/new.txt ] || { ok=1; break; }
        fi
        [ -s $OUT/new.txt ] || { echo "a file doesn't compile, and no function is to blame:"; grep -E "error|failed|\.c:" $OUT/compare.txt | grep -v warning | head; exit 1; }
        echo "round $round: $(wc -l < $OUT/new.txt) $why"
        sed "s/\$/ $why/" $OUT/new.txt >> $OUT/skip.txt
    done
    [ "$ok" ] || { echo "not settled after $round rounds"; exit 1; }
    # the next folder starts from this result, and leaves alone what matches
    matching $OUT/compare.txt > $OUT/matched.txt
    rm -rf $OUT/before; mkdir $OUT/before; cp -r $OUT/src $OUT/map.txt $OUT/before/
    DRAFT=$OUT/before
    sed 's/$/ matches/' $OUT/matched.txt > $OUT/skip.txt
done
rm -rf $OUT/before

awk -F'\t' '$5 != "-" { print $4 }' $OUT/map.txt | sort > $OUT/carried.txt
echo "taken over and matching: $(comm -12 $OUT/carried.txt $OUT/matched.txt | wc -l) of $(wc -l < $OUT/carried.txt) of $(wc -l < $OUT/map.txt)"
echo "matching now but not as drafts: $(comm -13 <(awk '{ print $2 }' build/draft/matched.txt | sort) $OUT/matched.txt | tr '\n' ' ')"
echo "lost against the drafts: $(comm -23 <(awk '{ print $2 }' build/draft/matched.txt | sort) $OUT/matched.txt | tr '\n' ' ')"
tail -1 $OUT/compare.txt
