/**************************************************************************/
/*  test_pmdot_project_manager.h                                          */
/**************************************************************************/
/*  PMDoT Engine - Unit & Integration Tests for Project Manager           */
/**************************************************************************/

#ifndef TEST_PMDOT_PROJECT_MANAGER_H
#define TEST_PMDOT_PROJECT_MANAGER_H

#include "core/config/project_settings.h"
#include "core/io/config_file.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/string/translation.h"
#include "tests/test_macros.h"
#include "tests/test_utils.h"
#ifdef TOOLS_ENABLED
#include "editor/project_manager/pm_project_presets.h"
#include "editor/project_manager/theme/pm_translations.h"
#endif

namespace TestPMDoTProjectManager {

TEST_CASE("[PMDoT][ProjectManager] UTF-8 translation roundtrip for PT-BR, EN and ES") {
	TranslationServer *ts = TranslationServer::get_singleton();
	REQUIRE(ts != nullptr);

	Ref<Translation> tr_pt;
	tr_pt.instantiate();
	tr_pt->set_locale("pt_BR");
	tr_pt->add_message("Settings", String::utf8("Configurações"));
	tr_pt->add_message("Ready", String::utf8("Pronto"));
	tr_pt->add_message("Search projects...", String::utf8("Buscar projetos..."));
	ts->add_translation(tr_pt);

	Ref<Translation> tr_es;
	tr_es.instantiate();
	tr_es->set_locale("es");
	tr_es->add_message("Settings", String::utf8("Configuración"));
	tr_es->add_message("Ready", String::utf8("Listo"));
	ts->add_translation(tr_es);

	String prev_locale = ts->get_locale();

	ts->set_locale("pt_BR");
	CHECK(ts->translate("Settings") == String::utf8("Configurações"));
	CHECK(ts->translate("Ready") == String::utf8("Pronto"));

	ts->set_locale("es");
	CHECK(ts->translate("Settings") == String::utf8("Configuración"));
	CHECK(ts->translate("Ready") == String::utf8("Listo"));

	ts->set_locale(prev_locale);
}

#ifdef TOOLS_ENABLED
TEST_CASE("[PMDoT][ProjectManager] PMTranslations covers popup and empty-state keys in PT-BR, EN, ES") {
	TranslationServer *ts = TranslationServer::get_singleton();
	REQUIRE(ts != nullptr);

	String prev_locale = ts->get_locale();

	PMTranslations::apply_locale("pt_BR");
	CHECK(ts->tool_translate("Remove Project", "") == String::utf8("Remover Projeto"));
	CHECK(ts->tool_translate("Save Tags", "") == String::utf8("Salvar Tags"));
	CHECK(ts->tool_translate("Clear Filters", "") == String::utf8("Limpar Filtros"));
	CHECK(ts->tool_translate("No projects match the current filter.", "") == String::utf8("Nenhum projeto corresponde ao filtro atual."));

	PMTranslations::apply_locale("es");
	CHECK(ts->tool_translate("Remove Project", "") == String::utf8("Eliminar Proyecto"));
	CHECK(ts->tool_translate("Save Tags", "") == String::utf8("Guardar Etiquetas"));
	CHECK(ts->tool_translate("Clear Filters", "") == String::utf8("Limpiar Filtros"));

	PMTranslations::apply_locale("en");
	CHECK(ts->tool_translate("Remove Project", "") == String::utf8("Remove Project"));
	CHECK(ts->tool_translate("Save Tags", "") == String::utf8("Save Tags"));

	ts->set_locale(prev_locale);
}

TEST_CASE("[PMDoT][ProjectManager] PMTranslations locale registry normalizes and indexes locales") {
	CHECK(PMTranslations::normalize_locale("en_US") == "en");
	CHECK(PMTranslations::normalize_locale("es_AR") == "es");
	CHECK(PMTranslations::normalize_locale("pt_BR") == "pt_BR");
	CHECK(PMTranslations::normalize_locale("fr") == "pt_BR");
	for (int i = 0; i < PMTranslations::get_supported_locales().size(); i++) {
		CHECK(PMTranslations::get_locale_index(PMTranslations::get_locale_code(i)) == i);
	}
}

TEST_CASE("[PMDoT][ProjectManager] PMProjectPresets catalog is consistent") {
	using namespace PMProjectPresets;
	CHECK(get_pixel_presets().size() == PIXEL_PRESET_MAX);
	CHECK(get_arch_patterns().size() == ARCH_MAX);
	CHECK(get_script_languages().size() == LANG_MAX);
	CHECK(detect_pixel_preset_tag(320, 180) == "px320");
	CHECK(detect_pixel_preset_tag(1, 1).is_empty());
	CHECK(get_pixel_preset(PIXEL_PRESET_320).win_w == 1280);
	for (const ProjectTemplateDef &tpl : get_project_templates()) {
		CHECK(tpl.preset >= 0);
		CHECK(tpl.preset < PIXEL_PRESET_MAX);
		CHECK(tpl.arch < ARCH_MAX);
		CHECK(tpl.lang < LANG_MAX);
	}
}
#endif

TEST_CASE("[PMDoT][ProjectManager] Pixel Art preset px320 configuration & Git HEAD parsing") {
	String temp_dir = TestUtils::get_temp_path("pmdot_pm_test_proj");
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
	REQUIRE(da.is_valid());
	if (!da->dir_exists(temp_dir)) {
		REQUIRE(da->make_dir_recursive(temp_dir) == OK);
	}

	String proj_file = temp_dir.path_join("project.godot");
	Ref<ConfigFile> cf = memnew(ConfigFile);
	cf->set_value("application", "config/name", "PMDoT Pixel Test");
	cf->set_value("application", "config/tags", PackedStringArray({ "pixel-art", "px320", "csharp" }));
	cf->set_value("display", "window/size/viewport_width", 320);
	cf->set_value("display", "window/size/viewport_height", 180);
	cf->set_value("display", "window/stretch/mode", "viewport");
	cf->set_value("rendering", "textures/canvas_textures/default_texture_filter", 0);
	cf->set_value("rendering", "renderer/rendering_method", "gl_compatibility");
	REQUIRE(cf->save(proj_file) == OK);

	Ref<ConfigFile> loaded = memnew(ConfigFile);
	REQUIRE(loaded->load(proj_file) == OK);
	CHECK((int)loaded->get_value("display", "window/size/viewport_width", 0) == 320);
	CHECK((int)loaded->get_value("display", "window/size/viewport_height", 0) == 180);
	CHECK((String)loaded->get_value("display", "window/stretch/mode", "") == "viewport");
	CHECK((int)loaded->get_value("rendering", "textures/canvas_textures/default_texture_filter", 1) == 0);

	// Verify .git/HEAD branch extraction logic
	String git_dir = temp_dir.path_join(".git");
	REQUIRE(da->make_dir_recursive(git_dir) == OK);
	{
		Ref<FileAccess> f = FileAccess::open(git_dir.path_join("HEAD"), FileAccess::WRITE);
		REQUIRE(f.is_valid());
		f->store_string("ref: refs/heads/main\n");
	}
	String head_content = FileAccess::get_file_as_string(git_dir.path_join("HEAD")).strip_edges();
	CHECK(head_content.begins_with("ref: refs/heads/"));
	CHECK(head_content.trim_prefix("ref: refs/heads/") == "main");

	// Cleanup
	da->remove(git_dir.path_join("HEAD"));
	da->remove(git_dir);
	da->remove(proj_file);
	da->remove(temp_dir);
}

} // namespace TestPMDoTProjectManager

#endif // TEST_PMDOT_PROJECT_MANAGER_H
