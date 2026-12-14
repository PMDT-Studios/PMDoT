(function () {
  const IDE = (window.PMDoTIDE = window.PMDoTIDE || {});
  let gitDecorations = [];
  let diffEditor = null;
  const gitState = {
    branch: "main",
    changes: [],
    commits: [],
    commitsLoaded: false
  };

  function renderGutter(hunks) {
    const editor = IDE.editor;
    if (!editor || typeof monaco === "undefined") return;
    const decos = (hunks || []).map((h) => {
      let cls = "pmdot-git-modified";
      if (h.type === 0) cls = "pmdot-git-added";
      else if (h.type === 2) cls = "pmdot-git-deleted";
      return {
        range: new monaco.Range(h.startLine, 1, h.endLine, 1),
        options: { isWholeLine: true, linesDecorationsClassName: cls }
      };
    });
    gitDecorations = editor.deltaDecorations(gitDecorations, decos);
  }

  function openSideBySideDiff(params) {
    if (typeof monaco === "undefined") return;
    const monacoRoot = document.getElementById("monaco-root");
    const diffWrapper = document.getElementById("diff-wrapper");
    const diffRoot = document.getElementById("diff-root");
    const diffTitle = document.getElementById("diff-title");
    if (!diffRoot || !diffWrapper) return;

    if (monacoRoot) monacoRoot.style.display = "none";
    diffWrapper.style.display = "flex";
    if (diffTitle) diffTitle.textContent = "Diff: " + (params.path || "");

    if (!diffEditor) {
      diffEditor = monaco.editor.createDiffEditor(diffRoot, {
        theme: "pmdot-dark",
        automaticLayout: true,
        renderSideBySide: true
      });
      const closeBtn = document.getElementById("btn-close-diff");
      if (closeBtn && IDE.closeDiffView) {
        closeBtn.addEventListener("click", IDE.closeDiffView);
      }
    }
    const prevModel = diffEditor.getModel();
    const origModel = monaco.editor.createModel(params.original || "", params.language || "plaintext");
    const modModel = monaco.editor.createModel(params.modified || "", params.language || "plaintext");
    diffEditor.setModel({ original: origModel, modified: modModel });
    if (prevModel) {
      if (prevModel.original && !prevModel.original.isDisposed()) prevModel.original.dispose();
      if (prevModel.modified && !prevModel.modified.isDisposed()) prevModel.modified.dispose();
    }
    diffEditor.layout();
  }

  function updateBadges() {
    const badge = document.getElementById("badge-scm");
    if (badge) {
      badge.textContent = String(gitState.changes.length);
      badge.style.display = gitState.changes.length > 0 ? "flex" : "none";
    }
    const branchEl = document.getElementById("status-branch");
    if (branchEl) branchEl.textContent = gitState.branch || "main";
  }

  function escapeHtml(str) {
    return String(str || "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  function renderRefPills(refsStr) {
    if (!refsStr || !refsStr.trim()) return "";
    return refsStr
      .split(",")
      .map((raw) => {
        const ref = raw.trim();
        if (!ref) return "";
        let bg = "rgba(139, 92, 246, 0.18)";
        let fg = "var(--pm-purple-light, #C4B5FD)";
        let border = "var(--pm-purple, #8B5CF6)";
        if (ref.startsWith("HEAD")) {
          bg = "rgba(16, 185, 129, 0.18)";
          fg = "var(--pm-green, #10B981)";
          border = "var(--pm-green, #10B981)";
        } else if (ref.startsWith("tag:")) {
          bg = "rgba(245, 158, 11, 0.18)";
          fg = "var(--pm-amber, #F59E0B)";
          border = "var(--pm-amber, #F59E0B)";
        } else if (ref.includes("/")) {
          bg = "rgba(56, 189, 248, 0.15)";
          fg = "var(--pm-info, #38BDF8)";
          border = "var(--pm-info, #38BDF8)";
        }
        return `<span class="ref-pill" style="display:inline-flex;align-items:center;padding:1px 6px;border-radius:10px;font-size:10px;font-weight:600;background:${bg};color:${fg};border:1px solid ${border};line-height:1.4;flex-shrink:0;">${escapeHtml(ref)}</span>`;
      })
      .join("");
  }

  function renderSCMSidebar(container) {
    container.innerHTML = `
      <div style="padding:8px;border-bottom:1px solid var(--pm-border, #1F2330);">
        <div style="display:flex;gap:4px;margin-bottom:6px;align-items:center;">
          <select id="scm-cc-type" class="sidebar-input" style="margin:0;width:auto;flex:0 0 auto;padding:4px 6px;background:var(--pm-bg-card);border:1px solid var(--pm-purple);color:var(--pm-text-primary, #F9FAFB);font-size:11px;">
            <option value="feat">feat</option>
            <option value="fix">fix</option>
            <option value="perf">perf</option>
            <option value="refactor">refactor</option>
            <option value="style">style</option>
            <option value="test">test</option>
            <option value="docs">docs</option>
            <option value="build">build</option>
            <option value="chore">chore</option>
          </select>
          <input id="scm-cc-scope" class="sidebar-input" style="margin:0;flex:1;min-width:0;padding:4px 7px;background:var(--pm-bg-card);font-size:11px;" placeholder="scope" />
        </div>
        <input id="scm-msg" class="sidebar-input" style="margin:0 0 6px 0;width:100%;background:var(--pm-bg-card);" placeholder="Commit message..." />
        <div style="display:flex;gap:6px;">
          <button id="scm-commit" class="icon-btn" style="flex:1;justify-content:center;background:var(--pm-green);color:#07080B;font-weight:600;">Commit</button>
          <button id="scm-graph" class="icon-btn secondary">Graph</button>
          <button id="scm-refresh" class="icon-btn secondary">Sync</button>
        </div>
      </div>
      <div class="section-title">Changes (${gitState.changes.length})</div>
      <div id="scm-list"></div>
    `;

    const submitCommit = () => {
      const msgEl = container.querySelector("#scm-msg");
      const typeEl = container.querySelector("#scm-cc-type");
      const scopeEl = container.querySelector("#scm-cc-scope");
      const rawMsg = (msgEl.value || "").trim();
      if (!rawMsg) return;

      const ccRegex = /^(feat|fix|perf|refactor|style|test|docs|build|chore)(\([^)]+\))?!?:\s/;
      let finalMsg = rawMsg;
      if (!ccRegex.test(rawMsg)) {
        const ccType = typeEl ? typeEl.value.trim() : "";
        const ccScope = scopeEl ? scopeEl.value.trim() : "";
        if (ccType) {
          finalMsg = ccScope ? `${ccType}(${ccScope}): ${rawMsg}` : `${ccType}: ${rawMsg}`;
        }
      }

      IDE.postToGodot("git_commit_req", { message: finalMsg });
      msgEl.value = "";
      if (scopeEl) scopeEl.value = "";
    };

    container.querySelector("#scm-commit").addEventListener("click", submitCommit);
    container.querySelector("#scm-msg").addEventListener("keydown", (e) => {
      if (e.key === "Enter") {
        e.preventDefault();
        submitCommit();
      }
    });
    container.querySelector("#scm-graph").addEventListener("click", () => {
      IDE.postToGodot("git_graph_req", {});
      IDE.openBottomTab("git-graph");
    });
    container.querySelector("#scm-refresh").addEventListener("click", () => {
      IDE.postToGodot("git_status_req", {});
    });

    const list = container.querySelector("#scm-list");
    if (!gitState.changes.length) {
      list.innerHTML = `<div class="tree-item" style="color:var(--pm-text-muted, #788296);">Working tree clean</div>`;
      return;
    }

    gitState.changes.forEach((c) => {
      const isStaged = c.index !== " " && c.index !== "?";
      const statusChar = c.worktree !== " " ? c.worktree : c.index;
      const color = statusChar === "?" || statusChar === "A" ? "var(--pm-green, #10B981)" : statusChar === "D" ? "var(--pm-red, #EF4444)" : "var(--pm-amber, #F59E0B)";
      const row = document.createElement("div");
      row.className = "tree-item";
      row.style.justifyContent = "space-between";
      row.innerHTML = `
        <span class="scm-file" style="overflow:hidden;text-overflow:ellipsis;">${escapeHtml(c.path)}</span>
        <span style="display:flex;align-items:center;gap:6px;">
          <button class="icon-btn secondary scm-act" style="padding:1px 5px;">${isStaged ? "-" : "+"}</button>
          <span style="color:${color};font-weight:700;">${escapeHtml(statusChar)}</span>
        </span>
      `;
      row.querySelector(".scm-file").addEventListener("click", () => {
        IDE.postToGodot("git_diff_req", { path: c.path });
      });
      row.querySelector(".scm-act").addEventListener("click", (e) => {
        e.stopPropagation();
        IDE.postToGodot(isStaged ? "git_unstage_req" : "git_stage_req", { path: c.path });
      });
      list.appendChild(row);
    });
  }

  function drawLaneEdge(x1, y1, x2, y2, color) {
    if (x1 === x2) {
      return `<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="${color}" stroke-width="2" />`;
    }
    const midY = (y1 + y2) / 2;
    return `<path d="M ${x1} ${y1} C ${x1} ${midY}, ${x2} ${midY}, ${x2} ${y2}" fill="none" stroke="${color}" stroke-width="2" />`;
  }

  function renderGitGraphTab(el) {
    if (!gitState.commitsLoaded) {
      IDE.postToGodot("git_graph_req", {});
      el.innerHTML = `<div style="color:var(--pm-text-muted, #788296);">Loading Git Graph...</div>`;
      return;
    }
    if (!gitState.commits.length) {
      el.innerHTML = `<div style="color:var(--pm-text-muted, #788296);">No git commits found.</div>`;
      return;
    }

    const rowH = 26;
    const laneW = 16;
    const padX = 14;
    const xOf = (lane) => padX + lane * laneW;
    const svgH = gitState.commits.length * rowH + 10;
    const palette = ["#8B5CF6", "#10B981", "#38BDF8", "#F59E0B", "#EC4899", "#A78BFA"];

    const activeLanes = [];
    let maxLane = 0;
    let svgPaths = "";
    let svgCircles = "";
    let rowsHtml = "";

    gitState.commits.forEach((c, idx) => {
      const y = idx * rowH + rowH / 2;
      const prevY = y - rowH;

      let commitLane = activeLanes.findIndex((s) => s && s.hash === c.hash);
      if (commitLane === -1) {
        const freeIdx = activeLanes.indexOf(null);
        commitLane = freeIdx !== -1 ? freeIdx : activeLanes.length;
      }
      maxLane = Math.max(maxLane, commitLane);

      for (let l = 0; l < activeLanes.length; l++) {
        const slot = activeLanes[l];
        if (!slot) continue;
        maxLane = Math.max(maxLane, l);
        const srcX = xOf(slot.fromLane);
        const laneColor = palette[l % palette.length];
        if (slot.hash === c.hash) {
          svgPaths += drawLaneEdge(srcX, prevY, xOf(commitLane), y, laneColor);
          activeLanes[l] = null;
        } else {
          svgPaths += drawLaneEdge(srcX, prevY, xOf(l), y, laneColor);
          activeLanes[l] = { hash: slot.hash, fromLane: l };
        }
      }

      const parents = (c.parents || "").trim() ? c.parents.trim().split(/\s+/) : [];
      if (parents.length > 0) {
        activeLanes[commitLane] = { hash: parents[0], fromLane: commitLane };
        for (let k = 1; k < parents.length; k++) {
          const pHash = parents[k];
          const existingLane = activeLanes.findIndex((s) => s && s.hash === pHash);
          if (existingLane >= 0) {
            if (idx < gitState.commits.length - 1) {
              svgPaths += drawLaneEdge(xOf(commitLane), y, xOf(existingLane), y + rowH, palette[existingLane % palette.length]);
            }
          } else {
            const freeIdx = activeLanes.indexOf(null);
            const pLane = freeIdx !== -1 ? freeIdx : activeLanes.length;
            activeLanes[pLane] = { hash: pHash, fromLane: commitLane };
            maxLane = Math.max(maxLane, pLane);
          }
        }
      }

      while (activeLanes.length > 0 && activeLanes[activeLanes.length - 1] === null) {
        activeLanes.pop();
      }

      const cx = xOf(commitLane);
      const commitColor = palette[commitLane % palette.length];
      const isHead = (c.refs || "").includes("HEAD");
      if (isHead) {
        svgCircles += `<circle cx="${cx}" cy="${y}" r="7" fill="none" stroke="${commitColor}" stroke-width="1.5" opacity="0.55" />`;
      }
      svgCircles += `<circle cx="${cx}" cy="${y}" r="4.5" fill="${commitColor}" stroke="var(--pm-bg-base, #07080B)" stroke-width="1.5" />`;

      const refPills = renderRefPills(c.refs);
      rowsHtml += `
        <div style="height:${rowH}px;display:flex;align-items:center;gap:8px;font-size:12px;white-space:nowrap;">
          <span style="color:var(--pm-info, #38BDF8);font-family:monospace;flex-shrink:0;">${escapeHtml(c.hash)}</span>
          ${refPills}
          <span style="color:var(--pm-text-primary, #F9FAFB);flex:1;overflow:hidden;text-overflow:ellipsis;">${escapeHtml(c.message)}</span>
          <span style="color:var(--pm-text-muted, #788296);flex-shrink:0;">${escapeHtml(c.author)}</span>
          <span style="color:var(--pm-green, #10B981);flex-shrink:0;">${escapeHtml(c.date)}</span>
        </div>
      `;
    });

    const svgW = Math.max(48, padX * 2 + maxLane * laneW + 8);
    el.innerHTML = `
      <div style="display:flex;gap:8px;align-items:flex-start;">
        <svg width="${svgW}" height="${svgH}" style="flex-shrink:0;">${svgPaths}${svgCircles}</svg>
        <div style="flex:1;min-width:0;">${rowsHtml}</div>
      </div>
    `;
  }

  function boot() {
    if (IDE.registerSidebarView) {
      IDE.registerSidebarView("scm", "SOURCE CONTROL", renderSCMSidebar);
    }
    if (IDE.registerBottomTab) {
      IDE.registerBottomTab("git-graph", "Git Graph", renderGitGraphTab);
    }
    if (IDE.registerCommand) {
      IDE.registerCommand("git.status", "Git: Show Source Control", () => IDE.switchSidebarView("scm"));
      IDE.registerCommand("git.graph", "Git: Open Commit Graph", () => {
        IDE.postToGodot("git_graph_req", {});
        IDE.openBottomTab("git-graph");
      });
    }
  }

  if (IDE.onReady) {
    IDE.onReady(boot);
  } else {
    window.addEventListener("load", () => setTimeout(boot, 350));
  }

  if (IDE.onMessage) {
    IDE.onMessage((msg) => {
      if (!msg || !msg.params) return;
      if (msg.method === "git_gutter_update") {
        renderGutter(msg.params.hunks);
      } else if (msg.method === "git_open_diff") {
        openSideBySideDiff(msg.params);
      } else if (msg.method === "git_status_update") {
        gitState.branch = msg.params.branch || "main";
        gitState.changes = msg.params.changes || [];
        updateBadges();
        if (IDE.activeView === "scm") IDE.switchSidebarView("scm");
      } else if (msg.method === "git_graph_update") {
        gitState.commitsLoaded = true;
        gitState.commits = msg.params.commits || [];
        if (IDE.activeBottomTab === "git-graph") IDE.openBottomTab("git-graph");
      }
    });
  }
})();
