.PHONY: screenshots docs docs-web docs-pdf docs-serve

# Versión y fecha de la última entrada de CHANGELOG.md («## [1.0.0] - 2026-11-30»).
VERSION  := $(shell grep -m1 -E '^\#\# \[[0-9]' CHANGELOG.md | sed -E 's/^\#\# \[([^]]+)\].*/\1/')
PUB_DATE := $(shell grep -m1 -E '^\#\# \[[0-9]' CHANGELOG.md | sed -E 's/.* - ([0-9]+)-([0-9]+)-([0-9]+)/\3\/\2\/\1/')

# Escenas del simulador (tools/sim/harness.cpp) que se convierten en capturas del manual.
SCENES := main main_hold main_alarm main_notime main_nonschool settings \
	programs program_edit program_add program_copy bells bell_edit bell_duration \
	alarms alarm_edit datetime datetime_picker center center_date center_name \
	wifi wifi_scan wifi_password wifi_ip remote remote_password \
	updates updates_available updates_downloading updates_error

## Regenera las capturas del manual con el simulador del PC (no hace falta la placa).
## Requiere clang, Pillow y haber compilado antes el firmware (pio run) para tener LVGL en .pio/libdeps.
screenshots:
	@for s in $(SCENES); do \
		tools/sim/shot.sh $$s "$(CURDIR)/docs/manual/img/$$s.png" >/dev/null || exit 1; done
	@echo "Capturas actualizadas en docs/manual/img"

## Web del manual (docs/manual-site/) con MkDocs Material: pip install -r docs/manual/requirements.txt
docs: docs-pdf docs-web
docs-web:
	@command -v mkdocs >/dev/null 2>&1 || { echo "Necesitas MkDocs Material: pip install -r docs/manual/requirements.txt"; exit 1; }
	MANUAL_COPYRIGHT="EduBell · versión $(VERSION) · $(PUB_DATE)" mkdocs build -f docs/manual/mkdocs.yml

## Previsualiza la web en http://127.0.0.1:8000
docs-serve:
	MANUAL_COPYRIGHT="EduBell · versión $(VERSION) · $(PUB_DATE)" mkdocs serve -f docs/manual/mkdocs.yml

## Manual en PDF (docs/manual/edubell-manual.pdf): pandoc (Markdown -> HTML) y pagedjs-cli (Chrome).
docs-pdf:
	@command -v pandoc >/dev/null 2>&1 || { echo "Necesitas pandoc (brew install pandoc)."; exit 1; }
	@command -v npx >/dev/null 2>&1 || { echo "Necesitas Node.js/npx."; exit 1; }
	pandoc -s -f markdown-auto_identifiers --toc --toc-depth=2 \
		--lua-filter=docs/pandoc-admonitions.lua \
		--lua-filter=docs/pandoc-internal-links.lua \
		--metadata title="EduBell" \
		--metadata subtitle="Manual de usuario" \
		--metadata date="Versión $(VERSION) · $(PUB_DATE)" \
		--metadata lang=es \
		-c assets/print.css \
		-o docs/manual/_build.html \
		docs/manual/index.md docs/manual/[0-9][0-9]-*.md
	cd docs/manual && CHROME="$${PUPPETEER_EXECUTABLE_PATH:-$$(for c in \
		"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome" \
		"/Applications/Chromium.app/Contents/MacOS/Chromium" \
		"$$(command -v google-chrome)" "$$(command -v chromium)" "$$(command -v chromium-browser)"; do \
		[ -x "$$c" ] && echo "$$c" && break; done)}"; \
		PUPPETEER_EXECUTABLE_PATH="$$CHROME" npx --yes pagedjs-cli _build.html -o edubell-manual.pdf
