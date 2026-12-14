# Especificação Geral de Design, UX e DevEX — PMDoT Engine UI

**Versão:** 2.0  
**Base Técnica:** Fork customizado da Godot Engine 4.3-stable (C++), focado em Desktop, Pixel Art, C#/.NET e C++  
**Objetivo:** Eliminar fadiga visual, simplificar e unificar a interface ("Zero Ruído"), maximizar legibilidade em telas 1080p/1440p/HiDPI, acelerar busca e navegação com atalhos descobríveis e reduzir o *context switching* com IDEs externas (VS Code / Aseprite).

---

## 1. Arquitetura Sistêmica (O Conjunto)

Toda a interface do PMDoT obedece a **5 princípios globais**:

1. **Princípio "Zero Ruído" (Manter Apenas o Útil):**
   - Remover ou ocultar da UI qualquer resquício de **GDScript**, **Mobile (Android/iOS)**, **Web/HTML5** e opções de export/renderer não suportadas.
   - Aplicar *progressive disclosure*: ações avançadas ou raramente usadas saem das toolbars principais e vão para menus contextuais (`...`) ou para a **Command Palette**.
   - Máximo de 1 linha de toolbar por painel. Ações críticas exibem label ou badge de atalho no tooltip.
2. **Profundidade por Camadas:** Separação nítida entre área de trabalho pura (`bg_void`), docks periféricos (`bg_panel`) e cards/modais (`bg_card`).
3. **Legibilidade Prioritária:** Substituição do padrão condensado `11–12px` por tipografia confortável (`13px` UI / `12.5px` mono), com `v_separation` ampliado (`+3px` a `+4px` em árvores e listas) e padding mínimo de `8px` em cards.
4. **Atalhos Descobríveis (Padrão VS Code):** Todo campo de busca e ação principal exibe seu atalho inline (ex.: `[Ctrl+P]`, `[Ctrl+Shift+P]`, `[Ctrl+F]`, `[F5]`).
5. **Fim do Context Switching Cego:** Feedback visual imediato (`[HOT-RELOAD]`, status de build C#, integração VS Code/Aseprite) sem exigir troca manual de janela para validar alterações.

---

## 2. Sistema de Design: Cores e Tipografia

### 2.1. Paleta de Cores (Dark Mode de Alto Contraste)

| Token | Hex | Aplicação na Interface |
| :--- | :--- | :--- |
| `bg_void` (Fundo Base) | `#0A090E` | Fundo da Viewport 2D/3D, canvas Aseprite, fundo de inputs, áreas de código e terminal. |
| `bg_panel` (Painéis) | `#13111C` | Docks laterais (Scene, FileSystem, Inspector), barra superior e painel inferior. |
| `bg_card` (Cards/Modais) | `#1B1826` | Cards de projetos, grupos de propriedades no Inspector, abas ativas, modais e popups. |
| `border_subtle` (Bordas) | `#2A253A` | Divisórias de `1px` entre docks, contornos de inputs, cards e separadores. |
| `accent_purple` (Primária) | `#A855F7` | Seleção ativa, aba em foco, switches ligados, borda da câmera/viewport, barra lateral de seleção. |
| `accent_yellow` (Ação/Foco) | `#FACC15` | Botões primários de criação (`+ Novo`), presets ativos, destaques de régua/pixel snap, `[WARNING]`. |
| `semantic_green` (Execução) | `#10B981` | Botão Play / Executar, status `[HOT-RELOAD]`, badges C# e Build OK. |
| `semantic_red` (Alerta/Erro) | `#EF4444` | Logs `[ERROR]`, botões destrutivos (Remover), indicadores de falha de build. |
| `semantic_info` (Info) | `#38BDF8` | Logs `[INFO]` e eventos informativos do sistema. |
| `text_primary` (Texto Base) | `#FFFFFF` | Títulos, nomes de nós, valores numéricos e labels principais. |
| `text_secondary` (Metadados) | `#94A3B8` | Caminhos `res://`, timestamps, dicas de atalho e labels secundários. |

### 2.2. Tipografia

- **Interface Geral (`Inter` — Semi-Bold / Medium / Regular):**
  - `14px–16px Semi-Bold`: Títulos de projetos, modais e cabeçalhos de seção.
  - `13px Medium`: Labels de painéis, abas, botões e nomes de propriedades (para leitura confortável em telas 1080p/1440p e HiDPI).
- **Código, Logs e Valores Numéricos (`JetBrains Mono` — Regular / Bold):**
  - `12px–13px`: Saída do console/terminal, caminhos `res://`, coordenadas (`X, Y, Z`), valores de sliders, badges de status e dicas de atalho (`[Ctrl+P]`).

---

## 3. Especificação Detalhada por Seção e Interface

### 3.1. Gerenciador de Projetos (Project Manager)
- **Simplificação:** Remover banners genéricos da Godot e abas redundantes; manter apenas **Projetos**, **Templates & Presets** e **Configurações**.
- **Cabeçalho e Filtros Rápidos:**
  - Logo **PMDoT** à esquerda.
  - Botão `+ Novo Projeto [Ctrl+N]` destacado em `#FACC15` com texto escuro.
  - Campo de busca `Filtrar projetos... [Ctrl+F]` e pílulas de filtro rápido: `Todos` | `2D Pixel Art` | `3D` | `C#` | `C++` | `Favoritos`.
- **Lista em Cards (`#1B1826`, borda `1px #2A253A`, ativo `#A855F7`):**
  - Metadados em `JetBrains Mono 12px`: tipo (`2D`/`3D`), preset (`px320`), linguagem (`C#`), branch (`Git: main`), versão (`PMDoT 1.0`) e status (`● Pronto` em `#10B981`).
  - **Ações Inline no Hover:** Botões diretos `Editar` e `Play` dentro de cada card.
- **Painel Lateral Direito:** Preview ampliado + botões hierárquicos: `EDITAR PROJETO` (`#A855F7`), `EXECUTAR` (`#10B981`) e ações secundárias (`Abrir no VS Code`, `Renomear`, `Remover` em `#EF4444`).
- **Modal "Novo Projeto":** Seleção visual dos presets Pixel Art (`px128` a `px640` com preview de escala), padrão de arquitetura (`mvc`, `feature`, `ecs`, etc.) e escolha apenas entre **Forward+** e **Compatibility**.
- **Rodapé:** Status de integração (`PMDoT Engine • .NET OK • VS Code OK`).
- **Atalhos:** `Ctrl+N` Novo | `Ctrl+F` Filtrar | `Enter` Editar | `F5` Executar | `Del` Remover.

### 3.2. Barra Superior Global (Top Bar) & Presets de Layout
- **Esquerda (Menu Compacto):** Ícone PMDoT + menus essenciais (`Projeto`, `Cena`, `Build`, `Ferramentas`, `Ajuda`).
- **Centro-Esquerda (Abas de Contexto):** `2D` | `3D` | `Aseprite` | `ReactUI` | `VS Code` | `AssetLib` com indicador ativo `#A855F7` (`2px`).
- **Centro (Command Palette Visível):** Barra clicável `Buscar nós, arquivos, comandos... [Ctrl+Shift+P]` em `#0A090E`.
- **Centro-Direita (Presets de Layout com 1 Clique):**
  - Pílulas rápidas: `Pixel Art` | `Programação` | `UI / Design` | `Foco Total [Shift+F11]` + botão `+ Salvar Layout`.
  - Carregam layouts `.cfg` pré-configurados do `EditorNode`, redimensionando docks automaticamente.
- **Direita (Execução & Build):** Status discreto de build C# (`✓ C# Ready`) + `Play [F5]` (`#10B981`), `Play Cena [F6]`, `Pause [F7]`, `Stop [F8]`.
- **Atalhos:** `Ctrl+1..5` Contextos | `Ctrl+Shift+P` Command Palette | `Alt+1..4` Presets de Layout | `Shift+F11` Foco Total.

### 3.3. Busca Global Unificada & Command Palette (`Ctrl+Shift+P` / `Ctrl+P`)
- **Modal Centralizado (`#1B1826`, largura ~640px, borda `#A855F7`):**
  - **Fuzzy Search real** tolerante a erros de digitação e iniciais.
  - **Modos por Prefixo:**
    - Sem prefixo (`Ctrl+P`): Arquivos (`res://`), cenas e sprites (com **thumbnail preview** em Nearest-Neighbor para Pixel Art).
    - `>` (`Ctrl+Shift+P`): Comandos do editor e troca de presets.
    - `@`: Nós/símbolos da cena aberta.
    - `?`: Busca direta na **Documentação Embutida**.
  - **Ordenação e Contexto:** Itens recentes no topo, caminho em `#94A3B8` (`JetBrains Mono`) e exibição do atalho correspondente à direita.

### 3.4. Viewport Central (2D Pixel Art & 3D)
- **Contraste Máximo:** Fundo `#0A090E` com grid sutil que não compete com sprites escuros; contorno de câmera em `#A855F7` (`1.5px`).
- **Toolbar Enxuta (`32px` de altura):** Agrupada em blocos lógicos `[Seleção Q | Mover W | Rotacionar E | Escala R]` • `[Régua | Grid Snap G | Pixel Snap]` • `[Zoom 100% | Enquadrar F]` • `[◫ Split]`.
- **Pílulas de Estado Flutuantes (Canto Superior Esquerdo):** `Base: 320×180 (4x)` | `Pixel Snap: ON` (`#FACC15`) | `Câmera Ativa` (`#A855F7`).
- **Atalhos:** `Q/W/E/R` Ferramentas | `G` Snap | `F` Focar | `Ctrl+0` Zoom 100% | `Espaço + Arrastar` Pan | `Ctrl+Shift+Space` Maximizar.

### 3.5. Scene Tree Dock & Modal "Create New Node"
- **Simplificação:** Remover cascata de ícones inativos à direita de cada nó; manter apenas ícone do tipo + nome + indicadores ativos (ex.: olho fechado quando oculto, badge `C#` quando há script).
- **Legibilidade:** `v_separation` ampliado (`+4px`), linhas guia `#2A253A` e seleção com barra lateral `3px` `#A855F7` + fundo roxo translúcido.
- **Topo:** `CENA`, botão `+ [Ctrl+A]` e filtro fixo `Filtrar nós... [Ctrl+F]`.
- **Modal "Create New Node" (`Ctrl+A`):** Fuzzy search + seção **"Favoritos / Mais Usados"** no topo + descrição curta legível (`Inter 13px`) sem painel oculto.
- **Atalhos:** `Ctrl+A` Novo Nó | `F2` Renomear | `Ctrl+D` Duplicar | `H` Visibilidade | `Ctrl+F` Filtrar.

### 3.6. FileSystem Dock (Arquivos)
- **Simplificação:** Árvore unificada limpa como padrão (estilo VS Code Explorer), evitando divisão dupla que consome metade do painel.
- **Topo Fixo:** `Filtrar arquivos... [Ctrl+Shift+F]` + pílulas de filtro: `Tudo` | `Cenas` | `C#` | `Sprites` | `Pastas`.
- **Legibilidade:** Ícones coloridos por extensão (`.tscn` roxo, `.cs` `#10B981`, `.png`/`.aseprite` `#FACC15`, `.md` azul/cinza).
- **Preview Pixel Art:** Hover em sprites exibe tooltip com preview em **Nearest-Neighbor** (sem blur) e dimensões.

### 3.7. Inspector Dock (Inspetor de Propriedades)
- **Busca Sticky (Fixa no Topo):** `Filtrar propriedades... [Ctrl+I]` permanece fixa durante a rolagem, com toggle `[★ Modificadas]` para exibir apenas alterações da instância.
- **Agrupamento em Cards:** Categorias (`Transform`, `Texture`, `Physics`, `Visibility`) encapsuladas em blocos `#1B1826` com `corner_radius = 6px`, borda `1px #2A253A` e gap de `8px`. Seções base herdadas colapsadas por padrão.
- **Legibilidade:** Labels à esquerda (`Inter 13px`) e valores à direita (`JetBrains Mono 12.5px`) alinhados; vetores `X`/`Y` com badges de cor; switches modernos em `#A855F7`; marcador vertical `#A855F7` + botão `↺` visível no hover para propriedades modificadas.
- **Atalhos:** `Ctrl+I` Focar busca | `Tab` Próximo campo | `Ctrl+Clique` no slider para valor exato.

### 3.8. Painel Inferior (Output, Debugger, Console VS Code, Animação, Áudio, Shader)
- **Abas Limpas:** `Output` | `Debugger` | `VS Code / Build` | `Animação` | `Áudio` | `Shader`, com badge numérico vermelho em `Output`/`Debugger` quando houver erros.
- **Logs Semânticos Estruturados (`JetBrains Mono 12.5px`, line-height `1.5`):**
  - `[INFO]` (`#38BDF8`) — Inicialização e eventos do sistema.
  - `[HOT-RELOAD]` (`#10B981`) — Sincronização automática de arquivos modificados no VS Code/Aseprite sem focar a janela da engine.
  - `[WARNING]` (`#FACC15`) — Avisos de configuração ou assets.
  - `[ERROR]` (`#EF4444` com destaque sutil na linha) — Falhas de compilação ou runtime clicáveis para abrir diretamente no VS Code.
- **Filtros Rápidos:** Pílulas `[Todos] [Erros] [Avisos] [Hot-Reload]` + `Filtrar log... [Ctrl+F]` + ações fixas `Limpar [Ctrl+L]`, `Copiar`, `Auto-scroll`.
- **Atalhos:** ``Ctrl+` `` Abrir/Fechar painel | `Ctrl+L` Limpar Output | `F9` Breakpoint | `F10/F11` Step Over/Into.

### 3.9. Módulos Nativos PMDoT (`pmdot_aseprite`, `pmdot_vscode`, `pmdot_reactui`)
- **Regra de Coesão:** Proibido hardcode de cores nos módulos; todos devem ler `get_theme_color()`, `get_theme_stylebox()` e `get_theme_font()` do `EditorTheme`.
- **`pmdot_aseprite`:** Canvas `#0A090E` com checker pattern sutil, barra lateral de ferramentas (`Lápis B`, `Borracha E`, `Balde G`, `Conta-gotas I`) `32×32px` com estado ativo `#A855F7`, paleta em grid limpo e botão destacado `Exportar para res://assets/sprites/ [Ctrl+E]`.
- **`pmdot_vscode`:** Status de conexão no rodapé/top bar, abertura de `.cs`/`.cpp` na linha exata de erros e emissão de logs `[HOT-RELOAD]`.
- **`pmdot_reactui`:** Preview em `#0A090E` e inspetor seguindo o padrão de cards `#1B1826`.

### 3.10. Popups, Modais, Configurações & Documentação (`Search Help`)
- **Modais Padronizados (`AcceptDialog`, `PopupPanel`, `EditorSettings`, `ProjectSettings`):** Fundo `#1B1826`, borda `1px #2A253A`, `corner_radius = 6px`, título `Inter 15px Semi-Bold`, ações alinhadas à direita.
- **Settings Enxutas:** Ocultar seções Mobile/Web/GDScript e destacar **"PMDoT Presets & DevEX"** no topo.
- **Search Help (`F1`):** Coluna de leitura confortável (`Inter 14px`, largura máxima `72ch`) e blocos de código C#/C++ em `JetBrains Mono` sobre `#0A090E` com botão `Copiar`.

---

## 4. Checklist de Purga Visual (O que Sai vs. O que Fica)

| Área | Mantido / Otimizado | Removido / Ocultado |
| :--- | :--- | :--- |
| **Plataformas / Linguagens** | Desktop (Win/Linux/Mac), C#, C++, Markdown | GDScript, Android, iOS, Web/HTML5, Renderer Mobile |
| **Top Bar** | Abas limpas, Command Palette visível, Presets 1-clique | Menus redundantes e botões sem hierarquia |
| **Inspector** | Busca sticky, filtro "Modificadas", cards por categoria | Propriedades base expandidas por padrão, reset escondido |
| **Scene Tree** | Ícone + Nome + apenas status ativos | Cascata de ícones inativos à direita de cada nó |
| **Output / Console** | Tags coloridas `[INFO]`, `[HOT-RELOAD]`, `[ERROR]` | Texto corrido monocromático sem filtro rápido |

---

## 5. Guia de Implementação C++ (`source-godot`)

- **`source-godot/editor/themes/editor_theme_manager.cpp` e `editor_theme.cpp`:**
  - Mapear os tokens `#0A090E`, `#13111C`, `#1B1826` e `#A855F7` nas constantes `base_color`, `dark_color_1`, `dark_color_2` e `accent_color`.
  - Padronizar `StyleBoxFlat` para `PopupPanel`, `AcceptDialog`, `TabContainer` e grupos do Inspector com `corner_radius = 6` e `border_width = 1` (`#2A253A`).
  - Aumentar `v_separation` em `Tree` e `ItemList` (`+3px` a `+4px`).
- **`source-godot/editor/themes/editor_fonts.cpp`:**
  - Embutir os arquivos `.ttf` de `Inter` e `JetBrains Mono` no sistema de fontes padrão do editor com escala ajustada (`13px` UI / `12.5px` mono).
- **`source-godot/editor/editor_node.cpp`:**
  - Adicionar a barra de busca central invocando `EditorCommandPalette::get_singleton()->popup_centered()`.
  - Adicionar os botões de **Presets de Layout** na `menu_hb` carregando layouts `.cfg` embutidos.
- **`source-godot/editor/project_manager/`:**
  - Aplicar o estilo de card (`StyleBoxFlat`) nos itens da lista de projetos, adicionar botões inline `Editar` / `Play` e pílulas de filtro por tag/linguagem.
- **`source-godot/modules/pmdot_aseprite/`, `pmdot_vscode/`, `pmdot_reactui/`:**
  - Substituir estilos hardcoded por consultas ao `EditorTheme` (`get_theme_color`, `get_theme_stylebox`, `get_theme_font`).
