echo "=== CONF_UTILITIES ==="
rm -rf /tmp/confutil
mkdir /tmp/confutil
printf 'alpha\nbeta\ngamma\n' > /tmp/confutil/in
cd /tmp/confutil || exit 1

if test -f /bin/cat || test -f /usr/bin/cat; then
  out=`cat in`
  exp=`printf 'alpha\nbeta\ngamma'`
  if test "$out" = "$exp"; then echo "CONF_RESULT utilities.cat PASS"; else echo "CONF_RESULT utilities.cat FAIL"; fi
else echo "CONF_RESULT utilities.cat UNSUPPORTED"; fi

if test -f /bin/cp || test -f /usr/bin/cp; then
  cp in cp.out 2>/dev/null && cmp -s in cp.out && echo "CONF_RESULT utilities.cp PASS" || echo "CONF_RESULT utilities.cp FAIL"
else echo "CONF_RESULT utilities.cp UNSUPPORTED"; fi

if test -f /bin/mv || test -f /usr/bin/mv; then
  cp in mv.in 2>/dev/null; mv mv.in mv.out 2>/dev/null && test -f mv.out && echo "CONF_RESULT utilities.mv PASS" || echo "CONF_RESULT utilities.mv FAIL"
else echo "CONF_RESULT utilities.mv UNSUPPORTED"; fi

if test -f /bin/rm || test -f /usr/bin/rm; then
  touch rmfile 2>/dev/null; rm -f rmfile 2>/dev/null && test ! -f rmfile && echo "CONF_RESULT utilities.rm PASS" || echo "CONF_RESULT utilities.rm FAIL"
else echo "CONF_RESULT utilities.rm UNSUPPORTED"; fi

if test -f /bin/mkdir || test -f /usr/bin/mkdir; then
  mkdir sub 2>/dev/null && test -d sub && rmdir sub 2>/dev/null && echo "CONF_RESULT utilities.mkdir_rmdir PASS" || echo "CONF_RESULT utilities.mkdir_rmdir FAIL"
else echo "CONF_RESULT utilities.mkdir_rmdir UNSUPPORTED"; fi

if test -f /bin/ln || test -f /usr/bin/ln; then
  ln in hard 2>/dev/null && test -f hard && echo "CONF_RESULT utilities.ln PASS" || echo "CONF_RESULT utilities.ln FAIL"
else echo "CONF_RESULT utilities.ln UNSUPPORTED"; fi

if test -f /bin/chmod || test -f /usr/bin/chmod; then
  cp in modefile 2>/dev/null
  chmod 600 modefile 2>/dev/null
  perm=`ls -l modefile | awk '{print $1}'`
  if test "$perm" = "-rw-------"; then echo "CONF_RESULT utilities.chmod PASS"; else echo "CONF_RESULT utilities.chmod FAIL"; fi
else echo "CONF_RESULT utilities.chmod UNSUPPORTED"; fi

if test -f /bin/expr || test -f /usr/bin/expr; then
  out=`expr 2 + 3`
  test "$out" = 5 && echo "CONF_RESULT utilities.expr PASS" || echo "CONF_RESULT utilities.expr FAIL"
else echo "CONF_RESULT utilities.expr UNSUPPORTED"; fi

if test -f /bin/wc || test -f /usr/bin/wc; then
  out=`wc -l < in`
  test "$out" -eq 3 && echo "CONF_RESULT utilities.wc PASS" || echo "CONF_RESULT utilities.wc FAIL"
else echo "CONF_RESULT utilities.wc UNSUPPORTED"; fi

if test -f /bin/head || test -f /usr/bin/head; then
  out=`head -n 2 in | wc -l`
  test "$out" -eq 2 && echo "CONF_RESULT utilities.head PASS" || echo "CONF_RESULT utilities.head FAIL"
else echo "CONF_RESULT utilities.head UNSUPPORTED"; fi

if test -f /bin/tail || test -f /usr/bin/tail; then
  out=`tail -n 1 in`
  test "$out" = gamma && echo "CONF_RESULT utilities.tail PASS" || echo "CONF_RESULT utilities.tail FAIL"
else echo "CONF_RESULT utilities.tail UNSUPPORTED"; fi

if test -f /bin/sort || test -f /usr/bin/sort; then
  out=`printf 'b\na\n' | sort | head -n 1`
  test "$out" = a && echo "CONF_RESULT utilities.sort PASS" || echo "CONF_RESULT utilities.sort FAIL"
