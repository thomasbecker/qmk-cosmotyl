# Daily build keeps the serial console and runtime debug logging off (no input
# latency from per-scan logging). Build with COSMOTYL_DEBUG=yes to turn them
# back on for diagnosing tap-hold timing, e.g.:
#   make handwired/cosmotyl_3x5_5:manna-harbour_miryoku COSMOTYL_DEBUG=yes
ifeq ($(strip $(COSMOTYL_DEBUG)),yes)
    CONSOLE_ENABLE = yes
    COMMAND_ENABLE = yes
    OPT_DEFS += -DCOSMOTYL_DEBUG
endif
