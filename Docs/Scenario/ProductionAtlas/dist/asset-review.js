(function(){
  'use strict';
  const library=window.ATLAS_ASSET_REVIEW;
  if(!library)return;
  const tabs={gather:'채집물',dragon:'드래곤',weapon:'무기',crop:'작물'};
  const memoKey='isekai.atlas.asset-review.v1';
  const searchState={};
  const pageSize=24;
  let notes={};
  try{notes=JSON.parse(localStorage.getItem(memoKey)??'{}')??{};}catch{}

  function pictures(row,clean){
    return `<div class="asset-review-views${row.provider==='Meshy'?' asset-review-portrait':''}">${row.photos.map(({src,label,width=720,height=620})=>`<figure>
      <a href="${clean(src)}" target="_blank" rel="noopener" aria-label="${clean(row.ko+' '+label+' 크게 보기')}">
      <img src="${clean(src)}" width="${width}" height="${height}" loading="lazy" decoding="async" alt="${clean(row.ko+' '+label)}"></a>
      <figcaption>${clean(label)}</figcaption></figure>`).join('')}</div>`;
  }

  function exportNotes(){
    const heading='검수 ID\t한국어 이름\tEnglish name\t검수 메모';
    const cleanCell=value=>String(value??'').replace(/[\t\n\r]+/g,' ');
    const entries=Object.entries(notes).filter(([,note])=>note.ko||note.en||note.note);
    const body=entries.map(([id,note])=>[id,note.ko,note.en,note.note].map(cleanCell).join('\t')).join('\n');
    const download=document.createElement('a');
    download.href=URL.createObjectURL(new Blob(['\uFEFF'+heading+'\n'+body+'\n'],{type:'text/plain;charset=utf-8'}));
    download.download='이세계클래스_에셋_검수메모.txt';
    document.body.append(download);
    download.click();
    const url=download.href;
    download.remove();
    setTimeout(()=>URL.revokeObjectURL(url),3000);
  }

  window.atlasReviewPictures=pictures;
  window.renderAtlasAssetReview=(view,modalOpen,kind,clean,filter)=>{
    const pick=Object.hasOwn(tabs,kind)?kind:'gather';
    const meshy=pick==='weapon'&&filter==='meshy';
    const rows=meshy?library.weapon.filter(row=>row.provider==='Meshy'):library[pick];
    const state=searchState[meshy?'meshy':pick]??={q:'',group:'',page:0};
    const groups=[...new Set(rows.map(row=>row.group))];
    view.innerHTML=`<section aria-labelledby="asset-review-title">
      <header class="section-head"><div><h2 id="asset-review-title">${meshy?'Meshy 스태프':tabs[pick]+' 에셋 검수'}</h2>
      <p>${pick==='dragon'?'정면에서 표정을, 사선에서 몸통과 꼬리를 확인하세요.':pick==='gather'?'SampleLevel 폴더의 실제 채집 후보를 통합했습니다.':'실제 에셋의 색상과 형태를 두 방향에서 확인하세요.'} 상세에서 이름과 메모를 적을 수 있습니다.</p></div>
      <div class="actions">${pick==='weapon'?'<a class="ghost" href="#production/assets/weapon/meshy">Meshy 스태프 4종</a> <a class="ghost" href="staff-concepts.html">스태프 시안 10종</a>':''}<a class="ghost" href="asset-review-list.tsv" download>전체 목록 내려받기</a><button type="button" class="ghost" id="asset-notes-export">검수 메모 내려받기</button></div></header>
      <nav class="asset-review-tabs" aria-label="에셋 종류">${Object.entries(tabs).map(([id,label])=>
        `<a class="ghost" href="#production/assets/${id}" ${id===pick?'aria-current="page"':''}>${label} <span>${library[id].length}</span></a>`).join('')}</nav>
      <div class="filters asset-review-filters"><label>이름·에셋 검색<input type="search" id="asset-review-query" placeholder="예: 산딸기, Face23, SWORD-05" value="${clean(state.q)}"></label>
        <label>유형<select id="asset-review-group"><option value="">전체</option>${groups.map(group=>`<option ${group===state.group?'selected':''} value="${clean(group)}">${clean(group)}</option>`).join('')}</select></label></div>
      <p id="asset-review-count" class="countline" aria-live="polite"></p><div class="asset-review-grid"></div><div class="asset-review-pages"></div></section>`;

    const grid=view.querySelector('.asset-review-grid');
    const pages=view.querySelector('.asset-review-pages');
    const exportButton=view.querySelector('#asset-notes-export');
    const recordCount=()=>Object.values(notes).filter(n=>n.ko||n.en||n.note).length;
    function refreshExport(){
      const count=recordCount();
      exportButton.disabled=count===0;
      exportButton.textContent=`검수 메모 내려받기${count?' ('+count+')':''}`;
    }
    exportButton.addEventListener('click',exportNotes);
    refreshExport();

    function traits(row){
      if(pick==='dragon')return `<dl class="asset-review-traits"><div><dt>색상</dt><dd>${clean(row.colorName)} <code>${clean(row.color)}</code></dd></div>
        <div><dt>얼굴</dt><dd><code>${clean(row.face)}</code></dd></div><div><dt>몸통</dt><dd><code>${clean(row.body)}</code></dd></div></dl>`;
      return `<p class="asset-review-source">${clean(row.source)}</p>`;
    }

    function renderResults(){
      const terms=state.q.toLocaleLowerCase().trim().split(/\s+/).filter(Boolean);
      const found=rows.filter(row=>{
        const memo=notes[row.id]??{};
        const text=[row.id,row.ko,row.en,row.asset,row.pack,row.source,row.color,row.colorName,row.face,row.body,row.placedName,row.gameName,memo.ko,memo.en,memo.note].join(' ').toLocaleLowerCase();
        return (!state.group||state.group===row.group)&&terms.every(term=>text.includes(term));
      });
      const count=Math.max(1,Math.ceil(found.length/pageSize));
      state.page=Math.min(count-1,state.page);
      view.querySelector('#asset-review-count').textContent=`${found.length}개 확인 · ${state.page+1}/${count} 페이지`;
      const displayed=found.slice(state.page*pageSize,(state.page+1)*pageSize);
      grid.innerHTML=displayed.length?displayed.map(row=>`<article class="box asset-review-card" id="asset-card-${clean(row.id)}">
        ${pictures(row,clean)}<h3>${clean(notes[row.id]?.ko||row.ko)}</h3><p>${clean(notes[row.id]?.en||row.en)}</p>
        ${traits(row)}<button type="button" class="ghost" data-review-id="${clean(row.id)}">${notes[row.id]?'메모 보기':'외형·이름 검수'}</button></article>`).join(''):
        '<p>검색 결과가 없습니다.</p>';
      pages.innerHTML=count>1?`<button type="button" class="ghost" ${state.page===0?'disabled':''} data-review-page="${state.page-1}">이전</button>
        <label>페이지 <select aria-label="에셋 검수 페이지" id="asset-review-page">${Array.from({length:count},(_,i)=>`<option value="${i}" ${i===state.page?'selected':''}>${i+1}</option>`).join('')}</select></label>
        <button type="button" class="ghost" ${state.page+1===count?'disabled':''} data-review-page="${state.page+1}">다음</button>`:'';
    }

    function go(page){
      state.page=page;
      renderResults();
      view.querySelector('#asset-review-title').scrollIntoView({block:'start'});
    }

    pages.addEventListener('click',event=>{
      const value=event.target.closest('[data-review-page]')?.dataset.reviewPage;
      if(value!==undefined)go(Number(value));
    });
    pages.addEventListener('change',event=>{if(event.target.id==='asset-review-page')go(Number(event.target.value));});
    view.querySelector('#asset-review-query').addEventListener('input',event=>{
      state.q=event.target.value;
      state.page=0;
      renderResults();
    });
    view.querySelector('#asset-review-group').addEventListener('change',event=>{
      state.group=event.target.value;
      state.page=0;
      renderResults();
    });
    grid.addEventListener('click',event=>{
      const id=event.target.closest('[data-review-id]')?.dataset.reviewId;
      const row=rows.find(candidate=>candidate.id===id);
      if(!row)return;
      const note=notes[id]??{};
      modalOpen('에셋 외형·이름 검수',`<h2 class="detail-title">${clean(row.ko)} <small>${clean(row.en)}</small></h2>
        <p>${clean(id)}${row.placedName?' · 기존 후보명 '+clean(row.placedName):''}${row.gameName?' · 게임 표기 '+clean(row.gameName):''}</p>
        ${pictures(row,clean)}${traits(row)}<form id="asset-review-form" class="asset-review-form">
        <label>한국어 이름<input name="ko" value="${clean(note.ko??'')}" placeholder="${clean(row.ko)}" maxlength="80"></label>
        <label>영어 이름<input name="en" value="${clean(note.en??'')}" placeholder="${clean(row.en)}" maxlength="80"></label>
        <label>검수 메모<textarea name="note" rows="3" maxlength="1200">${clean(note.note??'')}</textarea></label>
        <div class="actions"><button type="submit" class="ghost">메모 저장</button><span role="status" id="asset-note-status"></span></div></form>`);
      document.querySelector('#asset-review-form').addEventListener('submit',event=>{
        event.preventDefault();
        const current=Object.fromEntries(new FormData(event.currentTarget));
        for(const key of Object.keys(current))current[key]=current[key].trim();
        if(Object.values(current).some(Boolean))notes[id]=current;
        else delete notes[id];
        const report=document.querySelector('#asset-note-status');
        try{
          localStorage.setItem(memoKey,JSON.stringify(notes));
          report.textContent='검수 메모를 저장했습니다.';
        }catch{report.textContent='현재 창에서 메모를 내려받아 보관할 수 있습니다.';}
        refreshExport();
        renderResults();
      });
    });
    renderResults();
  };
})();
