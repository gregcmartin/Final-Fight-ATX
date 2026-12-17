#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/world/runs
test_group() {
    ids=''
    for item do
        case "$item" in
            guy)    mode='' fighter='' region=euro ;;
            us|japan) mode='' fighter='' region=$item ;;
            cody|haggar|team) mode='' fighter=$item region=euro ;;
            *) mode=$item fighter='' region=euro ;;
        esac
        SIXTH_REGION=$region FIGHTER=$fighter SCENE=$mode ./game/run.sh >"build/world/runs/$item.log" 2>&1 &
        ids="$ids $!"
    done
    failed=0
    for id in $ids; do wait "$id" || failed=1; done
    for item do
        grep 'passed ' "build/world/runs/$item.log" || {
            tail -12 "build/world/runs/$item.log"
            exit 1
        }
    done
    return "$failed"
}
if [ "${1:-}" = scenes ]; then
   test_group 000 001 002 100 101 102
   test_group 103 200 201 202 300 301
   test_group 400 500 501 502 600 700
else
   test_group guy cody haggar team
   test_group us
   test_group japan
fi
