// Lord Krishna — Sudarshana Chakra raised, serene, 9:16 reel frame.
// Render: node skills/mythic-epic-art/scripts/render.mjs skills/mythic-epic-art/examples/krishna.mjs
import { svgDoc, sky, clouds, mountains, mist, halo, flameRing, embers, finish, PALETTE as P } from '../scripts/kit.mjs';

const W = 1080, H = 1920;

// Krishna's blue skin, cel-shaded in 4 values + warm rim from the chakra fire.
const S = { base: '#3f64b3', light: '#6c92da', shadow: '#26407f', deep: '#172a5c', rim: '#ffb257' };
const YELLOW = { base: '#f2b42a', light: '#ffd75e', shadow: '#b9741a', deep: '#7c4510' };

const CH = { x: 850, y: 330, r: 135 }; // chakra

function chakra({ x, y, r }) {
  const teeth = 32;
  let saw = '';
  for (let i = 0; i < teeth; i++) {
    const a0 = (i / teeth) * Math.PI * 2, a1 = ((i + 0.55) / teeth) * Math.PI * 2, a2 = ((i + 1) / teeth) * Math.PI * 2;
    const p = (a, rr) => `${(x + Math.cos(a) * rr).toFixed(1)},${(y + Math.sin(a) * rr).toFixed(1)}`;
    saw += `${i ? 'L' : 'M'}${p(a0, r * 0.9)} L${p(a1, r * 1.08)} L${p(a2, r * 0.9)} `;
  }
  let spokes = '';
  for (let i = 0; i < 12; i++) {
    const a = (i / 12) * Math.PI * 2;
    spokes += `<line x1="${x + Math.cos(a) * r * 0.22}" y1="${y + Math.sin(a) * r * 0.22}" x2="${x + Math.cos(a + 0.25) * r * 0.66}" y2="${y + Math.sin(a + 0.25) * r * 0.66}" stroke="${P.goldDeep}" stroke-width="7" stroke-linecap="round"/>`;
  }
  let swirls = '';
  for (let i = 0; i < 5; i++) {
    const rr = r * (1.15 + i * 0.09), a0 = i * 1.3, a1 = a0 + 1.6;
    swirls += `<path d="M${x + Math.cos(a0) * rr},${y + Math.sin(a0) * rr} A${rr},${rr} 0 0 1 ${x + Math.cos(a1) * rr},${y + Math.sin(a1) * rr}" fill="none" stroke="${i % 2 ? P.fireHot : P.goldCore}" stroke-width="${6 - i}" stroke-linecap="round" opacity="${0.8 - i * 0.12}"/>`;
  }
  return `
  ${flameRing({ cx: x, cy: y, r: r * 1.02, count: 30, len: 0.5, wid: 0.13, swirl: 0.9 })}
  <g filter="url(#glow)">
    <path d="${saw}Z" fill="url(#goldMetal)" stroke="#fff1b5" stroke-width="2"/>
    <circle cx="${x}" cy="${y}" r="${r * 0.86}" fill="url(#goldOrb)"/>
    <circle cx="${x}" cy="${y}" r="${r * 0.72}" fill="none" stroke="${P.goldDeep}" stroke-width="5"/>
    <circle cx="${x}" cy="${y}" r="${r * 0.68}" fill="none" stroke="#fff3c4" stroke-width="2" stroke-dasharray="6 10"/>
    ${spokes}
    <circle cx="${x}" cy="${y}" r="${r * 0.22}" fill="${P.goldCore}" stroke="${P.goldDeep}" stroke-width="5"/>
    <circle cx="${x}" cy="${y}" r="${r * 0.09}" fill="#fff"/>
  </g>
  <g filter="url(#glow)">${swirls}</g>`;
}

