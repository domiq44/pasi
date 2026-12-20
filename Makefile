# ---------------------------------------------------------------------------
# Makefile — Interpréteur de pseudo-code (pasi)
# ---------------------------------------------------------------------------
# Variables de configuration (surchargeables depuis l'environnement ou la
# ligne de commande : make CC=clang CFLAGS=...)
#
# Compilation par objets : chaque module est compilé une fois dans
# build/obj/ (variantes san/cov/test dans des répertoires séparés), avec
# dépendances d'en-têtes générées par -MMD. make -j fonctionne.
# ---------------------------------------------------------------------------

CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -std=c11 -D_GNU_SOURCE -DUNITY_INCLUDE_DOUBLE -Iinclude -Itests/support -Ivendor/unity
LDFLAGS ?= -lncurses -ltinfo -pthread

# Répertoire de sortie des artefacts de build (isolé des sources)
BUILD_DIR := build

# Nom du binaire principal (surchargeable : make APP_BIN=monprog)
APP_BIN ?= pasi

# Fichiers sources de production et cœur (hors point d'entrée)
SRC = src/app.c src/expr.c src/expr_utils.c src/expr_primary.c src/expr_unary.c src/expr_binary.c src/parser.c src/parser_classify.c src/parser_normalize.c src/parser_records.c src/parser_routines.c src/parser_blocks.c src/parser_extract.c src/parser_decl.c src/parser_utils.c src/vm.c src/vm_vars.c src/vm_routines.c src/vm_io.c src/vm_errors.c src/log.c src/main.c src/utils.c src/config.c src/ui.c src/ui_event.c src/exec_control.c src/clipboard.c src/resize.c src/file.c src/file_browser.c src/batch.c
CORE_SRC = $(filter-out src/main.c,$(SRC))

# Cœur sans UI : mêmes sources moins la couche ncurses (ui, ui_event,
# clipboard, resize), compilées avec -DALGO_NO_UI et liées sans ncurses.
UI_SRC = src/ui.c src/ui_event.c src/exec_control.c src/clipboard.c src/resize.c
BATCH_CORE_SRC = $(filter-out $(UI_SRC),$(CORE_SRC))
BATCH_SRC = $(BATCH_CORE_SRC) src/main.c
# Suites de tests liees au coeur seul (les suites UI/clipboard/resize
# s'enregistrent par constructeur : non liees ici, elles ne tournent pas).
CORE_TESTS = $(filter-out tests/test_ui.c tests/test_ui_event.c tests/test_exec_control.c tests/test_clipboard.c tests/test_resize.c,$(TESTS))

# Fichiers de tests
TEST_SUPPORT = tests/support
TESTS = tests/test_expr.c tests/test_expr_utils.c tests/test_expr_primary.c tests/test_expr_unary.c tests/test_expr_binary.c tests/test_parser.c tests/test_parser_classify.c tests/test_parser_records.c tests/test_parser_routines.c tests/test_parser_blocks.c tests/test_parser_extract.c tests/test_parser_decl.c tests/test_parser_normalize.c tests/test_parser_utils.c tests/test_vm.c tests/test_vm_vars.c tests/test_vm_routines.c tests/test_vm_io.c tests/test_vm_errors.c tests/test_log.c tests/test_config.c tests/test_ui.c tests/test_ui_event.c tests/test_exec_control.c tests/test_clipboard.c tests/test_resize.c tests/test_batch.c tests/test_utils.c tests/test_file.c tests/test_file_browser.c
TEST_RUNNER = tests/test_runner.c

# En-têtes publics soumis au formatage
HEADERS = include/app.h include/exec_control.h include/expr.h include/expr_utils.h include/expr_primary.h include/expr_unary.h include/expr_binary.h include/parser.h include/parser_classify.h include/parser_normalize.h include/parser_records.h include/parser_routines.h include/parser_blocks.h include/parser_extract.h include/parser_decl.h include/parser_utils.h include/vm.h include/vm_vars.h include/vm_routines.h include/vm_io.h include/vm_errors.h include/vm_call.h include/log.h include/utils.h include/config.h include/ui.h include/clipboard.h include/resize.h include/file.h include/file_browser.h include/batch.h

