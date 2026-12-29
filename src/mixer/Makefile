# DarkLand Mixer. Needs (serve): gcc, pkgconf, libpipewire
CXX      ?= g++
CXXFLAGS ?= -O2
VBAN_IP  ?= 127.100.10.1

darkland-mixer: mixer.cpp
	$(CXX) -std=c++20 -Wall -Wextra $(CXXFLAGS) -DVBAN_IP='"$(VBAN_IP)"' $< -o $@ $$(pkg-config --cflags --libs libpipewire-0.3) $(LDFLAGS)

clean:
	rm -f darkland-mixer

.PHONY: clean
