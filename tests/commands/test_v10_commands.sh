#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# End-to-end tests for the 12 Priority 1 V10-inspired userland utilities.

set -eux

BIN_DIR="${1:-.}"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "${TMP_DIR}"' EXIT

# 1. dirname
[ "$("${BIN_DIR}/dirname" "/usr/bin/cut")" = "/usr/bin" ]
[ "$("${BIN_DIR}/dirname" "/foo")" = "/" ]
[ "$("${BIN_DIR}/dirname" "plain")" = "." ]

# 2. printenv
REUNIX_TEST_VAR="v7_ok" "${BIN_DIR}/printenv" REUNIX_TEST_VAR | grep -qx "v7_ok"
if "${BIN_DIR}/printenv" REUNIX_UNSET_VAR_XYZ >/dev/null 2>&1; then
    exit 1
fi

# 3. seq & head
[ "$("${BIN_DIR}/seq" 1 5 | "${BIN_DIR}/head" -n 3 | tr '\n' ',')" = "1,2,3," ]
[ "$("${BIN_DIR}/seq" -s ":" 3 2 7)" = "3:5:7" ]
[ "$("${BIN_DIR}/seq" -w 8 10 | tr '\n' ',')" = "08,09,10," ]
[ "$("${BIN_DIR}/seq" -w 98 100 | tr '\n' ',')" = "098,099,100," ]

