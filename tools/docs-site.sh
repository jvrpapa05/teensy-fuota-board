#!/usr/bin/env bash
# Build the documentation site in website/ with Zensical.
#
#   tools/docs-site.sh            into build/docs/online/ and build/docs/offline/
#   tools/docs-site.sh --serve    show it on http://127.0.0.1:8000 while you edit
#
# The offline one works from a folder, without a web server: open its index.html.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"

venv="$TOOLS_DIR/docs-venv" wanted="$(sha256sum < "$REPO_DIR/website/requirements.txt")"
if [[ "$(cat "$venv/.made-from" 2>/dev/null)" != "$wanted" ]]; then
	rm -rf "$venv"; python3 -m venv "$venv"
	"$venv/bin/pip" install -q --require-hashes --no-deps -r "$REPO_DIR/website/requirements.txt"
	echo "$wanted" > "$venv/.made-from"
fi

out="$REPO_DIR/build/docs"
rm -rf "$out"; mkdir -p "$out"
cp -r "$REPO_DIR/website" "$out/src"
cp "$REPO_DIR"/arduino/board/public/{NOTICE,LICENSE.md} "$out/src/"
cd "$out/src"
[[ "${1:-}" != --serve ]] || exec "$venv/bin/zensical" serve
"$venv/bin/zensical" build --clean --strict
mv site "$out/online"

# Offline: what the pages would load from the internet comes along, checked against its hash.
get() {
	curl -fsSL "https://unpkg.com/$1" -o "$2"
	echo "$3  $2" | sha256sum -c --quiet
}
js=docs/assets/javascripts; mkdir -p "$js"
get mermaid@12.4.1/dist/mermaid.min.js "$js/mermaid.min.js" 9b5293fd4b93ee841010d1089147c585d2a29a7f9605070d2a0d8d3c32f90820
get glightbox@3.3.1/dist/js/glightbox.min.js "$js/glightbox.min.js" c67c59cdf980793b0216c9de9c6ebf688418838822af1e50b09439e3aa289ff3
get glightbox@3.3.1/dist/css/glightbox.min.css docs/stylesheets/glightbox.min.css 6d3f62d4d17969f9c70e9438cf671004725019e868123f2ebc295a006f8d5d2d
get iframe-worker@1.0.4/shim/index.js "$js/shim.js" e8e412dbcfea9b7e31b5ffa288d7b6035915e714c542f4176a0cdbe262fc9609
sed -i -e 's|^extra_css = \[|&"stylesheets/glightbox.min.css", |' \
	-e 's|^extra_css = .*|&\nextra_javascript = ["assets/javascripts/mermaid.min.js", "assets/javascripts/glightbox.min.js"]|' \
	-e '/"navigation.instant/d' -e 's|^\[project.theme\]|[project.plugins.offline]\nenabled = true\n\n&\nfont = false|' zensical.toml
"$venv/bin/zensical" build --clean --strict
python3 - <<'PY'
from pathlib import Path
for page in Path("site").rglob("*.html"):
    up = "../" * (len(page.relative_to("site").parts) - 1)
    page.write_text(page.read_text().replace("https://unpkg.com/iframe-worker/shim", f"{up}assets/javascripts/shim.js"))
PY
mv site "$out/offline"
echo "Made $out/online and $out/offline"
