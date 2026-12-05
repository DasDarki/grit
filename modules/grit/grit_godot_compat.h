#pragma once

#include "core/object/script_language.h"
#include "core/version.h"

class MethodBind;

#define GRIT_GODOT_AT_LEAST(m_major, m_minor) (GODOT_VERSION_MAJOR > (m_major) || (GODOT_VERSION_MAJOR == (m_major) && GODOT_VERSION_MINOR >= (m_minor)))

#if GRIT_GODOT_AT_LEAST(4, 8)
using GritCodegenMethodBind = const MethodBind;
#else
using GritCodegenMethodBind = MethodBind;
#endif

namespace GritCompat {

_FORCE_INLINE_ bool is_script_valid(const Script *p_script) {
#if GRIT_GODOT_AT_LEAST(4, 8)
	return p_script->is_script_valid();
#else
	return p_script->is_valid();
#endif
}

_FORCE_INLINE_ Script *script_pointer(const Ref<Script> &p_script) {
	return p_script.ptr();
}

_FORCE_INLINE_ Script *script_pointer(Script *p_script) {
	return p_script;
}

} // namespace GritCompat