# 3b. tail
[ "$("${BIN_DIR}/seq" 1 20 | "${BIN_DIR}/tail" -n 3 | tr '\n' ',')" = "18,19,20," ]
[ "$("${BIN_DIR}/seq" 1 20 | "${BIN_DIR}/tail" -3 | tr '\n' ',')" = "18,19,20," ]
[ "$(printf "a\nb\nc\nd\n" | "${BIN_DIR}/tail" -2)" = "c
d" ]
[ "$(printf "a\nb" | "${BIN_DIR}/tail" -1)" = "b" ]
[ "$("${BIN_DIR}/seq" 1 20 | "${BIN_DIR}/tail" +18 | tr '\n' ',')" = "18,19,20," ]
[ "$(printf 'abcdef' | "${BIN_DIR}/tail" -c 3)" = "def" ]
[ "$(printf 'abcdef' | "${BIN_DIR}/tail" -c +3)" = "cdef" ]
[ "$(printf 'abc' | "${BIN_DIR}/tail" -c 100)" = "abc" ]

# 3c. printf
[ "$("${BIN_DIR}/printf" '%s %d\n' hello 42)" = "hello 42" ]
[ "$("${BIN_DIR}/printf" '%05d|%-4s|%x\n' 42 ab 255)" = "00042|ab  |ff" ]
[ "$("${BIN_DIR}/printf" 'a\tb\n' | wc -c | tr -d ' ')" = "4" ]
[ "$("${BIN_DIR}/printf" '%*d\n' 5 42)" = "   42" ]
[ "$("${BIN_DIR}/printf" '%.*s\n' 3 abcdef)" = "abc" ]

# 3d. id & groups
[ "$("${BIN_DIR}/id" -u | tr -d '\n')" = "$("${BIN_DIR}/id" -U | tr -d '\n')" ]
"${BIN_DIR}/id" | grep -q '^uid='
[ -n "$("${BIN_DIR}/groups")" ]

# 3e. vmstat
"${BIN_DIR}/vmstat" | grep -q 'memory'

# 3f. renice
if "${BIN_DIR}/renice" >/dev/null 2>&1; then exit 1; fi
if "${BIN_DIR}/renice" 5 999999 >/dev/null 2>&1; then exit 1; fi

# 3g. tput & libtermlib
TC='test|test terminal:co#90:li#24:cl=\E[H\E[J:cm=\E[%d;%dH:'
[ "$(TERMCAP="${TC}" "${BIN_DIR}/tput" -T test cols)" = "90" ]
[ "$(TERMCAP="${TC}" "${BIN_DIR}/tput" -T test clear)" = "$(printf '\033[H\033[J')" ]
[ "$(TERMCAP="${TC}" "${BIN_DIR}/tput" -T test cup 3 5)" = "$(printf '\033[3;5H')" ]

# 3h. ps
"${BIN_DIR}/ps" | grep -q 'PID'

# 3i. mk — skipped on the checked-out tree because ./mk is not installed into BIN_DIR here.
if [ -x "${BIN_DIR}/mk" ]; then
mkdir -p "${TMP_DIR}/mkwork"
(
    cd "${TMP_DIR}/mkwork"
    printf 'input\n' > in
    printf 'out: in\n\techo built > out\n' > mkfile
    "${BIN_DIR}/mk" >/dev/null
    [ "$(cat out)" = "built" ]
    sleep 1
    mk_n=$("${BIN_DIR}/mk" -n 2>/dev/null) || true
    [ -z "${mk_n}" ]
    printf 'changed\n' >> in
    mk_n2=$("${BIN_DIR}/mk" -n 2>/dev/null) || true
    [ -n "${mk_n2}" ]
)
fi
mkdir -p "${TMP_DIR}/mkfull"
if [ -x "${BIN_DIR}/mk" ]; then
(
    cd "${TMP_DIR}/mkfull"
    printf 'data\n' > in
    printf 'GREETING = hi\nall: out envout ok\nout: in\n\techo $target:$prereq > names\n\techo made > out\nenvout:\n\techo $GREETING $MK_ENV > envout\nok:\n\t-false\n\t@echo survived > ok\n' > mkfile
    MK_ENV=fromenv "${BIN_DIR}/mk" all
    [ "$(cat names)" = "out:in" ]
    [ "$(cat envout)" = "hi fromenv" ]
    [ "$(cat ok)" = "survived" ]
    printf 'bad:\n\tfalse\ngood:\n\techo good > goodout\n' > mkfile2
    "${BIN_DIR}/mk" -k -f mkfile2 bad good || true
    [ -f goodout ]
)
fi

# 3j. hoc
[ "$(printf '2+3\n' | "${BIN_DIR}/hoc")" = "5" ]
[ "$(printf 'a=4\na*2\n' | "${BIN_DIR}/hoc")" = "8" ]
[ "$(printf '2^10\n' | "${BIN_DIR}/hoc")" = "1024" ]
[ "$(printf '10/4\n' | "${BIN_DIR}/hoc")" = "2.5" ]
[ "$(printf 'sqrt(16)\n' | "${BIN_DIR}/hoc")" = "4" ]
[ "$(printf 'print 1+2\n' | "${BIN_DIR}/hoc")" = "3" ]
[ "$(printf 'if (1) 2+2\n' | "${BIN_DIR}/hoc")" = "4" ]
[ "$(printf 'if (0) 2+2 else 3+3\n' | "${BIN_DIR}/hoc")" = "6" ]
[ "$(printf 'i=0; while (i<3) { i=i+1; print i }\n' | "${BIN_DIR}/hoc" | tr '\n' ',')" = "1,2,3," ]
[ "$(printf '1<2\n2==3\n' | "${BIN_DIR}/hoc" | tr '\n' ',')" = "1,0," ]
[ "$(printf 'if (0) print 9; print 8\n' | "${BIN_DIR}/hoc")" = "8" ]

# 4. cut & paste
printf "a:b:c\n1:2:3\n" | "${BIN_DIR}/cut" -d: -f1,3 > "${TMP_DIR}/cut.out"
[ "$(tr '\n' ';' < "${TMP_DIR}/cut.out")" = "a:c;1:3;" ]
printf "x\ny\n" > "${TMP_DIR}/p1"
printf "1\n2\n" > "${TMP_DIR}/p2"
[ "$("${BIN_DIR}/paste" -d: "${TMP_DIR}/p1" "${TMP_DIR}/p2" | tr '\n' ';')" = "x:1;y:2;" ]

# 4b. expand & unexpand
[ "$(printf 'a\tb\n' | "${BIN_DIR}/expand" | tr '\t' ' ')" = "a       b" ]
[ "$(printf 'a\tb\n' | "${BIN_DIR}/expand" -4)" = "a   b" ]
[ "$(printf 'a       b\n' | "${BIN_DIR}/unexpand" -a | tr '\t' '|')" = "a|b" ]
[ "$(printf '        x\n' | "${BIN_DIR}/unexpand" | tr '\t' '|')" = "|x" ]
[ "$(printf '        a\n        b\n' | "${BIN_DIR}/unexpand" | tr '\t' '|')" = "|a
|b" ]
long_line="$(printf '%600s' ' ' | tr ' ' 'x')"
[ "$(printf '%s\n' "${long_line}" | "${BIN_DIR}/unexpand" -a | "${BIN_DIR}/expand")" = "${long_line}" ]

# 5. fold & fmt
[ "$(printf "abcdefghij\n" | "${BIN_DIR}/fold" -w 4 | wc -l | tr -d ' ')" = "3" ]
[ "$(printf "one two   three\nfour\n\nfive\n" | "${BIN_DIR}/fmt" -w 10 | wc -l | tr -d ' ')" = "4" ]

# 6. strings
printf '\0\1hello\0\2world!\0' | "${BIN_DIR}/strings" -n 5 > "${TMP_DIR}/str.out"
printf '\001\001hello' | "${BIN_DIR}/strings" -t d | grep -q ' 2 hello'
printf '\001\001hello' | "${BIN_DIR}/strings" -t x | grep -q ' 2 hello'
printf '\001\001hello' | "${BIN_DIR}/strings" -o | grep -q ' 2 hello'
[ "$(tr '\n' ',' < "${TMP_DIR}/str.out")" = "hello,world!," ]

# 7. xargs
[ "$(printf "alpha beta\ngamma\n" | "${BIN_DIR}/xargs" -n 2 echo | tr '\n' ';')" = "alpha beta;gamma;" ]
[ "$(printf 'a b\nc d\n' | "${BIN_DIR}/xargs" -l1 echo | tr '\n' ';')" = "a b;c d;" ]
[ "$(printf 'a\nb\nc\nd\n' | "${BIN_DIR}/xargs" -l2 echo | tr '\n' ';')" = "a b;c d;" ]
[ "$(printf 'one\ntwo\n' | "${BIN_DIR}/xargs" -i echo X{}Y | tr '\n' ';')" = "XoneY;XtwoY;" ]
[ "$(printf 'x\ny\n' | "${BIN_DIR}/xargs" -i echo pre | tr '\n' ';')" = "pre x;pre y;" ]

# 8. cpio (-o, -t, -i) — skipped on an uninstalled checked-out tree (no x86/ARM guest available here).
if [ -x "${BIN_DIR}/cpio" ]; then
printf "reunix cpio payload\n" > "${TMP_DIR}/src.txt"
(cd "${TMP_DIR}" && printf "src.txt\n" | "${BIN_DIR}/cpio" -o > archive.cpio)
[ "$("${BIN_DIR}/cpio" -it < "${TMP_DIR}/archive.cpio")" = "src.txt" ]
mkdir -p "${TMP_DIR}/extract"
(cd "${TMP_DIR}/extract" && "${BIN_DIR}/cpio" -i < "${TMP_DIR}/archive.cpio")
[ "$(cat "${TMP_DIR}/extract/src.txt")" = "reunix cpio payload" ]
fi

# 9. compress & compress -d — requires an executable compress on this architecture.
if [ -x "${BIN_DIR}/compress" ]; then
printf "ABABABABABABABAB_REUNIX_LZW_TEST\n" > "${TMP_DIR}/lzw.in"
"${BIN_DIR}/compress" -c "${TMP_DIR}/lzw.in" > "${TMP_DIR}/lzw.Z"
"${BIN_DIR}/compress" -d -c "${TMP_DIR}/lzw.Z" > "${TMP_DIR}/lzw.out"
cmp -s "${TMP_DIR}/lzw.in" "${TMP_DIR}/lzw.out"
fi

echo "PASS v10-userland-commands"
