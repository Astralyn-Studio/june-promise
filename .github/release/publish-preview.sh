#!/usr/bin/env bash
set -euo pipefail
source .github/release/preview.env
repo=${GITHUB_REPOSITORY:?}
zip=JunePromise-P5-x64.zip
checksums=SHA256SUMS.txt

( cd release && sha256sum -c "$checksums" )

tag_sha() {
  local ref
  ref="$(git ls-remote --tags origin "refs/tags/$TAG" "refs/tags/$TAG^{}")"
  awk 'END {print previous} {previous=$1}' <<< "$ref"
}

remote_sha="$(tag_sha)"
if [[ -n "$remote_sha" && "$remote_sha" != "$TARGET" ]]; then
  echo "Existing tag $TAG targets $remote_sha. Refusing to move it." >&2
  exit 1
fi

# The list includes drafts. If this request fails, stop before creating anything.
metadata="$(gh api --paginate "repos/$repo/releases" --jq ".[] | select(.tag_name == \"$TAG\")" | jq -sc 'first // empty')"

verify_assets() {
  local directory
  directory="$(mktemp -d)"
  gh release download "$TAG" --repo "$repo" --dir "$directory" \
    --pattern "$zip" --pattern "$checksums"
  cmp "release/$checksums" "$directory/$checksums"
  ( cd "$directory" && sha256sum -c "$checksums" )
}

if [[ -z "$metadata" ]]; then
  gh release create "$TAG" --repo "$repo" --target "$TARGET" --draft \
    --prerelease --latest=false --title "《六月之约》$TAG · 与现实同频" \
    --notes-file .github/release/NOTES.md
  metadata="$(gh release view "$TAG" --repo "$repo" \
    --json isDraft,isPrerelease,targetCommitish,assets |
    jq -c '{draft:.isDraft, prerelease:.isPrerelease, target_commitish:.targetCommitish, assets}')"
fi

jq -e --arg target "$TARGET" '.prerelease and .target_commitish == $target' <<< "$metadata" >/dev/null
if jq -e '.draft' <<< "$metadata" >/dev/null; then
  for asset in "$zip" "$checksums"; do
    if ! jq -e --arg name "$asset" '.assets | any(.name == $name)' <<< "$metadata" >/dev/null; then
      gh release upload "$TAG" "release/$asset" --repo "$repo"
    fi
  done
  verify_assets
  gh release edit "$TAG" --repo "$repo" --draft=false --prerelease --latest=false
fi

[[ "$(tag_sha)" == "$TARGET" ]]
gh api "repos/$repo/releases/tags/$TAG" | jq -e --arg zip "$zip" --arg sum "$checksums" '
  select(.draft == false and .prerelease == true)
  | select(any(.assets[]; .name == $zip and .state == "uploaded"))
  | select(any(.assets[]; .name == $sum and .state == "uploaded"))
  | {tag_name, prerelease, html_url, assets:[.assets[] | {name, size, browser_download_url}]}'
verify_assets
