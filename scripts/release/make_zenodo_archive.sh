#!/usr/bin/env bash
# scripts/release/make_zenodo_archive.sh
#
# Build a self-contained source archive for a Zenodo deposit. GitHub's source archives (and
# Zenodo's GitHub integration, which uses them) leave the vendor/hqc-ref submodule empty, so
# they do not build. This one contains the submodule at the commit recorded in REF.
#
# Only committed files are packed. The same REF always gives the same bytes (for the same
# tar and gzip versions).
#
# Usage: make_zenodo_archive.sh [REF] [--out DIR] [--test]
#   REF        tag or commit to pack (default: HEAD)
#   --out DIR  output directory (default: build/zenodo)
#   --test     also unpack the archive outside the repo and run the vector_zvk KATs at
#              HQC-128 from it (needs the toolchain and Spike, see README.md)
#
# Output: hqc-riscv-thesis-<tag or commit>.tar.gz and its .sha256

set -euo pipefail
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SUB=vendor/hqc-ref

usage() { sed -n '4,19p' "$0" | sed 's/^# \{0,1\}//'; }
die() { echo "[zenodo] ERROR: $*" >&2; exit 1; }

REF="" OUT="$REPO_ROOT/build/zenodo" TEST=0
while [[ $# -gt 0 ]]; do
    case "$1" in
        --out)     OUT="${2:?--out needs a directory}"; shift 2 ;;
        --test)    TEST=1; shift ;;
        -h|--help) usage; exit 0 ;;
        -*)        usage >&2; die "unknown option $1" ;;
        *)         [[ -z "$REF" ]] || die "more than one REF"; REF="$1"; shift ;;
    esac
done
REF="${REF:-HEAD}"
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
cd "$REPO_ROOT"

commit="$(git rev-parse --verify --quiet "$REF^{commit}")" || die "not a commit: $REF"
sub_commit="$(git ls-tree "$commit" "$SUB" | awk '$2 == "commit" {print $3}')"
[[ -n "$sub_commit" ]] || die "$SUB is not a submodule in $REF"
git -C "$SUB" rev-parse --show-superproject-working-tree 2>/dev/null | grep -q . \
    && git -C "$SUB" cat-file -e "$sub_commit^{commit}" 2>/dev/null \
    || die "$SUB does not have commit $sub_commit; run: git submodule update --init"
sub_url="$(git config --blob "$commit:.gitmodules" "submodule.$SUB.url")"

if [[ -n "$(git status --porcelain --untracked-files=no)" ]]; then
    echo "[zenodo] WARNING: uncommitted changes are NOT in the archive" >&2
fi
if ! git cat-file -e "$commit:LICENSE" 2>/dev/null; then
    echo "[zenodo] WARNING: no LICENSE file at $REF; add one before depositing" >&2
fi

version="$(git describe --tags --always "$commit")"
name="hqc-riscv-thesis-${version//\//-}"
epoch="$(git show -s --format=%ct "$commit")"
tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT

git archive --prefix="$name/" "$commit" | tar x -C "$tmp"
git -C "$SUB" archive --prefix="$name/$SUB/" "$sub_commit" | tar x -C "$tmp"
cat > "$tmp/$name/ARCHIVE_INFO" <<INFO
hqc-riscv-thesis $version
commit:    $commit ($(git show -s --format=%cs "$commit"))
source:    https://github.com/fraidakis/hqc-riscv-thesis
submodule: $SUB at $sub_commit
           $sub_url
Made by scripts/release/make_zenodo_archive.sh. The submodule is included, so skip the
git clone / git submodule steps in README.md.
INFO

# The KAT reference files are symlinks into the submodule: every link must resolve.
broken="$(find "$tmp/$name" -xtype l)"
[[ -z "$broken" ]] || die "broken symlinks in the archive:"$'\n'"$broken"

archive="$OUT/$name.tar.gz"
tar --sort=name --format=gnu --mtime="@$epoch" --owner=0 --group=0 --numeric-owner \
    --mode='u=rwX,go=rX' -C "$tmp" -cf - "$name" | gzip -9n > "$archive"
(cd "$OUT" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256")
echo "[zenodo] $archive ($(du -h "$archive" | cut -f1), $(tar tzf "$archive" | grep -vc '/$') files)"
echo "[zenodo] sha256 $(cut -d' ' -f1 "$archive.sha256")"

if [[ "$TEST" -eq 1 ]]; then
    echo "[zenodo] Testing the unpacked archive"
    mkdir "$tmp/test"; tar xzf "$archive" -C "$tmp/test"
    # GIT_CEILING_DIRECTORIES: behave as on a machine without the git repository.
    (cd "$tmp/test/$name" && export GIT_CEILING_DIRECTORIES="$tmp" \
        && source toolchain/toolchain.env && ./scripts/test/run_kat.sh --variant vector_zvk --level 128) \
        || die "the KATs fail from the unpacked archive"
fi
