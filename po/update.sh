#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 PlankSaver contributors
# SPDX-License-Identifier: CC0-1.0
#
# Refreshes the translation template (po/planksaver.pot) from the source, and brings each
# translation (po/LANG/planksaver.po) up to date with it. Needs gettext's tools.
set -euo pipefail
cd "$(dirname "$0")/.."
# The source only, not a build folder's copies
xgettext --from-code=UTF-8 -C --kde --package-name=planksaver -ci18n \
    -ki18n:1 -ki18nc:1c,2 -ki18np:1,2 -ki18ncp:1c,2,3 -kki18n:1 -kki18nc:1c,2 -kI18N_NOOP:1 -kI18NC_NOOP:1c,2 \
    -o po/planksaver.pot $(find app -name '*.cpp' -o -name '*.h' -o -name "*.qml" | sort)
for po in po/*/planksaver.po; do
    [ -e "$po" ] || continue
    msgmerge --quiet --update --backup=none --no-fuzzy-matching "$po" po/planksaver.pot
    msgattrib --no-obsolete -o "$po" "$po"
done
