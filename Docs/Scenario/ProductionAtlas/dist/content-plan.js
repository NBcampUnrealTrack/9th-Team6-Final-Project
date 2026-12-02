(function () {
  'use strict';

  const { common, order, groups } = window.ATLAS_CONTENT_PLAN;
  const drafts = new Map();
  const fields = [
    ['flow', '플레이 흐름'],
    ['work', '구현 방법'],
    ['data', 'DT·저장'],
    ['verify', '검수 기준'],
  ];

  function itemText(item) {
    return `${item.title}\n\n${fields.map(([key, label]) => `${label}\n${item[key]}`).join('\n\n')}`;
  }

  function draftText(item) {
    return drafts.get(item.id) ?? itemText(item);
  }

  function planText(selection) {
    return [
      '이세계클래스 콘텐츠 추가 · 작업 지시문',
      '공통 작업 기준\n' + common.map(line => `- ${line}`).join('\n'),
      '권장 진행 순서\n' + order.map(line => `- ${line}`).join('\n'),
      ...selection.map(group => `## ${group.label}\n\n${group.items.map(draftText).join('\n\n---\n\n')}`),
    ].join('\n\n');
  }

  async function copyText(value, fallback, button) {
    const notice = button.nextElementSibling;
    notice.textContent = '';
    try {
      await navigator.clipboard.writeText(value);
    } catch {
      const wasHidden = fallback.hidden;
      fallback.hidden = false;
      if (fallback.value !== value) fallback.value = value;
      fallback.focus({ preventScroll: true });
      fallback.select();
      let copied = false;
      try { copied = document.execCommand('copy'); } catch { /* Keep the text selected. */ }
      if (!copied) {
        notice.textContent = '선택된 텍스트를 Ctrl+C로 복사하세요.';
        return;
      }
      fallback.hidden = wasHidden;
      button.focus({ preventScroll: true });
    }
    notice.textContent = '복사했습니다.';
  }

  function renderItem(item, escape) {
    return `<details class="content-plan-item">
      <summary><span>${escape(item.title)}</span><small>${escape(item.status)}</small></summary>
      <div class="content-plan-details">
        <dl>${fields.map(([key, label]) => `<div><dt>${label}</dt><dd>${escape(item[key])}</dd></div>`).join('')}</dl>
        <label for="plan-${item.id}">전달할 작업 지시문</label>
        <textarea id="plan-${item.id}" data-draft="${item.id}" rows="7"></textarea>
        <div class="content-plan-actions">
          <button class="ghost" type="button" data-copy-item="${item.id}">항목 복사</button>
          <span class="content-plan-notice" role="status"></span>
        </div>
      </div>
    </details>`;
  }

  window.renderAtlasContentPlan = function (view, selected, escape) {
    const group = groups.find(entry => entry.id === selected);
    const selection = group ? [group] : groups;
    const items = selection.flatMap(entry => entry.items);

    view.innerHTML = `<section class="content-plan" aria-labelledby="content-plan-title">
      <header class="section-head content-plan-head">
        <div>
          <h2 id="content-plan-title">${group ? escape(group.label) : '콘텐츠 추가'}</h2>
          <p>구현 전 작업 지시서입니다. 항목을 펼쳐 확인하고, 전달할 문구를 직접 고쳐 복사할 수 있어요.</p>
        </div>
        <div class="content-plan-actions">
          <button class="ghost" type="button" data-copy-plan>${group ? '이 분류 복사' : '전체 복사'}</button>
          <span class="content-plan-notice" role="status"></span>
        </div>
      </header>
      <textarea class="content-plan-fallback" aria-label="복사용 전체 작업 지시문" rows="5" hidden></textarea>
      ${group ? '' : `<div class="content-plan-guide">
        <section><h3>권장 진행 순서</h3><ul>${order.map(line => `<li>${escape(line)}</li>`).join('')}</ul></section>
        <section><h3>공통 작업 기준</h3><ul>${common.map(line => `<li>${escape(line)}</li>`).join('')}</ul></section>
      </div>`}
      ${selection.map(entry => `<section class="content-plan-group" aria-labelledby="plan-group-${entry.id}">
        <h3 id="plan-group-${entry.id}"><a href="#content-plan/${entry.id}">${escape(entry.label)}</a><span>${entry.items.length}개</span></h3>
        ${entry.items.map(item => renderItem(item, escape)).join('')}
      </section>`).join('')}
    </section>`;

    const fallback = view.querySelector('.content-plan-fallback');
    const copyPlan = view.querySelector('[data-copy-plan]');
    copyPlan.addEventListener('click', () => copyText(planText(selection), fallback, copyPlan));

    for (const item of items) {
      const input = view.querySelector(`[data-draft="${item.id}"]`);
      const button = view.querySelector(`[data-copy-item="${item.id}"]`);
      input.value = draftText(item);
      input.addEventListener('input', () => {
        drafts.set(item.id, input.value);
        button.nextElementSibling.textContent = '';
      });
      button.addEventListener('click', () => copyText(input.value, input, button));
    }
  };
})();
