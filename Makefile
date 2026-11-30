.PHONY: screenshots docs docs-web docs-serve

# Versión y fecha de la última entrada de CHANGELOG.md («## [1.0.0] - 2026-11-30»).
VERSION  := $(shell grep -m1 -E '^\#\# \[[0-9]' CHANGELOG.md | sed -E 's/^\#\# \[([^]]+)\].*/\1/')
PUB_DATE := $(shell grep -m1 -E '^\#\# \[[0-9]' CHANGELOG.md | sed -E 's/.* - ([0-9]+)-([0-9]+)-([0-9]+)/\3\/\2\/\1/')

# Escenas del simulador (tools/sim/harness.cpp) que se convierten en capturas del manual.
SCENES := main main_hold main_alarm main_notime main_nonschool settings \
	programs program_edit program_add program_copy bells bell_edit bell_duration \
	alarms alarm_edit datetime datetime_picker center center_date center_name \
	wifi wifi_scan wifi_password remote remote_password \
	updates updates_available updates_downloading updates_error

## Regenera las capturas del manual con el simulador del PC (no hace falta la placa).
## Requiere clang, Pillow y haber compilado antes el firmware (pio run) para tener LVGL en .pio/libdeps.
screenshots:
	@for s in $(SCENES); do \
		tools/sim/shot.sh $$s "$(CURDIR)/docs/manual/img/$$s.png" >/dev/null || exit 1; done
	@echo "Capturas actualizadas en docs/manual/img"

## Web del manual (docs/manual-site/) con MkDocs Material: pip install -r docs/manual/requirements.txt
docs: docs-web
docs-web:
	@command -v mkdocs >/dev/null 2>&1 || { echo "Necesitas MkDocs Material: pip install -r docs/manual/requirements.txt"; exit 1; }
	MANUAL_COPYRIGHT="EduBell · versión $(VERSION) · $(PUB_DATE)" mkdocs build -f docs/manual/mkdocs.yml

## Previsualiza la web en http://127.0.0.1:8000
docs-serve:
	MANUAL_COPYRIGHT="EduBell · versión $(VERSION) · $(PUB_DATE)" mkdocs serve -f docs/manual/mkdocs.yml
