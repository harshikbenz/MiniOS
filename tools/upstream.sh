#!/bin/sh
# Make the exact MIT ancestry accessible without rebasing MiniOS.
set -eu
cd "$(dirname "$0")/.."
rev=$(cat docs/upstream.txt)
if ! git cat-file -e "$rev^{commit}" 2>/dev/null; then
    git fetch --no-tags https://github.com/mit-pdos/xv6-riscv.git "$rev"
fi
if ! git show-ref --verify --quiet refs/heads/mit-xv6; then
    git branch mit-xv6 "$rev"
fi
if [ "$(git rev-parse refs/heads/mit-xv6)" != "$rev" ]; then
    echo "Local mit-xv6 already points elsewhere. Kept it unchanged." >&2
    exit 1
fi
echo "MIT reference: $(git rev-parse refs/heads/mit-xv6)"
echo "Reachable commits: $(git rev-list --count mit-xv6)"
git diff --stat mit-xv6 HEAD -- kernel user mkfs Makefile LICENSE README
