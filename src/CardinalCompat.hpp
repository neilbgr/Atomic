// Atomic, a VCV Rack plugin. Copyright (C) 2026 Jakub Ciupinski.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// What Atomic asks of Rack 2.5 and later, built from what Cardinal's Rack (2.4.1) has.
//
// Rack 2.4.1 carries one cable at a time (`getIncompleteCable`), keeps a cable's plugs as its own children (there is
// no plug container) and has no `PlugWidget` in its headers, and its key events have no `isKeyCommand`.

#ifdef USING_CARDINAL_NOT_RACK

#include <rack.hpp>
#include <cctype>
#include <vector>

namespace rig {
namespace compat {

/** The cables being carried: none or the one. */
inline std::vector<rack::app::CableWidget*> incompleteCables() {
	rack::app::CableWidget* cw = APP->scene->rack->getIncompleteCable();
	return cw ? std::vector<rack::app::CableWidget*>{cw} : std::vector<rack::app::CableWidget*>{};
}

/** A cable's end of `type`, as Rack 2.5's `CableWidget::getPort`. */
inline rack::app::PortWidget*& portOf(rack::app::CableWidget* cw, rack::engine::Port::Type type) {
	return type == rack::engine::Port::INPUT ? cw->inputPort : cw->outputPort;
}

/** A cable's plug of `type`, as a plain widget: `PlugWidget` is only declared in 2.4.1's headers. It is a
`widget::Widget` with no other base, so the pointer is the widget's. */
inline rack::widget::Widget* plugOf(rack::app::CableWidget* cw, rack::engine::Port::Type type) {
	return reinterpret_cast<rack::widget::Widget*>(type == rack::engine::Port::INPUT ? cw->inputPlug : cw->outputPlug);
}

/** Rack 2.5's `KeyBaseEvent::isKeyCommand`: a press or repeat of `key` with exactly `mods`; a printable key is
matched by the name the keyboard layout gives it. */
inline bool isKeyCommand(const rack::widget::Widget::KeyBaseEvent& e, int key, int mods = 0) {
	if (e.action != GLFW_PRESS && e.action != GLFW_REPEAT)
		return false;
	if ((e.mods & RACK_MOD_MASK) != mods)
		return false;
	if (key < 128 && std::isprint(key) && e.keyName.size() == 1)
		return std::tolower((unsigned char) e.keyName[0]) == std::tolower(key);
	return e.key == key;
}

} // namespace compat
} // namespace rig

#endif
