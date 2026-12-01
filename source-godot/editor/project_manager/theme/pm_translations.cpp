/**************************************************************************/
/*  pm_translations.cpp                                                   */
/**************************************************************************/

#include "pm_translations.h"

#include "core/string/translation.h"

static void _add_tr(const Ref<Translation> &p_tr, const char *p_src, const char *p_dst_utf8) {
	p_tr->add_message(String::utf8(p_src), String::utf8(p_dst_utf8));
}

void PMTranslations::apply_locale(const String &p_locale) {
	TranslationServer *ts = TranslationServer::get_singleton();
	if (!ts) {
		return;
	}

	Ref<Translation> tr;
	tr.instantiate();

	if (p_locale.begins_with("en")) {
		tr->set_locale("en");
		// Main Navigation & Toolbar
		_add_tr(tr, "Projects", "Projects");
		_add_tr(tr, "Templates", "Templates");
		_add_tr(tr, "New Project", "New Project");
		_add_tr(tr, "Import", "Import");
		_add_tr(tr, "Import Project", "Import Project");
		_add_tr(tr, "Clone Git", "Clone Git");
		_add_tr(tr, "Scan", "Scan");
		_add_tr(tr, "Scan Projects", "Scan Projects");
		_add_tr(tr, "Search projects...", "Search projects...");
		_add_tr(tr, "Sort:", "Sort:");
		_add_tr(tr, "Last Edited", "Last Edited");
		_add_tr(tr, "Name", "Name");
		_add_tr(tr, "Path", "Path");
		_add_tr(tr, "Tags", "Tags");
		_add_tr(tr, "Language", "Language");
		_add_tr(tr, "All", "All");
		_add_tr(tr, "2D Pixel Art", "Pixel Art");
		_add_tr(tr, "3D", "3D");
		_add_tr(tr, "Favorites", "Favorites");
		_add_tr(tr, "projects", "projects");
		_add_tr(tr, "Click to copy version", "Click to copy version");
		_add_tr(tr, "Loading, please wait...", "Loading, please wait...");

		// Empty & Filter States
		_add_tr(tr, "You don't have any projects yet.", "You don't have any projects yet.");
		_add_tr(tr, "Create a new project, import one, or start from a PMDoT template.", "Create a new project, import one, or start from a PMDoT template.");
		_add_tr(tr, "Browse PMDoT Templates", "Browse PMDoT Templates");
		_add_tr(tr, "No projects match the current filter.", "No projects match the current filter.");
		_add_tr(tr, "Clear Filters", "Clear Filters");

		// Sidebar & Project List
		_add_tr(tr, "Edit", "Edit");
		_add_tr(tr, "Edit Project", "Edit Project");
		_add_tr(tr, "Edit selected project (Enter)", "Edit selected project (Enter)");
		_add_tr(tr, "Run", "Run");
		_add_tr(tr, "Run Project", "Run Project");
		_add_tr(tr, "Run selected project (F5)", "Run selected project (F5)");
		_add_tr(tr, "Open Folder", "Open Folder");
		_add_tr(tr, "Show in File Manager", "Show in File Manager");
		_add_tr(tr, "Rename", "Rename");
		_add_tr(tr, "Rename Project", "Rename Project");
		_add_tr(tr, "Manage Tags", "Manage Tags");
		_add_tr(tr, "Manage Project Tags", "Manage Project Tags");
		_add_tr(tr, "Remove", "Remove");
		_add_tr(tr, "Remove Project", "Remove Project");
		_add_tr(tr, "Remove Missing", "Remove Missing");
		_add_tr(tr, "Remove Missing Projects", "Remove Missing Projects");
		_add_tr(tr, "Remove All", "Remove All");
		_add_tr(tr, "Ready", "Ready");
		_add_tr(tr, "Missing", "Missing");
		_add_tr(tr, "Missing on disk", "Missing on disk");
		_add_tr(tr, "Missing Project", "Missing Project");
		_add_tr(tr, "Unnamed Project", "Unnamed Project");
		_add_tr(tr, "Multiple projects selected.", "Multiple projects selected.");
		_add_tr(tr, "Incompatible", "Incompatible");
		_add_tr(tr, "Incompatible version", "Incompatible version");
		_add_tr(tr, "No description set.", "No description set.");
		_add_tr(tr, "Favorite Project", "Favorite Project");
		_add_tr(tr, "Last edited timestamp", "Last edited timestamp");
		_add_tr(tr, "Error: Project is missing on the filesystem.", "Error: Project is missing on the filesystem.");
		_add_tr(tr, "This project was last edited in a different PMDoT version: ", "This project was last edited in a different PMDoT version: ");
		_add_tr(tr, "This project uses features unsupported by the current build:", "This project uses features unsupported by the current build:");
		_add_tr(tr, "New Window", "New Window");

		// Git Clone View
		_add_tr(tr, "Clone & Import via Git", "Clone & Import via Git");
		_add_tr(tr, "Clone & Import", "Clone & Import");
		_add_tr(tr, "Clone a remote Git repository and automatically import its PMDoT project.", "Clone a remote Git repository and automatically import its PMDoT project.");
		_add_tr(tr, "Git Repository URL:", "Git Repository URL:");
		_add_tr(tr, "Branch (optional):", "Branch (optional):");
		_add_tr(tr, "Destination Folder:", "Destination Folder:");
		_add_tr(tr, "Enter a Git repository URL (.git) to clone and import automatically.", "Enter a Git repository URL (.git) to clone and import automatically.");
		_add_tr(tr, "Error: Please enter a Git repository URL.", "Error: Please enter a Git repository URL.");
		_add_tr(tr, "Error: Please choose a destination folder.", "Error: Please choose a destination folder.");
		_add_tr(tr, "Failed to clone (code %d): %s", "Failed to clone (code %d): %s");

		// New Project View & Project Dialog
		_add_tr(tr, "New PMDoT Project", "New PMDoT Project");
		_add_tr(tr, "New Game Project", "New Game Project");
		_add_tr(tr, "Create & Edit", "Create & Edit");
		_add_tr(tr, "Import Existing Project", "Import Existing Project");
		_add_tr(tr, "Import & Edit", "Import & Edit");
		_add_tr(tr, "Install Project:", "Install Project:");
		_add_tr(tr, "Install & Edit", "Install & Edit");
		_add_tr(tr, "Project Installation Path:", "Project Installation Path:");
		_add_tr(tr, "Project Name:", "Project Name:");
		_add_tr(tr, "Project Path:", "Project Path:");
		_add_tr(tr, "Create Folder", "Create Folder");
		_add_tr(tr, "Browse", "Browse");
		_add_tr(tr, "Cancel", "Cancel");
		_add_tr(tr, "Continue", "Continue");
		_add_tr(tr, "OK", "OK");
		_add_tr(tr, "Close", "Close");
		_add_tr(tr, "None", "None");
		_add_tr(tr, "Project", "Project");
		_add_tr(tr, "ZIP File", "ZIP File");
		_add_tr(tr, "Select a Folder", "Select a Folder");
		_add_tr(tr, "Select a Folder to Scan", "Select a Folder to Scan");
		_add_tr(tr, "Version Control:", "Version Control:");
		_add_tr(tr, "Pixel Art Preset:", "Pixel Art Preset:");
		_add_tr(tr, "None (Standard 2D/3D)", "None (Standard 2D/3D)");
		_add_tr(tr, "Architecture:", "Architecture:");
		_add_tr(tr, "Language:", "Language:");
		_add_tr(tr, "Renderer:", "Renderer:");
		_add_tr(tr, "Initial Tags:", "Initial Tags:");
		_add_tr(tr, "e.g. 2d, rpg, action (comma-separated)", "e.g. 2d, rpg, action (comma-separated)");
		_add_tr(tr, "Default resolution 1152x648 (No Pixel Art preset)", "Default resolution 1152x648 (No Pixel Art preset)");
		_add_tr(tr, "Minimal (Quick Prototype)", "Minimal (Quick Prototype)");
		_add_tr(tr, "PMDoT (No Initial Script)", "PMDoT (No Initial Script)");
		_add_tr(tr, "Supports desktop platforms.", "Supports desktop platforms.");
		_add_tr(tr, "Advanced 3D graphics available.", "Advanced 3D graphics available.");
		_add_tr(tr, "Uses RenderingDevice backend.", "Uses RenderingDevice backend.");
		_add_tr(tr, "Fastest rendering of 2D & Pixel Art scenes.", "Fastest rendering of 2D & Pixel Art scenes.");
		_add_tr(tr, "Uses OpenGL 3 backend.", "Uses OpenGL 3 backend.");

		// Validation & Path Messages
		_add_tr(tr, "It would be a good idea to name your project.", "It would be a good idea to name your project.");
		_add_tr(tr, "Valid project found at path.", "Valid project found at path.");
		_add_tr(tr, "Please choose a \"project.godot\", a directory with one, or a \".zip\" file.", "Please choose a \"project.godot\", a directory with one, or a \".zip\" file.");
		_add_tr(tr, "The path specified is invalid.", "The path specified is invalid.");
		_add_tr(tr, "The directory name specified contains invalid characters or trailing whitespace.", "The directory name specified contains invalid characters or trailing whitespace.");
		_add_tr(tr, "Creating a project at the engine's working directory or executable directory is not allowed, as it would prevent the project manager from starting.", "Creating a project at the engine's working directory or executable directory is not allowed, as it would prevent the project manager from starting.");
		_add_tr(tr, "You cannot save a project at the selected path. Please create a subfolder or choose a new path.", "You cannot save a project at the selected path. Please create a subfolder or choose a new path.");
		_add_tr(tr, "The parent directory of the path specified doesn't exist.", "The parent directory of the path specified doesn't exist.");
		_add_tr(tr, "The project folder already exists and is empty.", "The project folder already exists and is empty.");
		_add_tr(tr, "The project folder will be automatically created.", "The project folder will be automatically created.");
		_add_tr(tr, "The path specified doesn't exist.", "The path specified doesn't exist.");
		_add_tr(tr, "The project folder exists and is empty.", "The project folder exists and is empty.");
		_add_tr(tr, "The selected path is not empty. Choosing an empty folder is highly recommended.", "The selected path is not empty. Choosing an empty folder is highly recommended.");
		_add_tr(tr, "Warning: This folder is not empty", "Warning: This folder is not empty");
		_add_tr(tr, "You are about to create a PMDoT project in a non-empty folder.\nThe entire contents of this folder will be imported as project resources!\n\nAre you sure you wish to continue?", "You are about to create a PMDoT project in a non-empty folder.\nThe entire contents of this folder will be imported as project resources!\n\nAre you sure you wish to continue?");
		_add_tr(tr, "Invalid \".zip\" project file; it is not in ZIP format.", "Invalid \".zip\" project file; it is not in ZIP format.");
		_add_tr(tr, "Invalid \".zip\" project file; it doesn't contain a \"project.godot\" file.", "Invalid \".zip\" project file; it doesn't contain a \"project.godot\" file.");
		_add_tr(tr, "Error opening package file, not in ZIP format.", "Error opening package file, not in ZIP format.");
		_add_tr(tr, "The following files failed extraction from package:", "The following files failed extraction from package:");
		_add_tr(tr, "Couldn't create project directory, check permissions.", "Couldn't create project directory, check permissions.");
		_add_tr(tr, "Couldn't create project.godot in project path.", "Couldn't create project.godot in project path.");
		_add_tr(tr, "Couldn't load project at '%s' (error %d). It may be missing or corrupted.", "Couldn't load project at '%s' (error %d). It may be missing or corrupted.");
		_add_tr(tr, "Couldn't load project at '%s'. It may be missing or corrupted.", "Couldn't load project at '%s'. It may be missing or corrupted.");
		_add_tr(tr, "Couldn't save project at '%s' (error %d).", "Couldn't save project at '%s' (error %d).");

		// Tag Manager Dialog
		_add_tr(tr, "Project Tags", "Project Tags");
		_add_tr(tr, "Click tag to remove it from the project.", "Click tag to remove it from the project.");
		_add_tr(tr, "All Tags", "All Tags");
		_add_tr(tr, "Click tag to add it to the project.", "Click tag to add it to the project.");
		_add_tr(tr, "New Tag", "New Tag");
		_add_tr(tr, "Create New Tag", "Create New Tag");
		_add_tr(tr, "Create Tag", "Create Tag");
		_add_tr(tr, "Save Tags", "Save Tags");
		_add_tr(tr, "Tags are capitalized automatically when displayed.", "Tags are capitalized automatically when displayed.");
		_add_tr(tr, "e.g. rpg, pixelart, coop", "e.g. rpg, pixelart, coop");
		_add_tr(tr, "Tag name can't be empty.", "Tag name can't be empty.");
		_add_tr(tr, "Tag name can't contain spaces.", "Tag name can't contain spaces.");
		_add_tr(tr, "These characters are not allowed in tags: %s.", "These characters are not allowed in tags: %s.");
		_add_tr(tr, "Tag name must be lowercase.", "Tag name must be lowercase.");

		// Confirmation & Error Dialogs
		_add_tr(tr, "Error", "Error");
		_add_tr(tr, "Remove %d projects from the list?", "Remove %d projects from the list?");
		_add_tr(tr, "Remove this project from the list?", "Remove this project from the list?");
		_add_tr(tr, "The project folder's contents won't be modified.", "The project folder's contents won't be modified.");
		_add_tr(tr, "Remove all missing projects from the list?\nThe project folders' contents won't be modified.", "Remove all missing projects from the list?\nThe project folders' contents won't be modified.");
		_add_tr(tr, "Open Multiple Projects", "Open Multiple Projects");
		_add_tr(tr, "Run Multiple Projects", "Run Multiple Projects");
		_add_tr(tr, "Are you sure to run %d projects at once?", "Are you sure to run %d projects at once?");
		_add_tr(tr, "You requested to open %d projects in parallel. Do you confirm?\nNote that usual checks for engine version compatibility will be bypassed.", "You requested to open %d projects in parallel. Do you confirm?\nNote that usual checks for engine version compatibility will be bypassed.");
		_add_tr(tr, "Can't run project: Project has no main scene defined.\nPlease edit the project and set the main scene in the Project Settings under the \"Application\" category.", "Can't run project: Project has no main scene defined.\nPlease edit the project and set the main scene in the Project Settings under the \"Application\" category.");
		_add_tr(tr, "Can't run project: Assets need to be imported first.\nPlease edit the project to trigger the initial import.", "Can't run project: Assets need to be imported first.\nPlease edit the project to trigger the initial import.");
		_add_tr(tr, "Can't open project at '%s'.\nProject file doesn't exist or is inaccessible.", "Can't open project at '%s'.\nProject file doesn't exist or is inaccessible.");
		_add_tr(tr, "Can't open project at '%s'.\nFailed to start the editor.", "Can't open project at '%s'.\nFailed to start the editor.");
		_add_tr(tr, "Convert Project", "Convert Project");
		_add_tr(tr, "Convert project.godot Only", "Convert project.godot Only");
		_add_tr(tr, "Convert project.godot", "Convert project.godot");
		_add_tr(tr, "Convert Full Project", "Convert Full Project");
		_add_tr(tr, "Unsupported Features", "Unsupported Features");
		_add_tr(tr, "The selected project \"%s\" was generated by Godot 3.x, and needs to be converted for Godot 4.x.\n\nProject path: %s", "The selected project \"%s\" was generated by Godot 3.x, and needs to be converted for Godot 4.x.\n\nProject path: %s");
		_add_tr(tr, "The selected project \"%s\" needs to be converted for this version.\n\nProject path: %s", "The selected project \"%s\" needs to be converted for this version.\n\nProject path: %s");
		_add_tr(tr, "Can't open project \"%s\" at the following path:\n\n%s\n\nThe project settings were created by a newer engine version.", "Can't open project \"%s\" at the following path:\n\n%s\n\nThe project settings were created by a newer engine version.");
		_add_tr(tr, "Warning: This project uses features not supported by this build:\n\n%s\n\nOpen anyway?", "Warning: This project uses features not supported by this build:\n\n%s\n\nOpen anyway?");
		_add_tr(tr, "This option will perform full project conversion from Godot 3 to Godot 4.", "This option will perform full project conversion from Godot 3 to Godot 4.");

		// Quick Settings Dialog
		_add_tr(tr, "Quick Settings", "Quick Settings");
		_add_tr(tr, "Interface Theme", "Interface Theme");
		_add_tr(tr, "Display Scale", "Display Scale");
		_add_tr(tr, "Network Mode", "Network Mode");
		_add_tr(tr, "Directory Naming Convention", "Directory Naming Convention");
		_add_tr(tr, "Custom preset can be further configured in the editor.", "Custom preset can be further configured in the editor.");
		_add_tr(tr, "Settings changed! The project manager must be restarted for changes to take effect.", "Settings changed! The project manager must be restarted for changes to take effect.");
		_add_tr(tr, "Restart Now", "Restart Now");

		// Templates View
		_add_tr(tr, "PMDoT Pixel Art & Engine Templates", "PMDoT Pixel Art & Engine Templates");
		_add_tr(tr, "Start with a curated Pixel Art preset, folder architecture and language configuration.", "Start with a curated Pixel Art preset, folder architecture and language configuration.");
		_add_tr(tr, "Use Template", "Use Template");
		_add_tr(tr, "Pixel Art Retro (320x180)", "Pixel Art Retro (320x180)");
		_add_tr(tr, "Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.", "Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.");
		_add_tr(tr, "Pixel HD Action (480x270)", "Pixel HD Action (480x270)");
		_add_tr(tr, "Crisp modern pixel art with extra vertical room. Organized by independent game features.", "Crisp modern pixel art with extra vertical room. Organized by independent game features.");
		_add_tr(tr, "Top-Down RPG (256x144)", "Top-Down RPG (256x144)");
		_add_tr(tr, "Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.", "Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.");
		_add_tr(tr, "Ultra Retro Jam (128x72)", "Ultra Retro Jam (128x72)");
		_add_tr(tr, "Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.", "Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.");
		_add_tr(tr, "Modern Pixel Art (640x360)", "Modern Pixel Art (640x360)");
		_add_tr(tr, "High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.", "High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.");
		_add_tr(tr, "3D Desktop Core (Forward+)", "3D Desktop Core (Forward+)");
		_add_tr(tr, "Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.", "Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.");
	} else if (p_locale.begins_with("es")) {
		tr->set_locale("es");
		// Main Navigation & Toolbar
		_add_tr(tr, "Projects", "Proyectos");
		_add_tr(tr, "Templates", "Plantillas");
		_add_tr(tr, "New Project", "Nuevo Proyecto");
		_add_tr(tr, "Import", "Importar");
		_add_tr(tr, "Import Project", "Importar Proyecto");
		_add_tr(tr, "Clone Git", "Clonar Git");
		_add_tr(tr, "Scan", "Escanear");
		_add_tr(tr, "Scan Projects", "Escanear Proyectos");
		_add_tr(tr, "Search projects...", "Buscar proyectos...");
		_add_tr(tr, "Sort:", "Ordenar:");
		_add_tr(tr, "Last Edited", "Última Edición");
		_add_tr(tr, "Name", "Nombre");
		_add_tr(tr, "Path", "Ruta");
		_add_tr(tr, "Tags", "Etiquetas");
		_add_tr(tr, "Language", "Lenguaje");
		_add_tr(tr, "All", "Todos");
		_add_tr(tr, "2D Pixel Art", "Pixel Art");
		_add_tr(tr, "3D", "3D");
		_add_tr(tr, "Favorites", "Favoritos");
		_add_tr(tr, "projects", "proyectos");
		_add_tr(tr, "Click to copy version", "Clic para copiar la versión");
		_add_tr(tr, "Loading, please wait...", "Cargando, por favor espere...");

		// Empty & Filter States
		_add_tr(tr, "You don't have any projects yet.", "Aún no tienes proyectos.");
		_add_tr(tr, "Create a new project, import one, or start from a PMDoT template.", "Crea un nuevo proyecto, importa uno o comienza desde una plantilla PMDoT.");
		_add_tr(tr, "Browse PMDoT Templates", "Explorar Plantillas PMDoT");
		_add_tr(tr, "No projects match the current filter.", "Ningún proyecto coincide con el filtro actual.");
		_add_tr(tr, "Clear Filters", "Limpiar Filtros");

		// Sidebar & Project List
		_add_tr(tr, "Edit", "Editar");
		_add_tr(tr, "Edit Project", "Editar Proyecto");
		_add_tr(tr, "Edit selected project (Enter)", "Editar proyecto seleccionado (Enter)");
		_add_tr(tr, "Run", "Ejecutar");
		_add_tr(tr, "Run Project", "Ejecutar Proyecto");
		_add_tr(tr, "Run selected project (F5)", "Ejecutar proyecto seleccionado (F5)");
		_add_tr(tr, "Open Folder", "Abrir Carpeta");
		_add_tr(tr, "Show in File Manager", "Mostrar en el Explorador de Archivos");
		_add_tr(tr, "Rename", "Renombrar");
		_add_tr(tr, "Rename Project", "Renombrar Proyecto");
		_add_tr(tr, "Manage Tags", "Gestionar Etiquetas");
		_add_tr(tr, "Manage Project Tags", "Gestionar Etiquetas del Proyecto");
		_add_tr(tr, "Remove", "Eliminar");
		_add_tr(tr, "Remove Project", "Eliminar Proyecto");
		_add_tr(tr, "Remove Missing", "Eliminar Faltantes");
		_add_tr(tr, "Remove Missing Projects", "Eliminar Proyectos Faltantes");
		_add_tr(tr, "Remove All", "Eliminar Todos");
		_add_tr(tr, "Ready", "Listo");
		_add_tr(tr, "Missing", "Faltante");
		_add_tr(tr, "Missing on disk", "Faltante en disco");
		_add_tr(tr, "Missing Project", "Proyecto Faltante");
		_add_tr(tr, "Unnamed Project", "Proyecto Sin Nombre");
		_add_tr(tr, "Multiple projects selected.", "Múltiples proyectos seleccionados.");
		_add_tr(tr, "Incompatible", "Incompatible");
		_add_tr(tr, "Incompatible version", "Versión incompatible");
		_add_tr(tr, "No description set.", "Sin descripción definida.");
		_add_tr(tr, "Favorite Project", "Marcar como Favorito");
		_add_tr(tr, "Last edited timestamp", "Fecha de última edición");
		_add_tr(tr, "Error: Project is missing on the filesystem.", "Error: El proyecto no se encuentra en el disco.");
		_add_tr(tr, "This project was last edited in a different PMDoT version: ", "Este proyecto fue editado en otra versión de PMDoT: ");
		_add_tr(tr, "This project uses features unsupported by the current build:", "Este proyecto usa funciones no soportadas por esta compilación:");
		_add_tr(tr, "New Window", "Nueva Ventana");

		// Git Clone View
		_add_tr(tr, "Clone & Import via Git", "Clonar e Importar vía Git");
		_add_tr(tr, "Clone & Import", "Clonar e Importar");
		_add_tr(tr, "Clone a remote Git repository and automatically import its PMDoT project.", "Clona un repositorio Git remoto e importa automáticamente su proyecto PMDoT.");
		_add_tr(tr, "Git Repository URL:", "URL del Repositorio Git:");
		_add_tr(tr, "Branch (optional):", "Rama (opcional):");
		_add_tr(tr, "Destination Folder:", "Carpeta de Destino:");
		_add_tr(tr, "Enter a Git repository URL (.git) to clone and import automatically.", "Ingresa la URL de un repositorio Git (.git) para clonar e importar automáticamente.");
		_add_tr(tr, "Error: Please enter a Git repository URL.", "Error: Ingresa la URL del repositorio Git.");
		_add_tr(tr, "Error: Please choose a destination folder.", "Error: Elige una carpeta de destino.");
		_add_tr(tr, "Failed to clone (code %d): %s", "Error al clonar (código %d): %s");

		// New Project View & Project Dialog
		_add_tr(tr, "New PMDoT Project", "Nuevo Proyecto PMDoT");
		_add_tr(tr, "New Game Project", "Nuevo Proyecto de Juego");
		_add_tr(tr, "Create & Edit", "Crear y Editar");
		_add_tr(tr, "Import Existing Project", "Importar Proyecto Existente");
		_add_tr(tr, "Import & Edit", "Importar y Editar");
		_add_tr(tr, "Install Project:", "Instalar Proyecto:");
		_add_tr(tr, "Install & Edit", "Instalar y Editar");
		_add_tr(tr, "Project Installation Path:", "Ruta de Instalación del Proyecto:");
		_add_tr(tr, "Project Name:", "Nombre del Proyecto:");
		_add_tr(tr, "Project Path:", "Ruta del Proyecto:");
		_add_tr(tr, "Create Folder", "Crear Carpeta");
		_add_tr(tr, "Browse", "Examinar");
		_add_tr(tr, "Cancel", "Cancelar");
		_add_tr(tr, "Continue", "Continuar");
		_add_tr(tr, "OK", "Aceptar");
		_add_tr(tr, "Close", "Cerrar");
		_add_tr(tr, "None", "Ninguno");
		_add_tr(tr, "Project", "Proyecto");
		_add_tr(tr, "ZIP File", "Archivo ZIP");
		_add_tr(tr, "Select a Folder", "Seleccionar una Carpeta");
		_add_tr(tr, "Select a Folder to Scan", "Seleccionar Carpeta para Escanear");
		_add_tr(tr, "Version Control:", "Control de Versiones:");
		_add_tr(tr, "Pixel Art Preset:", "Preset Pixel Art:");
		_add_tr(tr, "None (Standard 2D/3D)", "Ninguno (Estándar 2D/3D)");
		_add_tr(tr, "Architecture:", "Arquitectura:");
		_add_tr(tr, "Language:", "Lenguaje:");
		_add_tr(tr, "Renderer:", "Renderizador:");
		_add_tr(tr, "Initial Tags:", "Etiquetas Iniciales:");
		_add_tr(tr, "e.g. 2d, rpg, action (comma-separated)", "ej: 2d, rpg, action (separadas por coma)");
		_add_tr(tr, "Default resolution 1152x648 (No Pixel Art preset)", "Resolución estándar 1152x648 (Sin preset Pixel Art)");
		_add_tr(tr, "Minimal (Quick Prototype)", "Minimal (Prototipo Rápido)");
		_add_tr(tr, "PMDoT (No Initial Script)", "PMDoT (Sin Script Inicial)");
		_add_tr(tr, "Supports desktop platforms.", "Compatible con plataformas de escritorio.");
		_add_tr(tr, "Advanced 3D graphics available.", "Gráficos 3D avanzados disponibles.");
		_add_tr(tr, "Uses RenderingDevice backend.", "Usa el backend RenderingDevice.");
		_add_tr(tr, "Fastest rendering of 2D & Pixel Art scenes.", "Renderizado más rápido para escenas 2D y Pixel Art.");
		_add_tr(tr, "Uses OpenGL 3 backend.", "Usa el backend OpenGL 3.");

		// Validation & Path Messages
		_add_tr(tr, "It would be a good idea to name your project.", "Sería una buena idea darle un nombre a tu proyecto.");
		_add_tr(tr, "Valid project found at path.", "Proyecto válido encontrado en la ruta.");
		_add_tr(tr, "Please choose a \"project.godot\", a directory with one, or a \".zip\" file.", "Elige un \"project.godot\", una carpeta que contenga uno o un archivo \".zip\".");
		_add_tr(tr, "The path specified is invalid.", "La ruta especificada no es válida.");
		_add_tr(tr, "The directory name specified contains invalid characters or trailing whitespace.", "El nombre de la carpeta contiene caracteres no válidos o espacios al final.");
		_add_tr(tr, "Creating a project at the engine's working directory or executable directory is not allowed, as it would prevent the project manager from starting.", "No está permitido crear un proyecto en el directorio del motor o del ejecutable.");
		_add_tr(tr, "You cannot save a project at the selected path. Please create a subfolder or choose a new path.", "No se puede guardar un proyecto en la ruta seleccionada. Crea una subcarpeta o elige otra ruta.");
		_add_tr(tr, "The parent directory of the path specified doesn't exist.", "La carpeta padre de la ruta especificada no existe.");
		_add_tr(tr, "The project folder already exists and is empty.", "La carpeta del proyecto ya existe y está vacía.");
		_add_tr(tr, "The project folder will be automatically created.", "La carpeta del proyecto se creará automáticamente.");
		_add_tr(tr, "The path specified doesn't exist.", "La ruta especificada no existe.");
		_add_tr(tr, "The project folder exists and is empty.", "La carpeta del proyecto existe y está vacía.");
		_add_tr(tr, "The selected path is not empty. Choosing an empty folder is highly recommended.", "La carpeta seleccionada no está vacía. Se recomienda elegir una carpeta vacía.");
		_add_tr(tr, "Warning: This folder is not empty", "Aviso: Esta carpeta no está vacía");
		_add_tr(tr, "You are about to create a PMDoT project in a non-empty folder.\nThe entire contents of this folder will be imported as project resources!\n\nAre you sure you wish to continue?", "Estás a punto de crear un proyecto PMDoT en una carpeta no vacía.\n¡Todo el contenido de esta carpeta será importado como recursos del proyecto!\n\n¿Seguro que deseas continuar?");
		_add_tr(tr, "Invalid \".zip\" project file; it is not in ZIP format.", "Archivo \".zip\" no válido; no está en formato ZIP.");
		_add_tr(tr, "Invalid \".zip\" project file; it doesn't contain a \"project.godot\" file.", "Archivo \".zip\" no válido; no contiene un archivo \"project.godot\".");
		_add_tr(tr, "Error opening package file, not in ZIP format.", "Error al abrir el paquete; no tiene formato ZIP.");
		_add_tr(tr, "The following files failed extraction from package:", "Los siguientes archivos fallaron al extraerse del paquete:");
		_add_tr(tr, "Couldn't create project directory, check permissions.", "No se pudo crear la carpeta del proyecto; verifica los permisos.");
		_add_tr(tr, "Couldn't create project.godot in project path.", "No se pudo crear project.godot en la ruta del proyecto.");
		_add_tr(tr, "Couldn't load project at '%s' (error %d). It may be missing or corrupted.", "No se pudo cargar el proyecto en '%s' (error %d). Puede faltar o estar dañado.");
		_add_tr(tr, "Couldn't load project at '%s'. It may be missing or corrupted.", "No se pudo cargar el proyecto en '%s'. Puede faltar o estar dañado.");
		_add_tr(tr, "Couldn't save project at '%s' (error %d).", "No se pudo guardar el proyecto en '%s' (error %d).");

		// Tag Manager Dialog
		_add_tr(tr, "Project Tags", "Etiquetas del Proyecto");
		_add_tr(tr, "Click tag to remove it from the project.", "Haz clic en una etiqueta para quitarla del proyecto.");
		_add_tr(tr, "All Tags", "Todas las Etiquetas");
		_add_tr(tr, "Click tag to add it to the project.", "Haz clic en una etiqueta para añadirla al proyecto.");
		_add_tr(tr, "New Tag", "Nueva Etiqueta");
		_add_tr(tr, "Create New Tag", "Crear Nueva Etiqueta");
		_add_tr(tr, "Create Tag", "Crear Etiqueta");
		_add_tr(tr, "Save Tags", "Guardar Etiquetas");
		_add_tr(tr, "Tags are capitalized automatically when displayed.", "Las etiquetas se capitalizan automáticamente al mostrarse.");
		_add_tr(tr, "e.g. rpg, pixelart, coop", "ej: rpg, pixelart, coop");
		_add_tr(tr, "Tag name can't be empty.", "El nombre de la etiqueta no puede estar vacío.");
		_add_tr(tr, "Tag name can't contain spaces.", "El nombre de la etiqueta no puede contener espacios.");
		_add_tr(tr, "These characters are not allowed in tags: %s.", "Caracteres no permitidos en etiquetas: %s.");
		_add_tr(tr, "Tag name must be lowercase.", "El nombre de la etiqueta debe estar en minúsculas.");

		// Confirmation & Error Dialogs
		_add_tr(tr, "Error", "Error");
		_add_tr(tr, "Remove %d projects from the list?", "¿Eliminar %d proyectos de la lista?");
		_add_tr(tr, "Remove this project from the list?", "¿Eliminar este proyecto de la lista?");
		_add_tr(tr, "The project folder's contents won't be modified.", "El contenido de la carpeta del proyecto no será modificado.");
		_add_tr(tr, "Remove all missing projects from the list?\nThe project folders' contents won't be modified.", "¿Eliminar todos los proyectos faltantes de la lista?\nEl contenido de las carpetas no será modificado.");
		_add_tr(tr, "Open Multiple Projects", "Abrir Múltiples Proyectos");
		_add_tr(tr, "Run Multiple Projects", "Ejecutar Múltiples Proyectos");
		_add_tr(tr, "Are you sure to run %d projects at once?", "¿Seguro que deseas ejecutar %d proyectos a la vez?");
		_add_tr(tr, "You requested to open %d projects in parallel. Do you confirm?\nNote that usual checks for engine version compatibility will be bypassed.", "Solicitaste abrir %d proyectos en paralelo. ¿Confirmas?\nLas comprobaciones habituales de compatibilidad de versión se omitirán.");
		_add_tr(tr, "Can't run project: Project has no main scene defined.\nPlease edit the project and set the main scene in the Project Settings under the \"Application\" category.", "No se puede ejecutar el proyecto: No hay escena principal definida.\nEdita el proyecto y define la escena principal en Configuración del Proyecto > \"Aplicación\".");
		_add_tr(tr, "Can't run project: Assets need to be imported first.\nPlease edit the project to trigger the initial import.", "No se puede ejecutar el proyecto: Primero deben importarse los recursos.\nEdita el proyecto para realizar la importación inicial.");
		_add_tr(tr, "Can't open project at '%s'.\nProject file doesn't exist or is inaccessible.", "No se puede abrir el proyecto en '%s'.\nEl archivo del proyecto no existe o no es accesible.");
		_add_tr(tr, "Can't open project at '%s'.\nFailed to start the editor.", "No se puede abrir el proyecto en '%s'.\nError al iniciar el editor.");
		_add_tr(tr, "Convert Project", "Convertir Proyecto");
		_add_tr(tr, "Convert project.godot Only", "Convertir solo project.godot");
		_add_tr(tr, "Convert project.godot", "Convertir project.godot");
		_add_tr(tr, "Convert Full Project", "Convertir Proyecto Completo");
		_add_tr(tr, "Unsupported Features", "Funciones No Soportadas");
		_add_tr(tr, "The selected project \"%s\" was generated by Godot 3.x, and needs to be converted for Godot 4.x.\n\nProject path: %s", "El proyecto seleccionado \"%s\" fue generado con Godot 3.x y debe convertirse para esta versión.\n\nRuta del proyecto: %s");
		_add_tr(tr, "The selected project \"%s\" needs to be converted for this version.\n\nProject path: %s", "El proyecto seleccionado \"%s\" debe convertirse para esta versión.\n\nRuta del proyecto: %s");
		_add_tr(tr, "Can't open project \"%s\" at the following path:\n\n%s\n\nThe project settings were created by a newer engine version.", "No se puede abrir el proyecto \"%s\" en la ruta:\n\n%s\n\nLa configuración fue creada por una versión más reciente del motor.");
		_add_tr(tr, "Warning: This project uses features not supported by this build:\n\n%s\n\nOpen anyway?", "Aviso: Este proyecto utiliza funciones no soportadas por esta compilación:\n\n%s\n\n¿Abrir de todos modos?");
		_add_tr(tr, "This option will perform full project conversion from Godot 3 to Godot 4.", "Esta opción realizará la conversión completa del proyecto de Godot 3 a Godot 4.");

		// Quick Settings Dialog
		_add_tr(tr, "Quick Settings", "Configuración Rápida");
		_add_tr(tr, "Interface Theme", "Tema de la Interfaz");
		_add_tr(tr, "Display Scale", "Escala de Pantalla");
		_add_tr(tr, "Network Mode", "Modo de Red");
		_add_tr(tr, "Directory Naming Convention", "Convención de Nombres de Carpeta");
		_add_tr(tr, "Custom preset can be further configured in the editor.", "El preset personalizado puede configurarse con más detalle en el editor.");
		_add_tr(tr, "Settings changed! The project manager must be restarted for changes to take effect.", "¡Configuración modificada! Reinicia el gestor de proyectos para aplicar los cambios.");
		_add_tr(tr, "Restart Now", "Reiniciar Ahora");

		// Templates View
		_add_tr(tr, "PMDoT Pixel Art & Engine Templates", "Plantillas Pixel Art y Arquitectura PMDoT");
		_add_tr(tr, "Start with a curated Pixel Art preset, folder architecture and language configuration.", "Comienza con un preset Pixel Art, arquitectura de carpetas y lenguaje preconfigurados.");
		_add_tr(tr, "Use Template", "Usar Plantilla");
		_add_tr(tr, "Pixel Art Retro (320x180)", "Pixel Art Retro (320x180)");
		_add_tr(tr, "Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.", "Ideal para plataformas 16-bit y juegos de acción. Escala entera 4x con Nearest-Neighbor y carpetas MVC.");
		_add_tr(tr, "Pixel HD Action (480x270)", "Acción Pixel HD (480x270)");
		_add_tr(tr, "Crisp modern pixel art with extra vertical room. Organized by independent game features.", "Pixel art moderno nítido con mayor espacio vertical. Organizado por features independientes.");
		_add_tr(tr, "Top-Down RPG (256x144)", "RPG Top-Down (256x144)");
		_add_tr(tr, "Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.", "Densidad clásica portátil con estructura Entity-Component-System para RPGs y roguelikes.");
		_add_tr(tr, "Ultra Retro Jam (128x72)", "Jam Ultra Retro (128x72)");
		_add_tr(tr, "Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.", "Lienzo minimalista de 8-bit para prototipos rápidos y game jams. Cero boilerplate.");
		_add_tr(tr, "Modern Pixel Art (640x360)", "Pixel Art Moderno (640x360)");
		_add_tr(tr, "High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.", "Pixel art de alto detalle alineado a 1080p (3x) con arquitectura en capas y soporte C# + C++.");
		_add_tr(tr, "3D Desktop Core (Forward+)", "Núcleo 3D Escritorio (Forward+)");
		_add_tr(tr, "Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.", "Base 3D de escritorio con renderizador Forward+, scripts C# y estructura MVC limpia.");
	} else {
		tr->set_locale("pt_BR");
		// Main Navigation & Toolbar
		_add_tr(tr, "Projects", "Projetos");
		_add_tr(tr, "Templates", "Templates");
		_add_tr(tr, "New Project", "Novo Projeto");
		_add_tr(tr, "Import", "Importar");
		_add_tr(tr, "Import Project", "Importar Projeto");
		_add_tr(tr, "Clone Git", "Clonar Git");
		_add_tr(tr, "Scan", "Escanear");
		_add_tr(tr, "Scan Projects", "Escanear Projetos");
		_add_tr(tr, "Search projects...", "Buscar projetos...");
		_add_tr(tr, "Sort:", "Ordenar:");
		_add_tr(tr, "Last Edited", "Última Edição");
		_add_tr(tr, "Name", "Nome");
		_add_tr(tr, "Path", "Caminho");
		_add_tr(tr, "Tags", "Tags");
		_add_tr(tr, "Language", "Linguagem");
		_add_tr(tr, "All", "Todos");
		_add_tr(tr, "2D Pixel Art", "Pixel Art");
		_add_tr(tr, "3D", "3D");
		_add_tr(tr, "Favorites", "Favoritos");
		_add_tr(tr, "projects", "projetos");
		_add_tr(tr, "Click to copy version", "Clique para copiar a versão");
		_add_tr(tr, "Loading, please wait...", "Carregando, aguarde...");

		// Empty & Filter States
		_add_tr(tr, "You don't have any projects yet.", "Você ainda não tem projetos.");
		_add_tr(tr, "Create a new project, import one, or start from a PMDoT template.", "Crie um novo projeto, importe um existente ou comece por um template PMDoT.");
		_add_tr(tr, "Browse PMDoT Templates", "Explorar Templates PMDoT");
		_add_tr(tr, "No projects match the current filter.", "Nenhum projeto corresponde ao filtro atual.");
		_add_tr(tr, "Clear Filters", "Limpar Filtros");

		// Sidebar & Project List
		_add_tr(tr, "Edit", "Editar");
		_add_tr(tr, "Edit Project", "Editar Projeto");
		_add_tr(tr, "Edit selected project (Enter)", "Editar projeto selecionado (Enter)");
		_add_tr(tr, "Run", "Executar");
		_add_tr(tr, "Run Project", "Executar Projeto");
		_add_tr(tr, "Run selected project (F5)", "Executar projeto selecionado (F5)");
		_add_tr(tr, "Open Folder", "Abrir Pasta");
		_add_tr(tr, "Show in File Manager", "Mostrar no Gerenciador de Arquivos");
		_add_tr(tr, "Rename", "Renomear");
		_add_tr(tr, "Rename Project", "Renomear Projeto");
		_add_tr(tr, "Manage Tags", "Gerenciar Tags");
		_add_tr(tr, "Manage Project Tags", "Gerenciar Tags do Projeto");
		_add_tr(tr, "Remove", "Remover");
		_add_tr(tr, "Remove Project", "Remover Projeto");
		_add_tr(tr, "Remove Missing", "Remover Ausentes");
		_add_tr(tr, "Remove Missing Projects", "Remover Projetos Ausentes");
		_add_tr(tr, "Remove All", "Remover Todos");
		_add_tr(tr, "Ready", "Pronto");
		_add_tr(tr, "Missing", "Ausente");
		_add_tr(tr, "Missing on disk", "Ausente no disco");
		_add_tr(tr, "Missing Project", "Projeto Ausente");
		_add_tr(tr, "Unnamed Project", "Projeto Sem Nome");
		_add_tr(tr, "Multiple projects selected.", "Múltiplos projetos selecionados.");
		_add_tr(tr, "Incompatible", "Incompatível");
		_add_tr(tr, "Incompatible version", "Versão incompatível");
		_add_tr(tr, "No description set.", "Sem descrição definida.");
		_add_tr(tr, "Favorite Project", "Favoritar Projeto");
		_add_tr(tr, "Last edited timestamp", "Data da última edição");
		_add_tr(tr, "Error: Project is missing on the filesystem.", "Erro: O projeto não foi encontrado no disco.");
		_add_tr(tr, "This project was last edited in a different PMDoT version: ", "Este projeto foi editado em outra versão do PMDoT: ");
		_add_tr(tr, "This project uses features unsupported by the current build:", "Este projeto usa recursos não suportados por esta compilação:");
		_add_tr(tr, "New Window", "Nova Janela");

		// Git Clone View
		_add_tr(tr, "Clone & Import via Git", "Clonar & Importar via Git");
		_add_tr(tr, "Clone & Import", "Clonar & Importar");
		_add_tr(tr, "Clone a remote Git repository and automatically import its PMDoT project.", "Clone um repositório Git remoto e importe automaticamente o projeto PMDoT.");
		_add_tr(tr, "Git Repository URL:", "URL do Repositório Git:");
		_add_tr(tr, "Branch (optional):", "Branch (opcional):");
		_add_tr(tr, "Destination Folder:", "Pasta de Destino:");
		_add_tr(tr, "Enter a Git repository URL (.git) to clone and import automatically.", "Informe a URL de um repositório Git (.git) para clonar e importar automaticamente.");
		_add_tr(tr, "Error: Please enter a Git repository URL.", "Erro: Informe a URL do repositório Git.");
		_add_tr(tr, "Error: Please choose a destination folder.", "Erro: Escolha uma pasta de destino.");
		_add_tr(tr, "Failed to clone (code %d): %s", "Falha ao clonar (código %d): %s");

		// New Project View & Project Dialog
		_add_tr(tr, "New PMDoT Project", "Novo Projeto PMDoT");
		_add_tr(tr, "New Game Project", "Novo Projeto de Jogo");
		_add_tr(tr, "Create & Edit", "Criar & Editar");
		_add_tr(tr, "Import Existing Project", "Importar Projeto Existente");
		_add_tr(tr, "Import & Edit", "Importar & Editar");
		_add_tr(tr, "Install Project:", "Instalar Projeto:");
		_add_tr(tr, "Install & Edit", "Instalar & Editar");
		_add_tr(tr, "Project Installation Path:", "Caminho de Instalação do Projeto:");
		_add_tr(tr, "Project Name:", "Nome do Projeto:");
		_add_tr(tr, "Project Path:", "Caminho do Projeto:");
		_add_tr(tr, "Create Folder", "Criar Pasta");
		_add_tr(tr, "Browse", "Procurar");
		_add_tr(tr, "Cancel", "Cancelar");
		_add_tr(tr, "Continue", "Continuar");
		_add_tr(tr, "OK", "OK");
		_add_tr(tr, "Close", "Fechar");
		_add_tr(tr, "None", "Nenhum");
		_add_tr(tr, "Project", "Projeto");
		_add_tr(tr, "ZIP File", "Arquivo ZIP");
		_add_tr(tr, "Select a Folder", "Selecionar uma Pasta");
		_add_tr(tr, "Select a Folder to Scan", "Selecionar Pasta para Escanear");
		_add_tr(tr, "Version Control:", "Controle de Versão:");
		_add_tr(tr, "Pixel Art Preset:", "Preset Pixel Art:");
		_add_tr(tr, "None (Standard 2D/3D)", "Nenhum (Padrão 2D/3D)");
		_add_tr(tr, "Architecture:", "Arquitetura:");
		_add_tr(tr, "Language:", "Linguagem:");
		_add_tr(tr, "Renderer:", "Renderizador:");
		_add_tr(tr, "Initial Tags:", "Tags Iniciais:");
		_add_tr(tr, "e.g. 2d, rpg, action (comma-separated)", "ex: 2d, rpg, action (separadas por vírgula)");
		_add_tr(tr, "Default resolution 1152x648 (No Pixel Art preset)", "Resolução padrão 1152x648 (Sem preset Pixel Art)");
		_add_tr(tr, "Minimal (Quick Prototype)", "Minimal (Protótipo Rápido)");
		_add_tr(tr, "PMDoT (No Initial Script)", "PMDoT (Sem Script Inicial)");
		_add_tr(tr, "Supports desktop platforms.", "Suporta plataformas desktop.");
		_add_tr(tr, "Advanced 3D graphics available.", "Gráficos 3D avançados disponíveis.");
		_add_tr(tr, "Uses RenderingDevice backend.", "Usa backend RenderingDevice.");
		_add_tr(tr, "Fastest rendering of 2D & Pixel Art scenes.", "Renderização mais rápida para cenas 2D e Pixel Art.");
		_add_tr(tr, "Uses OpenGL 3 backend.", "Usa backend OpenGL 3.");

		// Validation & Path Messages
		_add_tr(tr, "It would be a good idea to name your project.", "Informe um nome para o seu projeto.");
		_add_tr(tr, "Valid project found at path.", "Projeto válido encontrado no caminho.");
		_add_tr(tr, "Please choose a \"project.godot\", a directory with one, or a \".zip\" file.", "Escolha um arquivo \"project.godot\", uma pasta contendo um ou um arquivo \".zip\".");
		_add_tr(tr, "The path specified is invalid.", "O caminho especificado é inválido.");
		_add_tr(tr, "The directory name specified contains invalid characters or trailing whitespace.", "O nome da pasta contém caracteres inválidos ou espaços no final.");
		_add_tr(tr, "Creating a project at the engine's working directory or executable directory is not allowed, as it would prevent the project manager from starting.", "Não é permitido criar um projeto na pasta de trabalho ou na pasta do executável da engine.");
		_add_tr(tr, "You cannot save a project at the selected path. Please create a subfolder or choose a new path.", "Não é possível salvar um projeto no caminho selecionado. Crie uma subpasta ou escolha outro caminho.");
		_add_tr(tr, "The parent directory of the path specified doesn't exist.", "A pasta pai do caminho especificado não existe.");
		_add_tr(tr, "The project folder already exists and is empty.", "A pasta do projeto já existe e está vazia.");
		_add_tr(tr, "The project folder will be automatically created.", "A pasta do projeto será criada automaticamente.");
		_add_tr(tr, "The path specified doesn't exist.", "O caminho especificado não existe.");
		_add_tr(tr, "The project folder exists and is empty.", "A pasta do projeto existe e está vazia.");
		_add_tr(tr, "The selected path is not empty. Choosing an empty folder is highly recommended.", "A pasta selecionada não está vazia. Recomenda-se fortemente escolher uma pasta vazia.");
		_add_tr(tr, "Warning: This folder is not empty", "Aviso: Esta pasta não está vazia");
		_add_tr(tr, "You are about to create a PMDoT project in a non-empty folder.\nThe entire contents of this folder will be imported as project resources!\n\nAre you sure you wish to continue?", "Você está prestes a criar um projeto PMDoT em uma pasta que não está vazia.\nTodo o conteúdo desta pasta será importado como recursos do projeto!\n\nDeseja realmente continuar?");
		_add_tr(tr, "Invalid \".zip\" project file; it is not in ZIP format.", "Arquivo \".zip\" inválido; não está no formato ZIP.");
		_add_tr(tr, "Invalid \".zip\" project file; it doesn't contain a \"project.godot\" file.", "Arquivo \".zip\" inválido; não contém um arquivo \"project.godot\".");
		_add_tr(tr, "Error opening package file, not in ZIP format.", "Erro ao abrir o pacote; o arquivo não está no formato ZIP.");
		_add_tr(tr, "The following files failed extraction from package:", "Os seguintes arquivos falharam ao serem extraídos do pacote:");
		_add_tr(tr, "Couldn't create project directory, check permissions.", "Não foi possível criar a pasta do projeto; verifique as permissões.");
		_add_tr(tr, "Couldn't create project.godot in project path.", "Não foi possível criar project.godot no caminho do projeto.");
		_add_tr(tr, "Couldn't load project at '%s' (error %d). It may be missing or corrupted.", "Não foi possível carregar o projeto em '%s' (erro %d). Ele pode estar ausente ou corrompido.");
		_add_tr(tr, "Couldn't load project at '%s'. It may be missing or corrupted.", "Não foi possível carregar o projeto em '%s'. Ele pode estar ausente ou corrompido.");
		_add_tr(tr, "Couldn't save project at '%s' (error %d).", "Não foi possível salvar o projeto em '%s' (erro %d).");

		// Tag Manager Dialog
		_add_tr(tr, "Project Tags", "Tags do Projeto");
		_add_tr(tr, "Click tag to remove it from the project.", "Clique em uma tag para removê-la do projeto.");
		_add_tr(tr, "All Tags", "Todas as Tags");
		_add_tr(tr, "Click tag to add it to the project.", "Clique em uma tag para adicioná-la ao projeto.");
		_add_tr(tr, "New Tag", "Nova Tag");
		_add_tr(tr, "Create New Tag", "Criar Nova Tag");
		_add_tr(tr, "Create Tag", "Criar Tag");
		_add_tr(tr, "Save Tags", "Salvar Tags");
		_add_tr(tr, "Tags are capitalized automatically when displayed.", "As tags são capitalizadas automaticamente ao serem exibidas.");
		_add_tr(tr, "e.g. rpg, pixelart, coop", "ex: rpg, pixelart, coop");
		_add_tr(tr, "Tag name can't be empty.", "O nome da tag não pode estar vazio.");
		_add_tr(tr, "Tag name can't contain spaces.", "O nome da tag não pode conter espaços.");
		_add_tr(tr, "These characters are not allowed in tags: %s.", "Caracteres não permitidos em tags: %s.");
		_add_tr(tr, "Tag name must be lowercase.", "O nome da tag deve conter apenas letras minúsculas.");

		// Confirmation & Error Dialogs
		_add_tr(tr, "Error", "Erro");
		_add_tr(tr, "Remove %d projects from the list?", "Remover %d projetos da lista?");
		_add_tr(tr, "Remove this project from the list?", "Remover este projeto da lista?");
		_add_tr(tr, "The project folder's contents won't be modified.", "Os arquivos da pasta do projeto no disco não serão modificados.");
		_add_tr(tr, "Remove all missing projects from the list?\nThe project folders' contents won't be modified.", "Remover todos os projetos ausentes da lista?\nOs arquivos das pastas no disco não serão modificados.");
		_add_tr(tr, "Open Multiple Projects", "Abrir Múltiplos Projetos");
		_add_tr(tr, "Run Multiple Projects", "Executar Múltiplos Projetos");
		_add_tr(tr, "Are you sure to run %d projects at once?", "Tem certeza de que deseja executar %d projetos ao mesmo tempo?");
		_add_tr(tr, "You requested to open %d projects in parallel. Do you confirm?\nNote that usual checks for engine version compatibility will be bypassed.", "Você solicitou abrir %d projetos em paralelo. Deseja confirmar?\nAs verificações usuais de compatibilidade de versão serão ignoradas.");
		_add_tr(tr, "Can't run project: Project has no main scene defined.\nPlease edit the project and set the main scene in the Project Settings under the \"Application\" category.", "Não é possível executar o projeto: Nenhuma cena principal foi definida.\nEdite o projeto e defina a cena principal em Configurações do Projeto na categoria \"Application\".");
		_add_tr(tr, "Can't run project: Assets need to be imported first.\nPlease edit the project to trigger the initial import.", "Não é possível executar o projeto: Os recursos precisam ser importados primeiro.\nAbra o projeto para disparar a importação inicial.");
		_add_tr(tr, "Can't open project at '%s'.\nProject file doesn't exist or is inaccessible.", "Não é possível abrir o projeto em '%s'.\nO arquivo do projeto não existe ou está inacessível.");
		_add_tr(tr, "Can't open project at '%s'.\nFailed to start the editor.", "Não é possível abrir o projeto em '%s'.\nFalha ao iniciar o editor.");
		_add_tr(tr, "Convert Project", "Converter Projeto");
		_add_tr(tr, "Convert project.godot Only", "Converter apenas project.godot");
		_add_tr(tr, "Convert project.godot", "Converter project.godot");
		_add_tr(tr, "Convert Full Project", "Converter Projeto Completo");
		_add_tr(tr, "Unsupported Features", "Recursos Não Suportados");
		_add_tr(tr, "The selected project \"%s\" was generated by Godot 3.x, and needs to be converted for Godot 4.x.\n\nProject path: %s", "O projeto selecionado \"%s\" foi criado no Godot 3.x e precisa ser convertido para esta versão.\n\nCaminho do projeto: %s");
		_add_tr(tr, "The selected project \"%s\" needs to be converted for this version.\n\nProject path: %s", "O projeto selecionado \"%s\" precisa ser convertido para esta versão.\n\nCaminho do projeto: %s");
		_add_tr(tr, "Can't open project \"%s\" at the following path:\n\n%s\n\nThe project settings were created by a newer engine version.", "Não é possível abrir o projeto \"%s\" no caminho:\n\n%s\n\nAs configurações foram criadas por uma versão mais recente da engine.");
		_add_tr(tr, "Warning: This project uses features not supported by this build:\n\n%s\n\nOpen anyway?", "Aviso: Este projeto usa recursos não suportados por esta compilação:\n\n%s\n\nAbrir mesmo assim?");
		_add_tr(tr, "This option will perform full project conversion from Godot 3 to Godot 4.", "Esta opção realizará a conversão completa do projeto de Godot 3 para Godot 4.");

		// Quick Settings Dialog
		_add_tr(tr, "Quick Settings", "Configurações Rápidas");
		_add_tr(tr, "Interface Theme", "Tema da Interface");
		_add_tr(tr, "Display Scale", "Escala de Exibição");
		_add_tr(tr, "Network Mode", "Modo de Rede");
		_add_tr(tr, "Directory Naming Convention", "Convenção de Nomes de Pasta");
		_add_tr(tr, "Custom preset can be further configured in the editor.", "O preset personalizado pode ser ajustado com mais detalhes no editor.");
		_add_tr(tr, "Settings changed! The project manager must be restarted for changes to take effect.", "Configurações alteradas! Reinicie o gerenciador de projetos para aplicar as mudanças.");
		_add_tr(tr, "Restart Now", "Reiniciar Agora");

		// Templates View
		_add_tr(tr, "PMDoT Pixel Art & Engine Templates", "Templates Pixel Art & Arquitetura PMDoT");
		_add_tr(tr, "Start with a curated Pixel Art preset, folder architecture and language configuration.", "Comece com um preset Pixel Art, arquitetura de pastas e linguagem pré-configurados.");
		_add_tr(tr, "Use Template", "Usar Template");
		_add_tr(tr, "Pixel Art Retro (320x180)", "Pixel Art Retrô (320x180)");
		_add_tr(tr, "Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.", "Ideal para jogos de plataforma 16-bit e ação. Escala inteira 4x com Nearest-Neighbor e pastas MVC.");
		_add_tr(tr, "Pixel HD Action (480x270)", "Ação Pixel HD (480x270)");
		_add_tr(tr, "Crisp modern pixel art with extra vertical room. Organized by independent game features.", "Pixel art moderno nítido com espaço vertical extra. Organizado por features independentes.");
		_add_tr(tr, "Top-Down RPG (256x144)", "RPG Top-Down (256x144)");
		_add_tr(tr, "Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.", "Densidade clássica portátil com estrutura Entity-Component-System para RPGs e roguelikes.");
		_add_tr(tr, "Ultra Retro Jam (128x72)", "Jam Ultra Retrô (128x72)");
		_add_tr(tr, "Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.", "Canvas minimalista 8-bit para protótipos rápidos e game jams. Sem código desnecessário.");
		_add_tr(tr, "Modern Pixel Art (640x360)", "Pixel Art Moderno (640x360)");
		_add_tr(tr, "High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.", "Pixel art de alto detalhe alinhado a 1080p (3x) com arquitetura em camadas e suporte a C# + C++.");
		_add_tr(tr, "3D Desktop Core (Forward+)", "Base 3D Desktop (Forward+)");
		_add_tr(tr, "Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.", "Projeto inicial 3D para desktop com renderizador Forward+, scripts C# e estrutura MVC limpa.");
	}

	ts->set_tool_translation(tr);
	ts->set_locale(tr->get_locale());
}
