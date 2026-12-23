PIO ?= pio

.PHONY: colortest holiday flames flash-colortest flash-holiday flash-flames monitor clean

colortest:
	$(PIO) run -e colortest

holiday:
	$(PIO) run -e holiday

flames:
	$(PIO) run -e flames

flash-colortest:
	$(PIO) run -e colortest -t upload && $(PIO) device monitor

flash-holiday:
	$(PIO) run -e holiday -t upload && $(PIO) device monitor

flash-flames:
	$(PIO) run -e flames -t upload && $(PIO) device monitor

monitor:
	$(PIO) device monitor

clean:
	$(PIO) run -t clean