else echo "CONF_RESULT utilities.sort UNSUPPORTED"; fi

if test -f /bin/uniq || test -f /usr/bin/uniq; then
  out=`printf 'a\na\nb\n' | uniq | wc -l`
  test "$out" -eq 2 && echo "CONF_RESULT utilities.uniq PASS" || echo "CONF_RESULT utilities.uniq FAIL"
else echo "CONF_RESULT utilities.uniq UNSUPPORTED"; fi

if test -f /bin/tr || test -f /usr/bin/tr; then
  out=`printf 'abc\n' | tr a-z A-Z`
  test "$out" = ABC && echo "CONF_RESULT utilities.tr PASS" || echo "CONF_RESULT utilities.tr FAIL"
else echo "CONF_RESULT utilities.tr UNSUPPORTED"; fi

if test -f /bin/cut || test -f /usr/bin/cut; then
  out=`printf 'a:b\n' | cut -d: -f2`
  test "$out" = b && echo "CONF_RESULT utilities.cut PASS" || echo "CONF_RESULT utilities.cut FAIL"
else echo "CONF_RESULT utilities.cut UNSUPPORTED"; fi

if test -f /bin/paste || test -f /usr/bin/paste; then
  printf 'a\n' > p1
  printf 'b\n' > p2
  out=`paste -d: p1 p2`
  test "$out" = a:b && echo "CONF_RESULT utilities.paste PASS" || echo "CONF_RESULT utilities.paste FAIL"
else echo "CONF_RESULT utilities.paste UNSUPPORTED"; fi

if test -f /bin/sed || test -f /usr/bin/sed; then
  out=`printf 'hello\n' | sed 's/hello/world/'`
  test "$out" = world && echo "CONF_RESULT utilities.sed PASS" || echo "CONF_RESULT utilities.sed FAIL"
else echo "CONF_RESULT utilities.sed UNSUPPORTED"; fi

if test -f /bin/grep || test -f /usr/bin/grep; then
  echo hello | grep hello >/dev/null && echo "CONF_RESULT utilities.grep_basic PASS" || echo "CONF_RESULT utilities.grep_basic FAIL"
  if echo abc | grep -E 'a(b|c)c' >/dev/null 2>&1; then echo "CONF_RESULT utilities.grep_extended PASS"; else echo "CONF_RESULT utilities.grep_extended FAIL"; fi
else echo "CONF_RESULT utilities.grep_basic UNSUPPORTED"; echo "CONF_RESULT utilities.grep_extended UNSUPPORTED"; fi

if test -f /bin/find || test -f /usr/bin/find; then
  out=`find . -name in -print | wc -l`
  test "$out" -ge 1 && echo "CONF_RESULT utilities.find PASS" || echo "CONF_RESULT utilities.find FAIL"
else echo "CONF_RESULT utilities.find UNSUPPORTED"; fi

if test -f /bin/xargs || test -f /usr/bin/xargs; then
  out=`printf 'a\nb\n' | xargs echo`
  test "$out" = "a b" && echo "CONF_RESULT utilities.xargs PASS" || echo "CONF_RESULT utilities.xargs FAIL"
else echo "CONF_RESULT utilities.xargs UNSUPPORTED"; fi

if test -f /bin/basename || test -f /usr/bin/basename; then
  out=`basename /usr/bin/cut`
  test "$out" = cut && echo "CONF_RESULT utilities.basename PASS" || echo "CONF_RESULT utilities.basename FAIL"
else echo "CONF_RESULT utilities.basename UNSUPPORTED"; fi

if test -f /usr/bin/dirname || test -f /bin/dirname; then
  out=`dirname /usr/bin/cut`
  test "$out" = /usr/bin && echo "CONF_RESULT utilities.dirname PASS" || echo "CONF_RESULT utilities.dirname FAIL"
else echo "CONF_RESULT utilities.dirname UNSUPPORTED"; fi

if test -f /bin/date || test -f /usr/bin/date; then
  out=`date`
  test -n "$out" && echo "CONF_RESULT utilities.date PASS" || echo "CONF_RESULT utilities.date FAIL"
else echo "CONF_RESULT utilities.date UNSUPPORTED"; fi

if test -f /bin/pwd || test -f /usr/bin/pwd; then
  out=`pwd`
  test "$out" = /tmp/confutil && echo "CONF_RESULT utilities.pwd PASS" || echo "CONF_RESULT utilities.pwd FAIL"
