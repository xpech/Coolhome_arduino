// CoolHome - JS commun
async function api(path, options) {
  const r = await fetch(path, options);
  if (!r.ok) throw new Error('HTTP ' + r.status);
  return r.json();
}

async function getJSON(path) { return api(path); }
async function postJSON(path, data) {
  return api(path, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(data)
  });
}

function nav(active) {
  const links = [
    ['/', 'Accueil'],
    ['/setup', 'Setup'],
    ['/program', 'Programme'],
    ['/historique', 'Historique'],
    ['/update', 'Mise à jour']
  ];
  return '<nav><div class="wrap">' +
    '<a class="brand" href="/">CoolHome</a>' +
    links.map(l =>
      '<a class="link' + (l[0] === active ? ' active' : '') + '" href="' + l[0] + '">' + l[1] + '</a>'
    ).join('') +
    '<span class="meta" id="meta"></span>' +
    '</div></nav>';
}

function renderNav(active) {
  const h = document.getElementById('nav');
  if (h) h.innerHTML = nav(active);
  // remplir la méta (version, plateforme, état)
  getJSON('/json').then(d => {
    const m = document.getElementById('meta');
    if (m) m.textContent = 'v' + d.version + ' (' + d.platform + ') · ' +
                           d.temperature + '° · ' + d.humidity + '%';
  }).catch(() => {});
}

function fmtTime(ts) {
  const d = new Date(ts * 1000);
  return d.toLocaleDateString('fr-FR', { day: '2-digit', month: '2-digit' }) + ' ' +
         d.toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' });
}
