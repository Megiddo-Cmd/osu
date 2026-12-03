#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
DEST="$ROOT/.tools/pspdev"
CACHE="$ROOT/.tools/cache"
BIN_URL="https://github.com/pspdev/pspdev/releases/latest/download/pspdev-ubuntu-latest-x86_64.tar.gz"

if [[ -x "$DEST/bin/psp-config" ]]; then
  echo "PSPDEV is already installed at $DEST"
  "$DEST/bin/psp-config" --pspdev-path
  exit 0
fi
mkdir -p "$CACHE"

case "$(uname -m)" in
  x86_64)
    ARCHIVE="$CACHE/pspdev-ubuntu-latest-x86_64.tar.gz"
    STAGE="$ROOT/.tools/pspdev.tmp"
    echo "Downloading the official PSPDEV Ubuntu x86_64 release..."
    curl --fail --location --retry 3 --output "$ARCHIVE" "$BIN_URL"
    rm -rf "$STAGE"
    mkdir -p "$STAGE"
    tar -xzf "$ARCHIVE" --strip-components=1 -C "$STAGE"
    if [[ ! -x "$STAGE/bin/psp-config" ]]; then
      rm -rf "$STAGE"
      echo "Downloaded archive did not contain bin/psp-config; installation aborted." >&2
      exit 3
    fi
    rm -rf "$DEST"
    mv "$STAGE" "$DEST"
    ;;
  aarch64|arm64)
    # No official arm64 binary is provided by the Ubuntu download link; build
    # PSPDEV with its upstream bootstrap scripts into the project-local prefix.
    SOURCE="$ROOT/.tools/pspdev-source"
    if [[ ! -d "$SOURCE/.git" ]]; then
      git clone --depth 1 https://github.com/pspdev/pspdev.git "$SOURCE"
    else
      git -C "$SOURCE" pull --ff-only
    fi
    mkdir -p "$DEST"
    export PSPDEV="$DEST"
    export PATH="$PSPDEV/bin:$PATH"
    cd "$SOURCE"
    ./prepare.sh
    ./build-all.sh
    ;;
  *)
    echo "Unsupported host architecture: $(uname -m). Use PSPDEV's official installation guide." >&2
    exit 2
    ;;
esac

if [[ ! -x "$DEST/bin/psp-config" ]]; then
  echo "PSPDEV setup finished without bin/psp-config; inspect the upstream build output above." >&2
  exit 4
fi
"$DEST/bin/psp-config" --pspdev-path
"$DEST/bin/psp-config" --pspsdk-path
