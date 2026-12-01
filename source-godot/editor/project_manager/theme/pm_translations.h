/**************************************************************************/
/*  pm_translations.h                                                     */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Dynamic i18n Dictionaries              */
/**************************************************************************/

#ifndef PM_TRANSLATIONS_H
#define PM_TRANSLATIONS_H

#include "core/string/ustring.h"
#include "core/templates/vector.h"

class PMTranslations {
public:
	struct LocaleInfo {
		const char *code = "";
		const char *display_name = "";
	};

	static const Vector<LocaleInfo> &get_supported_locales();
	static String normalize_locale(const String &p_locale);
	static int get_locale_index(const String &p_locale);
	static String get_locale_code(int p_index);
	static void apply_locale(const String &p_locale);
};

#endif // PM_TRANSLATIONS_H
