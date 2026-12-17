#!/bin/sh
# usage: tst/run.sh <path to concat>

BIN=${1:-bin/concat}
TMP=$(mktemp -d) || exit 1
trap 'rm -rf "$TMP"' EXIT
pass=0
fail=0

# check <name> <expected exit code> <expected output, printf format> <input, printf format> [concat args...]
check()
{
   name=$1; code=$2; expected=$3; input=$4
   shift 4
   printf "$input" > "$TMP/in"
   printf "$expected" > "$TMP/expected"
   "$BIN" "$@" < "$TMP/in" > "$TMP/out" 2> "$TMP/err"
   result $? "$code" "$name"
}

# result <actual exit code> <expected exit code> <name>, compares $TMP/out with $TMP/expected
result()
{
   if [ "$1" -eq "$2" ] && cmp -s "$TMP/expected" "$TMP/out"; then
      pass=$((pass + 1))
   else
      fail=$((fail + 1))
      echo "FAIL: $3 (exit code $1, expected $2)"
      diff "$TMP/expected" "$TMP/out"
   fi
}

# README examples
check "simple"                 0 'abc\n'            'a\nb\nc\n'
check "separator"              0 'a,b,c\n'          'a\nb\nc\n'           -s ','
check "long separator"         0 'a - b - c\n'      'a\nb\nc\n'           -s ' - '
check "tab separator"          0 'a\tb\tc\n'        'a\nb\nc\n'           -e -s '\t'
check "keep empty lines"       0 'a;;b;;c\n'        'a\n\nb\n\nc\n'       -s ';'
check "-l"                     0 'a;b;c\n'          'a\n\nb\n\nc\n'       -s ';' -l
check "keep whitespace"        0 'a:  b:    c\n'    'a\n  b\n    c\n'     -s ':'
check "-w"                     0 'a:b:c\n'          'a\n  b\n    c\n'     -s ':' -w
check "-g"                     0 'abc\nabc\n'       'a\nb\nc\na\nb\nc\n'  -g 3
check "-g -S"                  0 'abc\n---\nabc\n'  'a\nb\nc\na\nb\nc\n'  -e -g 3 -S '\n---\n'
check "-n"                     0 'ab'               'a\nb\n'              -n

# file arguments and stdin
printf 'a\nb\n' > "$TMP/file"
check "file, other stdin"      0 'a,b\n'            'ignored\n'           -s ',' "$TMP/file"
check "- reads stdin"          0 'a,b\n'            'a\nb\n'              -s ',' -
check "too many files"         3 ''                 ''                    "$TMP/file" "$TMP/file"
check "missing file"           4 ''                 ''                    "$TMP/missing"
check "directory"              9 ''                 ''                    "$TMP"

# -l and -w at the edges
check "edges without -l"       0 ';a;  b;c;\n'      '\na\n  b\nc\n\n'     -s ';'
check "edges -l"               0 'a;  b;c\n'        '\na\n  b\nc\n\n'     -s ';' -l
check "edges -l -w"            0 'a;b;c\n'          '\na\n  b\nc\n\n'     -s ';' -l -w
check "-w first line"          0 'a;b\n'            '  a\n  b\n'          -s ';' -w
check "-l keeps spaces"        0 'a;  ;b\n'         'a\n  \nb\n'          -s ';' -l
check "-l -w drops spaces"     0 'a;b\n'            'a\n  \nb\n  \n'      -s ';' -l -w
check "-l with groups"         0 'ab\nc\n'          '\na\n\nb\n\nc\n\n'   -l -g 2
check "-l complete group"      0 'ab\n'             'a\nb\n\n'            -l -g 2

# escape sequences
check "-e without separators"  0 'ab\nc\n'          'a\nb\nc\n'           -e -g 2
check "backslash"              0 'a\\b\n'           'a\nb\n'              -e -s '\\'
check "tab, backslash"         0 'a\t\\b\n'         'a\nb\n'              -e -s '\t\\'
check "tab, unknown sequence"  0 'a\t\\xb\n'        'a\nb\n'              -e -s '\t\x'
check "trailing backslash"     0 'a\t\\b\n'         'a\nb\n'              -e -s '\t\'

# group size
for size in abc 0 -2 2x '' 99999999999999999999; do
   check "-g '$size'"          11 ''                'a\nb\n'              -g "$size"
done

# paragraphs
check "-p"                     0 'a b\n\nc\n'       'a\nb\n\nc\n'         -p -s ' '
check "-p -l"                  0 'a b\nc\n'         'a\nb\n\nc\n'         -p -l -s ' '
check "-p several empty lines" 0 'a\n\n\nb\n'       'a\n\n\nb\n'          -p
check "-p -l several empty"    0 'a\nb\n'           'a\n\n\nb\n'          -p -l
check "-p empty at edges"      0 '\na b\n\n'        '\na\nb\n\n'          -p -s ' '
check "-p -l empty at edges"   0 'a b\n'            '\n\na\nb\n\n\n'      -p -l -s ' '
check "-p keeps spaces line"   0 'a;  ;b\n'         'a\n  \nb\n'          -p -s ';'
check "-p -w ends paragraph"   0 'a\n\nb\n'         'a\n  \nb\n'          -p -w -s ';'
check "-p -n"                  0 'a b\nc'           'a\nb\n\nc\n'         -p -l -n -s ' '
check "-p without separator"   0 'ab\n\ncd\n'       'a\nb\n\nc\nd\n'      -p
check "-p -l -S"                0 'a b\n---\nc\n'  'a\nb\n\nc\n'         -p -l -s ' ' -e -S '\n---\n'
check "-p -S keeps empty lines" 0 'a b |\nc\n'      'a\nb\n\nc\n'         -p -s ' ' -S ' |'
check "-p -S several empty"    0 'a|\n\nb\n'        'a\n\n\nb\n'          -p -S '|'
check "-p -l -S several empty" 0 'a|b\n'            'a\n\n\nb\n'          -p -l -S '|'
check "-p -S not at the end"   0 'a\n'              'a\n\n'              -p -l -S '|'
check "-p -S trailing empty"   0 'a|\n'             'a\n\n'              -p -S '|'
check "-p -S leading empty"    0 '\na\n'            '\na\n'              -p -S '|'
check "-p and -g"              5 ''                 'a\n'                 -p -g 2
check "-g and -p"              5 ''                 'a\n'                 -g 2 -p

# long separators
long=$(printf '%0600d' 0)
check "600 character -s"       0 "a${long}b\n"      'a\nb\n'              -s "$long"
check "600 character -S"       0 "a${long}b\n"      'a\nb\n'              -g 1 -S "$long"

# write error, /dev/full only exists on some systems
if [ -c /dev/full ]; then
   : > "$TMP/expected"
   : > "$TMP/out"
   "$BIN" "$TMP/file" > /dev/full 2> "$TMP/err"
   result $? 10 "write error"
else
   echo "SKIP: write error (no /dev/full)"
fi

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
