/**************************************************************************/
/*  pm_translations.h                                                     */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Dynamic i18n Dictionaries              */
/**************************************************************************/

#ifndef PM_TRANSLATIONS_H
#define PM_TRANSLATIONS_H

#include "core/string/ustring.h"

class PMTranslations {
public:
	static void apply_locale(const String &p_locale);
};

#endif // PM_TRANSLATIONS_H