else echo "CONF_RESULT utilities.pwd UNSUPPORTED"; fi

if test -f /usr/bin/id || test -f /bin/id; then
  id >/dev/null 2>&1 && echo "CONF_RESULT utilities.id PASS" || echo "CONF_RESULT utilities.id FAIL"
else echo "CONF_RESULT utilities.id UNSUPPORTED"; fi

if test -f /usr/bin/getconf || test -f /bin/getconf; then
  if getconf _POSIX_VERSION >/dev/null 2>&1; then echo "CONF_RESULT utilities.getconf PASS"; else echo "CONF_RESULT utilities.getconf FAIL"; fi
else echo "CONF_RESULT utilities.getconf UNSUPPORTED"; fi

if test -f /usr/bin/locale || test -f /bin/locale; then
  if locale >/dev/null 2>&1; then echo "CONF_RESULT utilities.locale PASS"; else echo "CONF_RESULT utilities.locale FAIL"; fi
else echo "CONF_RESULT utilities.locale UNSUPPORTED"; fi

if test -f /usr/bin/mkfifo || test -f /bin/mkfifo; then
  if mkfifo fifo1 2>/dev/null; then echo "CONF_RESULT utilities.mkfifo PASS"; else echo "CONF_RESULT utilities.mkfifo FAIL"; fi
else echo "CONF_RESULT utilities.mkfifo UNSUPPORTED"; fi

if test -f /usr/bin/tee || test -f /bin/tee; then
  printf 'z\n' > z.exp
  printf 'z\n' > z.in
  tee tee.out < z.in > /tmp/tee.out 2>/dev/null
  cmp tee.out z.exp >/dev/null 2>&1 && echo "CONF_RESULT utilities.tee PASS" || echo "CONF_RESULT utilities.tee FAIL"
else echo "CONF_RESULT utilities.tee UNSUPPORTED"; fi

if test -f /usr/bin/touch || test -f /bin/touch; then
  touch touchfile 2>/dev/null && test -f touchfile && echo "CONF_RESULT utilities.touch PASS" || echo "CONF_RESULT utilities.touch FAIL"
else echo "CONF_RESULT utilities.touch UNSUPPORTED"; fi

if test -f /usr/bin/printf || test -f /bin/printf; then
  out=`printf '%05d' 42`
  test "$out" = 00042 && echo "CONF_RESULT utilities.printf PASS" || echo "CONF_RESULT utilities.printf FAIL"
else echo "CONF_RESULT utilities.printf UNSUPPORTED"; fi

if test -f /bin/awk || test -f /usr/bin/awk; then
  out=`printf '2 3\n' | awk '{print $2}'`
  test "$out" = 3 && echo "CONF_RESULT utilities.awk PASS" || echo "CONF_RESULT utilities.awk FAIL"
else echo "CONF_RESULT utilities.awk UNSUPPORTED"; fi

if test -f /bin/cmp || test -f /usr/bin/cmp; then
  cmp in cp.out >/dev/null 2>&1 && echo "CONF_RESULT utilities.cmp PASS" || echo "CONF_RESULT utilities.cmp FAIL"
else echo "CONF_RESULT utilities.cmp UNSUPPORTED"; fi

if test -f /bin/diff || test -f /usr/bin/diff; then
  cp in diff.out 2>/dev/null
  diff in diff.out >/dev/null 2>&1 && echo "CONF_RESULT utilities.diff PASS" || echo "CONF_RESULT utilities.diff FAIL"
else echo "CONF_RESULT utilities.diff UNSUPPORTED"; fi

if test -f /bin/od || test -f /usr/bin/od; then
  od -c in >/dev/null 2>&1 && echo "CONF_RESULT utilities.od PASS" || echo "CONF_RESULT utilities.od FAIL"
else echo "CONF_RESULT utilities.od UNSUPPORTED"; fi

if test -f /bin/sleep || test -f /usr/bin/sleep; then
  sleep 0 2>/dev/null && echo "CONF_RESULT utilities.sleep PASS" || echo "CONF_RESULT utilities.sleep FAIL"
else echo "CONF_RESULT utilities.sleep UNSUPPORTED"; fi

if test -f /usr/bin/env || test -f /bin/env; then
  env >/dev/null 2>&1 && echo "CONF_RESULT utilities.env PASS" || echo "CONF_RESULT utilities.env FAIL"
else echo "CONF_RESULT utilities.env UNSUPPORTED"; fi

echo "=== CONF_UTILITIES_END ==="
