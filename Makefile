PIO ?= pio

.PHONY: colortest holiday flash-colortest flash-holiday monitor clean

colortest:
	$(PIO) run -e colortest

holiday:
	$(PIO) run -e holiday

flash-colortest:
	$(PIO) run -e colortest -t upload && $(PIO) device monitor

flash-holiday:
	$(PIO) run -e holiday -t upload && $(PIO) device monitor

monitor:
	$(PIO) device monitor

clean:
	$(PIO) run -t clean
