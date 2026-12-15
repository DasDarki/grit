#include "grit_export_plugin.h"

#include "grit_project_compiler.h"

#include "grit/runtime/grit_registry.h"

#include "modules/gdscript/gdscript.h"

#include "core/config/project_settings.h"
#include "core/io/resource.h"

static const GritExportPlugin *active_export_plugin = nullptr;

bool GritExportPlugin::override_export_source(const String &p_path, String &r_source) {
	if (!active_export_plugin) {
		return false;
	}
	const String *source = active_export_plugin->stripped_sources.getptr(p_path);
	if (!source) {
		return false;
	}
	r_source = *source;
	return true;
}

GritExportPlugin::~GritExportPlugin() {
	if (active_export_plugin == this) {
		active_export_plugin = nullptr;
		GDScriptLanguage::set_export_source_override(nullptr);
	}
}

void GritExportPlugin::_get_export_options(const Ref<EditorExportPlatform> &p_export_platform, List<EditorExportPlatform::ExportOption> *r_options) const {
	r_options->push_back(EditorExportPlatform::ExportOption(PropertyInfo(Variant::BOOL, OPTION_STRIP_SCRIPTS), false));
}

void GritExportPlugin::_export_begin(const HashSet<String> &p_features, bool p_debug, const String &p_path, int p_flags) {
	stripped_sources.clear();
	if (active_export_plugin == this) {
		active_export_plugin = nullptr;
		GDScriptLanguage::set_export_source_override(nullptr);
	}
	export_is_debug = p_debug;
}

// Godot calls this once per export, after it has selected the files of the export and before it processes any of
// them; it saves the files added here and reads the customization hash right after. So grit compiles here: exactly
// the scripts the pack holds, whatever selects them (the export mode, dependencies, include and exclude filters).
bool GritExportPlugin::_begin_customize_resources(const Ref<EditorExportPlatform> &p_platform, const Vector<String> &p_features) {
	// The preset is set from _export_begin to _export_end, so without it no export of this plugin is under way.
	if (get_export_preset().is_null() || !bool(GLOBAL_GET(SETTING_ENABLED))) {
		return false;
	}

	const bool strip_requested = bool(get_option(OPTION_STRIP_SCRIPTS));
	const bool strip = strip_requested && !export_is_debug;
	if (strip_requested && export_is_debug) {
		print_line("Grit: scripts are only stripped in release exports, this debug export keeps them.");
	}

	const String output_directory = ProjectSettings::get_singleton()->globalize_path(GLOBAL_GET(SETTING_GENERATED_DIRECTORY));
	GritProjectCompiler compiler;
	GritProjectCompiler::Report report;
	const Error error = compiler.compile(get_export_paths(), output_directory, strip, report);
	if (error != OK) {
		ERR_PRINT("Grit: native code generation failed, the exported project will use the GDScript VM.");
		return false;
	}

	stripped_sources = report.stripped_sources;
	if (!stripped_sources.is_empty()) {
		active_export_plugin = this;
		GDScriptLanguage::set_export_source_override(&GritExportPlugin::override_export_source);
	}
	customization_hash = GritRegistry::make_pack_fingerprint(report.fingerprint, strip).hash64();
	add_file(GritRegistry::get_fingerprint_path(), GritRegistry::make_pack_fingerprint(report.fingerprint, strip).to_utf8_buffer(), false);
	print_line(vformat("Grit: generated C++ written to \"%s\". Rebuild the export template with grit_generated pointing there.", output_directory));

	for (const KeyValue<String, String> &entry : stripped_sources) {
		if (entry.key.contains("::")) {
			return true;
		}
	}
	return false;
}

Ref<Resource> GritExportPlugin::_customize_resource(const Ref<Resource> &p_resource, const String &p_path) {
	const Ref<GDScript> script = p_resource;
	if (script.is_null() || !script->is_built_in()) {
		return Ref<Resource>();
	}
	const String *source = stripped_sources.getptr(script->get_path());
	if (!source || ResourceCache::get_ref(script->get_path()).ptr() == script.ptr()) {
		return Ref<Resource>();
	}
	script->set_source_code(*source);
	return script;
}

uint64_t GritExportPlugin::_get_customization_configuration_hash() const {
	return customization_hash;
}

void GritExportPlugin::_export_end() {
	if (active_export_plugin == this) {
		active_export_plugin = nullptr;
		GDScriptLanguage::set_export_source_override(nullptr);
	}
	stripped_sources.clear();
}
