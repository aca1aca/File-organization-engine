#!/usr/bin/env bash
# Renders every ```mermaid block of README.md into docs/diagrams/ as JPG.
# Requires Node.js (mermaid-cli is fetched through npx) and Python 3 with Pillow.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/docs/diagrams"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

NAMES=(01-code-architecture 02-data-flow 03-program-menu 04-data-model
       05-sequential-file-layout 06-index-sequential-layout 07-search-algorithm
       08-ordered-insert 09-sorted-overflow-chain 10-operation-pipeline)

# Split README.md into one .mmd file per mermaid block.
awk -v dir="$TMP" '
    /^```mermaid/ { n++; file = sprintf("%s/%02d.mmd", dir, n); inblock = 1; next }
    /^```/ && inblock { inblock = 0; next }
    inblock { print > file }
' "$ROOT/README.md"

count=$(ls "$TMP"/*.mmd | wc -l)
if [[ $count -ne ${#NAMES[@]} ]]; then
    echo "README has $count mermaid blocks, expected ${#NAMES[@]} - update NAMES." >&2
    exit 1
fi

echo '{"args":["--no-sandbox"]}' > "$TMP/puppeteer.json"
mkdir -p "$OUT"
i=0
for f in "$TMP"/*.mmd; do
    name="${NAMES[$i]}"; i=$((i + 1))
    echo "Rendering $name"
    npx -y @mermaid-js/mermaid-cli@11 -p "$TMP/puppeteer.json" -q -b white -s 3 -i "$f" -o "$TMP/$name.png"
    python3 -c 'import sys; from PIL import Image; Image.open(sys.argv[1]).convert("RGB").save(sys.argv[2], "JPEG", quality=92, optimize=True)' \
        "$TMP/$name.png" "$OUT/$name.jpg"
done
echo "Done: $OUT"
