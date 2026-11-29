/**
 * Computer Graphics Hub — Studio & Quiz Interactive Controller
 * Renders study notebooks, collapsible oral answers, interactive quizzes, checklists, and KaTeX math.
 */

(function () {
  'use strict';

  const studyState = {
    modules: [],
    activeModuleId: null,
    activeFilter: 'all', // 'all' | 'theory' | 'quizzes' | 'checklist'
    searchQuery: '',
    quizAnswers: {}, // { quizId: { qIdx: selectedIdx } }
    checklist: JSON.parse(localStorage.getItem('cg_study_checklist') || '{}'),
    hideSintesi: false
  };

  const dom = {
    switcher: document.getElementById('studyModuleSwitcher'),
    toolbar: document.getElementById('studySubtoolbar'),
    toc: document.getElementById('studyToc'),
    content: document.getElementById('studyContent')
  };

  async function initStudy() {
    if (!dom.switcher || !dom.content) return;
    try {
      const res = await fetch('data/study.json');
      const data = await res.json();
      studyState.modules = data.modules || [];
      if (studyState.modules.length > 0) {
        studyState.activeModuleId = studyState.modules[0].id;
      }
      renderSwitcher();
      renderActiveModule();
    } catch (err) {
      console.error('Errore caricamento study.json:', err);
      dom.content.innerHTML = `<div class="study-section-card"><p>Impossibile caricare i materiali di studio.</p></div>`;
    }
  }

  function renderSwitcher() {
    if (!dom.switcher) return;
    dom.switcher.innerHTML = studyState.modules.map(mod => {
      const isActive = mod.id === studyState.activeModuleId;
      const quizCount = (mod.quizzes || []).reduce((acc, q) => acc + (q.questions ? q.questions.length : 0), 0);
      return `
        <button class="study-module-card ${isActive ? 'active' : ''}" data-mod-id="${escapeHtml(mod.id)}">
          <div>
            <span class="study-module-badge ${escapeHtml(mod.badgeColor || 'cyan')}">${escapeHtml(mod.badge)}</span>
            <h3 style="margin-top:8px;">${escapeHtml(mod.title)}</h3>
            <p style="margin-top:4px;">${escapeHtml(mod.subtitle)}</p>
          </div>
          <div class="study-module-meta">
            <span>${(mod.sections || []).length} sezioni</span>
            <span>${quizCount > 0 ? `${quizCount} domande quiz` : 'Appunti & Orali'}</span>
          </div>
        </button>
      `;
    }).join('');

    dom.switcher.querySelectorAll('.study-module-card').forEach(btn => {
      btn.addEventListener('click', () => {
        studyState.activeModuleId = btn.dataset.modId;
        studyState.activeFilter = 'all';
        renderSwitcher();
        renderActiveModule();
      });
    });
  }

  function renderActiveModule() {
    const mod = studyState.modules.find(m => m.id === studyState.activeModuleId);
    if (!mod) return;

    const hasQuizzes = mod.quizzes && mod.quizzes.length > 0;
    const hasChecklist = mod.checklist && mod.checklist.length > 0;

    if (dom.toolbar) {
      dom.toolbar.innerHTML = `
        <div class="study-view-pills">
          <button class="study-view-pill ${studyState.activeFilter === 'all' ? 'active' : ''}" data-filter="all">Tutto il Quaderno</button>
          <button class="study-view-pill ${studyState.activeFilter === 'theory' ? 'active' : ''}" data-filter="theory">Teoria & Orali</button>
          ${hasQuizzes ? `<button class="study-view-pill ${studyState.activeFilter === 'quizzes' ? 'active' : ''}" data-filter="quizzes">Quiz Interattivi (${mod.quizzes.length})</button>` : ''}
          ${hasChecklist ? `<button class="study-view-pill ${studyState.activeFilter === 'checklist' ? 'active' : ''}" data-filter="checklist">Checklist Ripasso</button>` : ''}
        </div>
        <div style="display:flex; gap:8px; align-items:center;">
          <button class="topbar-btn" id="toggleAllSintesiBtn" style="padding:6px 12px; font-size:0.78rem;">
            ${studyState.hideSintesi ? 'Mostra tutte le sintesi orali' : 'Nascondi sintesi (Autoverifica)'}
          </button>
          ${mod.relatedPdf ? `
            <button class="topbar-btn primary" style="padding:6px 12px; font-size:0.78rem;" onclick="window.CGHub.openPdfViewer('${escapeAttr(mod.title)}', '../${escapeAttr(encodeURI(mod.relatedPdf))}')">
              Apri Slide PDF
            </button>
          ` : ''}
          ${mod.playgroundUrl ? `
            <a href="${escapeAttr(mod.playgroundUrl)}" class="topbar-btn" style="padding:6px 12px; font-size:0.78rem;">
              Playground ↗
            </a>
          ` : ''}
        </div>
      `;

      dom.toolbar.querySelectorAll('.study-view-pill').forEach(pill => {
        pill.addEventListener('click', () => {
          studyState.activeFilter = pill.dataset.filter;
          renderActiveModule();
        });
      });

      const toggleBtn = document.getElementById('toggleAllSintesiBtn');
      if (toggleBtn) {
        toggleBtn.addEventListener('click', () => {
          studyState.hideSintesi = !studyState.hideSintesi;
          renderActiveModule();
        });
      }
    }

    // Filter sections by searchQuery if any
    const q = studyState.searchQuery.trim().toLowerCase();
    const showTheory = studyState.activeFilter === 'all' || studyState.activeFilter === 'theory';
    const showQuizzes = studyState.activeFilter === 'all' || studyState.activeFilter === 'quizzes';
    const showChecklist = studyState.activeFilter === 'all' || studyState.activeFilter === 'checklist';

    let sections = showTheory ? (mod.sections || []) : [];
    if (q && showTheory) {
      sections = sections.filter(s => JSON.stringify(s).toLowerCase().includes(q));
    }

    let quizzes = showQuizzes ? (mod.quizzes || []) : [];
    if (q && showQuizzes) {
      quizzes = quizzes.filter(qz => JSON.stringify(qz).toLowerCase().includes(q));
    }

    // Render TOC
    if (dom.toc) {
      const tocItems = [];
      sections.forEach(s => tocItems.push({ id: `sec-${mod.id}-${s.id}`, label: s.title }));
      quizzes.forEach(qz => tocItems.push({ id: `quiz-${qz.id}`, label: `Quiz: ${qz.title}` }));
      if (showChecklist && hasChecklist) {
        tocItems.push({ id: `chk-${mod.id}`, label: 'Checklist di Autoverifica' });
      }
      dom.toc.innerHTML = `
        <div class="study-toc-title">Indice del Modulo</div>
        <ul class="study-toc-list">
          ${tocItems.map(item => `
            <li><button class="study-toc-link" data-target="${escapeAttr(item.id)}">${escapeHtml(item.label)}</button></li>
          `).join('')}
        </ul>
      `;
      dom.toc.querySelectorAll('.study-toc-link').forEach(link => {
        link.addEventListener('click', () => {
          const target = document.getElementById(link.dataset.target);
          if (target) target.scrollIntoView({ behavior: 'smooth', block: 'start' });
        });
      });
    }

    // Render Content
    let html = '';
    if (mod.note) {
      html += `<div class="study-note-banner">${escapeHtml(mod.note)}</div>`;
    }

    sections.forEach(sec => {
      html += `
        <article class="study-section-card" id="sec-${escapeAttr(mod.id)}-${escapeAttr(sec.id)}">
          <h3>${escapeHtml(sec.title)}</h3>
          ${(sec.blocks || []).map(renderBlock).join('')}
        </article>
      `;
    });

    quizzes.forEach(qz => {
      html += renderQuiz(qz);
    });

    if (showChecklist && hasChecklist) {
      html += renderChecklist(mod);
    }

    if (!html) {
      html = `<div class="study-section-card"><p>Nessun contenuto trovato per la ricerca corrente.</p></div>`;
    }

    dom.content.innerHTML = html;
    bindInteractiveHandlers(mod);
    renderMath();
  }

  function renderBlock(b) {
    switch (b.type) {
      case 'heading':
        return `<div class="study-subsection"><h4>${escapeHtml(b.text)}</h4></div>`;
      case 'text':
        return `<div class="study-subsection">${b.title ? `<h4>${escapeHtml(b.title)}</h4>` : ''}<p>${formatInline(b.text)}</p></div>`;
      case 'list':
        return `
          <div class="study-subsection">
            ${b.title ? `<h4>${escapeHtml(b.title)}</h4>` : ''}
            <ul>${(b.items || []).map(it => `<li>${formatInline(it)}</li>`).join('')}</ul>
          </div>
        `;
      case 'formula':
        return `<div class="study-formula-box">${escapeHtml(b.latex)}</div>`;
      case 'code':
        return `<pre class="study-code-block">${escapeHtml(b.code)}</pre>`;
      case 'example':
        return `
          <div class="study-callout example">
            <div class="study-callout-title">${escapeHtml(b.title || 'Esempio guidato')}</div>
            <div>${formatInline(b.text)}</div>
          </div>
        `;
      case 'integration':
        return `
          <div class="study-callout integration">
            <div class="study-callout-title">${escapeHtml(b.title || 'Integrazione teorica — non esplicitata nelle slide')}</div>
            <div>${formatInline(b.text)}</div>
          </div>
        `;
      case 'sintesi':
        return `
          <div class="study-sintesi-box">
            <div class="study-sintesi-header">
              <span class="study-sintesi-title">${escapeHtml(b.title || 'Risposta riassuntiva — da ripetere')}</span>
              <button type="button" class="study-sintesi-toggle">${studyState.hideSintesi ? 'Mostra' : 'Nascondi'}</button>
            </div>
            <div class="study-sintesi-body ${studyState.hideSintesi ? 'hidden' : ''}">${formatInline(b.text)}</div>
          </div>
        `;
      case 'table':
        return `
          <div class="study-table-wrap">
            <table class="study-table">
              <thead><tr>${(b.headers || []).map(h => `<th>${escapeHtml(h)}</th>`).join('')}</tr></thead>
              <tbody>
                ${(b.rows || []).map(r => `<tr>${r.map(c => `<td>${formatInline(c)}</td>`).join('')}</tr>`).join('')}
              </tbody>
            </table>
          </div>
        `;
      default:
        return '';
    }
  }

  function renderQuiz(qz) {
    const answers = studyState.quizAnswers[qz.id] || {};
    const total = qz.questions.length;
    let answered = 0;
    let correct = 0;
    qz.questions.forEach((q, idx) => {
      if (answers[idx] !== undefined) {
        answered++;
        if (answers[idx] === q.answer) correct++;
      }
    });

    return `
      <section class="quiz-card" id="quiz-${escapeAttr(qz.id)}">
        <div class="quiz-header">
          <div>
            <h3 style="font-size:1.12rem; font-weight:700; color:var(--text-primary);">${escapeHtml(qz.title)}</h3>
            ${qz.description ? `<p style="font-size:0.82rem; color:var(--text-secondary); margin-top:2px;">${escapeHtml(qz.description)}</p>` : ''}
          </div>
          <div style="display:flex; gap:8px; align-items:center;">
            <span class="quiz-score-pill" id="score-${escapeAttr(qz.id)}">Punteggio: ${correct}/${answered} (su ${total})</span>
            <button type="button" class="topbar-btn quiz-reset-btn" data-quiz-id="${escapeAttr(qz.id)}" style="padding:5px 10px; font-size:0.76rem;">Reset</button>
          </div>
        </div>
        ${qz.questions.map((q, idx) => {
          const sel = answers[idx];
          const isVF = q.options.length === 2 && (q.options[0] === 'Vero' || q.options[0] === 'Falso');
          return `
            <div class="quiz-question-item" data-quiz-id="${escapeAttr(qz.id)}" data-q-idx="${idx}">
              <div class="quiz-question-text">${idx + 1}. ${formatInline(q.q)}</div>
              <div class="quiz-options-grid ${isVF ? 'vf' : ''}">
                ${q.options.map((opt, oIdx) => {
                  let cls = '';
                  if (sel !== undefined) {
                    if (oIdx === q.answer) cls = 'correct';
                    else if (oIdx === sel) cls = 'wrong';
                  }
                  const letter = isVF ? '' : `<strong>${String.fromCharCode(65 + oIdx)}.</strong>`;
                  return `
                    <button type="button" class="quiz-option-btn ${cls}" data-quiz-id="${escapeAttr(qz.id)}" data-q-idx="${idx}" data-opt-idx="${oIdx}" ${sel !== undefined ? 'disabled' : ''}>
                      ${letter} <span>${formatInline(opt)}</span>
                    </button>
                  `;
                }).join('')}
              </div>
              ${sel !== undefined && q.explanation ? `<div class="quiz-explanation">💡 ${formatInline(q.explanation)}</div>` : ''}
            </div>
          `;
        }).join('')}
      </section>
    `;
  }

  function renderChecklist(mod) {
    return `
      <section class="study-section-card" id="chk-${escapeAttr(mod.id)}">
        <h3>Checklist di Autoverifica</h3>
        ${mod.checklist.map((grp, gIdx) => `
          <div class="checklist-group">
            <h4>${escapeHtml(grp.group)}</h4>
            ${grp.items.map((item, iIdx) => {
              const key = `${mod.id}_${gIdx}_${iIdx}`;
              const checked = !!studyState.checklist[key];
              return `
                <label class="checklist-item ${checked ? 'checked' : ''}">
                  <input type="checkbox" data-chk-key="${escapeAttr(key)}" ${checked ? 'checked' : ''}>
                  <span>${formatInline(item)}</span>
                </label>
              `;
            }).join('')}
          </div>
        `).join('')}
      </section>
    `;
  }

  function bindInteractiveHandlers() {
    dom.content.querySelectorAll('.study-sintesi-header').forEach(hdr => {
      hdr.addEventListener('click', () => {
        const body = hdr.nextElementSibling;
        const btn = hdr.querySelector('.study-sintesi-toggle');
        if (body) {
          const hidden = body.classList.toggle('hidden');
          if (btn) btn.textContent = hidden ? 'Mostra' : 'Nascondi';
        }
      });
    });

    dom.content.querySelectorAll('.quiz-option-btn').forEach(btn => {
      btn.addEventListener('click', () => {
        const qzId = btn.dataset.quizId;
        const qIdx = parseInt(btn.dataset.qIdx, 10);
        const optIdx = parseInt(btn.dataset.optIdx, 10);
        if (!studyState.quizAnswers[qzId]) studyState.quizAnswers[qzId] = {};
        studyState.quizAnswers[qzId][qIdx] = optIdx;
        renderActiveModule();
      });
    });

    dom.content.querySelectorAll('.quiz-reset-btn').forEach(btn => {
      btn.addEventListener('click', () => {
        delete studyState.quizAnswers[btn.dataset.quizId];
        renderActiveModule();
      });
    });

    dom.content.querySelectorAll('input[data-chk-key]').forEach(chk => {
      chk.addEventListener('change', () => {
        studyState.checklist[chk.dataset.chkKey] = chk.checked;
        localStorage.setItem('cg_study_checklist', JSON.stringify(studyState.checklist));
        chk.closest('.checklist-item').classList.toggle('checked', chk.checked);
      });
    });
  }

  function renderMath() {
    if (typeof window.renderMathInElement === 'function' && dom.content) {
      try {
        window.renderMathInElement(dom.content, {
          delimiters: [
            { left: '$$', right: '$$', display: true },
            { left: '\\[', right: '\\]', display: true },
            { left: '$', right: '$', display: false },
            { left: '\\(', right: '\\)', display: false }
          ],
          throwOnError: false
        });
      } catch (e) {
        console.warn('KaTeX render warning:', e);
      }
    }
  }

  function formatInline(str) {
    if (!str) return '';
    return escapeHtml(str)
      .replace(/`([^`]+)`/g, '<code>$1</code>')
      .replace(/\*\*([^*]+)\*\*/g, '<strong>$1</strong>');
  }

  function escapeHtml(str) {
    if (!str) return '';
    return String(str)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#039;');
  }

  function escapeAttr(str) {
    return escapeHtml(str);
  }

  window.CGStudy = {
    onSearch(q) {
      studyState.searchQuery = q || '';
      renderActiveModule();
    }
  };

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', initStudy);
  } else {
    initStudy();
  }
})();
