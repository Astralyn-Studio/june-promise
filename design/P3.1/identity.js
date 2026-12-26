// Original 24-unit glyphs for the June Promise design studies.
const glyph={
  close:'M6 6l12 12M18 6L6 18',
  next:'M9 5l7 7-7 7',prev:'M15 5l-7 7 7 7',down:'M5 9l7 7 7-7',
  arrow:'M4 12h16m-6-6 6 6-6 6',
  pin:'M20 10Q20 14 12 22 4 14 4 10a8 8 0 1 1 16 0M15 10a3 3 0 1 0-6 0 3 3 0 1 0 6 0',
  calendar:'M5 5h14q2 0 2 2v12q0 2-2 2H5q-2 0-2-2V7q0-2 2-2M3 10h18M8 3v4m8-4v4M8 14h1m3 0h1m3 0h.1M8 17h1m3 0h1',
  sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2.2 2.2m11.6 11.6L20 20M4 20l2.2-2.2M17.8 6.2 20 4',
  moon:'M19 16A9 9 0 0 1 8 4a9 9 0 1 0 11 12M17 2q.3 5 5 5-4.7.4-5 5-.5-4.6-5-5 4.5 0 5-5',
  wind:'M2 8h11a3 3 0 1 0-3-3M2 12h17a3 3 0 1 0-3-3M4 16h9a3 3 0 1 1-3 3',
  display:'M5 4h14q2 0 2 2v10q0 2-2 2H5q-2 0-2-2V6q0-2 2-2M12 18v3m-5 0h10',
  sliders:'M2 7h4m6 0h10M2 17h10m6 0h4M12 7a3 3 0 1 1-6 0 3 3 0 1 1 6 0M18 17a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  info:'M21.5 12a9.5 9.5 0 1 1-19 0 9.5 9.5 0 1 1 19 0M11 11h1v6m-1 0h3M12 7.2v.3',
  clock:'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M12 6v6l4 2',
  play:'M6 5q0-2 2-1l12 7q1.7 1 0 2L8 20q-2 1-2-1Z',
  home:'M4 10a8 8 0 1 1 1 7M4 4v6h6M12 8v4l3 2',
  rise:'M1.5 17h21M4 20.5h16M6 17a6 6 0 0 1 12 0M2 10l2 1.5m18-1.5-2 1.5M12 8V1m-3 3 3-3 3 3',
  set:'M1.5 17h21M4 20.5h16M6 17a6 6 0 0 1 12 0M2 10l2 1.5m18-1.5-2 1.5M12 1v7M9 5l3 3 3-3',
  compass:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M7 17l3-7 7-3-3 7zM10 10l4 4',
  height:'M2 19h20M3 19 15 7M12 19a9 9 0 0 0-2.6-6.4M21 5a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
  pause:'M7 4v16m10-16v16', expand:'M3 9V3h6m6 0h6v6M3 15v6h6m6 0h6v-6',
  exit:'M11 3H5Q3 3 3 5v14q0 2 2 2h6m-1-9h12m-5-5 5 5-5 5',
  check:'M4 12l5 5L20 6', style:'M3 8V5h18v3m-9-3v15m-4 0h8',
  lamp:'M9 21h6M9 17H8c0-4-4-4-4-8a8 8 0 0 1 16 0c0 4-4 4-4 8ZM12 17v-6l-3-3m3 3 3-3',
  board:'M2 5h20v14H2zM5 15l4-4 3 3 4-5 3 4M8 22h8M12 22v-3',
  move:'M12 2v20M2 12h20M9 5l3-3 3 3m-6 14 3 3 3-3M5 9l-3 3 3 3m14-6 3 3-3 3',
  plane:'M2 10 22 2l-7 20-4-8-9-4ZM11 14 22 2M11 14l-2 6 4-3',
  seek:'M7 4v16l13-8zM2 5v14'
};
function icon(name,size=20){
 return '<svg aria-hidden="true" width="'+size+'" height="'+size+'" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round"><path d="'+glyph[name]+'"/></svg>';
}
function emblem(k,size=46){
 const start='<svg xmlns="http://www.w3.org/2000/svg" width="'+size+'" height="'+size+'" viewBox="0 0 96 96">';
 const c={A:['#20a9ec','#526ed2'],B:['#ffd39f','#cd5267'],C:['#275791','#101c41']}[k];
 const base='<defs><linearGradient id="paint'+k+'" x2=".46" y2="1"><stop stop-color="'+c[0]+'"/><stop offset="1" stop-color="'+c[1]+'"/></linearGradient><clipPath id="tile'+k+'"><rect x="1" y="1" width="94" height="94" rx="24"/></clipPath></defs><g clip-path="url(#tile'+k+')"><rect width="96" height="96" fill="url(#paint'+k+')"/>';
 const details={
 A:'<circle cx="63" cy="29" r="13" fill="#ffe397"/><path fill="#acf0fe" d="M0 62Q40 46 55 56T96 47V96H0Z"/><path fill="#6992ed" d="M0 76Q57 36 96 85V96H0"/><path d="M19 77V23L46 14V82L19 77ZM51 49H83M51 77H82V48" fill="none" stroke="white" stroke-width="5" stroke-linejoin="round"/><path fill="white" fill-opacity=".28" d="M20 24 46 15V81L20 77Z"/><path d="M95 61Q69 59 63 63T45 69L95 69" fill="white" opacity=".86"/>',
 B:'<circle cx="32" cy="36" r="29" fill="#fff7cc" opacity=".25"/><path d="M52-2V18M51 48V66" stroke="#fff8df" stroke-width="3.5"/><path d="M27 52Q23 38 33 25C45 9 71 18 73 39L74 50Q50 42 27 52Z" fill="#fff5e0" opacity=".35"/><path d="M27 52Q23 38 33 25C45 9 71 18 73 39L74 50Q50 42 27 52Z M27 52Q47 63 74 50M36 35Q37 30 43 27" fill="none" stroke="#fffbeb" stroke-linecap="round" stroke-width="4.5"/><path d="M45 62H58Q57 76 39 88L26 82Q44 72 45 62" fill="#fffbec"/><circle cx="57" cy="34" r="7.5" fill="#ffe082"/>',
 C:'<circle cx="48" cy="47" r="33" stroke="#94dfff" stroke-width="2" fill="none" opacity=".7"/><path d="M50 24A24 24 0 1 0 72 54Q43 61 50 24" fill="#ffdf9b"/><path d="M63 15Q64 30 77 31Q64 32 63 46Q62 32 49 31Q62 30 63 15" fill="#fff"/><ellipse cx="48" cy="51" rx="46" ry="12" transform="rotate(-28 48 51)" stroke="#fff1c8" fill="none" stroke-width="2"/><circle cx="29" cy="20" r="4.5" fill="#fff5de"/>'
 };
 return start+base+details[k]+'</g><rect x="2" y="2" width="92" height="92" rx="23" fill="none" stroke="white" opacity=".55" stroke-width="2"/></svg>';
}
