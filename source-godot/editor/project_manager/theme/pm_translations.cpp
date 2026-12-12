/**************************************************************************/
/*  pm_translations.cpp                                                   */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Dynamic i18n Dictionaries              */
/**************************************************************************/

#include "pm_translations.h"

#include "core/string/translation.h"

namespace {

struct TranslationRow {
	const char *key;
	const char *pt_br;
	const char *es;
};

// Single source of truth for Project Manager translations.
// English source keys are returned directly by TranslationServer::tool_translate();
// only keys that differ in English are added explicitly below.
static const TranslationRow PM_TRANSLATION_TABLE[] = {
	// Main Navigation & Toolbar
	{ "Projects", "Projetos", "Proyectos" },
	{ "Templates", "Templates", "Plantillas" },
	{ "New Project", "Novo Projeto", "Nuevo Proyecto" },
	{ "Import", "Importar", "Importar" },
	{ "Import Project", "Importar Projeto", "Importar Proyecto" },
	{ "Clone Git", "Clonar Git", "Clonar Git" },
	{ "Scan", "Escanear", "Escanear" },
	{ "Scan Projects", "Escanear Projetos", "Escanear Proyectos" },
	{ "Search projects...", "Buscar projetos...", "Buscar proyectos..." },
	{ "Sort:", "Ordenar:", "Ordenar:" },
	{ "Last Edited", "Última Edição", "Última Edición" },
	{ "Name", "Nome", "Nombre" },
	{ "Path", "Caminho", "Ruta" },
	{ "Tags", "Tags", "Etiquetas" },
	{ "Language", "Linguagem", "Lenguaje" },
	{ "All", "Todos", "Todos" },
	{ "2D Pixel Art", "Pixel Art", "Pixel Art" },
	{ "3D", "3D", "3D" },
	{ "Favorites", "Favoritos", "Favoritos" },
	{ "projects", "projetos", "proyectos" },
	{ "Click to copy version", "Clique para copiar a versão", "Clic para copiar la versión" },
	{ "Loading, please wait...", "Carregando, aguarde...", "Cargando, por favor espere..." },

	// Empty & Filter States
	{ "You don't have any projects yet.", "Você ainda não tem projetos.", "Aún no tienes proyectos." },
	{ "Create a new project, import one, or start from a PMDoT template.", "Crie um novo projeto, importe um existente ou comece por um template PMDoT.", "Crea un nuevo proyecto, importa uno o comienza desde una plantilla PMDoT." },
	{ "Browse PMDoT Templates", "Explorar Templates PMDoT", "Explorar Plantillas PMDoT" },
	{ "No projects match the current filter.", "Nenhum projeto corresponde ao filtro atual.", "Ningún proyecto coincide con el filtro actual." },
	{ "Clear Filters", "Limpar Filtros", "Limpiar Filtros" },

	// Sidebar & Project List
	{ "Edit", "Editar", "Editar" },
	{ "Edit Project", "Editar Projeto", "Editar Proyecto" },
	{ "Edit selected project (Enter)", "Editar projeto selecionado (Enter)", "Editar proyecto seleccionado (Enter)" },
	{ "Run", "Executar", "Ejecutar" },
	{ "Run Project", "Executar Projeto", "Ejecutar Proyecto" },
	{ "Run selected project (F5)", "Executar projeto selecionado (F5)", "Ejecutar proyecto seleccionado (F5)" },
	{ "Open Folder", "Abrir Pasta", "Abrir Carpeta" },
	{ "Show in File Manager", "Mostrar no Gerenciador de Arquivos", "Mostrar en el Explorador de Archivos" },
	{ "Rename", "Renomear", "Renombrar" },
	{ "Rename Project", "Renomear Projeto", "Renombrar Proyecto" },
	{ "Manage Tags", "Gerenciar Tags", "Gestionar Etiquetas" },
	{ "Manage Project Tags", "Gerenciar Tags do Projeto", "Gestionar Etiquetas del Proyecto" },
	{ "Remove", "Remover", "Eliminar" },
	{ "Remove Project", "Remover Projeto", "Eliminar Proyecto" },
	{ "Remove Missing", "Remover Ausentes", "Eliminar Faltantes" },
	{ "Remove Missing Projects", "Remover Projetos Ausentes", "Eliminar Proyectos Faltantes" },
	{ "Remove All", "Remover Todos", "Eliminar Todos" },
	{ "Ready", "Pronto", "Listo" },
	{ "Missing", "Ausente", "Faltante" },
	{ "Missing on disk", "Ausente no disco", "Faltante en disco" },
	{ "Missing Project", "Projeto Ausente", "Proyecto Faltante" },
	{ "Unnamed Project", "Projeto Sem Nome", "Proyecto Sin Nombre" },
	{ "Multiple projects selected.", "Múltiplos projetos selecionados.", "Múltiples proyectos seleccionados." },
	{ "Incompatible", "Incompatível", "Incompatible" },
	{ "Incompatible version", "Versão incompatível", "Versión incompatible" },
	{ "No description set.", "Sem descrição definida.", "Sin descripción definida." },
	{ "Favorite Project", "Favoritar Projeto", "Marcar como Favorito" },
	{ "Last edited timestamp", "Data da última edição", "Fecha de última edición" },
	{ "Error: Project is missing on the filesystem.", "Erro: O projeto não foi encontrado no disco.", "Error: El proyecto no se encuentra en el disco." },
	{ "This project was last edited in a different PMDoT version: ", "Este projeto foi editado em outra versão do PMDoT: ", "Este proyecto fue editado en otra versión de PMDoT: " },
	{ "This project uses features unsupported by the current build:", "Este projeto usa recursos não suportados por esta compilação:", "Este proyecto usa funciones no soportadas por esta compilación:" },
	{ "New Window", "Nova Janela", "Nueva Ventana" },

	// Git Clone View
	{ "Clone & Import via Git", "Clonar & Importar via Git", "Clonar e Importar vía Git" },
	{ "Clone & Import", "Clonar & Importar", "Clonar e Importar" },
	{ "Clone a remote Git repository and automatically import its PMDoT project.", "Clone um repositório Git remoto e importe automaticamente o projeto PMDoT.", "Clona un repositorio Git remoto e importa automáticamente su proyecto PMDoT." },
	{ "Git Repository URL:", "URL do Repositório Git:", "URL del Repositorio Git:" },
	{ "Branch (optional):", "Branch (opcional):", "Rama (opcional):" },
	{ "Destination Folder:", "Pasta de Destino:", "Carpeta de Destino:" },
	{ "Enter a Git repository URL (.git) to clone and import automatically.", "Informe a URL de um repositório Git (.git) para clonar e importar automaticamente.", "Ingresa la URL de un repositorio Git (.git) para clonar e importar automáticamente." },
	{ "Error: Please enter a Git repository URL.", "Erro: Informe a URL do repositório Git.", "Error: Ingresa la URL del repositorio Git." },
	{ "Error: Please choose a destination folder.", "Erro: Escolha uma pasta de destino.", "Error: Elige una carpeta de destino." },
	{ "Failed to clone (code %d): %s", "Falha ao clonar (código %d): %s", "Error al clonar (código %d): %s" },

	// New Project View & Project Dialog
	{ "New PMDoT Project", "Novo Projeto PMDoT", "Nuevo Proyecto PMDoT" },
	{ "New Game Project", "Novo Projeto de Jogo", "Nuevo Proyecto de Juego" },
	{ "Create & Edit", "Criar & Editar", "Crear y Editar" },
	{ "Import Existing Project", "Importar Projeto Existente", "Importar Proyecto Existente" },
	{ "Import & Edit", "Importar & Editar", "Importar y Editar" },
	{ "Project Name:", "Nome do Projeto:", "Nombre del Proyecto:" },
	{ "Project Path:", "Caminho do Projeto:", "Ruta del Proyecto:" },
	{ "Create Folder", "Criar Pasta", "Crear Carpeta" },
	{ "Browse", "Procurar", "Examinar" },
	{ "Cancel", "Cancelar", "Cancelar" },
	{ "OK", "OK", "Aceptar" },
	{ "Close", "Fechar", "Cerrar" },
	{ "None", "Nenhum", "Ninguno" },
	{ "Project", "Projeto", "Proyecto" },
	{ "Select a Folder", "Selecionar uma Pasta", "Seleccionar una Carpeta" },
	{ "Select a Folder to Scan", "Selecionar Pasta para Escanear", "Seleccionar Carpeta para Escanear" },
	{ "Version Control:", "Controle de Versão:", "Control de Versiones:" },
	{ "Pixel Art Preset:", "Preset Pixel Art:", "Preset Pixel Art:" },
	{ "None (Standard 2D/3D)", "Nenhum (Padrão 2D/3D)", "Ninguno (Estándar 2D/3D)" },
	{ "Architecture:", "Arquitetura:", "Arquitectura:" },
	{ "Language:", "Linguagem:", "Lenguaje:" },
	{ "Renderer:", "Renderizador:", "Renderizador:" },
	{ "Initial Tags:", "Tags Iniciais:", "Etiquetas Iniciales:" },
	{ "e.g. 2d, rpg, action (comma-separated)", "ex: 2d, rpg, action (separadas por vírgula)", "ej: 2d, rpg, action (separadas por coma)" },
	{ "Default resolution 1152x648 (No Pixel Art preset)", "Resolução padrão 1152x648 (Sem preset Pixel Art)", "Resolución estándar 1152x648 (Sin preset Pixel Art)" },
	{ "Minimal (Quick Prototype)", "Minimal (Protótipo Rápido)", "Minimal (Prototipo Rápido)" },
	{ "PMDoT (No Initial Script)", "PMDoT (Sem Script Inicial)", "PMDoT (Sin Script Inicial)" },
	{ "Supports desktop platforms.", "Suporta plataformas desktop.", "Compatible con plataformas de escritorio." },
	{ "Advanced 3D graphics available.", "Gráficos 3D avançados disponíveis.", "Gráficos 3D avanzados disponibles." },
	{ "Uses RenderingDevice backend.", "Usa backend RenderingDevice.", "Usa el backend RenderingDevice." },
	{ "Fastest rendering of 2D & Pixel Art scenes.", "Renderização mais rápida para cenas 2D e Pixel Art.", "Renderizado más rápido para escenas 2D y Pixel Art." },
	{ "Uses OpenGL 3 backend.", "Usa backend OpenGL 3.", "Usa el backend OpenGL 3." },

	// Validation & Path Messages
	{ "It would be a good idea to name your project.", "Informe um nome para o seu projeto.", "Sería una buena idea darle un nombre a tu proyecto." },
	{ "Valid project found at path.", "Projeto válido encontrado no caminho.", "Proyecto válido encontrado en la ruta." },
	{ "Please choose a \"project.godot\" file or a directory containing one.", "Escolha um arquivo \"project.godot\" ou uma pasta contendo um.", "Elige un archivo \"project.godot\" o una carpeta que contenga uno." },
	{ "The path specified is invalid.", "O caminho especificado é inválido.", "La ruta especificada no es válida." },
	{ "The directory name specified contains invalid characters or trailing whitespace.", "O nome da pasta contém caracteres inválidos ou espaços no final.", "El nombre de la carpeta contiene caracteres no válidos o espacios al final." },
	{ "Creating a project at the engine's working directory or executable directory is not allowed, as it would prevent the project manager from starting.", "Não é permitido criar um projeto na pasta de trabalho ou na pasta do executável da engine.", "No está permitido crear un proyecto en el directorio del motor o del ejecutable." },
	{ "You cannot save a project at the selected path. Please create a subfolder or choose a new path.", "Não é possível salvar um projeto no caminho selecionado. Crie uma subpasta ou escolha outro caminho.", "No se puede guardar un proyecto en la ruta seleccionada. Crea una subcarpeta o elige otra ruta." },
	{ "The parent directory of the path specified doesn't exist.", "A pasta pai do caminho especificado não existe.", "La carpeta padre de la ruta especificada no existe." },
	{ "The path specified doesn't exist.", "O caminho especificado não existe.", "La ruta especificada no existe." },
	{ "Couldn't create project directory, check permissions.", "Não foi possível criar a pasta do projeto; verifique as permissões.", "No se pudo crear la carpeta del proyecto; verifica los permisos." },
	{ "Couldn't create project.godot in project path.", "Não foi possível criar project.godot no caminho do projeto.", "No se pudo crear project.godot en la ruta del proyecto." },
	{ "Couldn't load project at '%s' (error %d). It may be missing or corrupted.", "Não foi possível carregar o projeto em '%s' (erro %d). Ele pode estar ausente ou corrompido.", "No se pudo cargar el proyecto en '%s' (error %d). Puede faltar o estar dañado." },
	{ "Couldn't load project at '%s'. It may be missing or corrupted.", "Não foi possível carregar o projeto em '%s'. Ele pode estar ausente ou corrompido.", "No se pudo cargar el proyecto en '%s'. Puede faltar o estar dañado." },
	{ "Couldn't save project at '%s' (error %d).", "Não foi possível salvar o projeto em '%s' (erro %d).", "No se pudo guardar el proyecto en '%s' (error %d)." },

	// Tag Manager Dialog
	{ "Project Tags", "Tags do Projeto", "Etiquetas del Proyecto" },
	{ "Click tag to remove it from the project.", "Clique em uma tag para removê-la do projeto.", "Haz clic en una etiqueta para quitarla del proyecto." },
	{ "All Tags", "Todas as Tags", "Todas las Etiquetas" },
	{ "Click tag to add it to the project.", "Clique em uma tag para adicioná-la ao projeto.", "Haz clic en una etiqueta para añadirla al proyecto." },
	{ "New Tag", "Nova Tag", "Nueva Etiqueta" },
	{ "Create New Tag", "Criar Nova Tag", "Crear Nueva Etiqueta" },
	{ "Create Tag", "Criar Tag", "Crear Etiqueta" },
	{ "Save Tags", "Salvar Tags", "Guardar Etiquetas" },
	{ "Tags are capitalized automatically when displayed.", "As tags são capitalizadas automaticamente ao serem exibidas.", "Las etiquetas se capitalizan automáticamente al mostrarse." },
	{ "e.g. rpg, pixelart, coop", "ex: rpg, pixelart, coop", "ej: rpg, pixelart, coop" },
	{ "Tag name can't be empty.", "O nome da tag não pode estar vazio.", "El nombre de la etiqueta no puede estar vacío." },
	{ "Tag name can't contain spaces.", "O nome da tag não pode conter espaços.", "El nombre de la etiqueta no puede contener espacios." },
	{ "These characters are not allowed in tags: %s.", "Caracteres não permitidos em tags: %s.", "Caracteres no permitidos en etiquetas: %s." },
	{ "Tag name must be lowercase.", "O nome da tag deve conter apenas letras minúsculas.", "El nombre de la etiqueta debe estar en minúsculas." },

	// Confirmation & Error Dialogs
	{ "Error", "Erro", "Error" },
	{ "Remove %d projects from the list?", "Remover %d projetos da lista?", "¿Eliminar %d proyectos de la lista?" },
	{ "Remove this project from the list?", "Remover este projeto da lista?", "¿Eliminar este proyecto de la lista?" },
	{ "The project folder's contents won't be modified.", "Os arquivos da pasta do projeto no disco não serão modificados.", "El contenido de la carpeta del proyecto no será modificado." },
	{ "Remove all missing projects from the list?\nThe project folders' contents won't be modified.", "Remover todos os projetos ausentes da lista?\nOs arquivos das pastas no disco não serão modificados.", "¿Eliminar todos los proyectos faltantes de la lista?\nEl contenido de las carpetas no será modificado." },
	{ "Open Multiple Projects", "Abrir Múltiplos Projetos", "Abrir Múltiples Proyectos" },
	{ "Run Multiple Projects", "Executar Múltiplos Projetos", "Ejecutar Múltiples Proyectos" },
	{ "Are you sure to run %d projects at once?", "Tem certeza de que deseja executar %d projetos ao mesmo tempo?", "¿Seguro que deseas ejecutar %d proyectos a la vez?" },
	{ "You requested to open %d projects in parallel. Do you confirm?\nNote that usual checks for engine version compatibility will be bypassed.", "Você solicitou abrir %d projetos em paralelo. Deseja confirmar?\nAs verificações usuais de compatibilidade de versão serão ignoradas.", "Solicitaste abrir %d proyectos en paralelo. ¿Confirmas?\nLas comprobaciones habituales de compatibilidad de versión se omitirán." },
	{ "Can't run project: Project has no main scene defined.\nPlease edit the project and set the main scene in the Project Settings under the \"Application\" category.", "Não é possível executar o projeto: Nenhuma cena principal foi definida.\nEdite o projeto e defina a cena principal em Configurações do Projeto na categoria \"Application\".", "No se puede ejecutar el proyecto: No hay escena principal definida.\nEdita el proyecto y define la escena principal en Configuración del Proyecto > \"Aplicación\"." },
	{ "Can't run project: Assets need to be imported first.\nPlease edit the project to trigger the initial import.", "Não é possível executar o projeto: Os recursos precisam ser importados primeiro.\nAbra o projeto para disparar a importação inicial.", "No se puede ejecutar el proyecto: Primero deben importarse los recursos.\nEdita el proyecto para realizar la importación inicial." },
	{ "Can't open project at '%s'.\nProject file doesn't exist or is inaccessible.", "Não é possível abrir o projeto em '%s'.\nO arquivo do projeto não existe ou está inacessível.", "No se puede abrir el proyecto en '%s'.\nEl archivo del proyecto no existe o no es accesible." },
	{ "Can't open project at '%s'.\nFailed to start the editor.", "Não é possível abrir o projeto em '%s'.\nFalha ao iniciar o editor.", "No se puede abrir el proyecto en '%s'.\nError al iniciar el editor." },
	{ "Convert Project", "Converter Projeto", "Convertir Proyecto" },
	{ "Convert project.godot", "Converter project.godot", "Convertir project.godot" },
	{ "Unsupported Features", "Recursos Não Suportados", "Funciones No Soportadas" },
	{ "The selected project \"%s\" needs to be converted for this version.\n\nProject path: %s", "O projeto selecionado \"%s\" precisa ser convertido para esta versão.\n\nCaminho do projeto: %s", "El proyecto seleccionado \"%s\" debe convertirse para esta versión.\n\nRuta del proyecto: %s" },
	{ "Can't open project \"%s\" at the following path:\n\n%s\n\nThe project settings were created by a newer engine version.", "Não é possível abrir o projeto \"%s\" no caminho:\n\n%s\n\nAs configurações foram criadas por uma versão mais recente da engine.", "No se puede abrir el proyecto \"%s\" en la ruta:\n\n%s\n\nLa configuración fue creada por una versión más reciente del motor." },
	{ "Warning: This project uses features not supported by this build:\n\n%s\n\nOpen anyway?", "Aviso: Este projeto usa recursos não suportados por esta compilação:\n\n%s\n\nAbrir mesmo assim?", "Aviso: Este proyecto utiliza funciones no soportadas por esta compilación:\n\n%s\n\n¿Abrir de todos modos?" },

	// Templates View
	{ "PMDoT Pixel Art & Engine Templates", "Templates Pixel Art & Arquitetura PMDoT", "Plantillas Pixel Art y Arquitectura PMDoT" },
	{ "Start with a curated Pixel Art preset, folder architecture and language configuration.", "Comece com um preset Pixel Art, arquitetura de pastas e linguagem pré-configurados.", "Comienza con un preset Pixel Art, arquitectura de carpetas y lenguaje preconfigurados." },
	{ "Use Template", "Usar Template", "Usar Plantilla" },
	{ "Pixel Art Retro (320x180)", "Pixel Art Retrô (320x180)", "Pixel Art Retro (320x180)" },
	{ "Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.", "Ideal para jogos de plataforma 16-bit e ação. Escala inteira 4x com Nearest-Neighbor e pastas MVC.", "Ideal para plataformas 16-bit y juegos de acción. Escala entera 4x con Nearest-Neighbor y carpetas MVC." },
	{ "Pixel HD Action (480x270)", "Ação Pixel HD (480x270)", "Acción Pixel HD (480x270)" },
	{ "Crisp modern pixel art with extra vertical room. Organized by independent game features.", "Pixel art moderno nítido com espaço vertical extra. Organizado por features independentes.", "Pixel art moderno nítido con mayor espacio vertical. Organizado por features independientes." },
	{ "Top-Down RPG (256x144)", "RPG Top-Down (256x144)", "RPG Top-Down (256x144)" },
	{ "Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.", "Densidade clássica portátil com estrutura Entity-Component-System para RPGs e roguelikes.", "Densidad clásica portátil con estructura Entity-Component-System para RPGs y roguelikes." },
	{ "Ultra Retro Jam (128x72)", "Jam Ultra Retrô (128x72)", "Jam Ultra Retro (128x72)" },
	{ "Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.", "Canvas minimalista 8-bit para protótipos rápidos e game jams. Sem código desnecessário.", "Lienzo minimalista de 8-bit para prototipos rápidos y game jams. Cero boilerplate." },
	{ "Modern Pixel Art (640x360)", "Pixel Art Moderno (640x360)", "Pixel Art Moderno (640x360)" },
	{ "High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.", "Pixel art de alto detalhe alinhado a 1080p (3x) com arquitetura em camadas e suporte a C# + C++.", "Pixel art de alto detalle alineado a 1080p (3x) con arquitectura en capas y soporte C# + C++." },
	{ "3D Desktop Core (Forward+)", "Base 3D Desktop (Forward+)", "Núcleo 3D Escritorio (Forward+)" },
	{ "Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.", "Projeto inicial 3D para desktop com renderizador Forward+, scripts C# e estrutura MVC limpa.", "Base 3D de escritorio con renderizador Forward+, scripts C# y estructura MVC limpia." },
};

} // namespace