function peacockFeather(x, y, angle, len) {
  // shaft from (x,y) along angle; eye near the tip
  const dx = Math.cos(angle), dy = Math.sin(angle);
  const ex = x + dx * len, ey = y + dy * len;
  let barbs = '';
  for (let i = 0; i < 26; i++) {
    const t = 0.15 + (i / 26) * 0.8;
    const bx = x + dx * len * t, by = y + dy * len * t;
    const spread = 30 + 60 * Math.sin(t * Math.PI);
    for (const s of [-1, 1]) {
      barbs += `<path d="M${bx.toFixed(1)},${by.toFixed(1)} q${(-dy * s * spread * 0.5 + dx * 20).toFixed(1)},${(dx * s * spread * 0.5 + dy * 20).toFixed(1)} ${(-dy * s * spread + dx * 30).toFixed(1)},${(dx * s * spread + dy * 30).toFixed(1)}" stroke="${i % 3 ? '#2e7d5b' : '#5fae6e'}" stroke-width="3" fill="none" opacity="0.85"/>`;
    }
  }
  const rot = (angle * 180) / Math.PI + 90;
  return `<g filter="url(#paint)">
    ${barbs}
    <line x1="${x}" y1="${y}" x2="${ex}" y2="${ey}" stroke="#d9c58a" stroke-width="4"/>
    <g transform="translate(${ex - dx * 55} ${ey - dy * 55}) rotate(${rot})">
      <ellipse rx="48" ry="64" fill="#1f6e57"/>
      <ellipse rx="38" ry="50" fill="#c9a43a"/>
      <ellipse rx="28" ry="38" fill="#2a9a8a"/>
      <ellipse rx="19" ry="26" cy="4" fill="#1a3f8f"/>
      <ellipse rx="10" ry="14" cy="6" fill="#0b1640"/>
    </g>
  </g>`;
}

function garland() {
  // vaijayanti mala: U from both sides of the neck down to the belly
  let out = '';
  const pts = [];
  for (let i = 0; i <= 40; i++) {
    const t = i / 40;
    const x = 400 + 210 * t + Math.sin(t * Math.PI) * -20 - 20;
    const y = 900 + Math.sin(t * Math.PI) * 470;
    pts.push([x, y]);
  }
  pts.forEach(([x, y], i) => {
    const c = ['#d63a4a', '#f4f0e4', '#f0a32c', '#7bbf5a'][i % 4];
    out += `<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="${i % 4 === 1 ? 11 : 13}" fill="${c}" stroke="#3a1a22" stroke-width="1.5"/>`;
    if (i % 4 === 0) out += `<circle cx="${(x - 3).toFixed(1)}" cy="${(y - 4).toFixed(1)}" r="4" fill="#ff8a8a" opacity="0.8"/>`;
  });
  return `<g filter="url(#paint)">${out}</g>`;
}