# Objets par variante — générés par Makefile.variants
include Makefile.variants

# Drapeaux des variantes (défini avant les $(eval $(call variant,...)) pour
# que $(SAN_CFLAGS)/$(TSAN_CFLAGS)/$(COV_CFLAGS) soient résolus au moment de
# l'expansion des règles de compilation dans Makefile.variants)
SAN_CFLAGS = $(CFLAGS) -fsanitize=address,undefined -g
TSAN_CFLAGS = $(CFLAGS) -fsanitize=thread -g
COV_CFLAGS = $(CFLAGS) -fprofile-arcs -ftest-coverage
COV_LDFLAGS = $(LDFLAGS) -lgcov

# Cible par défaut : `make` (sans argument) construit le binaire principal
pasi: $(BUILD_DIR)/$(APP_BIN)

$(eval $(call variant,NORMAL,obj,$(CFLAGS),$(SRC),$(TESTS) $(TEST_RUNNER)))
$(eval $(call variant,SAN,obj-san,$(SAN_CFLAGS),$(SRC),$(TESTS) $(TEST_RUNNER)))
$(eval $(call variant,TSAN,obj-tsan,$(TSAN_CFLAGS),$(CORE_SRC),$(TESTS) $(TEST_RUNNER)))
$(eval $(call variant,COV,obj-cov,$(COV_CFLAGS),$(CORE_SRC),$(TESTS) $(TEST_RUNNER)))
$(eval $(call variant,BATCH,obj-batch,$(CFLAGS) -DALGO_NO_UI,$(BATCH_CORE_SRC),$(CORE_TESTS) $(TEST_RUNNER)))

# Alias pour compatibilité avec les règles d'édition de liens
PROD_OBJS      := $(NORMAL_PROD_OBJS)
CORE_OBJS      := $(filter-out $(NORMAL_OBJ_DIR)/main.o,$(NORMAL_PROD_OBJS))
TEST_OBJS      := $(NORMAL_TEST_OBJS)
SAN_CORE_OBJS  := $(filter-out $(SAN_OBJ_DIR)/main.o,$(SAN_PROD_OBJS))
TSAN_CORE_OBJS := $(TSAN_PROD_OBJS)
COV_CORE_OBJS  := $(COV_PROD_OBJS)
BATCH_CORE_OBJS:= $(BATCH_PROD_OBJS)
BATCH_OBJS      := $(BATCH_PROD_OBJS) $(BATCH_OBJ_DIR)/main.o
CORE_TEST_OBJS := $(BATCH_TEST_OBJS)
COV_DIR        := $(COV_OBJ_DIR)

ALL_OBJ_DIRS += $(BUILD_DIR)/tests

# ---------------------------------------------------------------------------
# Cibles principales
# ---------------------------------------------------------------------------

.PHONY: all clean run run-log run-batch test test-core test-headless test-integration test-ui quality format lint cppcheck sanitize tsan coverage fuzz

# Build par défaut : binaire principal
all: $(BUILD_DIR)/$(APP_BIN)

# Répertoires objets (créés une seule fois, sûrs en parallèle)
$(ALL_OBJ_DIRS):
	mkdir -p $@

# Règles de compilation : voir Makefile.variants (générées par $(eval $(call variant,...)))

# Dépendances d'en-têtes générées (-MMD) : recompile seulement ce qui change
-include $(PROD_OBJS:.o=.d) $(TEST_OBJS:.o=.d) \
         $(SAN_PROD_OBJS:.o=.d) $(SAN_TEST_OBJS:.o=.d) \
         $(TSAN_CORE_OBJS:.o=.d) $(TSAN_TEST_OBJS:.o=.d) \
         $(COV_CORE_OBJS:.o=.d) $(COV_TEST_OBJS:.o=.d) \
         $(BATCH_OBJS:.o=.d) $(CORE_TEST_OBJS:.o=.d)

