'use strict';

const $ = selector => document.querySelector(selector);
const $$ = selector => Array.from(document.querySelectorAll(selector));
const studio = $('#studio');
const settings = $('#settings');
const chat = $('#conversation');
const input = $('#message');
const search = $('#search');
const mobile = matchMedia('(max-width:680px)');
const small = matchMedia('(max-width:870px)');
let current = 0;
let en = false;
let unread = false;

const colors = [
  ['#56dfe7', '#0a758a', 'Бирюзовый', 'Turquoise'],
  ['#609cff', '#245cb6', 'Синий', 'Blue'],
  ['#ae87ff', '#7447b1', 'Фиолетовый', 'Purple'],
  ['#fc86b5', '#a93468', 'Розовый', 'Pink'],
  ['#ffb45c', '#9c5710', 'Оранжевый', 'Orange'],
  ['#5ce1aa', '#137458', 'Зелёный', 'Green']
];
const chats = [
  {photo:0, name:['Алиса Белова','Alice Belova'], time:'18:42', content:[
    ['Смотри, какой вид! 😍','Look at this view! 😍','18:39','peaks'],
    ['Вот это красота! Где это?','That’s beautiful! Where is it?','18:40',true],
    ['В Альпах. Поедем летом?','The Alps. Let’s go this summer?','18:42']
  ]},
  {photo:1, name:['Максим Волков','Max Volkov'],time:'18:31',count:2,content:[
    ['Нашёл пару мест для съёмки','Found a couple of spots for the shoot','18:21'],
    ['Покажешь?','Can I see?','18:26',true],
    ['У моря сегодня идеально','The coast is perfect today','18:30','coast'],
    ['Встречаемся в семь?','Meet at seven?','18:31']
  ]},
  {photo:'oxygen', name:['Oxygen Team','Oxygen Team'],time:'18:20',group:true,content:[
    ['Какой фон оставим в демо?','Which background should we use in the demo?','18:12'],
    ['Мне нравится сияние','I like the northern lights','18:16',true],
    ['Обновили палитру тем ✨','Updated the theme palette ✨','18:20','aurora']
  ]},
  {photo:3, name:['Соня Ли','Sonya Lee'],time:'17:56',count:1,content:[
    ['Сегодня слушаем джаз?','Are we listening to jazz tonight?','17:50',true],
    ['Как раз собрала плейлист','I just made a playlist','17:53'],
    ['Сейчас отправлю 🎧','Sending it over 🎧','17:56']
  ]},
  {photo:7, name:['Путешествия','Travel club'],time:'17:28',group:true,content:[
    ['Тот самый берег','That very beach','17:15','coast'],
    ['Успели к закату?','In time for sunset?','17:18',true],
    ['Да, успели!','Yes, we made it!','17:28']
  ]},
  {photo:4, name:['Даниил Орлов','Daniil Orlov'],time:'16:49',content:[
    ['Как тебе новый фон?','How do you like the new wallpaper?','16:37',true],
    ['Собрал тему под цвет обоев','I matched the theme to it','16:41'],
    ['Получилось здорово!','It looks great!','16:49']
  ]},
  {photo:2, name:['Семья','Family'],time:'16:10',group:true,content:[
    ['Он опять уснул на клавиатуре','He fell asleep on the keyboard again','16:02'],
    ['Пусть отдыхает 😄','Let him rest 😄','16:08',true],
    ['Главный в доме 🐈','Boss of the house 🐈','16:10']
  ]}
];
for (const person of chats) person.draft = '';
const tr = (ru,eng) => en ? eng : ru;
const photoURL = person => person.photo === 'oxygen' ? 'assets/oxygen.svg' : 'assets/person-' + person.photo + '.webp';

function el(tag, name, text) {
  const item = document.createElement(tag);
  if (name) item.className = name;
  if (text !== undefined) item.textContent = text;
  return item;
}

