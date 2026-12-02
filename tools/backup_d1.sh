#!/usr/bin/env bash
# ============================================================
# D1 backup, and the restore that proves it is one.
#
# Cloudflare Time Travel keeps 30 days of point-in-time restore,
# which is genuinely good. It is not a backup on its own for two
# reasons: it lives in the same account as the thing it protects,
# and a restore procedure nobody has run is a hope rather than a
# plan.
#
#   ./tools/backup_d1.sh export          # to a local file
#   ./tools/backup_d1.sh verify FILE     # check it restores
#   ./tools/backup_d1.sh restore FILE    # into production, with confirmation
#   ./tools/backup_d1.sh timetravel      # show the Time Travel window
# ============================================================
set -euo pipefail

DB="${D1_DATABASE:-signalstudio}"
DIR="${BACKUP_DIR:-backups}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"

usage() { sed -n '2,20p' "$0" | sed 's/^# \{0,1\}//'; exit 1; }

cmd_export() {
  mkdir -p "$DIR"
  local out="$DIR/${DB}-${STAMP}.sql"
  echo "Exporting $DB ..."
  wrangler d1 export "$DB" --remote --output "$out"

  # An empty export is worse than no export: it gives
  # the impression of a backup. It is checked before celebrating.
  local lines
  lines=$(wc -l < "$out")
  if [ "$lines" -lt 10 ]; then
    echo "ERROR: the export has $lines lines. That is not a backup." >&2
    exit 1
  fi

  gzip -f "$out"
  echo "Wrote ${out}.gz ($(du -h "${out}.gz" | cut -f1), $lines lines before compression)"
  echo
  echo "Now verify it restores:  $0 verify ${out}.gz"
}

cmd_verify() {
  local file="${1:?give the backup file}"
  local tmpdb="verify-${STAMP}"

  echo "Creating a throwaway database to restore into ..."
  wrangler d1 create "$tmpdb" >/dev/null

  local sql="/tmp/${tmpdb}.sql"
  if [[ "$file" == *.gz ]]; then gunzip -c "$file" > "$sql"; else cp "$file" "$sql"; fi

  echo "Restoring ..."
  wrangler d1 execute "$tmpdb" --remote --file="$sql" --yes

  echo
  echo "Row counts in the restored copy:"
  wrangler d1 execute "$tmpdb" --remote --command "
    SELECT 'catalog' AS t, COUNT(*) AS n FROM catalog
    UNION ALL SELECT 'posts',      COUNT(*) FROM posts
    UNION ALL SELECT 'replies',    COUNT(*) FROM replies
    UNION ALL SELECT 'publishers', COUNT(*) FROM publishers
    UNION ALL SELECT 'reviews',    COUNT(*) FROM reviews;"

  echo
  read -r -p "Do those numbers look right? Delete the throwaway database? [y/N] " ok
  if [ "$ok" = "y" ]; then
    wrangler d1 delete "$tmpdb" --yes
    echo "Verified and cleaned up."
  else
    echo "Left in place as $tmpdb. Delete it yourself when done."
  fi
  rm -f "$sql"
}

cmd_restore() {
  local file="${1:?give the backup file}"
  echo "This restores into PRODUCTION ($DB)."
  echo "It does not empty the database first: existing rows with the same"
  echo "primary key will collide and the import will stop."
  echo
  read -r -p "Type the database name to confirm: " typed
  [ "$typed" = "$DB" ] || { echo "Aborted."; exit 1; }

  local sql="/tmp/restore-${STAMP}.sql"
  if [[ "$file" == *.gz ]]; then gunzip -c "$file" > "$sql"; else cp "$file" "$sql"; fi
  wrangler d1 execute "$DB" --remote --file="$sql" --yes
  rm -f "$sql"
  echo "Restored. Check https://eeg.studio/api/status"
}

cmd_timetravel() {
  echo "Time Travel window for $DB:"
  wrangler d1 time-travel info "$DB"
  echo
  echo "To restore to a moment:"
  echo "  wrangler d1 time-travel restore $DB --timestamp <ISO-8601>"
  echo
  echo "Time Travel covers the last 30 days and is the fastest route back"
  echo "from a bad migration. It does not cover the account being lost, or"
  echo "a deletion older than 30 days. That is what the exports are for."
}

case "${1:-}" in
  export)     cmd_export ;;
  verify)     shift; cmd_verify "$@" ;;
  restore)    shift; cmd_restore "$@" ;;
  timetravel) cmd_timetravel ;;
  *)          usage ;;
esac