# Édition de liens du binaire principal
$(BUILD_DIR)/$(APP_BIN): $(PROD_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(PROD_OBJS) -o $@ $(LDFLAGS)

# Édition de liens du runner de tests (cœur sans main.c)
$(BUILD_DIR)/tests/test_runner: $(CORE_OBJS) $(TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(CORE_OBJS) $(TEST_OBJS) -o $@ $(LDFLAGS)

# Binaire batch autonome (coeur sans UI, lie sans ncurses)
$(BUILD_DIR)/pasi-batch: $(BATCH_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(BATCH_OBJS) -o $@

# Runner de tests du coeur seul (sans les suites UI, sans ncurses)
$(BUILD_DIR)/tests/test_runner-core: $(BATCH_CORE_OBJS) $(CORE_TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(CFLAGS) $(BATCH_CORE_OBJS) $(CORE_TEST_OBJS) -o $@

# Nettoyage complet des artefacts
clean:
	rm -rf $(BUILD_DIR)

# ---------------------------------------------------------------------------
# Cibles d'exécution
# ---------------------------------------------------------------------------

run: $(BUILD_DIR)/$(APP_BIN)
	./$(BUILD_DIR)/$(APP_BIN)

run-log: $(BUILD_DIR)/$(APP_BIN)
	./$(BUILD_DIR)/$(APP_BIN) --log trace.log

run-batch: $(BUILD_DIR)/$(APP_BIN)
	./$(BUILD_DIR)/$(APP_BIN) --batch

# ---------------------------------------------------------------------------
# Cibles de tests et qualité
# ---------------------------------------------------------------------------

test: $(BUILD_DIR)/tests/test_runner $(BUILD_DIR)/tests/test_runner-core
	./$(BUILD_DIR)/tests/test_runner-core
	@if [ -t 0 ] && [ -z "$$ALGO_HEADLESS" ]; then \
		echo ">>> Terminal détecté : exécution des tests UI complets"; \
		./$(BUILD_DIR)/tests/test_runner; \
	else \
		echo ">>> Aucun terminal détecté : tests UI ignorés (make test-headless pour le cœur uniquement, ALGO_HEADLESS=1 pour forcer)"; \
	fi

# Tests unitaires du coeur seul (aucune dependance ncurses)
test-core: $(BUILD_DIR)/tests/test_runner-core
	./$(BUILD_DIR)/tests/test_runner-core

# Alias explicite de test-core : exécution headless, utilisable sans terminal
test-headless: test-core

# Tests d'intégration du mode batch (codes de sortie + stdout du binaire)
test-integration: $(BUILD_DIR)/$(APP_BIN) $(BUILD_DIR)/pasi-batch
	sh tests/integration.sh ./$(BUILD_DIR)/$(APP_BIN)
	sh tests/integration.sh ./$(BUILD_DIR)/pasi-batch

# Smoke test de l'interface ncurses dans un pseudo-terminal (python3)
test-ui: $(BUILD_DIR)/$(APP_BIN)
	python3 tests/ui_smoke.py ./$(BUILD_DIR)/$(APP_BIN)

# Toutes les vérifications qualité (format, lint, analyse statique, sanitize)
quality: format lint cppcheck sanitize

# Formatage du code (clang-format)
format:
	clang-format -i $(SRC) $(HEADERS) $(TESTS) $(TEST_RUNNER) tests/fuzz_parser.c

# Analyse statique (clang-tidy) — utilise .clang-tidy
lint:
	clang-tidy --config-file=.clang-tidy $(SRC) -- -std=c11 -D_GNU_SOURCE -Iinclude

# Analyse statique (cppcheck) — sources de production uniquement. Les fichiers
# de tests ne sont pas passés : cppcheck ne voit pas qu'il les appelle et
# signale à tort staticFunction sur les 6 fonctions déclarées publiques dans
# les headers (add_array_var, add_record_var, stored_error_slot,
# ui_breakpoint_clear_all, ui_breakpoint_should_pause, ui_step_over_should_stop)
# mais uniquement invoquées depuis tests/. Ce sont des faux positifs bénins,
# documentés, car ces fonctions font partie de l'API de test.
cppcheck:
	cppcheck --enable=all --std=c11 -I include --suppress=missingIncludeSystem $(SRC)

# Compilation et exécution avec AddressSanitizer + UBSan (objets dédiés)
sanitize: $(BUILD_DIR)/pasi-san $(BUILD_DIR)/tests/test_runner-san
	./$(BUILD_DIR)/tests/test_runner-san
	./$(BUILD_DIR)/pasi-san --batch data/04_table_multiplication_paires_pour.txt > /dev/null

$(BUILD_DIR)/pasi-san: $(SAN_PROD_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(SAN_CFLAGS) $(SAN_PROD_OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/tests/test_runner-san: $(SAN_CORE_OBJS) $(SAN_TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(SAN_CFLAGS) $(SAN_CORE_OBJS) $(SAN_TEST_OBJS) -o $@ $(LDFLAGS)

# ThreadSanitizer : runner complet (inclut les tests du thread pas à pas
# test_exec_control.c, sans terminal). Incompatible avec ASan : objets dédiés.
# Le binaire batch n'a pas de thread : seul le runner est exécuté ici.
tsan: $(BUILD_DIR)/tests/test_runner-tsan
	./$(BUILD_DIR)/tests/test_runner-tsan

$(BUILD_DIR)/tests/test_runner-tsan: $(TSAN_CORE_OBJS) $(TSAN_TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(TSAN_CFLAGS) $(TSAN_CORE_OBJS) $(TSAN_TEST_OBJS) -o $@ $(LDFLAGS)

# Fuzzing du parseur + VM (libFuzzer/AddressSanitizer, corpus data/)
# Compilation monolithique : libFuzzer impose son propre main et ses
# drapeaux d'instrumentation, distincts des objets des autres variantes.
fuzz:
	mkdir -p $(BUILD_DIR)/fuzz_corpus
	clang -std=c11 -D_GNU_SOURCE -Iinclude -g -O1 -fsanitize=fuzzer,address,undefined \
		tests/fuzz_parser.c $(CORE_SRC) -o $(BUILD_DIR)/fuzz_parser $(LDFLAGS)
	./$(BUILD_DIR)/fuzz_parser -max_total_time=5 -rss_limit_mb=1024

# ---------------------------------------------------------------------------
# Couverture de code (gcov, objets dédiés dans build/obj-cov)
# ---------------------------------------------------------------------------

$(BUILD_DIR)/tests/test_runner-cov: $(COV_CORE_OBJS) $(COV_TEST_OBJS) | $(BUILD_DIR)/tests
	$(CC) $(COV_CFLAGS) $(COV_CORE_OBJS) $(COV_TEST_OBJS) -o $@ $(COV_LDFLAGS)

coverage: $(BUILD_DIR)/tests/test_runner-cov
	./$(BUILD_DIR)/tests/test_runner-cov
	@cd $(COV_DIR) && gcov --json -o . $(addprefix ../../,$(CORE_SRC)) 2>&1 | grep -E '(^File|^Lignes|^Création|^Lignes exécutées)' || true
	@echo ""
	@echo "=== Résumé couverture par module ==="
	@for f in $(CORE_SRC); do \
		b=$$(basename $$f .c); \
		for j in $(COV_DIR)/$$b.c.gcov.json.gz $(COV_DIR)/$$b.gcov.json.gz; do \
			if [ -f $$j ]; then \
				zcat $$j | python3 -c "import json,sys; d=json.load(sys.stdin); f=d['files'][0]; lines=f['lines']; covered=sum(1 for l in lines if l.get('count',0)>0); total=len(lines); pct=covered*100.0/total if total>0 else 0; print('{:10s} : {:4d} / {:4d} lignes ({:.1f}%)'.format('$$b', covered, total, pct))" 2>/dev/null || true; \
				break; \
			fi; \
		done; \
	done
	@echo ""
	python3 tests/coverage_check.py $(COV_DIR)
	@rm -f $(COV_DIR)/*.gcov.json.gz
