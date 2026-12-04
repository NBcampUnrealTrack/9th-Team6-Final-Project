// Completed original image concepts only; unfinished groups remain empty.
window.ATLAS_SCENE_TITLE = {
  left: window.ATLAS_NEW_LEFT_TITLE_CONCEPTS ?? [],
  bottom: window.ATLAS_NEW_BOTTOM_TITLE_CONCEPTS ?? [],
};
window.ATLAS_SCENE_TITLE_EXTRA = [
  {id:'topbar', title:'상단 탐험 메뉴형', summary:'상단 탐색 메뉴와 오른쪽 위 설정 아이콘', options:[]},
  {id:'radial', title:'원형 선택형', summary:'화면의 한쪽에서 원형으로 펼쳐지는 메뉴', options:[]},
  {id:'phone', title:'스마트폰 화면형', summary:'친구와의 연결을 담은 휴대전화 스타일 메뉴', options:[]},
  {id:'journal', title:'여행 기록형', summary:'세계와 여정 기록을 함께 보여주는 메뉴', options:[]},
  {id:'corner', title:'화면 모서리형', summary:'게임 장면을 넓게 보여주는 모서리 분산 메뉴', options:[]},
];
window.ATLAS_SCENE_SCREENS = {};
// Preserve earlier drafts for comparison. Warnings distinguish superseded mockups
// from confirmed rules (e.g. fishing has no bait and breeding starts automatically).
window.ATLAS_SCENE_ARCHIVE = {
  'main-screen': [
    ...(window.ATLAS_SIMPLE_TITLE_THEMES ?? []).flatMap(g => g.options.map(o=>({...o,title:g.title+' · '+o.title}))),
    ...(window.ATLAS_NEUTRAL_TITLES?.left ?? []).map(o=>({...o,title:'무채색 배경 · '+o.title})),
    ...Array.from({length:6},(_,i)=>{const id=String(i+1).padStart(2,'0'); const path='assets/ui-title-themes/scene-v2/topbar/'+id+'.png';return {title:'초기 상단 탐험형 '+id,original:path,preview:path};}),
  ],
  'save-screen': [{title:'초기 저장 화면',original:'assets/ui-scene-v2/save-screen/slot-list/01.png',preview:'assets/ui-scene-v2/save-screen/slot-list/01.png'}],
  'breeding': Array.from({length:10},(_,i)=>{const id=String(i+1).padStart(2,'0');const p='assets/ui-scene-v2/muted-v1/breeding/view-01/'+id+'.png';return {title:'초기 번식 시안 '+id+' · 자동 시작 규칙 반영 전',original:p,preview:p};}),
  'fishing': ['01','03','06','07'].map(id=>{const p='assets/ui-scene-v2/muted-v1/fishing/view-05/'+id+'.png';return {title:'수정 전 낚시 시안 '+id+' · 입력 및 미끼 표시 오류',original:p,preview:p};}),
};
