#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# End-to-end tests for the 12 Priority 1 V10-inspired userland utilities.

set -eu

BIN_DIR="$1"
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

# 4. cut & paste
printf "a:b:c\n1:2:3\n" | "${BIN_DIR}/cut" -d: -f1,3 > "${TMP_DIR}/cut.out"
[ "$(cat "${TMP_DIR}/cut.out" | tr '\n' ';')" = "a:c;1:3;" ]
printf "x\ny\n" > "${TMP_DIR}/p1"
printf "1\n2\n" > "${TMP_DIR}/p2"
[ "$("${BIN_DIR}/paste" -d: "${TMP_DIR}/p1" "${TMP_DIR}/p2" | tr '\n' ';')" = "x:1;y:2;" ]

# 5. fold & fmt
[ "$(printf "abcdefghij\n" | "${BIN_DIR}/fold" -w 4 | wc -l | tr -d ' ')" = "3" ]
[ "$(printf "one two   three\nfour\n\nfive\n" | "${BIN_DIR}/fmt" -w 10 | wc -l | tr -d ' ')" = "4" ]

# 6. strings
printf '\0\1hello\0\2world!\0' | "${BIN_DIR}/strings" -n 5 > "${TMP_DIR}/str.out"
[ "$(cat "${TMP_DIR}/str.out" | tr '\n' ',')" = "hello,world!," ]

# 7. xargs
[ "$(printf "alpha beta\ngamma\n" | "${BIN_DIR}/xargs" -n 2 echo | tr '\n' ';')" = "alpha beta;gamma;" ]

# 8. cpio (-o, -t, -i)
printf "reunix cpio payload\n" > "${TMP_DIR}/src.txt"
(cd "${TMP_DIR}" && printf "src.txt\n" | "${BIN_DIR}/cpio" -o > archive.cpio)
[ "$("${BIN_DIR}/cpio" -it < "${TMP_DIR}/archive.cpio")" = "src.txt" ]
mkdir -p "${TMP_DIR}/extract"
(cd "${TMP_DIR}/extract" && "${BIN_DIR}/cpio" -i < "${TMP_DIR}/archive.cpio")
[ "$(cat "${TMP_DIR}/extract/src.txt")" = "reunix cpio payload" ]

# 9. compress & compress -d
printf "ABABABABABABABAB_REUNIX_LZW_TEST\n" > "${TMP_DIR}/lzw.in"
"${BIN_DIR}/compress" -c "${TMP_DIR}/lzw.in" > "${TMP_DIR}/lzw.Z"
"${BIN_DIR}/compress" -d -c "${TMP_DIR}/lzw.Z" > "${TMP_DIR}/lzw.out"
cmp -s "${TMP_DIR}/lzw.in" "${TMP_DIR}/lzw.out"

echo "PASS v10-userland-commands"