function renderList() {
  const list = $('#people');
  list.replaceChildren();
  chats.forEach((person,i) => {
    const name = person.name[+en];
    if ((unread && !person.count) || !name.toLowerCase().includes(search.value.toLowerCase().trim())) return;
    const row = el('button','contact');
    row.type = 'button';
    row.setAttribute('aria-pressed',String(i===current));
    const pic = el('img','avatar');
    pic.alt = '';
    pic.src = photoURL(person);
    const last = person.content.at(-1);
    row.append(pic,el('strong','',name),el('time','',last[2]),
      el('span','snippet' + (person.count ? ' unread' : ''),last[+en]));
    if (person.count) row.append(el('span','badge',person.count));
    row.addEventListener('click', () => {
      current = i;
      person.count = 0;
      studio.classList.remove('show-contacts');
      renderList();
      renderChat();
      if (small.matches) $('#open-contacts').focus({preventScroll:true});
      else list.querySelector('[aria-pressed=true]')?.focus({preventScroll:true});
    });
    list.append(row);
  });
  $('#no-results').hidden = list.childElementCount > 0;
}
function addBubble(entry) {
  const media = typeof entry[3] === 'string';
  const mine = entry[3] === true;
  const bubble = el('div', 'bubble' + (mine ? ' mine' : media ? ' photo' : ''));
  const line = el('p','',entry[+en]);
  if (media) {
    const pic = el('img');
    pic.src = 'assets/' + entry[3] + '.webp';
    pic.alt = ({peaks:tr('Озеро в горах','Alpine lake'),coast:tr('Берег на закате','Sunset beach'),aurora:tr('Северное сияние','Northern lights')})[entry[3]];
    bubble.append(pic);
  }
  const time = el('time','',entry[2]);
  if (mine) time.insertAdjacentHTML('beforeend','<svg class="icon" aria-hidden="true"><use href="assets/icons.svg#CheckCheck"/></svg>');
  line.append(time);
  bubble.append(line);
  chat.append(bubble);
}
function renderChat() {
  const person = chats[current];
  $('#contact-name').textContent = person.name[+en];
  $('#avatar').src = photoURL(person);
  $('#presence').textContent = person.group ? tr('групповой чат','group chat') : tr('в сети','online');
  chat.replaceChildren(el('span','day',tr('Сегодня','Today')));
  person.content.forEach(addBubble);
  input.value = person.draft;
  chat.scrollTop = chat.scrollHeight;
}
search.addEventListener('input',renderList);
$('#filter').onclick = () => {
  unread = !unread;
  $('#filter').setAttribute('aria-pressed',String(unread));
  renderList();
};
$('#open-contacts').onclick = () => {
  studio.classList.add('show-contacts');
  $('#close-contacts').focus({preventScroll:true});
};
$('#close-contacts').onclick = () => {
  studio.classList.remove('show-contacts');
  $('#open-contacts').focus({preventScroll:true});
};
input.oninput = () => chats[current].draft = input.value;
$('#composer').onsubmit = event => {
  event.preventDefault();
  const value = input.value.trim();
  if (value) {
    const when = new Date().toLocaleTimeString('en-GB',{hour:'2-digit',minute:'2-digit'});
    const entry = [value,value,when,true];
    chats[current].content.push(entry);
    addBubble(entry);
    chat.scrollTop = chat.scrollHeight;
    chats[current].draft = input.value = '';
    renderList();
  }
  input.focus({preventScroll:true});
};
for (const emoji of ['😍','💙','👍','✨','🔥','👏']) {
  const btn = el('button','',emoji);
  btn.type = 'button';
  btn.onclick = () => {
    if (input.value.length + emoji.length <= input.maxLength) {
      input.setRangeText(emoji,input.selectionStart,input.selectionEnd,'end');
      chats[current].draft = input.value;
    }
    input.focus({preventScroll:true});
    popover('emoji','emojis',false);
  };
  $('#emojis').append(btn);
}

