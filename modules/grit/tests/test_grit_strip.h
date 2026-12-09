#pragma once

#include "tests/test_macros.h"

#ifdef TOOLS_ENABLED

#include "grit/editor/grit_script_stripper.h"

#include "modules/gdscript/gdscript_parser.h"

namespace TestGritStrip {

// A return type's node starts at the token before it ("->" of a function, ":" of a property), so its source text is
// not a type name. The stub of a stripped enum function must name the enum alone, also through an inner class.
// No body names `Inner` as a value: the analyzer would load the script from disk to fold it, and there is no file.
static const String ENUM_CODE = String("extends Node\n") +
		"\n" +
		"enum Mode { A, B }\n" +
		"\n" +
		"var current: Mode:\n" +
		"\tget:\n" +
		"\t\treturn Mode.B\n" +
		"\n" +
		"func mode() -> Mode:\n" +
		"\treturn Mode.B\n" +
		"\n" +
		"func inner_kind() -> Inner.Kind:\n" +
		"\treturn 1 as Inner.Kind\n" +
		"\n" +
		"class Inner:\n" +
		"\tenum Kind { X, Y }\n";

TEST_CASE("[Modules][Grit][Strip] A stripped function returning an enum gets a stub that parses") {
	HashSet<String> strippable;
	strippable.insert("res://enums.gd::mode");
	strippable.insert("res://enums.gd::inner_kind");
	strippable.insert("res://enums.gd::@current_getter");
	GritScriptStripper stripper;
	String stripped;
	REQUIRE(stripper.strip("res://enums.gd", ENUM_CODE, strippable, stripped) == OK);

	CHECK(stripper.get_stripped().size() == 3);
	CHECK_MESSAGE(stripped.count("return 0 as Mode\n") == 2, stripped);
	CHECK_MESSAGE(stripped.count("return 0 as Inner.Kind\n") == 1, stripped);
	GDScriptParser parser;
	CHECK_MESSAGE(parser.parse(stripped, "res://enums.gd", false) == OK, stripped);
}

}

#endif
