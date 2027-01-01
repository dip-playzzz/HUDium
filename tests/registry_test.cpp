#include "core/Registry.hpp"
#include <cassert>
#include <cstdio>

static int result = 0;
static int calls = 0;
static int render(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    ++calls;
    ops->rect(c, 2, 2, 10, 10, 0xFF000000u);
    ops->set_bounds(c, 12, 12);
    return result;
}

int main() {
    auto& r = hudium::Registry::get();
    HudiumWidgetDesc d{};
    d.struct_size = sizeof d;
    d.id = "t.a";
    d.name = "A";
    d.update_interval_ms = 100;
    d.render = render;
    assert(!r.add(nullptr));
    assert(r.add(&d));
    assert(!r.add(&d)); // duplicate id

    assert(r.update(0).size() == 1);
    assert(r.update(50).empty() && calls == 1);  // not due
    assert(r.update(100).empty() && calls == 2); // due, same output

    assert(r.set("t.a", "scale", "2") && r.set("t.a", "opacity", "0.5"));
    assert(!r.set("t.a", "x", "junk") && !r.set("t.a", "x", "nan"));
    assert(r.update(101).size() == 1);
    assert(r.find("t.a")->items[0].w == 20 && (r.find("t.a")->items[0].color >> 24) == 128);

    r.setEnabled("t.a", false);
    const int before = calls;
    assert(r.update(500).size() == 1 && r.find("t.a")->items.empty());
    assert(r.update(900).empty() && calls == before); // hidden widgets do no work

    r.setEnabled("t.a", true);
    result = 1;
    r.update(1000);
    r.update(1100);
    r.update(1200);
    assert(r.find("t.a")->failed);

    assert(r.remove("t.a") && !r.remove("t.a"));
    std::puts("all registry tests passed");
}
