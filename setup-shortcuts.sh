#!/bin/sh
# One-time setup for macOS and Linux: makes the short command `felix` work in every new terminal,
# in any folder. Run it ONCE from the FELIX-AI folder (building felix_agent can come before or after):
#
#   ./setup-shortcuts.sh
#
# What it does: adds one line that puts FELIX-AI/bin (it holds the `felix` launcher) on your PATH,
# to ~/.zshrc (macOS) and ~/.bashrc (Linux). To undo: delete the line marked "# FELIX-AI".
bin="$(cd "$(dirname "$0")" && pwd)/bin"
line="export PATH=\"$bin:\$PATH\"  # FELIX-AI"
for rc in "$HOME/.zshrc" "$HOME/.bashrc"; do
  case "$rc" in
    *zshrc) [ "$(uname)" = Darwin ] || [ -f "$rc" ] || continue ;;
    *bashrc) [ "$(uname)" = Darwin ] && [ ! -f "$rc" ] && continue ;;
  esac
  if [ -f "$rc" ] && grep -qF "$bin" "$rc"; then
    echo "$rc already has FELIX-AI/bin"
  else
    printf '\n%s\n' "$line" >> "$rc"
    echo "Added FELIX-AI/bin to $rc"
  fi
done
echo
echo "Done. Open a new terminal and try:  felix --help"