colors.forEach(([accent, ,ru,eng],i) => {
  const label = el('label');
  label.style.setProperty('--swatch',accent);
  const choice = el('input');
  choice.type = 'radio';
  choice.name = 'accent';
  choice.value = i;
  choice.defaultChecked = i === 0;
  choice.setAttribute('aria-label',ru);
  choice.dataset.label = eng;
  label.append(choice);
  label.insertAdjacentHTML('beforeend','<svg class="icon" aria-hidden="true"><use href="assets/icons.svg#Check"/></svg>');
  $('#swatches').append(label);
});
function updateAppearance() {
  const fields = settings.elements;
  const [accent,out] = colors[fields.accent.value];
  studio.style.setProperty('--accent',accent);
  studio.style.setProperty('--out',out);
  studio.style.setProperty('--round',fields.radius.value+'px');
  studio.style.setProperty('--wall','url("assets/'+fields.wall.value+'.webp")');
  studio.dataset.shape = fields.shape.value;
  fields.radius.style.setProperty('--progress',fields.radius.value / fields.radius.max * 100+'%');
  $('#value').value = fields.radius.value+' px';
}
settings.oninput = updateAppearance;
settings.onreset = () => requestAnimationFrame(updateAppearance);
settings.onsubmit = e => e.preventDefault();
function edit(open) {
  studio.classList.toggle('closed', !open);
  $('#edit').setAttribute('aria-expanded',String(open));
}
$('#edit').onclick = () => {
  edit(studio.classList.contains('closed'));
  if (!studio.classList.contains('closed') && mobile.matches && !document.body.classList.contains('expanded')) {
    settings.scrollIntoView({block:'nearest'});
  }
};
function expand(on) {
  document.body.classList.toggle('expanded',on);
  $('#zoom use').setAttribute('href','assets/icons.svg#'+(on ? 'Minimize2' : 'Maximize2'));
  $('#zoom').setAttribute('aria-label',on ? tr('Свернуть макет','Exit expanded view') : tr('Развернуть макет','Expand preview'));
  $('#zoom').title = $('#zoom').getAttribute('aria-label');
  for (const section of $$('.nav, .intro, main>.section, footer')) section.inert = on;
  if (on && mobile.matches) edit(false);
  if (!on) studio.scrollIntoView({block:'center',behavior:'instant'});
}
$('#zoom').onclick = () => expand(!document.body.classList.contains('expanded'));
for (const anchor of $$('[href="#studio"]')) {
  anchor.addEventListener('click',() => {
    edit(true);
    studio.classList.remove('show-contacts');
  });
}
small.addEventListener('change',() => studio.classList.remove('show-contacts'));

function popover(control,menu,open) {
  const trigger = $('#'+control);
  trigger.setAttribute('aria-expanded',String(open));
  if (menu === 'links') $('#links').classList.toggle('open',open);
  else $('#'+menu).hidden = !open;
}
for (const [control,menu] of [['menu','links'],['language','lang-list'],['emoji','emojis']]) {
  const trigger = $('#'+control);
  trigger.onclick = () => popover(control,menu,trigger.getAttribute('aria-expanded') !== 'true');
  document.addEventListener('click',e => {
    if (!trigger.contains(e.target)) popover(control,menu,false);
  });
}
addEventListener('keydown',e => {
  if (e.key !== 'Escape' || $('#build').open) return;
  if (!$('#emojis').hidden) {
    popover('emoji','emojis',false);
    input.focus({preventScroll:true});
  } else if (studio.classList.contains('show-contacts')) $('#close-contacts').click();
  else if (document.body.classList.contains('expanded')) expand(false);
  else if (!$('#lang-list').hidden) {
    popover('language','lang-list',false);
    $('#language').focus();
  } else if ($('#links').classList.contains('open')) {
    popover('menu','links',false);
    $('#menu').focus();
  }
});
function language(value) {
  en = value === 'en';
  document.documentElement.lang = value;
  document.title = tr('OxygenGram — Telegram для Windows с редактором тем','OxygenGram — Telegram for Windows with a theme editor');
  for (const node of $$('[data-en]')) {
    node.dataset.ru ??= node.textContent;
    node.textContent = tr(node.dataset.ru,node.dataset.en);
  }
  for (const node of $$('[data-label]')) {
    node.dataset.ruLabel ??= node.getAttribute('aria-label');
    node.setAttribute('aria-label',tr(node.dataset.ruLabel,node.dataset.label));
    if (node.matches('button,a')) node.title = node.getAttribute('aria-label');
  }
  $('#language span').textContent = value.toUpperCase();
  $('#links').setAttribute('aria-label',tr('Навигация','Navigation'));
  for (const option of $$('[data-language]')) option.setAttribute('aria-pressed',String(option.dataset.language === value));
  search.placeholder = tr('Поиск','Search');
  input.placeholder = tr('Сообщение…','Message…');
  renderChat();
  renderList();
}
for (const option of $$('[data-language]')) {
  option.onclick = () => {
    language(option.dataset.language);
    $('#language').focus({preventScroll:true});
  };
}

