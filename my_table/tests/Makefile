# Tests sur PC du code portable du gabarit MEMS (construction du signal)
# Linux, WSL2 ou Windows (MSYS2) : sous Windows, Python s'appelle python et le programme test_host.exe
ifeq ($(OS),Windows_NT)
PYTHON ?= python
# Python en UTF-8 : sinon print() échoue sur « → », « ↔ »… (cp1252)
export PYTHONUTF8 := 1
ifeq ($(origin CC),default)
CC     := gcc
endif
EXE    := .exe
else
PYTHON ?= python3
EXE    :=
endif
FW     := ../NUCLEO_L476RG_IKS01A3_TEMPLATE
FW2    := ../NUCLEO_L476RG_IKS01A2_TEMPLATE
CFLAGS := -std=c99 -Wall -Wextra -Werror -O2 -I$(FW)/Core/Inc
SRCS   := test_host.c $(FW)/Core/Src/signal.c
# Fichiers communs aux deux projets (seul imu_sensor.c dépend de la carte)
COMMUNS := Core/Inc/app_config.h Core/Inc/imu_sample.h Core/Inc/imu_sensor.h Core/Inc/signal.h \
           Core/Inc/decision.h Core/Inc/mems_ai.h Core/Inc/uart_io.h Core/Inc/app.h Core/Inc/NanoEdgeAI.h \
           Core/Src/app.c Core/Src/signal.c Core/Src/decision.c Core/Src/mems_ai.c Core/Src/uart_io.c Core/Src/libneai.a

test_host$(EXE): $(SRCS) $(wildcard $(FW)/Core/Inc/*.h)
	$(CC) $(CFLAGS) -o $@ $(SRCS) -lm

test: test_host$(EXE) communs profil collecte cubeide exemples
	./test_host$(EXE)

# Les deux projets (IKS01A2, IKS01A3) partagent tout sauf imu_sensor.c : une correction doit aller dans les deux
communs:
	@for f in $(COMMUNS); do cmp -s $(FW)/$$f $(FW2)/$$f \
	  || { echo "ECHEC : $$f differe entre les projets IKS01A2 et IKS01A3 : recopier la version a jour"; exit 1; }; done
	@echo "  ok    : projets IKS01A2 et IKS01A3 : fichiers communs identiques"

# Profil de collecte et lanceurs, cohérents avec le firmware (gabarit et exemples)
profil:
	$(PYTHON) test_profil.py

# Outil de collecte commun (outils/)
collecte:
	$(MAKE) -C ../../outils/tests test

# Parcours Baguette et Table (exemples/) : leurs fichiers compilent, et leur signal.c produit des signaux
# sur un flux d'échantillons simulés (flux_mems.h).
exemples:
	@rm -rf build_ex && mkdir -p build_ex/baguette build_ex/table
	@for d in baguette table; do \
	  cp $(FW)/Core/Inc/imu_sample.h $(FW)/Core/Inc/signal.h ../exemples/$$d/app_config.h ../exemples/$$d/signal.c ../exemples/$$d/signal_v1.c build_ex/$$d/; done
	@$(CC) $(CFLAGS:-I$(FW)/Core/Inc=) -Ibuild_ex/baguette -I. -o build_ex/ex_bag$(EXE) ex_mems.c build_ex/baguette/signal.c -lm
	@$(CC) $(CFLAGS:-I$(FW)/Core/Inc=) -DFLUX_TABLE -Ibuild_ex/table -I. -o build_ex/ex_tab$(EXE) ex_mems.c build_ex/table/signal.c -lm
	@for d in baguette table; do $(CC) $(CFLAGS:-I$(FW)/Core/Inc=) -Ibuild_ex/$$d -c -o build_ex/$$d/v1.o build_ex/$$d/signal_v1.c; done
	@./build_ex/ex_bag$(EXE) > build_ex/ex_bag.txt && ./build_ex/ex_tab$(EXE) > build_ex/ex_tab.txt
	@n=$$(wc -l < build_ex/ex_bag.txt); [ $$n -gt 0 ] \
	  && echo "  ok    : parcours Baguette : $$n gestes decoupes sur le flux simule ; signal_v1.c compile" \
	  || { echo "ECHEC : exemples/baguette/signal.c ne produit aucun geste"; exit 1; }
	@n=$$(wc -l < build_ex/ex_tab.txt); [ $$n -gt 0 ] \
	  && echo "  ok    : parcours Table : $$n tapes decoupees sur le flux simule ; signal_v1.c compile" \
	  || { echo "ECHEC : exemples/table/signal.c ne produit aucune tape"; exit 1; }

clean:
	rm -rf test_host test_host.exe build_ex

.PHONY: test communs profil collecte cubeide exemples clean

# .cproject des projets CubeIDE : chaîne d'outils, cible MCU, script de liaison. CubeIDE les abîme parfois
# à l'import (« make not found », « Not able to get mcu target ») : voir ../../CUBEIDE_IMPORT.md
cubeide:
	@$(PYTHON) ../../cubeide_cible.py --check ../NUCLEO_*
