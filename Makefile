CXX := g++
PACKAGES := allegro-5 allegro_primitives-5 allegro_font-5 allegro_image-5 allegro_audio-5 allegro_acodec-5
MODULES := core player combat enemies items resources upgrades ui
CPPFLAGS += $(addprefix -I,$(MODULES)) $(shell pkg-config --cflags $(PACKAGES))
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra
LDLIBS += $(shell pkg-config --libs $(PACKAGES))
SOURCES := $(wildcard $(addsuffix /*.cpp,$(MODULES)))
OBJECTS := $(patsubst %.cpp,build/%.o,$(SOURCES))
TESTS := $(patsubst %.cpp,build/%,$(wildcard tests/*_test.cpp))

.PHONY: all run test clean trace
all: lock-in
run: lock-in
	./lock-in

lock-in: build/main.o $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TESTS) build/tests/combat_trace: build/%: build/%.o $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

trace: build/tests/combat_trace
	./build/tests/combat_trace > build/combat.trace
	sha256sum build/combat.trace

test: $(TESTS)
	@set -e; dir=$$(mktemp -d); trap 'rm -rf "$$dir"' EXIT; \
	for test in $(TESTS); do \
	    echo "Running $$test"; \
	    case "$$test" in \
	        */game_ui_test|*/player_test) (cd "$$dir" && "$(CURDIR)/$$test") ;; \
	        *) "./$$test" ;; \
	    esac; \
	done

clean:
	rm -rf build lock-in

-include $(OBJECTS:.o=.d) build/main.d build/tests/combat_trace.d $(addsuffix .d,$(TESTS))