// A public, read-only status check on demand. No GitHub key or chat data.
const modal = $('#build');
const api = 'https://api.github.com/repos/foit23/OxygenGram/';
const branch = 'feature/oxygen-theme-engine-v1-foundation';
async function query(path) {
  const response = await fetch(api+path,{credentials:'omit',referrerPolicy:'no-referrer',signal:AbortSignal.timeout(6200)});
  if (!response.ok) throw Error(response.status);
  return response.json();
}
let attempt = 0;
async function checkBuild() {
  const id = ++attempt;
  const status = $('#build-status');
  const runs = $('#runs');
  const home = 'https://github.com/foit23/OxygenGram/';
  runs.href = home+'actions/workflows/win.yml';
  status.textContent = tr('Проверяем статус сборки…','Checking the build status…');
  const [versions,actions] = await Promise.allSettled([
    query('releases?per_page=10'),
    query('actions/workflows/win.yml/runs?branch='+encodeURIComponent(branch)+'&event=pull_request&per_page=1')
  ]);
  if (id !== attempt) return;
  const winRelease = Array.isArray(versions.value) && versions.value.find(release => release.assets?.some(a => /\.(exe|msi)$|(?:x64|win|portable).*\.zip$/i.test(a.name)));
  const run = actions.value?.workflow_runs?.[0];
  if (run && Number.isSafeInteger(run.id)) runs.href = home+'actions/runs/'+run.id;
  if (winRelease) {
    status.textContent = tr('Доступна версия ','Available version ')+winRelease.tag_name+tr('. Файлы для Windows находятся в разделе релизов.','. Find the Windows files in Releases.');
    return;
  }
  if (!run) {
    status.textContent = tr('Статус сейчас недоступен. Проверьте релизы и сборки на GitHub.','Status unavailable. Check releases and builds on GitHub.');
    return;
  }
  let detail = tr('Тестовая сборка ожидает запуска.','The test build is waiting to start.');
  if (run.status === 'in_progress') detail = tr('Тестовая сборка выполняется.','The test build is running.');
  if (run.status === 'completed') detail = ({
    success:tr('Тестовая сборка прошла успешно.','The test build passed.'),
    cancelled:tr('Последняя тестовая сборка отменена.','The latest test build was cancelled.')
  })[run.conclusion] || tr('Тестовая сборка не прошла.','The test build did not pass.');
  status.textContent = detail + (versions.status === 'fulfilled' ?
    tr(' Публичной версии для Windows пока нет.',' No public Windows version is available yet.') :
    tr(' Проверьте доступные версии в релизах.',' Check Releases for available versions.'));
}
$('[data-build]').onclick = () => {modal.showModal();checkBuild()};
$('.close').onclick = () => modal.close();
modal.addEventListener('click',e => {
  if (e.target !== modal) return;
  const rect = modal.getBoundingClientRect();
  if (e.clientX < rect.left || e.clientX > rect.right || e.clientY < rect.top || e.clientY > rect.bottom) modal.close();
});
updateAppearance();
language('ru');
