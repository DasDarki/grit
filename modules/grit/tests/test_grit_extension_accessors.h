#pragma once

#include "tests/test_macros.h"

#include "grit/grit_godot_compat.h"
#include "grit/runtime/grit_runtime.h"

#include "core/object/class_db.h"
#include "core/object/method_bind.h"

namespace TestGritExtensionAccessors {

// A method of a GDExtension class as an export template binds it: GDExtensionMethodBind generates its argument types
// only under DEBUG_ENABLED (core/extension/gdextension.cpp), so in a release template get_argument_type() reads a null
// array. Here the array is never generated, in any build.
class ReleaseExtensionMethod : public MethodBind {
protected:
	Variant::Type _gen_argument_type(int p_arg) const override { return Variant::INT; }
	PropertyInfo _gen_argument_type_info(int p_arg) const override { return PropertyInfo(Variant::INT, ""); }

public:
#ifdef DEBUG_ENABLED
	GodotTypeInfo::Metadata get_argument_meta(int p_arg) const override { return GodotTypeInfo::METADATA_NONE; }
#endif
	Variant call(Object *p_object, const Variant **p_args, int p_arg_count, Callable::CallError &r_error) const override {
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}
	void validated_call(Object *p_object, const Variant **p_args, Variant *r_ret) const override {}
	void ptrcall(Object *p_object, const void **p_args, void *r_ret) const override {}

	ReleaseExtensionMethod(const StringName &p_name, int p_argument_count, bool p_returns) {
		set_name(p_name);
		set_argument_count(p_argument_count);
		_set_returns(p_returns);
	}
};

TEST_CASE("[Modules][Grit] A GDExtension object's own properties get no direct accessors") {
	const StringName class_name = "GritReleaseExtension";
	const StringName property = "extension_value";
	ObjectGDExtension extension = {};
	extension.parent_class_name = "Object";
	extension.class_name = class_name;
#if !GRIT_GODOT_AT_LEAST(4, 8)
	extension.create_gdtype();
#endif
	ClassDB::register_extension_class(&extension);
	ClassDB::bind_method_custom(class_name, memnew(ReleaseExtensionMethod("get_extension_value", 0, true)));
	ClassDB::bind_method_custom(class_name, memnew(ReleaseExtensionMethod("set_extension_value", 1, false)));
	ClassDB::add_property(class_name, PropertyInfo(Variant::INT, property), "set_extension_value", "get_extension_value");

	Object *object = memnew(Object);
	int instance = 0;
	ClassDB::set_object_extension_instance(object, class_name, &instance);

	// As `extension_value` and `extension_value = 1` in a script attached to it: the object goes through Object::get and
	// Object::set, which ask the extension first, and its method binds are never read.
	GritRuntime::PropertyCache cache;
	CHECK(GritRuntime::member_getter(object, cache, property, Variant::INT) == nullptr);
	CHECK(GritRuntime::member_setter(object, cache, property, Variant::INT) == nullptr);

	memdelete(object);
	ClassDB::unregister_extension_class(class_name);
}

} // namespace TestGritExtensionAccessors