export default function krishna() {
  const body = `
  ${sky({ w: W, h: H, top: '#4b5a78', mid: '#7f8fab', haze: '#b9c3d4', horizon: 0.74 })}
  ${clouds({ w: W, h: H, count: 8, seed: 21, yMax: 0.6 })}
  ${mountains({ w: W, h: H, layers: 3, seed: 31, baseY: 0.84 })}
  ${mist({ w: W, h: H, y: 0.84, count: 6, seed: 5 })}

  ${halo({ cx: CH.x, cy: CH.y, r: CH.r * 2.1, opacity: 0.85 })}
  <!-- warm light spill from the chakra onto the scene -->
  <circle cx="${CH.x}" cy="${CH.y + 150}" r="520" fill="${P.fire}" opacity="0.18" filter="url(#bigGlow)"/>

  <!-- ===== scarf billowing behind (diagonal energy) ===== -->
  <g filter="url(#paintSoft)">
    <path d="M300,1000 C150,980 60,1120 20,1300 C70,1240 140,1210 210,1230 C120,1300 80,1420 70,1560 C150,1430 230,1360 320,1330 Z" fill="${YELLOW.shadow}"/>
    <path d="M300,1000 C170,1010 90,1130 50,1270 C110,1220 170,1200 240,1215 C170,1290 130,1380 120,1480 C190,1390 250,1340 330,1320 Z" fill="${YELLOW.base}"/>
    <path d="M290,1015 C190,1040 130,1120 95,1210 C150,1170 190,1160 240,1168" fill="none" stroke="${YELLOW.light}" stroke-width="10" stroke-linecap="round"/>
  </g>

  <!-- ===== hair, back mass ===== -->
  <g filter="url(#paintSoft)">
    <path d="M335,620 C290,700 300,780 270,850 C240,920 250,980 215,1040 C270,1030 300,1000 330,1010 C350,990 380,985 400,960 L540,960 C560,985 590,990 610,1010 C640,1000 670,1030 725,1040 C690,980 700,920 670,850 C640,780 650,700 605,620 Z" fill="${P.hair}"/>
    <path d="M330,700 C305,780 300,860 270,930 M350,760 C335,850 320,920 290,990 M610,700 C635,780 640,860 670,930 M590,760 C605,850 620,920 650,990" stroke="#3b4366" stroke-width="5" fill="none" opacity="0.8" stroke-linecap="round"/>
    <path d="M318,740 C300,820 290,880 262,950 M622,740 C640,820 650,880 678,950" stroke="${S.rim}" stroke-width="3" fill="none" opacity="0.45" stroke-linecap="round"/>
    <path d="M300,880 C280,940 250,990 215,1030 M650,880 C670,940 700,990 735,1030 M320,800 C300,900 270,960 240,990" stroke="${P.hair}" stroke-width="16" fill="none" stroke-linecap="round"/>
  </g>

  <!-- ===== torso ===== -->
  <g filter="url(#paint)">
    <!-- shoulders + chest + waist -->
    <path d="M250,1000 C260,950 330,925 420,915 L520,915 C610,925 680,945 700,995 C715,1090 690,1180 665,1260 C650,1360 640,1440 630,1520 L330,1520 C320,1440 300,1360 285,1260 C260,1180 240,1090 250,1000 Z" fill="${S.base}"/>
    <!-- shadow side (light from upper right) -->
    <path d="M250,1000 C260,950 330,925 420,915 L425,960 C380,1000 360,1060 365,1130 C370,1250 380,1380 395,1520 L330,1520 C320,1440 300,1360 285,1260 C260,1180 240,1090 250,1000 Z" fill="${S.shadow}"/>
    <!-- pectorals -->
    <path d="M330,1010 C380,990 450,995 470,1035 C470,1090 440,1130 380,1130 C340,1125 320,1080 330,1010 Z" fill="${S.shadow}" opacity="0.55"/>
    <path d="M490,1035 C510,995 585,990 635,1010 C645,1080 625,1125 585,1130 C525,1130 492,1090 490,1035 Z" fill="${S.light}" opacity="0.55"/>
    <path d="M370,1132 C420,1145 450,1140 476,1120 M490,1120 C520,1145 560,1148 610,1132" stroke="${S.deep}" stroke-width="6" fill="none" stroke-linecap="round" opacity="0.7"/>
    <!-- abs -->
    <path d="M478,1150 L480,1470" stroke="${S.deep}" stroke-width="5" opacity="0.55"/>
    <path d="M420,1205 Q450,1215 474,1205 M486,1205 Q515,1215 545,1203 M420,1290 Q450,1300 474,1290 M486,1290 Q515,1300 545,1290 M425,1375 Q452,1385 474,1378 M486,1378 Q512,1385 540,1375" stroke="${S.deep}" stroke-width="5" fill="none" opacity="0.45" stroke-linecap="round"/>
    <path d="M500,1160 Q530,1180 540,1200 M500,1245 Q530,1262 542,1282 M500,1330 Q528,1345 538,1365" stroke="${S.light}" stroke-width="7" fill="none" opacity="0.5" stroke-linecap="round"/>
    <!-- warm rim on the lit edge -->
    <path d="M700,995 C715,1090 690,1180 665,1260 C650,1360 640,1440 630,1520" stroke="${S.rim}" stroke-width="8" fill="none" opacity="0.85" filter="url(#blur3)"/>
  </g>

  <!-- angavastram across chest: left shoulder → right hip -->
  <g filter="url(#paint)">
    <path d="M255,990 C300,940 360,925 400,930 C470,1080 560,1250 655,1380 C640,1420 625,1450 600,1470 C510,1330 400,1160 255,990 Z" fill="${YELLOW.base}"/>
    <path d="M255,990 C300,940 330,935 360,932 C430,1080 520,1250 615,1440 L600,1470 C510,1330 400,1160 255,990 Z" fill="${YELLOW.shadow}" opacity="0.8"/>
    <path d="M400,940 C470,1080 560,1240 650,1370" stroke="${YELLOW.light}" stroke-width="6" fill="none" opacity="0.9"/>
    <path d="M330,1000 C400,1090 470,1200 540,1320 M300,990 C360,1070 430,1170 500,1290" stroke="${YELLOW.deep}" stroke-width="3" fill="none" opacity="0.5"/>
  </g>

  ${garland()}

  <!-- necklaces -->
  <g filter="url(#glow)">
    <path d="M410,915 Q470,990 535,915" stroke="url(#goldMetal)" stroke-width="14" fill="none"/>
    <path d="M385,930 Q470,1060 560,930" stroke="url(#goldMetal)" stroke-width="9" fill="none"/>
    <circle cx="470" cy="985" r="15" fill="#c0263a" stroke="${P.gold}" stroke-width="5"/>
    <circle cx="472" cy="1035" r="9" fill="#2a8a6a" stroke="${P.gold}" stroke-width="4"/>
  </g>

  <!-- ===== dhoti (pitambara) + waist sash ===== -->
  <g filter="url(#paint)">
    <path d="M300,1500 L660,1500 C720,1640 760,1800 790,1920 L190,1920 C210,1800 250,1640 300,1500 Z" fill="${YELLOW.base}"/>
    <path d="M300,1500 L420,1500 C400,1640 380,1800 370,1920 L190,1920 C210,1800 250,1640 300,1500 Z" fill="${YELLOW.shadow}"/>
    <path d="M470,1530 C480,1650 470,1800 460,1920 M560,1530 C590,1650 610,1800 640,1920 M380,1530 C360,1650 330,1800 300,1920" stroke="${YELLOW.deep}" stroke-width="5" fill="none" opacity="0.55"/>
    <path d="M600,1520 C640,1640 680,1780 720,1920" stroke="${YELLOW.light}" stroke-width="10" fill="none" opacity="0.8"/>
  </g>
  <g filter="url(#glow)">
    <path d="M300,1480 Q480,1540 665,1480 L670,1530 Q480,1590 295,1530 Z" fill="url(#goldMetal)"/>
    <circle cx="480" cy="1538" r="16" fill="#c0263a" stroke="${P.goldCore}" stroke-width="4"/>
    <circle cx="390" cy="1525" r="8" fill="#2a8a6a"/><circle cx="570" cy="1525" r="8" fill="#2a8a6a"/>
  </g>

  <!-- ===== left arm (viewer's left), holding the flute ===== -->
  <g filter="url(#paint)">
    <path d="M255,995 C215,1040 195,1140 190,1240 C188,1300 205,1380 230,1450 L290,1450 C285,1380 280,1300 285,1240 C292,1150 300,1080 310,1030 Z" fill="${S.shadow}"/>
    <path d="M290,1040 C285,1130 278,1220 282,1300 C284,1360 290,1410 292,1450 L270,1450 C262,1380 258,1300 262,1220 C266,1140 275,1080 290,1040 Z" fill="${S.base}" opacity="0.8"/>
    <!-- armband -->
    <path d="M200,1120 Q245,1140 300,1118 L298,1150 Q245,1172 197,1152 Z" fill="url(#goldMetal)"/>
    <!-- bracelet -->
    <path d="M222,1420 Q258,1432 296,1418 L296,1444 Q258,1458 222,1446 Z" fill="url(#goldMetal)"/>
  </g>
  <!-- flute -->
  <g filter="url(#paint)">
    <path d="M110,1640 L420,1385" stroke="#5a3418" stroke-width="22" stroke-linecap="round"/>
    <path d="M112,1632 L418,1378" stroke="#9a6a34" stroke-width="8" stroke-linecap="round"/>
    <circle cx="180" cy="1583" r="4" fill="#2a160a"/><circle cx="210" cy="1558" r="4" fill="#2a160a"/><circle cx="240" cy="1533" r="4" fill="#2a160a"/><circle cx="330" cy="1459" r="4" fill="#2a160a"/>
    <path d="M150,1600 l14,16 M380,1410 l14,16" stroke="${P.gold}" stroke-width="7"/>
    <path d="M395,1398 q30,10 40,45 q-20,-10 -45,-15" fill="#d63a4a"/>
  </g>
  <!-- hand gripping flute -->
  <g filter="url(#paint)">
    <path d="M225,1445 C215,1470 220,1520 245,1540 C270,1555 300,1545 312,1520 C322,1495 315,1465 298,1445 Z" fill="${S.shadow}"/>
    <path d="M250,1470 Q275,1470 300,1462 M248,1495 Q275,1495 305,1488 M250,1518 Q275,1520 302,1512" stroke="${S.deep}" stroke-width="4" fill="none"/>
    <path d="M290,1450 C305,1470 312,1495 310,1520" stroke="${S.light}" stroke-width="5" fill="none" opacity="0.6"/>
  </g>

  <!-- ===== right arm (viewer's right), raised, chakra on index finger ===== -->
  <g filter="url(#paint)">
    <!-- upper arm: shoulder → elbow (out and slightly down) -->
    <path d="M640,950 C700,930 780,940 860,960 C900,975 915,1010 900,1040 C860,1060 790,1050 720,1045 C690,1040 660,1020 640,950 Z" fill="${S.base}"/>
    <path d="M660,1020 C720,1048 800,1056 900,1040 C880,1060 800,1070 720,1062 C690,1058 668,1045 660,1020 Z" fill="${S.shadow}"/>
    <path d="M700,935 C780,925 850,940 885,965" stroke="${S.rim}" stroke-width="8" fill="none" opacity="0.9" filter="url(#blur3)"/>
    <!-- forearm: elbow → wrist (up) -->
    <path d="M845,1035 C820,960 805,860 805,760 C805,720 812,690 820,670 L878,672 C885,700 888,740 888,780 C890,880 905,960 910,1030 Z" fill="${S.base}"/>
    <path d="M845,1035 C820,960 805,860 805,760 C805,720 812,690 820,670 L842,671 C836,720 836,800 845,880 C852,950 865,1000 875,1035 Z" fill="${S.shadow}"/>
    <path d="M880,690 C890,780 893,880 908,1020" stroke="${S.rim}" stroke-width="9" fill="none" opacity="0.95" filter="url(#blur3)"/>
    <!-- armband + bracelet -->
    <path d="M745,938 Q760,990 752,1050 L780,1052 Q790,990 774,936 Z" fill="url(#goldMetal)"/>
    <path d="M812,700 Q848,712 884,700 L886,730 Q848,744 810,730 Z" fill="url(#goldMetal)"/>
    <!-- fist -->
    <path d="M800,600 C795,580 805,565 825,562 L870,560 C892,562 900,580 898,605 L895,660 C893,680 880,690 850,690 C820,690 808,680 804,660 Z" fill="${S.base}"/>
    <path d="M806,600 Q830,606 860,600 M806,628 Q832,634 864,628 M808,654 Q834,660 866,654" stroke="${S.deep}" stroke-width="4" fill="none" opacity="0.8"/>
    <!-- thumb -->
    <path d="M806,592 C796,618 812,646 852,644 C868,643 872,630 862,622 C840,624 824,614 820,594 Z" fill="${S.light}" stroke="${S.deep}" stroke-width="3"/>
    <!-- raised index finger -->
    <path d="M858,565 C856,540 857,515 860,498 C862,485 880,485 882,498 C885,515 884,540 882,565 Z" fill="${S.base}"/>
    <path d="M880,500 C884,520 884,545 882,565" stroke="${S.rim}" stroke-width="6" fill="none" filter="url(#blur3)"/>
    <path d="M870,565 C880,580 890,600 898,605" stroke="${S.rim}" stroke-width="7" fill="none" opacity="0.9" filter="url(#blur3)"/>
  </g>

  ${chakra(CH)}

  <!-- ===== neck + head ===== -->
  <g filter="url(#paint)">
    <path d="M425,800 L515,800 L522,925 Q470,945 418,925 Z" fill="${S.base}"/>
    <path d="M425,800 L455,800 L452,935 Q430,932 418,925 Z" fill="${S.shadow}"/>
    <path d="M430,860 Q470,885 512,860" stroke="${S.deep}" stroke-width="6" fill="none" opacity="0.6"/>
    <!-- face -->
    <path d="M372,660 C372,600 415,570 470,570 C525,570 568,600 568,660 C568,720 560,770 535,805 C515,832 492,845 470,845 C448,845 425,832 405,805 C380,770 372,720 372,660 Z" fill="${S.base}"/>
    <!-- shadow on the far (left) side of the face -->
    <path d="M372,660 C372,600 415,570 452,570 C420,610 410,660 415,720 C420,770 440,815 470,845 C448,845 425,832 405,805 C380,770 372,720 372,660 Z" fill="${S.shadow}"/>
    <!-- cheek light + rim -->
    <ellipse cx="520" cy="730" rx="32" ry="22" fill="${S.light}" opacity="0.55"/>
    <path d="M566,650 C568,715 558,770 535,805" stroke="${S.rim}" stroke-width="7" fill="none" filter="url(#blur3)"/>
    <!-- ears -->
    <path d="M372,690 C355,690 352,730 368,745" fill="${S.shadow}"/>
    <path d="M568,690 C585,690 588,730 572,745" fill="${S.base}"/>
  </g>

  <!-- face features -->
  <g filter="url(#paint)">
    <!-- brows -->
    <path d="M405,668 Q430,652 458,664" stroke="${P.hair}" stroke-width="8" fill="none" stroke-linecap="round"/>
    <path d="M482,664 Q510,652 537,668" stroke="${P.hair}" stroke-width="8" fill="none" stroke-linecap="round"/>
    <!-- closed serene eyes, long lashes, faint golden glow -->
    <path d="M410,700 Q432,716 456,702" stroke="${P.hair}" stroke-width="6" fill="none" stroke-linecap="round"/>
    <path d="M484,702 Q508,716 532,700" stroke="${P.hair}" stroke-width="6" fill="none" stroke-linecap="round"/>
    <path d="M412,703 l-8,6 M456,704 l7,5 M484,704 l-7,5 M530,703 l8,6" stroke="${P.hair}" stroke-width="4" stroke-linecap="round"/>
    <path d="M414,708 Q432,720 452,710 M488,710 Q508,720 528,708" stroke="${P.gold}" stroke-width="2" fill="none" opacity="0.8" filter="url(#glow)"/>
    <!-- nose -->
    <path d="M470,705 C468,735 462,755 458,768 Q470,778 484,768" stroke="${S.deep}" stroke-width="4" fill="none" stroke-linecap="round"/>
    <path d="M474,712 C476,740 480,755 482,762" stroke="${S.light}" stroke-width="4" fill="none" opacity="0.7"/>
    <!-- lips: soft knowing smile -->
    <path d="M440,798 Q470,814 502,796" stroke="#5a1d38" stroke-width="5" fill="none" stroke-linecap="round"/>
    <path d="M448,800 Q470,824 496,799 Q470,810 448,800 Z" fill="#8a2f55"/>
    <path d="M436,795 q-4,4 -2,8 M506,793 q4,4 2,8" stroke="#5a1d38" stroke-width="3" fill="none"/>
    <!-- tilak (urdhva pundra) -->
    <path d="M455,662 L452,600 M485,662 L488,600" stroke="#f6f1e2" stroke-width="7" stroke-linecap="round"/>
    <path d="M470,664 L470,604" stroke="#d01f3a" stroke-width="6" stroke-linecap="round"/>
    <path d="M455,662 Q470,676 485,662" stroke="#f6f1e2" stroke-width="7" fill="none"/>
  </g>

  <!-- earrings (makara kundala) -->
  <g filter="url(#glow)">
    <path d="M360,745 q-22,25 -8,55 q18,22 34,-4 q8,-25 -14,-26 Z" fill="url(#goldMetal)"/>
    <circle cx="364" cy="790" r="8" fill="#c0263a"/>
    <path d="M580,745 q22,25 8,55 q-18,22 -34,-4 q-8,-25 14,-26 Z" fill="url(#goldMetal)"/>
    <circle cx="576" cy="790" r="8" fill="#c0263a"/>
  </g>

  <!-- front hair strands framing the face -->
  <g filter="url(#paintSoft)">
    <path d="M375,620 C350,700 345,780 330,860 C360,800 372,720 385,650 Z" fill="${P.hair}"/>
    <path d="M565,620 C590,700 600,790 620,870 C585,810 570,720 555,650 Z" fill="${P.hair}"/>
    <path d="M380,600 C400,585 420,580 445,585 C420,590 400,600 385,620 Z M560,600 C540,585 520,580 495,585 C520,590 540,600 555,620 Z" fill="${P.hair}"/>
  </g>

  <!-- peacock feather (behind crown top) -->
  ${peacockFeather(420, 470, -2.05, 290)}

  <!-- crown (mukut): layered lotus-petal tiers -->
  <g filter="url(#glow)">
    <path d="M355,615 C350,565 372,525 402,500 C398,470 410,440 432,425 C440,400 455,380 470,350 C485,380 500,400 508,425 C530,440 542,470 538,500 C568,525 590,565 585,615 Q470,590 355,615 Z" fill="url(#goldMetal)" stroke="#7a5414" stroke-width="3"/>
    <path d="M380,598 C385,560 400,535 425,520 Q470,540 515,520 C540,535 555,560 560,598 Q470,578 380,598 Z" fill="${P.goldDeep}" opacity="0.7"/>
    <path d="M405,515 Q470,470 535,515 M425,455 Q470,425 515,455" stroke="#fff3c4" stroke-width="3" fill="none" opacity="0.9"/>
    <path d="M362,602 Q470,578 578,602 L580,628 Q470,604 360,628 Z" fill="${P.goldDeep}" stroke="${P.goldCore}" stroke-width="2"/>
    <path d="M372,616 Q470,594 568,616" stroke="#fff3c4" stroke-width="3" fill="none" stroke-dasharray="3 9"/>
    <path d="M470,470 l22,40 l-22,40 l-22,-40 Z" fill="#c0263a" stroke="${P.goldCore}" stroke-width="4"/>
    <circle cx="470" cy="510" r="7" fill="#ffd2d2"/>
    <circle cx="412" cy="565" r="10" fill="#2a8a6a" stroke="${P.goldCore}" stroke-width="3"/>
    <circle cx="528" cy="565" r="10" fill="#2a8a6a" stroke="${P.goldCore}" stroke-width="3"/>
    <circle cx="440" cy="440" r="6" fill="#2a8a6a"/><circle cx="500" cy="440" r="6" fill="#2a8a6a"/>
    <path d="M470,350 l9,-22 l-9,-14 l-9,14 Z" fill="${P.goldCore}"/>
    <!-- pearl strings hanging from the crown band -->
    <path d="M368,626 q-6,40 -22,70 M572,626 q6,40 22,70" stroke="#f3ead2" stroke-width="5" stroke-dasharray="1 9" stroke-linecap="round" fill="none"/>
  </g>

  ${embers({ w: W, h: H, count: 90, seed: 77, cx: CH.x, cy: CH.y + 80, spread: 0.42, minR: 1.5, maxR: 5.5 })}
  ${embers({ w: W, h: H, count: 30, seed: 78, minR: 1, maxR: 3 })}
  ${finish({ w: W, h: H, grain: 0.16 })}
  `;
  return svgDoc({ w: W, h: H, body });
}
