#pragma once

#include "tests/test_macros.h"

#ifdef TOOLS_ENABLED

#include "grit/compiler/grit_recording_code_generator.h"
#include "grit/compiler/grit_source_writer.h"
#include "grit/runtime/grit_function_nesting.h"
#include "grit/runtime/grit_registry.h"

#include "modules/gdscript/tests/gdscript_test_runner.h"

#include "core/os/os.h"
#include "core/templates/hash_set.h"

namespace TestGrit {

TEST_CASE("[Modules][Grit] Generate conformance code" * doctest::skip()) {
	const String output_directory = OS::get_singleton()->get_environment("GRIT_CONFORMANCE_OUTPUT");
	REQUIRE_MESSAGE(!output_directory.is_empty(), "Set GRIT_CONFORMANCE_OUTPUT to the directory receiving the generated code.");

	GritSourceWriter writer;
	HashSet<String> seen_functions;
	HashMap<String, int> rejection_counts;
	{
		GritScriptRecording recording(nullptr);
		GDScriptTests::GDScriptTestRunner runner("modules/gdscript/tests/scripts", true);
		runner.run_tests();

		for (const GritFunction &function : recording.functions) {
			const String &key = function.registry_key;
			if (seen_functions.has(key)) {
				continue;
			}
			seen_functions.insert(key);
			if (function.is_supported()) {
				writer.add_function(function);
			} else {
				const String reason = function.unsupported_reason.get_slicec('(', 0).strip_edges();
				rejection_counts[reason] = rejection_counts.has(reason) ? rejection_counts[reason] + 1 : 1;
			}
		}
	}

	print_line(vformat("Grit conformance: %d of %d functions compiled natively.", writer.get_function_count(), seen_functions.size()));
	for (const KeyValue<String, int> &entry : rejection_counts) {
		print_line(vformat("Grit rejection: %5d  %s", entry.value, entry.key));
	}
	CHECK(writer.write(output_directory, "conformance", false) == OK);
}

TEST_CASE("[Modules][Grit] A function that left its nesting frame takes no later function as a lambda") {
	// A function's frame is open while its code is generated, and its lambdas are compiled in that time. Attaching the
	// function afterwards builds its constants, which may load and compile a script that no declaration names (a
	// stripped export keeps no function bodies): that script's functions are top-level, with lambdas of their own.
	GritFunctionNesting<int> function;
	{
		GritFunctionNesting<int> lambda;
		CHECK(lambda.is_nested());
		lambda.add(StringName("first"), 2, 1);
		lambda.leave();
	}
	{
		GritFunctionNesting<int> lambda;
		CHECK_MESSAGE(lambda.is_nested(), "A lambda that left its frame leaves the function's frame open.");
		lambda.add(StringName("second"), 4, 2);
		lambda.leave();
	}
	function.leave();

	int other_lambdas = 0;
	{
		GritFunctionNesting<int> other_script_function;
		CHECK_FALSE(other_script_function.is_nested());
		{
			GritFunctionNesting<int> its_lambda;
			CHECK(its_lambda.is_nested());
			its_lambda.add(StringName("lambda"), 3, 4);
			its_lambda.leave();
		}
		other_script_function.leave();
		other_script_function.resolve("res://other.gd::f:1", [&other_lambdas](const String &p_key, int &p_payload) {
			CHECK(p_key == "res://other.gd::f:1>lambda:3#0");
			other_lambdas += p_payload;
		});
	}
	CHECK(other_lambdas == 4);

	int own_lambdas = 0;
	function.resolve("res://first.gd::g:1", [&own_lambdas](const String &, int &p_payload) {
		own_lambdas += p_payload;
	});
	CHECK_MESSAGE(own_lambdas == 3, "The function keeps exactly its own two lambdas.");
}

TEST_CASE("[Modules][Grit] Native coverage") {
	const GritRegistry *registry = GritRegistry::get_singleton();
	REQUIRE(registry != nullptr);
	print_line(vformat("Grit coverage: %d native functions registered, %d attached.", registry->get_function_count(), registry->get_attached_count()));
}

}

#endif