const Vector<PMTranslations::LocaleInfo> &PMTranslations::get_supported_locales() {
	static const Vector<LocaleInfo> locales = {
		{ "pt_BR", "🌐 PT-BR" },
		{ "en", "🌐 English (US)" },
		{ "es", "🌐 Español" },
	};
	return locales;
}

String PMTranslations::normalize_locale(const String &p_locale) {
	if (p_locale.begins_with("en")) {
		return "en";
	}
	if (p_locale.begins_with("es")) {
		return "es";
	}
	return "pt_BR";
}

int PMTranslations::get_locale_index(const String &p_locale) {
	String normalized = normalize_locale(p_locale);
	const Vector<LocaleInfo> &locales = get_supported_locales();
	for (int i = 0; i < locales.size(); i++) {
		if (normalized == locales[i].code) {
			return i;
		}
	}
	return 0;
}

String PMTranslations::get_locale_code(int p_index) {
	const Vector<LocaleInfo> &locales = get_supported_locales();
	if (p_index >= 0 && p_index < locales.size()) {
		return locales[p_index].code;
	}
	return locales[0].code;
}

void PMTranslations::apply_locale(const String &p_locale) {
	TranslationServer *ts = TranslationServer::get_singleton();
	if (!ts) {
		return;
	}

	const String locale = normalize_locale(p_locale);
	Ref<Translation> tr;
	tr.instantiate();
	tr->set_locale(locale);

	if (locale == "en") {
		tr->add_message(String::utf8("2D Pixel Art"), String::utf8("Pixel Art"));
	} else {
		const bool use_es = (locale == "es");
		for (const TranslationRow &row : PM_TRANSLATION_TABLE) {
			tr->add_message(String::utf8(row.key), String::utf8(use_es ? row.es : row.pt_br));
		}
	}

	ts->set_tool_translation(tr);
	ts->set_locale(locale);
}
