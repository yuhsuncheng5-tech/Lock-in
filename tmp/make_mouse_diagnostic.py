from pathlib import Path

source = Path('main.cpp').read_text(encoding='utf-8')
needle = '            auto view = viewport();\n            if (view[0] > 0) {'
replacement = '''            auto view = viewport();
            static int motionCount = 0;
            if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN || ++motionCount % 30 == 1) {
                std::fprintf(stderr, "MOUSE %s button=%u raw=(%d,%d) game=(%.1f,%.1f) display=%dx%d scale=%.3f screen=%d\\n",
                    ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ? "DOWN" : "MOVE",
                    ev.mouse.button, ev.mouse.x, ev.mouse.y,
                    (ev.mouse.x - view[1]) / view[0], (ev.mouse.y - view[2]) / view[0],
                    al_get_display_width(display), al_get_display_height(display), view[0], static_cast<int>(ui.screen));
                std::fflush(stderr);
            }
            if (view[0] > 0) {'''
assert source.count(needle) == 1
Path('tmp/mouse_diagnostic.cpp').write_text(source.replace(needle, replacement), encoding='utf-8')
