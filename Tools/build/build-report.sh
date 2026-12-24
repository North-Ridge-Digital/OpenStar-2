#!/bin/sh
# Build OS2 .NET projects one by one and summarize compiler errors.
# usage: build-report.sh <csproj>...   (run from Git Bash)
for p in "$@"; do
  n=$(basename "$p" .csproj)
  log="${TMPDIR:-/tmp}/os2-build-$n.log"
  dotnet build "$p" -nologo -v q -clp:NoSummary -p:Configuration=Release > "$log" 2>&1
  rc=$?
  errs=$(grep -E ': error ' "$log" | sort -u | wc -l)
  printf "%-28s rc=%-2s errors=%s\n" "$n" "$rc" "$errs"
  grep -E ': error ' "$log" | sort -u | sed -E 's/.*: error ([A-Z0-9]+):.*/\1/' | sort | uniq -c | sort -rn | head -5 | sed 's/^/      /'
done
